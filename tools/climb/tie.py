"""tie.py <addr> <file> <secs>: the slot-blind instruction difference of generated changes, for texts whose registers are off. Greedy: best change first, then changes on top of the best ones"""
import time, collections, concurrent.futures
from autotoolm import *
from many import *
def flat(r): return [(k, t) for k, t in (r.items() if isinstance(r, dict) else r)]
if __name__ == '__main__':
    a = int(sys.argv[1], 16); b = open(sys.argv[2]).read().split('\n', 1)[1].strip('\n') + '\n'; end = time.time() + float(sys.argv[3]); W = int(os.environ.get('W', 5)); seen = {b}
    def test(X):
        with concurrent.futures.ThreadPoolExecutor(W) as ex: M = [m for r in ex.map(lambda x: match.compile_variants(SRC, small(a), a, [t for _, t in X[x:x + 24]]), range(0, len(X), 24)) for m in r]
        return sorted((shape(a, m)[0], score(a, m), k, t) for (k, t), m in zip(X, M) if m)
    best = test([('start', b)]); print('start', best[0][:2]); beam = best
    while time.time() < end and beam[0][0]:
        X = []
        for d, s, k, t in beam[:4]:
            for k2, t2 in flat(generate(a, t)):
                if t2 not in seen: seen.add(t2); X.append((k + ' + ' + str(k2)[:70], t2))
        R = []
        for x in range(0, len(X), 24 * W * 2):
            if time.time() > end: break
            R += test(X[x:x + 24 * W * 2])
        R.sort(key=lambda r: r[:2]); print(len(R), 'compiled', sorted(collections.Counter(r[0] for r in R).items())[:6])
        for r in R[:6]: print('  %d %.3f %s' % r[:3])
        if not R: break
        Q = [r for r in R if r[0] == 0]; (HERE / ('tie_%x.py' % a)).write_text('T = %r\n' % {r[2]: r[3] for r in Q}) if Q else None; beam = sorted(beam + R, key=lambda r: r[:2]); (HERE / ('tie_%x.c' % a)).write_text('// %x\n%s\n' % (a, beam[0][3].strip('\n')))
