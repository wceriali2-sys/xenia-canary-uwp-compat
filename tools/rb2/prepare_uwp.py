#!/usr/bin/env python3
"""Prepare the pinned UWP sources and generated MSBuild solution on Windows.

Run from a normal terminal; Visual Studio's compiler environment is imported.
Nothing is installed system-wide and no signing key is generated or downloaded.
"""
from pathlib import Path
import argparse
import base64
import hashlib
import json
import os
import re
import shutil
import subprocess
import sys
import urllib.request
import zipfile

ROOT = Path(__file__).resolve().parents[2]
CPPWINRT_VERSION = '2.0.250303.1'
# SHA512 published in NuGet's catalog entry for this exact version.
CPPWINRT_SHA512 = 'rfnscFmliz4OsAV95SkAaS9YMFrui6cI0mXSc6gRJ5eL65vyWZsAhVthtyXU5usGIGtmiX6urvGuyDlI1gvCkw=='
APP_GUID = '{B235BEC7-29B5-4E46-88DB-0139CADB61CC}'


def run(args, **kwargs):
    print('+', subprocess.list2cmdline(list(map(str, args))), flush=True)
    return subprocess.run(list(map(str, args)), cwd=ROOT, check=True, **kwargs)


def visual_studio(path=None):
    if path:
        install = Path(path).resolve()
    else:
        where = Path(os.environ.get('ProgramFiles(x86)', 'C:/Program Files (x86)')) / 'Microsoft Visual Studio/Installer/vswhere.exe'
        if not where.is_file():
            raise RuntimeError('Install Visual Studio C++/UWP tools or pass --vs-path.')
        install = Path(subprocess.check_output([str(where), '-latest', '-products', '*', '-requires', 'Microsoft.VisualStudio.Component.VC.Tools.x86.x64', '-property', 'installationPath'], text=True).strip())
    vcvars = install / 'VC/Auxiliary/Build/vcvars64.bat'
    if not vcvars.is_file():
        raise RuntimeError('Visual Studio x64 C++ compiler is unavailable: ' + str(vcvars))
    # Pass the complete command line as a string: list2cmdline's backslash
    # escaping is for CRT argv parsing, not cmd.exe's nested quote rules.
    if any(c in str(vcvars) for c in ['"', '%', '&', '<', '>']):
        raise RuntimeError('Unsupported shell metacharacter in Visual Studio path')
    command = 'cmd.exe /d /s /c ""' + str(vcvars) + '" >nul && set"'
    result = subprocess.run(command, capture_output=True, text=True, check=True)
    os.environ.update(dict(s.split('=', 1) for s in result.stdout.splitlines() if '=' in s and not s.startswith('=')))
    return install


def restore_cppwinrt():
    package = ROOT / 'build/packages' / ('Microsoft.Windows.CppWinRT.' + CPPWINRT_VERSION)
    expected = package / 'build/native/Microsoft.Windows.CppWinRT.props'
    if expected.is_file():
        return
    cache = ROOT / 'build/rb2-downloads'
    cache.mkdir(parents=True, exist_ok=True)
    stem = 'microsoft.windows.cppwinrt.' + CPPWINRT_VERSION + '.nupkg'
    url = 'https://api.nuget.org/v3-flatcontainer/microsoft.windows.cppwinrt/' + CPPWINRT_VERSION + '/' + stem
    data = urllib.request.urlopen(url, timeout=120).read()
    if base64.b64encode(hashlib.sha512(data).digest()).decode() != CPPWINRT_SHA512:
        raise RuntimeError('C++/WinRT NuGet SHA512 verification failed')
    archive = cache / stem
    archive.write_bytes(data)
    package.mkdir(parents=True, exist_ok=True)
    with zipfile.ZipFile(archive) as z:
        if z.testzip() is not None:
            raise RuntimeError('Invalid C++/WinRT ZIP')
        for name in z.namelist():
            if not (package / name).resolve().is_relative_to(package.resolve()):
                raise RuntimeError('Unexpected path in NuGet package')
        z.extractall(package)
    if not expected.is_file():
        raise RuntimeError('C++/WinRT package did not contain its MSBuild props')


def configure_zlib(vs):
    cmake = vs / 'Common7/IDE/CommonExtensions/Microsoft/CMake/CMake/bin/cmake.exe'
    ninja = vs / 'Common7/IDE/CommonExtensions/Microsoft/CMake/Ninja/ninja.exe'
    cmake_exe = str(cmake) if cmake.is_file() else shutil.which('cmake')
    if not cmake_exe:
        raise RuntimeError('Install C++ CMake tools in Visual Studio.')
    os.environ['PATH'] = str(ninja.parent) + os.pathsep + os.environ['PATH'] if ninja.is_file() else os.environ['PATH']
    target = ROOT / 'build/rb2-zlib-config'
    run([cmake_exe, '-S', ROOT / 'third_party/zlib-ng', '-B', target, '-G', 'Ninja',
         '-DZLIB_ENABLE_TESTS=OFF', '-DWITH_GTEST=OFF', '-DZLIB_COMPAT=OFF',
         '-DCMAKE_POLICY_VERSION_MINIMUM=3.5'])
    # Premake builds zlib, so it also needs CMake's generated public headers.
    for name in ['zlib-ng.h', 'zconf-ng.h', 'zlib_name_mangling-ng.h', 'gzread.c']:
        shutil.copy2(target / name, ROOT / 'third_party/zlib-ng' / name)


