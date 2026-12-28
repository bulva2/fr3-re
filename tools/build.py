"""Build build/fr3.exe from source: compile src/**/*.c and link/*.c (as libraries), link with Watcom's wlink. Only the icon comes from the
original exe, if there is one in ghidra/.
--int builds build/int/fr3.exe, the international version (see match.py).
Usage: python tools/build.py [--int]"""
import csv, hashlib, os, re, shutil, struct, subprocess, sys, time
import match

ROOT, W, OUT = match.ROOT, match.W, match.ROOT / 'build' / ('int' if match.INT else '')
# Libraries, as in the original: an object file would put its data in front of the C library's
DIRECTX = ['dxguid', 'strmiids', 'dinput8']
ORIGINAL = match.ORIGINAL
if match.INT:
    ORIGINAL_MD5 = 'bc31685b0aced81dc68c23de45036ba6'
    LINK_TIME = 0x41641f72  # Oct 6 2004
else:
    ORIGINAL_MD5 = '71bfa8232193fa00e275925f6c32566d'
    LINK_TIME = 0x41c6f555  # Dec 20 2004, 15:52:53


def imports(objects):
    """wlink's import lines for the Windows functions the objects call, from imports.csv. The linker writes the jump
    stubs in reverse, and the order of the DLLs follows from that."""
    sizes = {m[1].decode(): m[2].decode() for o in objects for m in re.finditer(rb'_(?:_imp__)?(\w+?)@(\d+)', o)}
    return [f"import '_{r['name']}@{sizes[r['name']]}' '{r['dll']}'.{r['ordinal'] or repr(r['name'])}"
            for r in reversed(list(csv.DictReader(open(match.TABLES / 'imports.csv')))) if r['name'] in sizes]


def link_order(src):
    """The original's: by the address of a file's first function, or a data-only file's `// LINK:` address."""
    m = re.search(r'// (?:FUNCTION|LINK): 0x([0-9a-fA-F]+)', src.read_text('latin1'))
    return int(m[1], 16) if m else 1 << 32


def finish(exe, original):
    """Set the original's link time and, with the original exe at hand, append its icon (the .rsrc section, always last)."""
    exe = bytearray(exe)
    pe = struct.unpack_from('<I', exe, 0x3c)[0]
    struct.pack_into('<I', exe, pe + 8, LINK_TIME)
    if original:
        count, = struct.unpack_from('<H', exe, pe + 6)
        header = pe + 24 + struct.unpack_from('<H', exe, pe + 20)[0] + 40 * count
        section = original[header:header + 40]
        name, _, address, size, offset = struct.unpack_from('<8s4I', section)
        assert name == b'.rsrc\0\0\0' and offset == len(exe), 'the icon does not fit: another section has changed'
        exe[header:header + 40] = section
        struct.pack_into('<H', exe, pe + 6, count + 1)
        struct.pack_into('<I', exe, pe + 80, address + size)  # SizeOfImage
        struct.pack_into('<2I', exe, pe + 136, address, size)  # the resource directory
        exe += original[offset:offset + size]
    return bytes(exe)


def main():
    if os.name != 'nt':
        sys.exit('The linker (wlink.exe) needs Windows.')
    wlink = W / 'binnt' / 'wlink.exe'
    if not wlink.exists():
        sys.exit(f'{wlink} not found: run "sh tools/get_watcom.sh" first (see BUILDING.md)')
    start = time.time()
    shutil.rmtree(OUT / 'obj', ignore_errors=True)
    (OUT / 'obj').mkdir(parents=True)
    (OUT / 'fr3.exe').unlink(missing_ok=True)

    sources = [p for p in (ROOT / 'src').rglob('*.c') if not any(x.startswith('_tmp') for x in p.parts)]
    sources = sorted(sources, key=link_order)
    directx = [ROOT / 'link' / f'{name}.c' for name in DIRECTX]
    print(f'Compiling {len(sources) + len(directx)} files...')
    objects = match.parallel(match.compile_c, sources + directx)
    for i, (src, obj) in enumerate(zip(sources, objects)):
        (OUT / 'obj' / f'{i:03}_{src.stem}.obj').write_bytes(obj)
    for name, obj in zip(DIRECTX, objects[len(sources):]):
        (OUT / 'obj' / f'{name}.obj').write_bytes(obj)
        subprocess.run([str(W / 'binnt' / 'wlib.exe'), '-q', '-b', '-c', '-n', f'{name}.lib', f'+{name}.obj'], cwd=OUT / 'obj',
                       stdin=subprocess.DEVNULL, check=True)

    print('Linking...')
    libs = [W / 'lib386' / 'nt' / 'clib3r.lib', W / 'lib386' / 'math387r.lib']
    (OUT / 'fr3.lnk').write_text('\n'.join([
        'format windows nt', 'runtime windows=4.0', 'name fr3.exe',
        'option quiet, caseexact, nodefaultlibs, stack=128000, map=fr3.map', "option osname='Windows 95'",
        *(f"file 'obj\\{i:03}_{src.stem}.obj'" for i, src in enumerate(sources)),
        *(f"library '{lib}'" for lib in libs), *(f"library 'obj\\{name}.lib'" for name in DIRECTX), *imports([*objects, *(lib.read_bytes() for lib in libs)]), '']))
    r = subprocess.run([str(wlink), '@fr3.lnk'], cwd=OUT, stdin=subprocess.DEVNULL, capture_output=True, text=True, errors='replace')
    print((r.stdout + r.stderr).strip(), end='\n' if (r.stdout + r.stderr).strip() else '')
    if r.returncode or not (OUT / 'fr3.exe').exists():
        sys.exit('Link failed.')
    original = ORIGINAL.read_bytes() if ORIGINAL.exists() else b''
    if hashlib.md5(original).hexdigest() != ORIGINAL_MD5:
        print(f'No icon: ghidra\\{ORIGINAL.name} is ' + ('another version.' if original else 'missing.'))
        original = b''
    exe = finish((OUT / 'fr3.exe').read_bytes(), original)
    (OUT / 'fr3.exe').write_bytes(exe)
    if exe == original:
        print('Identical to the original, md5 ' + ORIGINAL_MD5)
    print(f"{(OUT / 'fr3.exe').relative_to(ROOT)}, {(OUT / 'fr3.exe').stat().st_size:,} bytes, {time.time() - start:.0f} s")


if __name__ == '__main__':
    main()
