from fit import *
"""many.py: many offline solutions, each compiled: the declaration order also decides register ties, which the slot model can't see"""
def mj(j):
    a, t, secs, seed, slack = j; s = Fit(a, t); m = logs(a, [s.text])[0]
    if m[0] is None: return []
    s.load(a, m); end = time.time() + secs; S = {}; k = seed * 1000; low = 999; out = []
    while time.time() < end:
        for _ in range(12):
            v, n, st = s.climb(.05, k); k += 1; low = min(low, v)
            if v <= low + slack: S[s.source(st)] = v
        B = [t2 for t2, v in S.items() if v <= low + slack and t2 not in [o[2] for o in out]][:12]
        if B: out += [(score(a, c), S[b], b) for b, c in zip(B, match.compile_variants(SRC, small(a), a, B))]; out.sort(key=lambda o: o[0]); out = out[:200]
        if out and out[0][0] < 1: break
    return out
def many(a, T, secs=30, w=10, slack=6):
    main = sys.modules['__main__']
    if hasattr(main, '__file__'): del main.__file__
    J = [(a, T[k % len(T)], secs, k, slack) for k in range(w)]
    with concurrent.futures.ProcessPoolExecutor(w) as ex: R = sorted((x for r in ex.map(mj, J) for x in r), key=lambda x: x[0])
    print('%x: %d layouts compiled; best %s' % (a, len(R), [(round(r[0], 3), r[1]) for r in R[:6]]), flush=True); (HERE / ('many_%x.c' % a)).write_text('// %x\n%s\n' % (a, R[0][2].strip('\n'))); return R
