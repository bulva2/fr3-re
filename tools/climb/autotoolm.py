import difflib, hashlib, collections, itertools
import fit as FT
from af import *
from noop import adds
import ins as IN
DECL = r'(\t+)(float|double|int|[A-Z]\w+ \*)\s?(\w+);'
def hunks(b, t):
    """a change as line replacements, so that changes can be combined"""
    B, T = b.split('\n'), t.split('\n'); return tuple((i, j, tuple(T[k:l])) for g, i, j, k, l in difflib.SequenceMatcher(None, B, T, False).get_opcodes() if g != 'equal')
def join(b, H):
    """several changes in one text; None if they touch the same lines (insertions at one place are both kept)"""
    A = sorted({h for hs in H for h in hs}, key=lambda h: (h[0], h[1])); 
    for x, y in zip(A, A[1:]):
        if y[0] < x[1] or (x[0] == y[0] and x[1] > x[0]): return None
    L = b.split('\n'); used = set()
    for i, j, r in reversed(A): L[i:j] = list(r)
    out = []; fn = set(); head = True
    for n, l in enumerate(L):  # the same helper declared by two changes: only in the declarations at the top
        m = head and n > 1 and re.fullmatch(r'\t((?:struct |unsigned |const )*\w+ \**)(\w+)(?: = [^;]*)?;', l)
        if n > 1 and not m: head = False
        if m:
            if m[2] in fn: continue
            fn.add(m[2])
        out.append(l)
    return '\n'.join(out)
def selftest(b, H, n=300):
    """combinations must hold exactly the lines of both changes; returns the first one that doesn't"""
    rnd = random.Random(1); K = list(H); B = collections.Counter(b.split('\n')); h = lambda l: re.fullmatch(r'\t(\w+ )+\**\w+;', l)
    for k in K:
        if join(b, [H[k]]) is None: return k, 'alone'
    for _ in range(n if len(K) > 1 else 0):
        x, y = rnd.sample(K, 2); t = join(b, [H[x], H[y]])
        if t is None: continue
        w = collections.Counter(B)
        for i, j, r in {z for q in (x, y) for z in H[q]}: w.subtract(b.split('\n')[i:j]); w.update(r)
        g = collections.Counter(t.split('\n')); d = [l for l in (w - g) + (g - w) if not h(l) or l.startswith('\treturn')]
        if d: return x, y, d[:3]
