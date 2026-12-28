"""Build build/fr3.exe from source: compile src/**/*.c and link/*.c (as libraries), link with Watcom's wlink. The original exe isn't used.
Usage: python tools/build.py"""
import csv, os, re, shutil, subprocess, sys, time
import match

ROOT, W, OUT = match.ROOT, match.W, match.ROOT / 'build'
# Libraries, as in the original: an object file would put its data in front of the C library's
DIRECTX = ['dxguid', 'strmiids', 'dinput8']


def imports(objects):
    """wlink's import lines for the Windows functions the objects call, from docs/imports.csv. The linker writes the jump
    stubs in reverse, and the order of the DLLs follows from that."""
    sizes = {m[1].decode(): m[2].decode() for o in objects for m in re.finditer(rb'_(?:_imp__)?(\w+?)@(\d+)', o)}
    return [f"import '_{r['name']}@{sizes[r['name']]}' '{r['dll']}'.{r['ordinal'] or repr(r['name'])}"
            for r in reversed(list(csv.DictReader(open(ROOT / 'docs' / 'imports.csv')))) if r['name'] in sizes]


def link_order(src):
    """The original's: by the address of a file's first function, or a data-only file's `// LINK:` address."""
    m = re.search(r'// (?:FUNCTION|LINK): 0x([0-9a-fA-F]+)', src.read_text('latin1'))
    return int(m[1], 16) if m else 1 << 32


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
    print(f"build\\fr3.exe, {(OUT / 'fr3.exe').stat().st_size:,} bytes, {time.time() - start:.0f} s")


if __name__ == '__main__':
    main()
