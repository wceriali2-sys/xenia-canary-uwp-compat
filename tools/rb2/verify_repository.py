#!/usr/bin/env python3
"""Check community docs, profiles, manifest identity and publication hygiene."""
from pathlib import Path
import ast
import json
import re
import subprocess
import sys
import xml.etree.ElementTree as ET

try:
    import tomllib
except ImportError:
    tomllib = None

ROOT = Path(__file__).resolve().parents[2]


def main():
    for p in (ROOT / 'tools/rb2').glob('*.py'):
        ast.parse(p.read_text(encoding='utf-8'), filename=str(p))
    docs = [ROOT / 'README.md', ROOT / 'README.pt-BR.md', ROOT / 'CHANGELOG.md', *(ROOT / 'docs/rb2').glob('*.md')]
    checked = 0
    for p in docs:
        text = p.read_text(encoding='utf-8')
        assert text.count('```') % 2 == 0, ('Unbalanced code fences', p)
        links = re.findall(r'\]\(([^)]+)\)', text) + re.findall(r'(?:src|href)="([^"]+)"', text)
        for link in links:
            if '://' in link or link.startswith(('#', 'mailto:')):
                continue
            path = link.split('#', 1)[0]
            assert (p.parent / path).exists(), ('Broken local link', str(p.relative_to(ROOT)), link)
            checked += 1
    identity = ET.parse(ROOT / 'xenia-canary-uwp/Package.appxmanifest').getroot().find('{*}Identity').attrib
    assert identity['Name'] == 'XeniaUWP.GPUTrace' and identity['Version'] == '1.1.7.11'
    project = (ROOT / 'xenia-canary-uwp/xenia-canary-uwp.vcxproj').read_text(encoding='utf-8-sig')
    assert 'Codex-Xenia' not in project
    assert 'PackageCertificatePassword' not in project and 'PackageCertificateKeyFile' not in project
    assert 'TemporaryKey.pfx' not in project
    assert '<AppxPackageSigningEnabled>False</AppxPackageSigningEnabled>' in project
    if tomllib:
        for name, manual, bypass in [('manual-depth.toml', True, False), ('bypass-fallback.toml', False, True)]:
            cfg = tomllib.loads((ROOT / 'configs/rb2' / name).read_text(encoding='utf-8'))
            assert cfg['D3D12']['rb2_particle_manual_depth'] == manual
            assert cfg['D3D12']['rb2_particle_depth_bypass'] == bypass
            assert cfg['GPU']['draw_resolution_scale_x'] == cfg['GPU']['draw_resolution_scale_y'] == 1
    else:
        print('TOML parsing skipped on Python <3.11; use Python 3.11+ for this optional check.')
    listed = subprocess.check_output(['git', 'ls-files', '-z', '--cached', '--others', '--exclude-standard'], cwd=ROOT).decode().split('\0')
    forbidden = {'.pfx', '.p12', '.key', '.xtr', '.xsh', '.xpso', '.zar', '.xex', '.appxbundle', '.appx'}
    for name in listed:
        path = ROOT / name
        if name and path.is_file():
            assert path.suffix.lower() not in forbidden, ('Unexpected source publication file', name)
    count = sum(x['compatible_draws'] for x in json.loads((ROOT / 'docs/rb2/validation/evidencias-das-capturas.json').read_text()))
    assert count == 312
    assert len(json.loads((ROOT / 'docs/rb2/validation/validacao-shader.json').read_text())['tests']) == 5
    print(f'PASS: Python syntax, {checked} local documentation links, package identity, profiles, evidence and source-file hygiene')


if __name__ == '__main__':
    main()