def locals_(L): return [(k, m[1], m[2], m[3]) for k, l in enumerate(L) for m in [re.fullmatch(DECL, l)] if m]
def generate(a, b):
    """{label: text}: all the changes, from the text alone"""
    T = {}; L = b.split('\n'); P = PARAM(a)
    try:
        from clm import usable
        ch, ex = choices(a, b); S = Search(a, b, ch, ex)
        for c in range(len(ch)):
            for k in range(len(ch[c][1])):
                x = S.base(); x['pick'][c] = k + 1; T['spelling %s => %s' % (ch[c][0].strip()[:50], ch[c][1][k].strip()[:70])] = S.render(x)
        T['rendered'] = S.render(S.base())
    except Exception as e: print('  no spellings:', repr(e)[:100])
    for k, t in adds(b).items(): T['no effect: ' + k] = t
    try:
        L2, V = IN.variants(b)
        for v in V: T['dead test if (%s) before %s' % (v[1], L2[v[0]].strip()[:40])] = IN.put(L2, [v])
        for k in IN.spots(b)[1]:
            q = re.match(r'\t*', L[k])[0]
            for c in {v[1] for v in V if v[0] == k}: T['empty if (%s) before %s' % (c, L[k].strip()[:40])] = '\n'.join(L[:k] + [q + 'if (%s) { }' % c] + L[k:])
    except Exception as e: print('  no tests:', repr(e)[:100])
    D = locals_(L); use = {}
    for k, q, ty, v in D: use[(k, v)] = [n for n, l in enumerate(L) if n > k and re.search(r'(?<![.>\w])%s\b' % v, l)]
    names = collections.Counter(d[3] for d in D)
    for (k, q, ty, v), (k2, q2, ty2, w) in itertools.permutations(D, 2):  # one variable for two values that don't overlap
        u, x = use[(k, v)], use[(k2, w)]
        if ty != ty2 or v == w or names[v] > 1 or names[w] > 1 or q != q2 or not u or not x or u[-1] >= x[0] or not re.match(r'\t+%s = ' % w, L[x[0]]): continue
        M = [re.sub(r'(?<![.>\w])%s\b' % w, v, l) for n, l in enumerate(L)]; del M[k2]; T['%s also for %s' % (v, w)] = '\n'.join(M)
    for k, q, ty, v in D:  # a variable set twice: a new one from there on
        if names[v] > 1: continue
        S_ = [n for n in use[(k, v)] if re.match(r'\t+%s = (?!.*\b%s\b)' % (v, v), L[n])]
        for n in S_[1:]:
            q3 = re.match(r'\t*', L[n])[0]; e = n
            while e < len(L) and (L[e].startswith(q3) or not L[e].strip()): e += 1
            if any(z >= e for z in use[(k, v)]) or any(z < n and len(re.match(r'\t*', L[z])[0]) < len(q3) and re.match(r'\t+(for|while)', L[z]) for z in range(k, n)): continue
            T['%s split at %s' % (v, L[n].strip()[:40])] = '\n'.join(L[:k + 1] + ['%s%s%ssecond_%s;' % (q, ty, '' if ty.endswith('*') else ' ', v)] + L[k + 1:n] + [re.sub(r'(?<![.>\w])%s\b' % v, 'second_' + v, l) for l in L[n:e]] + L[e:])
    for n, l in enumerate(L):
        m = re.fullmatch(r'(\t+)([\w.>\-\[\]]+) = (MIN|MAX)\(([^(),]+), ([^(),]+)\);', l)
        if m:
            q, d, f, x, y = m.groups(); o = '<' if f == 'MIN' else '>'; z = '>' if f == 'MIN' else '<'
            for lab, r in {'turned': ['%s%s = %s(%s, %s);' % (q, d, f, y, x)], 'written ==': ['%s%s = %s %s %s ? %s : %s;' % (q, d, x, o, y, x, y)], 'other side': ['%s%s = %s %s %s ? %s : %s;' % (q, d, y, z, x, x, y)], 'by a local': ['%s{' % q, '%s\tfloat chosen;' % q, '', '%s\tchosen = %s(%s, %s);' % (q, f, x, y), '%s\t%s = chosen;' % (q, d), '%s}' % q],
                'operand local': ['%s{' % q, '%s\tfloat operand = %s;' % (q, x), '', '%s\t%s = %s(operand, %s);' % (q, d, f, y), '%s}' % q], 'second operand local': ['%s{' % q, '%s\tfloat operand = %s;' % (q, y), '', '%s\t%s = %s(%s, operand);' % (q, d, f, x), '%s}' % q],
                'if else': ['%sif (%s %s %s)' % (q, x, o, y), '%s\t%s = %s;' % (q, d, x), '%selse' % q, '%s\t%s = %s;' % (q, d, y)], 'float cast': ['%s%s = (float)%s(%s, %s);' % (q, d, f, x, y)], 'self': [l, '%s%s = %s;' % (q, d, d)]}.items():
                T['%s %s' % (lab, l.strip()[:60])] = '\n'.join(L[:n] + r + L[n + 1:])
        m = re.fullmatch(r'(\t+)(\w+) = (.+);', l)
        if m and any(d[3] == m[2] and names[m[2]] == 1 for d in D):
            q, d, e = m.groups(); ty = next(x[2] for x in D if x[3] == d)
            if not ty.endswith('*'): T['%s = 0 first, before %s' % (d, l.strip()[:40])] = '\n'.join(L[:n] + ['%s%s = 0;' % (q, d)] + L[n:])
            T['%s twice' % l.strip()[:60]] = '\n'.join(L[:n] + [l, '%s%s = %s;' % (q, d, d)] + L[n + 1:])
    i = L.index('{')
    for p in P:
        m = re.search(r'([\w ]+[ *]+)%s\b' % p, L[0].split('(', 1)[1])
        if m: T['copy of parameter %s' % p] = '\n'.join(L[:i + 1] + ['\t%scopy_of_%s = %s;' % (m[1].strip() + ' ' if not m[1].strip().endswith('*') else m[1].strip(), p, p)] + [re.sub(r'(?<![.>\w])%s\b' % p, 'copy_of_' + p, l) for l in L[i + 1:]])
    return {k: t for k, t in T.items() if t != b}