def generate_projection(sdk):
    package = ROOT / 'build/packages' / ('Microsoft.Windows.CppWinRT.' + CPPWINRT_VERSION)
    kit = Path(os.environ.get('WindowsSdkDir', str(Path(os.environ.get('ProgramFiles(x86)', 'C:/Program Files (x86)')) / 'Windows Kits/10')))
    winmd = kit / 'UnionMetadata' / sdk / 'Windows.winmd'
    if not winmd.is_file():
        raise RuntimeError('Missing selected SDK metadata: ' + str(winmd))
    # Generate BEFORE building project references. Otherwise a clean native UI
    # build could pick the SDK projection while the app later generates NuGet's.
    run([package / 'bin/cppwinrt.exe', '-input', winmd, '-output',
         ROOT / 'xenia-canary-uwp/Generated Files', '-base'])


def apply_dependency_patch():
    patch = ROOT / 'tools/rb2/patches/ffmpeg-premake.patch'
    repo = ROOT / 'third_party/FFmpeg'
    args = ['git', '-C', str(repo), 'apply']
    if subprocess.run(args + ['--check', str(patch)], capture_output=True).returncode == 0:
        run(args + [str(patch)])
    elif subprocess.run(args + ['--reverse', '--check', str(patch)], capture_output=True).returncode != 0:
        raise RuntimeError('FFmpeg differs from the pinned sources. Inspect the local changes before applying its compatibility patch.')


def integrate_solution(build_dir=None):
    build = Path(build_dir) if build_dir else ROOT / 'build'
    sln = build / 'xenia.sln'
    data = sln.read_bytes().decode('utf-8-sig')
    newline = '\r\n' if '\r\n' in data else '\n'
    if APP_GUID not in data.upper():
        project = 'Project("{8BC9CEB8-8B4A-11D0-8D11-00A0C91BC942}") = "xenia-canary-uwp", "..\\xenia-canary-uwp\\xenia-canary-uwp.vcxproj", "' + APP_GUID + '"' + newline + 'EndProject' + newline
        data = data.replace(newline + 'Global' + newline, newline + project + 'Global' + newline, 1)
    mapping = APP_GUID + '.Release|Windows.ActiveCfg = Release|x64'
    if mapping not in data:
        section = 'GlobalSection(ProjectConfigurationPlatforms) = postSolution' + newline
        assert section in data
        data = data.replace(section, section + '\t\t' + mapping + newline + '\t\t' + APP_GUID + '.Release|Windows.Build.0 = Release|x64' + newline, 1)
    sln.write_bytes(data.encode('utf-8'))
    for project in build.glob('*.vcxproj'):
        data = project.read_bytes()
        data = re.sub(rb'<DebugInformationFormat>[^<]+</DebugInformationFormat>', b'<DebugInformationFormat>None</DebugInformationFormat>', data)
        data = data.replace(b'<MultiProcessorCompilation>true</MultiProcessorCompilation>', b'<MultiProcessorCompilation>false</MultiProcessorCompilation>')
        if project.name == 'xenia-ui-d3d12.vcxproj':
            # Both native UI and UWP must see the same C++/WinRT projection.
            prefix = b'..\\xenia-canary-uwp\\Generated Files;'
            if prefix not in data:
                data = data.replace(b'<AdditionalIncludeDirectories>', b'<AdditionalIncludeDirectories>' + prefix)
        project.write_bytes(data)
    zlib = build / 'zlib-ng.vcxproj'
    data = zlib.read_bytes()
    if b'gzread.c' not in data:
        data = data.replace(b'<ItemGroup>', b'<ItemGroup>\r\n    <ClCompile Include="..\\third_party\\zlib-ng\\gzread.c" />', 1)
        zlib.write_bytes(data)


def version_header():
    commit = subprocess.check_output(['git', 'rev-parse', 'HEAD'], cwd=ROOT, text=True).strip()
    branch = subprocess.check_output(['git', 'branch', '--show-current'], cwd=ROOT, text=True).strip() or 'detached'
    content = '\n'.join(['#ifndef GENERATED_VERSION_H_', '#define GENERATED_VERSION_H_',
        '#define XE_BUILD_BRANCH ' + json.dumps(branch), '#define XE_BUILD_COMMIT ' + json.dumps(commit),
        '#define XE_BUILD_COMMIT_SHORT ' + json.dumps(commit[:9]), '#define XE_BUILD_DATE __DATE__', '#endif', ''])
    (ROOT / 'build/version.h').write_text(content, encoding='utf-8')


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--vs-path')
    parser.add_argument('--sdk', default='10.0.22621.0')
    parser.add_argument('--toolset', choices=['v143', 'v145'])
    parser.add_argument('--skip-submodules', action='store_true', help='Use already initialized pinned submodules.')
    args = parser.parse_args()
    if os.name != 'nt':
        parser.error('The UWP packaging toolchain requires Windows.')
    vs = visual_studio(args.vs_path)
    if not args.skip_submodules:
        # Nested DXC test dependencies are not required by this UWP target.
        run(['git', 'submodule', 'update', '--init', '--depth', '1', '--jobs', '4'])
    apply_dependency_patch()
    restore_cppwinrt()
    generate_projection(args.sdk)
    configure_zlib(vs)
    run([sys.executable, 'tools/build/premake.py', '--file=premake5.lua', '--os=windows', 'vs2022'])
    integrate_solution()
    version_header()
    toolset = args.toolset or ('v145' if int(os.environ.get('VisualStudioVersion', '17').split('.')[0]) >= 18 else 'v143')
    state = {'vs_path': str(vs), 'sdk': args.sdk, 'toolset': toolset,
             'msbuild': str(vs / 'MSBuild/Current/Bin/MSBuild.exe')}
    (ROOT / 'build/rb2-toolchain.json').write_text(json.dumps(state, indent=2), encoding='utf-8')
    print('Prepared build/xenia.sln. Next: python tools/rb2/build_uwp.py')


if __name__ == '__main__':
    main()
