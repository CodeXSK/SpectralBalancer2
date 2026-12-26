#!/usr/bin/env python3
from pathlib import Path
import shutil, subprocess, sys, struct, plistlib

NAMES={15:['SpectralBalancer11SEM.sem','SpectralBalancerFast11SEM.sem'],16:['SpectralBalancer11SE16.gmpi']}
for version,names in NAMES.items():
    if len(sys.argv)>1 and int(sys.argv[1])!=version: continue
    out=Path('stage')/f'SE{version}';out.mkdir(parents=True,exist_ok=True)
    for name in names:
        mac=sys.platform=='darwin'
        candidates=[p for p in Path(f'build{version}').rglob(name) if (p.is_dir() if mac else p.is_file())]
        if len(candidates)!=1: raise RuntimeError(f'{name}: expected exactly one built module, got {candidates}')
        p=candidates[0]
        if mac:
            with (p/'Contents/Info.plist').open('rb') as f: info=plistlib.load(f)
            binary=p/'Contents/MacOS'/info['CFBundleExecutable']
            arch=subprocess.check_output(['lipo','-archs',str(binary)],text=True).split()
            if not {'x86_64','arm64'}.issubset(arch): raise RuntimeError(f'{name}: not universal: {arch}')
            shutil.copytree(p,out/name,symlinks=True)
        elif sys.platform=='win32':
            with p.open('rb') as f:
                if f.read(2)!=b'MZ':raise RuntimeError('Not a PE binary')
                f.seek(0x3c);off=struct.unpack('<I',f.read(4))[0];f.seek(off)
                if f.read(4)!=b'PE\x00\x00' or struct.unpack('<H',f.read(2))[0]!=0x8664:raise RuntimeError('Not x64 PE')
            shutil.copy2(p,out/name)
        else: raise RuntimeError('Staging is for Windows and macOS runners only.')
        print(p,'->',out/name)
