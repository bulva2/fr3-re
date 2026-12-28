"""Windows gives the compiler another memory layout in about 3% of the runs, and a multiplication on the `imul`/shift edge can flip with it
(docs/matching-lessons.md): the file matches, but now and then the build doesn't. This compiles the files that have such constants again and again and
reports every object that changes. Usage: python tools/stability.py [seconds, default 45] [file ...]"""
import collections, hashlib, json, sys, time
from pathlib import Path
sys.path.insert(0, str(Path(__file__).parent))
import match, mulwatch

seconds = float(sys.argv[1]) if len(sys.argv) > 1 else 45
root = Path(__file__).resolve().parent.parent
files = [Path(p).resolve() for p in sys.argv[2:]]
if not files:
    everything = [p for p in sorted((root / 'src').rglob('*.c')) if not p.parent.name.startswith('_tmp')]
    constants = match.parallel(mulwatch.watch, everything)
    files = [p for p, found in zip(everything, constants) if any(x[1] == 2 for x in found)]
print(len(files), 'files')
seen, end, rounds = collections.defaultdict(collections.Counter), time.time() + seconds, 0
while time.time() < end:
    for p, code in zip(files, match.parallel(match.compile_c, files)):
        seen[p][hashlib.md5(code).hexdigest()[:8]] += 1
    rounds += 1
bad = [p for p in files if len(seen[p]) > 1]
print(rounds, 'rounds:', 'all stable' if not bad else '')
for p in bad:
    print(p.relative_to(root), dict(seen[p]))
sys.exit(bool(bad))
