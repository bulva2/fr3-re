"""Build build/fr3.exe from source: compile src/**/*.c and link/*.c, link with Watcom's wlink. The original exe isn't used.
Usage: python tools/build.py"""
import csv, os, re, shutil, subprocess, sys, time
import match

ROOT, W, OUT = match.ROOT, match.W, match.ROOT / 'build'


def imports(objects):
    """wlink's import lines for the Windows functions the objects call; docs/imports.csv has the DLL of each."""
    dlls = {r['name']: r['dll'] for r in csv.DictReader(open(ROOT / 'docs' / 'imports.csv'))}
    calls = {(m[1].decode(), m[2].decode()) for o in objects for m in re.finditer(rb'_(?:_imp__)?(\w+?)@(\d+)', o)}
    return [f"import '_{name}@{size}' '{dlls[name]}'.'{name}'" for name, size in sorted(calls) if name in dlls]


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
    sources = sorted(sources, key=link_order) + sorted((ROOT / 'link').glob('*.c'))
    print(f'Compiling {len(sources)} files...')
    objects = match.parallel(match.compile_c, sources)
    for i, (src, obj) in enumerate(zip(sources, objects)):
        (OUT / 'obj' / f'{i:03}_{src.stem}.obj').write_bytes(obj)

    print('Linking...')
    libs = [W / 'lib386' / 'nt' / 'clib3r.lib', W / 'lib386' / 'math387r.lib']
    (OUT / 'fr3.lnk').write_text('\n'.join([
        'format windows nt', 'runtime windows=4.0', 'name fr3.exe',
        'option quiet, caseexact, nodefaultlibs, stack=128000, map=fr3.map',
        *(f"file 'obj\\{i:03}_{src.stem}.obj'" for i, src in enumerate(sources)),
        *(f"library '{lib}'" for lib in libs), *imports([*objects, *(lib.read_bytes() for lib in libs)]), '']))
    r = subprocess.run([str(wlink), '@fr3.lnk'], cwd=OUT, stdin=subprocess.DEVNULL, capture_output=True, text=True, errors='replace')
    print((r.stdout + r.stderr).strip(), end='\n' if (r.stdout + r.stderr).strip() else '')
    if r.returncode or not (OUT / 'fr3.exe').exists():
        sys.exit('Link failed.')
    print(f"build\\fr3.exe, {(OUT / 'fr3.exe').stat().st_size:,} bytes, {time.time() - start:.0f} s")


if __name__ == '__main__':
    main()
