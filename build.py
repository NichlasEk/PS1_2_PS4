#!/usr/bin/env python3
"""Generate C from a PS-X EXE and build Linux and OpenOrbis launchers."""
import argparse
from concurrent.futures import ThreadPoolExecutor
import hashlib
import json
import os
from pathlib import Path
import re
import shutil
import struct
import subprocess
import sys

ROOT = Path(__file__).resolve().parent
VENDOR = ROOT / 'vendor/psx-recomp'
REV = '56ba6bf5794e360ae83022a36e329960f0707213'
SDK = Path(os.environ.get('OO_PS4_TOOLCHAIN', '/opt/openorbis/OpenOrbis/PS4Toolchain'))


WORMS_BOOT = '96f0bad58b1d18a9dfc593f3e52eee5efe44b430eb8ca3a4be16b5f8e8dbb9c7'
RALPH_BOOT = '0b06145219479726a9360813444c6799f99265f4f78e7e5b999371297fe6e5a8'


def run(*args):
    subprocess.run(args, check=True)


def dependency():
    if not VENDOR.exists():
        VENDOR.parent.mkdir(exist_ok=True)
        run('git', 'clone', 'https://github.com/nicoSWD/psx-recomp.git', VENDOR)
        run('git', '-C', VENDOR, 'checkout', '--detach', REV)
    head = subprocess.check_output(['git', '-C', VENDOR, 'rev-parse', 'HEAD'], text=True).strip()
    if head != REV:
        sys.exit(f'Expected psx-recomp revision {REV}, found {head}')


def disc_boot(path):
    sys.path.insert(0, str(VENDOR / 'tools'))
    from discfs import Disc
    if path.suffix.lower() == '.cue':
        cue = path.read_text(errors='replace')
        tracks = re.findall(r'^\s*TRACK\s+(\d+)\s+(\S+)', cue, re.I | re.M)
        if tracks != [('01', 'MODE2/2352')] or not re.search(r'(?im)^\s*INDEX 01 00:00:00\s*$', cue):
            sys.exit('Supported CUE layout: one MODE2/2352 track with INDEX 01 at 00:00:00')
    disc = Disc(str(path))
    with disc.f:
        if not disc.raw or disc.sector(16)[:6] != b'\x01CD001':
            sys.exit('Expected a MODE2/2352 data track starting at sector zero')
        def read(name):
            sector, size, is_dir = disc.find(name)
            if is_dir or size > 0x201000:
                sys.exit(f'Unexpected size or directory for {name}')
            return disc.read(sector, size)
        cnf = read('SYSTEM.CNF').decode('ascii', errors='replace')
        boot = re.search(r'(?im)^\s*BOOT\s*=\s*cdrom:\s*([^\r\n]+)', cnf)
        if not boot:
            sys.exit('SYSTEM.CNF has no BOOT entry')
        name = boot[1].strip().strip('\\/').split(';')[0]
        return read(name), name, Path(disc.f.name).resolve()


def generate_front(raw, boot, out):
    from discfs import Disc
    from psxrecomp import Analyzer, Image, emit_all
    disc = Disc(str(raw))
    with disc.f:
        lba, size, _ = disc.find('FRONT.BIN')
        data = disc.read(lba, size)
    if hashlib.sha256(data).hexdigest() != 'a1a22825bd70335b3d1f18a8ba280f83e1fb4cc193e204987a3d772e4e555db3':
        sys.exit('Unexpected FRONT.BIN revision for SLES_023.32')
    image = Image(0x800426d0, data)
    entries = struct.unpack_from('<III', boot, 0x800 + 52)
    analyzer = Analyzer(image, entries)
    analyzer.pointer_seeds(None)
    analyzer.run()
    emit_all(analyzer.funcs, image, str(out), 'front', {})
    print(f'FRONT.BIN: generated {len(analyzer.funcs)} functions', flush=True)


