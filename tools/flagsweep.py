"""Score one source file under many flag sets (each set replaces the project flags), best first.
Usage: python tools/flagsweep.py <src/file.c> "<flags 1>" "<flags 2>" ...   ('{a|b}' expands to alternatives)"""
import csv, itertools, os, pathlib, re, sys
sys.path.insert(0, os.path.dirname(__file__))
import pefile
import match

ROOT = pathlib.Path(__file__).resolve().parent.parent
img = pefile.PE(str(ROOT / 'ghidra' / 'fr3.exe')).get_memory_mapped_image()
rows = {int(r['address'], 16): int(r['size']) for r in csv.DictReader(open(ROOT / 'docs' / 'functions.csv'))}
src = pathlib.Path(sys.argv[1]).resolve()
text = src.read_bytes().decode('latin-1').replace('\r\n', '\n')
addrs = [int(a, 16) for a, _ in match.MARK.findall(text)]


def expand(spec):
    parts = re.split(r'(\{[^}]*\})', spec)
    choices = [p[1:-1].split('|') if p.startswith('{') else [p] for p in parts]
    return [' '.join(''.join(c).split()) for c in itertools.product(*choices)]


res = []
body = match.FILE_FLAGS.sub('', text)
sets = [flags for spec in sys.argv[2:] for flags in expand(spec)]
for flags, obj in zip(sets, match.parallel(lambda f: match.compile_text(src, f'// FLAGS: {f}\n{body}'), sets)):
    if obj is None:
        continue
    code, fix = match.text_segment(obj)
    per = []
    for a in addrs:
        off = a - addrs[0]
        per.append(sum(1 for k in range(rows[a]) if off + k not in fix
                       and (off + k >= len(code) or code[off + k] != img[a - 0x400000 + k])))
    res.append((sum(per), flags, per))
for r in sorted(res)[:10]:
    print(f'{r[0]:5}  {r[1]:50} {r[2]}')
