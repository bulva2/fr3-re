"""Compile every source file with several Watcom builds (same flags) and compare per-function differences.
Answers "is it really this compiler": a different compiler version shows up as functions that change.
Usage: python tools/compilers.py [3rdparty/<compiler dir> ...]   (default: every 3rdparty dir with binnt/wcc386.exe)"""
import csv, os, pathlib, sys
sys.path.insert(0, os.path.dirname(__file__))
import pefile
import match

ROOT = pathlib.Path(__file__).resolve().parent.parent
dirs = [pathlib.Path(d) for d in sys.argv[1:]] or sorted(p.parent.parent for p in (ROOT / '3rdparty').glob('*/binnt/wcc386.exe'))
img = pefile.PE(str(ROOT / 'ghidra' / 'fr3.exe')).get_memory_mapped_image()
rows = {int(r['address'], 16): int(r['size']) for r in csv.DictReader(open(ROOT / 'docs' / 'functions.csv'))}
files = sorted(f for f in (ROOT / 'src').rglob('*.c') if not f.parent.name.startswith('_tmp'))
results = {}
for d in dirs:
    match.W = d.resolve()
    match.ENV['WATCOM'] = str(match.W)
    match.ENV['PATH'] = f'{match.W / "binnt"};{match.W / "binw"};' + os.environ['PATH']
    per = {}
    for src, obj in zip(files, match.parallel(match.compile_c, files)):
        text = src.read_text()
        addrs = [int(a, 16) for a, _ in match.MARK.findall(text)]
        code, fix = match.text_segment(obj)
        for a in addrs:
            off = a - addrs[0]
            per[a] = sum(1 for k in range(rows[a]) if off + k not in fix
                         and (off + k >= len(code) or code[off + k] != img[a - 0x400000 + k]))
    results[d.name] = per
    print(f'{d.name:10} {sum(v == 0 for v in per.values())}/{len(per)} matching, {sum(per.values())} bytes differ')
names = list(results)
for a in sorted(results[names[0]]):
    vals = [results[n][a] for n in names]
    if len(set(vals)) > 1 or vals[0]:
        print(f'  0x{a:x} ' + ' '.join(f'{n}={v}' for n, v in zip(names, vals)))