def extract_menu_music(raw, target):
    from discfs import Disc
    disc = Disc(str(raw))
    with disc.f:
        first, size, _ = disc.find('MUSIC/MUSIC1.XA')
        sectors, remainder = divmod(size, 2048)
        if remainder or sectors % 8:
            raise ValueError('Unexpected menu XA interleave')
        with target.open('wb') as bank:
            bank.write(struct.pack('<II', first, sectors // 8))
            for offset in range(0, sectors, 8):
                disc.f.seek((first + offset) * 2352)
                sector = disc.f.read(2352)
                if len(sector) != 2352 or sector[16:20] != bytes((1, 0, 0x64, 1)):
                    raise ValueError(f'Unexpected menu XA sector at {first + offset}')
                bank.write(sector[24:2328])


def build_ps4(out, generated, config, raw, front, ralph):
    stage = out / 'app0'
    stage.mkdir(exist_ok=True)
    runtime = VENDOR / 'runtime/src'
    sources = sorted(generated.glob('main_*.c'))
    sources += [p for p in sorted(runtime.glob('*.cpp')) if p.name != 'host.cpp']
    cdrom = out/'cdrom.cpp'
    # Apply file-backed IO to the same CD implementation exercised on Linux.
    run('patch', '--silent', '--output', cdrom, out/'host/cdrom.cpp', ROOT/'patches/orbis-cdrom.patch')
    core = out/'core.cpp'
    run('patch', '--silent', '--output', core, out/'host/core.cpp', ROOT/'patches/orbis-fatal.patch')
    if ralph:
        run('patch', '--silent', core, ROOT/'profiles/little-ralph/damage.patch')
        sources.append(ROOT/'profiles/little-ralph/cheats.cpp')
    sources[sources.index(runtime/'core.cpp')] = core
    sources[sources.index(runtime/'gpu.cpp')] = out/'host/gpu.cpp'
    sources[sources.index(runtime/'bios.cpp')] = out/'host/bios.cpp'
    sources[sources.index(runtime/'spu.cpp')] = out/'host/spu.cpp'
    sources.extend([ROOT/'src/xa_audio.cpp', ROOT/'src/xa_decode.cpp'])
    if front:
        extract_menu_music(raw, stage/'menu.xa')
        sources.append(ROOT/'src/menu_music.cpp')
        sources.extend(sorted(front.glob('front_*.c')))
        sources.append(ROOT/'profiles/worms/overlay.cpp')
    sources[sources.index(runtime/'cdrom.cpp')] = cdrom
    sources += [config, ROOT / 'src/host_ps4.cpp', ROOT / 'src/audio_ps4.cpp', ROOT / 'src/launch.cpp', ROOT / 'src/stack.S']
    def compile_one(source):
        obj = out / (source.name + '.o')
        cpp = source.suffix == '.cpp'
        flags = ['-D_GNU_SOURCE', '-std=c++17', '-isystem', SDK/'include/c++/v1'] if cpp else []
        if ralph and source.name in ('host_ps4.cpp', 'core.cpp'):
            flags.extend(['-DRALPH_CHEATS', '-include', ROOT/'profiles/little-ralph/cheats.h'])
        if front and cpp:
            flags.extend(['-DWORMS_MENU_MUSIC', '-DWORMS_PAD'])
        if source.name == 'bios.cpp':
            flags.extend(['-I', ROOT/'src/orbis'])
        if source == runtime/'main.cpp':
            flags.append('-Dmain=recompiled_main')
        if raw and source.name == 'launch.cpp':
            flags.append('-DGAME_DISC')
        run('clang++' if cpp else 'clang', '--target=x86_64-pc-freebsd12-elf',
            '-fPIC', '-funwind-tables', ('-O3' if source.name in ('gpu.cpp', 'host_ps4.cpp') else '-O1'), '-fno-strict-aliasing', '--sysroot', SDK,
            '-isystem', SDK/'include', '-I', VENDOR/'include', '-I', runtime,
            '-I', generated, '-I', ROOT/'src', *flags, '-c', source, '-o', obj)
        return obj
    with ThreadPoolExecutor(max_workers=4) as pool:
        objects = list(pool.map(compile_one, sources))
    elf = out/'game.elf'
    run('ld.lld', '-m', 'elf_x86_64', '-pie', '--script', SDK/'link.x', '--eh-frame-hdr',
        '-L', SDK/'lib', SDK/'lib/crt1.o', *objects, '-lSDL2', '-lc++', '-lc++abi',
        '-lc', '-lm', '-lkernel', '-lSceUserService', '-lScePad', '-lSceVideoOut',
        '-lSceAudioOut', '-lSceSysmodule', '-o', elf)
    run(SDK/'bin/linux/create-fself', '-in', elf, '-out', out/'game.oelf',
        '--eboot', stage/'eboot.bin', '--paid', '0x3800000000000011')
    shutil.copyfile(out/'boot.exe', stage/'boot.exe')
    if raw:
        shutil.copyfile(raw, stage/'disc.bin')


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    mode = parser.add_mutually_exclusive_group(required=True)
    mode.add_argument('--smoke', action='store_true')
    mode.add_argument('--disc', type=Path, help='local MODE2/2352 .bin or .cue')
    args = parser.parse_args()
    os.environ["OO_PS4_TOOLCHAIN"] = str(SDK)
    dependency()
    base = ROOT / 'build'
    base.mkdir(exist_ok=True)
    raw = None
    name = ''
    if args.smoke:
        run(sys.executable, VENDOR/'examples/hello/make_hello.py', base/'hello.exe')
        data = (base/'hello.exe').read_bytes()
        out = base/'smoke'
    else:
        data, name, raw = disc_boot(args.disc.resolve())
        out = base/('disc-' + hashlib.sha256(data).hexdigest()[:16])
    if len(data) < 2048 or data[:8] != b'PS-X EXE':
        sys.exit('BOOT file is not a PS-X EXE')
    addr, size = struct.unpack_from('<II', data, 0x18)
    if not size or size > len(data)-2048 or (addr & 0x1fffff) + size > 0x200000:
        sys.exit('Invalid PS-X EXE RAM range or truncated payload')
    digest = hashlib.sha256(data).hexdigest()
    worms = digest == WORMS_BOOT
    log_name = 'worms-recomp-013' if worms else ('little-ralph-003' if digest == RALPH_BOOT else 'ps1-recomp')
    if worms:
        out = out.with_name(out.name + '-v013')
    elif digest == RALPH_BOOT:
        out = out.with_name(out.name + '-v003')
    out.mkdir(exist_ok=True)
    front = out/'front' if worms else None
    if front:
        generate_front(raw, data, front)
    exe = out/'boot.exe'
    if not exe.exists() or exe.read_bytes() != data:
        exe.write_bytes(data)
    config = out/'game_config.cpp'
    config.write_text('#include "psxrecomp.h"\nconst char* game_exe_path() { return ' +
                      (json.dumps(name) if name else 'nullptr') + '; }\n' +
                      'const char* game_log_name() { return ' + json.dumps(log_name) + '; }\n')
    print(f'BOOT {name or "hello"}  SHA256 {hashlib.sha256(data).hexdigest()}', flush=True)
    host = out/'host'
    run('cmake', '-S', ROOT, '-B', host, '-G', 'Ninja', f'-DBOOT_EXE={exe}',
        f'-DGAME_CONFIG={config}', f'-DFRONT_DIR={front or ""}',
        f'-DRALPH_PROFILE={"ON" if digest == RALPH_BOOT else "OFF"}', '-DCMAKE_BUILD_TYPE=Release')
    run('cmake', '--build', host, '--target', 'ps1-host', '-j4')
    if args.smoke:
        run(sys.executable, VENDOR/'tests/run_program.py', host/'ps1-host', '--exe', exe,
            '--headless', '--expect', 'hello from a recompiled PlayStation program')
    build_ps4(out, host/'ps1-host_generated', config, raw, front, digest == RALPH_BOOT)
    (out/'app-version.txt').write_text('0.13\n' if worms else ('0.03\n' if digest == RALPH_BOOT else '0.01\n'))
    print(f'PS4 app0: {out / "app0"}')


if __name__ == '__main__':
    main()
