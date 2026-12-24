"""oracle.py <secs> <addr>...: see oraclem.py"""
from oraclem import *
OT = float(os.environ.get('OT', .025))  # seconds for each climb
if __name__ == '__main__':
    main = sys.modules['__main__']; del main.__file__; W = int(os.environ.get('W', 9)); lim = float(sys.argv[1])
    for x in sys.argv[2:]:
        a = int(x, 16); f = loaded(a); t0 = time.time(); print('%x: list %d, fixed part %d, passes %d, %d locals; model now %s, climbed %s' % (a, len(f.start), len(f.fix), len(f.K), len(f.loc), f.wrong(f.start), f.climb(2, 1)[0]), flush=True)
        S = singles(f); random.Random(1).shuffle(S); n = max(1, min(len(S), int(lim * .6 * W / (OT + .01)))); T = S[:n]
        with concurrent.futures.ProcessPoolExecutor(W) as ex:
            R = [r for p in ex.map(oj, [(a, T[i:i + 5], OT, 1) for i in range(0, len(T), 5)]) for r in p]; R.sort(key=lambda r: r[0]); print('  %d of %d single edits: %s' % (len(T), len(S), sorted(collections.Counter(r[0] for r in R).items())[:6]), flush=True)
            Z = [r for r in R if r[0] == 0]
            for v, E, o in R[:14]: print('   %3d  %s' % (v, tell(f, E)))
            if len(Z) < 5:
                top = [r[1][0] for r in R[:60]]; P = [(x, y) for x, y in itertools.combinations(top, 2)] + [(x, random.Random(i).choice(S)[0]) for i, x in enumerate(top * 20)]; random.Random(2).shuffle(P); P = P[:max(20, int((lim - (time.time() - t0)) * W / (OT + .01)))]
                R = [r for p in ex.map(oj, [(a, P[i:i + 5], OT, 1) for i in range(0, len(P), 5)]) for r in p]; R.sort(key=lambda r: r[0]); print('  %d pairs: %s' % (len(P), sorted(collections.Counter(r[0] for r in R).items())[:6]))
                for v, E, o in R[:8]: print('   %3d  %s' % (v, tell(f, E)))
        print('  %.0f s' % (time.time() - t0), flush=True)