def effect(f):
    n = {}
    return hashlib.md5(repr([([(k.get(x)) for k in f.K], f.size.get(x, 0), f.of.get(x) if not str(f.of.get(x)).startswith('t') else 't') for x in f.start]).encode()).hexdigest()
def look(j):
    """compile, trace, climb: [(label, score, model, effect, solved text)]"""
    a, part, secs, keep, done = j; FT.KEEP = keep; R = []; F = []
    for k, t in part:
        try: F.append((k, t, Fit(a, t)))
        except Exception: R.append((k, 9999, 999, None, None))
    if not F: return R
    Q = match.compile_variants(SRC, small(a), a, [f.text for _, _, f in F]); Z = []
    for (k, t, f), g in zip(F, Q):
        v = score(a, g) if g else 9999
        if v < 200: Z.append((k, t, f, v))
        else: R.append((k, v, 999, None, None))
    if not Z: return R
    try: M = logs(a, [f.text for _, _, f, _ in Z])
    except Exception: return R + [(k, v, 998, None, None) for k, _, _, v in Z]
    seen = set(done)
    for (k, t, f, v), g in zip(Z, M):
        try:
            f.load(a, g); e = effect(f)
            if e in seen or not secs: R.append((k, v, 997 if e in seen else 996, e, None)); continue
            seen.add(e); w, n, st = f.climb(secs, 1); R.append((k, v, w + 100 * (f.good > 0), e, f.source(st)))
        except Exception as x: R.append((k, v, 998, None, repr(x)[:60]))
    return R
