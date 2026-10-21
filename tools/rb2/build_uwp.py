#!/usr/bin/env python3
"""Build the prepared UWP target; output remains unsigned by default."""
import argparse
import json
from pathlib import Path
import subprocess

ROOT = Path(__file__).resolve().parents[2]


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--jobs', type=int, default=2)
    parser.add_argument('--validate-only', action='store_true', help='Validate solution mapping without compiling.')
    args = parser.parse_args()
    if args.jobs < 1:
        parser.error('--jobs must be positive')
    state = ROOT / 'build/rb2-toolchain.json'
    if not state.is_file():
        parser.error('Run python tools/rb2/prepare_uwp.py first.')
    cfg = json.loads(state.read_text(encoding='utf-8'))
    cmd = [cfg['msbuild'], str(ROOT / 'build/xenia.sln'),
           '/t:' + ('ValidateSolutionConfiguration' if args.validate_only else 'xenia-canary-uwp'),
           '/p:Configuration=Release', '/p:Platform=Windows', '/p:PlatformToolset=' + cfg['toolset'],
           '/p:WindowsTargetPlatformVersion=' + cfg['sdk'], '/p:AppxPackageSigningEnabled=false',
           '/p:GenerateAppxPackageOnBuild=true', '/m:' + str(args.jobs), '/v:minimal', '/nologo']
    subprocess.run(cmd, cwd=ROOT, check=True)
    if not args.validate_only:
        print('Unsigned bundle: build/AppPackages/xenia-canary-uwp/')
        print('Sign with your own certificate for deployment; see docs/rb2/BUILDING.md.')


if __name__ == '__main__':
    main()
