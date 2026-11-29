#!/usr/bin/env python3
"""Stage SDK metadata and package a local build directory for console testing."""
import argparse
import os
from pathlib import Path
import shutil
import subprocess
from build import ROOT, SDK

parser = argparse.ArgumentParser(description=__doc__)
parser.add_argument('build_dir', type=Path)
args = parser.parse_args()
out = args.build_dir.resolve()
stage = out/'app0'
game = (stage/'disc.bin').is_file()
title = 'Worms Armageddon Recomp Test' if game else 'PS1 Recomp Smoke Test'
version_file = out/'app-version.txt'
version = version_file.read_text().strip() if version_file.exists() else (
    '0.02' if (out/'front/front_table.c').is_file() else '0.01')
tid = 'WRMS02332' if game else 'PSRC00001'
cid = f'IV0000-{tid}_00-PS1RECOMPTEST001'
pkg = SDK/'bin/linux/PkgTool.Core'
os.environ['OO_PS4_TOOLCHAIN'] = str(SDK)
os.environ['DOTNET_BUNDLE_EXTRACT_BASE_DIR'] = str(out/'dotnet-cache')
os.environ.setdefault('DOTNET_SYSTEM_GLOBALIZATION_INVARIANT', '1')

def run(*args):
    subprocess.run(args, cwd=stage, check=True)

files = ['eboot.bin', 'boot.exe'] + (['disc.bin'] if game else [])
if (stage/'menu.xa').is_file():
    files.append('menu.xa')
for name in files:
    if not (stage/name).is_file():
        parser.error(f'missing {stage/name}')
sample = SDK/'samples/SDL2'
for name in ['sce_sys/icon0.png', 'sce_sys/about/right.sprx',
             'sce_module/libc.prx', 'sce_module/libSceFios2.prx']:
    (stage/name).parent.mkdir(parents=True, exist_ok=True)
    source = sample/name
    if game and name == 'sce_sys/icon0.png':
        source = ROOT/'profiles/worms/assets/icon0.png'
    shutil.copyfile(source, stage/name)
    files.append(name)
sfo = 'sce_sys/param.sfo'
run(pkg, 'sfo_new', sfo)
for key, value in dict(APP_TYPE=1, ATTRIBUTE=0, DOWNLOAD_DATA_SIZE=0, SYSTEM_VER=0,
                       APP_VER=version, CATEGORY='gd', CONTENT_ID=cid, TITLE=title,
                       TITLE_ID=tid, VERSION=version).items():
    integer = isinstance(value, int)
    limit = dict(CONTENT_ID=48, TITLE=128, TITLE_ID=12, CATEGORY=4).get(key, 8)
    run(pkg, 'sfo_setentry', sfo, key, '--type', 'Integer' if integer else 'Utf8',
        '--maxsize', str(4 if integer else limit), '--value', str(value))
run(SDK/'bin/linux/create-gp4', '-out', 'pkg.gp4', '--content-id='+cid,
    '--files', ' '.join(files + [sfo]))
run(pkg, 'pkg_build', 'pkg.gp4', str(out))
print(out/(cid+'.pkg'))
