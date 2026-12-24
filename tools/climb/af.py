"""af.py <secs> <workers> <addr>... : evolves spellings (autoc.auto + extra choices from pins/<addr>.py), each fitted offline (fit.Fit)"""
import sys
from fit import *
from autoc import auto
def base_text(a):
    p = HERE / ('af_%x.c' % a)
    return p.read_text().split('\n', 1)[1].strip('\n') + '\n' if os.environ.get('BASE') and p.exists() else body(a)
def choices(a, b):
    ch, ex = auto(b); L = b.split('\n'); fixed = []
    for o, X in ch:
        n = L.index(o.rstrip('\n')) if o.count('\n') == 1 and o.rstrip('\n') in L else 0; pre = L[n - 1].strip() if n else ''
        if re.match(r'(if|else|for|while)\b', pre) and not pre.endswith(';'):
            q = re.match(r'\t*', o)[0][1:]; X = [x if x.count(';') == 1 or x.strip().startswith('if') and x.count('\n') < 5 and False else q + '{\n' + x + q + '}\n' for x in X]
        fixed.append((o, X))
    ch = fixed
    if os.environ.get('NEWL'):
        import newl
        c2, e2 = newl.choices(b); ex.update(e2); D = dict((o, k) for k, (o, _) in enumerate(ch))
        for o, X in c2:
            if o in D: ch[D[o]] = (o, list(ch[D[o]][1]) + X)
            elif not any(o in y for y, _ in ch): ch.append((o, X))
    p = HERE / 'pins' / ('%x%s.py' % (a, os.environ.get('BASE', '')))
    if p.exists():
        g = {'b': b, 're': re, 'text': text}; exec(p.read_text(), g); used = [o for o, _ in g['ch']]
        ch = [c for c in ch if not any(c[0] in o or o in c[0] for o in used)] + g['ch']; ex.update(g.get('ex', {}))
    return ch, ex
def work(j):
    a, b, ch, ex, secs, seed, flag = j; S = Search(a, b, ch, ex); rnd = random.Random(seed); end = time.time() + secs; seen = {}; pool = []; TX = small(a); n = bad = 0; best = (999, 9999, b, '')
    m = len(ch); step = 0.12
    while time.time() < end and not os.path.exists(flag):
        B = []
        for _ in range(400):
            if len(B) >= 40: break
            if not seen and not B and seed % 3 == 0: p = [0] * m
            elif not pool or rnd.random() < .1: q = rnd.choice((.1, .3, .6)); p = [rnd.randrange(len(s)) if rnd.random() < q else 0 for s in S.alts]
            else:
                p = rnd.choice(pool[:8])[2][:]
                for _ in range(rnd.choice((1, 1, 2, 3))):
                    if m: c = rnd.randrange(m); p[c] = rnd.randrange(len(S.alts[c]))
            if tuple(p) in seen: continue
            seen[tuple(p)] = 1; x = S.base(); x['pick'] = p; B.append((p, S.render(x)))
        if not B: break
        try: F = [Fit(a, t) for _, t in B]; M = logs(a, [f.text for f in F])
        except Exception: bad += len(B); continue
        for (p, t), f, g in zip(B, F, M):
            if g[0] is None: bad += 1; continue
            sc = score(a, g[:2])
            if sc >= 200: bad += 1; pool.append((500 + sc, 0, p)); continue
            try: f.load(a, g); v, k, st = f.climb(step, seed)
            except Exception: bad += 1; continue
            n += 1; pool.append((v, sc, p))
            if v < best[0]: best = (v, sc, f.source(st), p)
            if v == 0:
                c = match.compile_variants(SRC, small(a), a, [f.source(st)])[0]; r = score(a, c)
                if r < 1: open(flag, 'w').close(); return (0, r, f.source(st), p, []), n, bad
                best = (0.5 + min(r, 9000) / 1e5, sc, f.source(st), p); pool[-1] = (1, sc, p)
        pool.sort(key=lambda x: x[0]); pool = pool[:14]
    tops = []
    for v, sc, p in pool[:3]:
        if v < 100: x = S.base(); x['pick'] = p; tops.append((v, S.render(x)))
    return best + (tops,), n, bad
def af(a, secs, w):
    from clm import usable
    b = body(a); ch, ex = choices(a, b); ch = [c for c in usable(a, b, ch, ex) if c[1]]; flag = str(HERE / ('_af_%x_%d' % (a, os.getpid())))
    main = sys.modules['__main__']
    if hasattr(main, '__file__'): del main.__file__
    with concurrent.futures.ProcessPoolExecutor(w) as pe: R = sorted(pe.map(work, [(a, b, ch, ex, secs, k, flag) for k in range(w)]), key=lambda r: r[0][:2])
    if os.path.exists(flag): os.remove(flag)
    t = R[0][0][2]; c = match.compile_variants(SRC, small(a), a, [t])[0]; r = score(a, c); print('%x: %d choices; %d fitted, %d other code; model %s; best compiles to %.3f; picks %s' % (a, len(ch), sum(x[1] for x in R), sum(x[2] for x in R), [round(x[0][0], 2) for x in R], r, [i for i, k in enumerate(R[0][0][3]) if k]), flush=True)
    (HERE / ('af_%x.c' % a)).write_text('// %x\n%s\n' % (a, t.strip('\n')))
    Z = sorted({(v, y) for x in R for v, y in (x[0][4] if len(x[0]) > 4 else [])}); return r, t, [y for v, y in Z if v <= Z[0][0] + 1][:8] if Z else []





