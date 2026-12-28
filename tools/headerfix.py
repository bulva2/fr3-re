"""For a file that broke because a header changed (its globals moved, or multiplications turned from shifts into `imul`, see docs/matching-lessons.md): looks
for a set of includes that repairs it. It prefers headers that declare what the file has as `extern`, and drops those externs; the rest of the
externs may move below the globals. Each set is compiled on all cores and must give the original's code and order of globals. Keeps the set that adds the fewest unrelated headers, else leaves the file as it was.
Usage: python tools/headerfix.py <file> [seconds, default 50] [seed] [a.h+b.h ...: only these sets, e.g. from edgescan.py]"""
import csv, itertools, pathlib, random, re, sys, time
sys.path.insert(0, str(pathlib.Path(__file__).parent))
import match, pefile
from edgescan import PLATFORM

path = pathlib.Path(sys.argv[1]).resolve()
seconds = float(sys.argv[2]) if len(sys.argv) > 2 else 50
random.seed(int(sys.argv[3]) if len(sys.argv) > 3 else 1)
root = pathlib.Path(__file__).resolve().parent.parent
original = path.read_bytes()
text = original.decode('latin-1').replace('\r\n', '\n')
image = pefile.PE(str(root / 'ghidra/fr3.exe'), fast_load=True).get_memory_mapped_image()
sizes = {int(r['address'], 16): int(r['size']) for r in csv.DictReader(open(root / 'docs/functions.csv'))}
known = {r['name'].strip('_'): int(r['address'], 16) for r in csv.DictReader(open(root / 'docs/symbols.csv'))}
marks = [(int(a, 16), n) for a, n in match.MARK.findall(text)]

first = text.index('// FUNCTION:')
EXTERN = re.compile(r'(?m)^extern [^;]*;[^\n]*\n')
externs = [m[0] for m in EXTERN.finditer(text[:first])]
head = EXTERN.sub('', text[:first])
at = [m.end() for m in re.finditer(r'(?m)^#include [^\n]*\n', head)][-1]
place = next((m.start() for m in EXTERN.finditer(text[:first])), None)
if place is None:
    place, externs = first, []
place = max(at, len(EXTERN.sub('', text[:place])))
have = set(re.findall(r'#include [<"](?:.*/)?(.*?)[>"]', text))
headers = {p.name: p.read_bytes().decode('latin-1') for p in (root / 'src/include').glob('*.h') if p.name not in have | PLATFORM}


def declared(extern):
    return re.search(r'(\w+)(?:\[[^\]]*\])*\s*(?:\(|;)', extern)[1]


useful = [h for h, t in headers.items() if any(re.search(rf'(?m)^extern .*\b{declared(e)}\b', t) for e in externs)]


def build(k, include):
    e = [x for x in externs if not any(re.search(rf'(?m)^extern .*\b{declared(x)}\b', headers[h]) for h in include)]
    n = max(0, len(e) - k)
    below = ''.join(e[n:])
    return (head[:at] + ''.join(f'#include <{h}>\n' for h in include) + head[at:place] + ''.join(e[:n]) + head[place:].rstrip() + '\n\n'
            + (below + '\n' if below else '') + text[first:])


def globals_right(publics):
    """The file's uninitialised globals lie at one distance from the addresses they have in the original."""
    return len({known[n.strip('_')] - o for n, (s, o) in publics.items() if s == '_BSS' and n.strip('_') in known}) <= 1


def wrong_functions(obj):
    code, relocs, publics = match.parse_obj(obj)
    skip = {r[0] + k for r in relocs for k in range(r[1])}
    bad = 0
    for address, name in marks:
        start = next((o for n, (s, o) in publics.items() if s == '_TEXT' and n.strip('_').split('@')[0] == name), None)
        bad += start is None or any(start + k >= len(code) or (start + k not in skip and code[start + k] != image[address - 0x400000 + k])
                                    for k in range(sizes[address]))
    return bad


def main():
    end = time.time() + seconds
    steps = sorted({*range(min(len(externs), 12) + 1), *range(0, len(externs) + 1, 3)})
    extra = [()] + [(h,) for h in headers if h not in useful]
    sets = [u + x for n in range(min(len(useful), 4) + 1) for u in itertools.combinations(useful, n) for x in extra]
    if sys.argv[4:]:
        sets, steps = [s for s in (tuple(a.split('+')) for a in sys.argv[4:]) if all(h in headers for h in s)], range(len(externs) + 1)
    tries = [(k, s) for s in sets for k in steps]
    random.shuffle(tries)
    print(f'{len(externs)} externs, headers that declare some: {useful}; {len(tries)} variants', flush=True)

    tries.sort(key=lambda t: (len(t[1]) > 2, sum(h not in useful for h in t[1])))
    ordered, good = [], []

    def works(t):
        if time.time() > end or len(good) > 20:
            return None
        obj = match.compile_text(path, build(*t))
        if obj and globals_right(match.parse_obj(obj)[2]):
            ordered.append(t)
            if not wrong_functions(obj):
                good.append(t)
        return True
    tried = sum(r is not None for r in match.parallel(works, tries))
    print(f'{tried} tried, {len(ordered)} with the globals in order', flush=True)
    good.sort(key=lambda t: (sum(h not in useful for h in t[1]), -len(t[1]), t[0]))
    for k, include in good[:6]:
        print(f'  works: {", ".join(include) or "nothing new"}, {k} externs below the globals')
    if good:
        path.write_bytes(build(*good[0]).replace('\n', '\r\n').encode('latin-1'))
        print(f'{path.name}: took the first. Check it with match.py.')
        return
    sys.exit(f'{path.name}: nothing found, file unchanged')


main()