def run(a, secs, W=10):
    p = os.environ.get('FILE'); b = pathlib.Path(p).read_text().split('\n', 1)[1].strip('\n') + '\n' if p else body(a); t0 = time.time(); out = HERE / ('auto_%x.c' % a); base = score(a, match.compile_variants(SRC, small(a), a, [b])[0]); best = (base, b)
    if base >= 200: print('%x: %d instructions differ besides the slots: solve those first (searchsrc.py auto, w97m.job)' % (a, base // 200)); 
    def test(X):
        nonlocal best
        X = list(dict.fromkeys(x for x in X if x)); M = match.compile_variants(SRC, small(a), a, X) if X else []
        for t, m in zip(X, M):
            v = score(a, m) if m else 9999
            if v < best[0]: best = (v, t); out.write_text('// %x\n%s\n' % (a, t.strip('\n'))); print('  %4.0f s  compiled %.3f' % (time.time() - t0, v), flush=True)
    with concurrent.futures.ProcessPoolExecutor(W) as ex:
        def many_(I, s, keep, done): n = max(1, min(16, len(I) // W + 1)); return [r for q in ex.map(look, [(a, I[i:i + n], s, keep, done) for i in range(0, len(I), n)]) for r in q]
        r = [many_([('base', b)], 3, k, ()) for k in (True, False)]; keep = r[0][0][2] <= r[1][0][2]; b0 = r[0 if keep else 1][0]; print('%x: score %.3f; model with the source\'s scopes %s, with the innermost ones %s%s' % (a, base, r[0][0][2], r[1][0][2], '' if b0[2] < 100 else '  MODEL IS NOT RIGHT HERE'), flush=True); test([b0[4]])
        from calib import calib, LIMIT
        z = calib((a, keep, 16)); print('  slot model against the compiler: %s' % z[3], flush=True)
        if z[2] is None or z[2] < LIMIT: print('%x: STOPPED, the slot model is not proven for this function (%s); see why.py and w133.py' % (a, z[3]), flush=True); return best
        try:  # the spellings are written out by Search: start from its own layout of the text, or every change also moves declarations
            z = Search(a, b, [], {}); z = z.render(z.base()); v = score(a, match.compile_variants(SRC, small(a), a, [z])[0])
            if z != b and v < 200: print('  starts from the written out text, %.3f' % v, flush=True); b = z
        except Exception as e: print('  not written out:', repr(e)[:80])
        T = generate(a, b); I = list(T.items()); random.Random(1).shuffle(I); R = many_(I, float(os.environ.get('CT', .12)), keep, (b0[3],)); lib = {}
        for k, v, w, e, t in sorted(R, key=lambda r: r[2]):
            if w < 996 and e not in lib: lib[e] = (w, k, t)
        c = collections.Counter('other code' if 200 <= r[1] < 9999 else "doesn't compile" if r[1] == 9999 else 'same list' if r[2] == 997 else 'model failed' if r[2] == 998 else 'fitted' for r in R)
        print('  %4.0f s  %d changes made from the text: %s; %d different effects; best %s' % (time.time() - t0, len(I), dict(c), len(lib), [(x[0], x[1][:70]) for x in sorted(lib.values())[:4]]), flush=True); test([x[2] for x in sorted(lib.values())[:12]])
        H = {x[1]: hunks(b, T[x[1]]) for x in lib.values()}; wrong = selftest(b, H)
        if wrong: print('%x: STOPPED, joining changes loses lines: %s' % (a, wrong), flush=True); return best
        print('  joining checked on 300 pairs', flush=True)
        rank = {x[1]: x[0] for x in lib.values()}; seen = {b0[3], *lib}; pool = [((k,), rank[k]) for k in sorted(rank, key=rank.get)]; tried = set(); rnd = random.Random(3); n = 0
        while time.time() - t0 < secs and best[0] >= 1 and pool:
            C = []
            for _ in range(20000):
                if len(C) >= W * (8 if os.environ.get('CT') else 32): break
                q = pool[min(len(pool) - 1, int(rnd.expovariate(1 / 25)))][0]; k = rnd.choice(list(rank)); s = tuple(sorted(set(q + (k,))))
                if len(s) > 4 or len(s) == len(q) or s in tried: continue
                tried.add(s); t = join(b, [H[x] for x in s])
                if t: C.append((s, t))
            if not C: break
            R = many_(C, float(os.environ.get('CT', .15)), keep, tuple(seen)); n += len(C); G = []; bad = sum(r[1] == 9999 for r in R)
            if bad > len(R) * .5: print('%x: STOPPED, %d of %d combinations do not compile: the tool is wrong, not the function' % (a, bad, len(R)), flush=True); break
            oth = sum(200 <= r[1] < 9999 for r in R)
            if oth > len(R) * .6 and not run.__dict__.get('told'):
                run.told = 1; s = next(r[0] for r in R if 200 <= r[1] < 9999); d = [l for l in difflib.unified_diff(b.split('\n'), dict(C)[s].split('\n'), lineterm='', n=0) if l[:3] not in ('---', '+++') and l[:2] != '@@']; print('  most combinations change the code, e.g. %s\n     %s' % (s, '\n     '.join(d[:16])), flush=True)
            for s, v, w, e, t in R:
                if w < 996 and e not in seen: seen.add(e); pool.append((s, w)); G.append((w, s, t))
            pool.sort(key=lambda x: x[1]); del pool[400:]; G.sort(key=lambda x: x[0]); test([g[2] for g in G[:24]])
            print('  %4.0f s  %d combinations (last %d: %d not compiling, %d other code), %d different lists; model best %s %s' % (time.time() - t0, n, len(R), bad, oth, len(seen), [p[1] for p in pool[:5]], ' + '.join(pool[0][0])[:150]), flush=True)
    print('%x: %.3f -> %.3f%s' % (a, base, best[0], '  SOLVED' if best[0] < 1 else ''), flush=True); return best
