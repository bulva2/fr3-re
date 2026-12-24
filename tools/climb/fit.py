"""fit.py: fit(a, {label: text}, secs): each spelling is compiled once with the sort log (every local in its innermost block); then
declaration order and scopes are climbed offline with the compiler's own sorts (perm.Model); the best are compiled and scored"""
from perm import *
from clm import Search, score
import concurrent.futures, pathlib, random, copy
HERE = match.ROOT / 'ref' / 'climb'; HERE.mkdir(parents=True, exist_ok=True)
import os
KEEP = os.environ.get('KEEP') == '1'  # the scopes as they are in the source
def blocks(S):
    """template line ranges of the blocks: [(first, last)]"""
    st = []; rg = {}
    k = -1
    for n, l in enumerate(S.T):
        x = l.strip()
        if x == '{': k += 1; st.append(k); rg[k] = [n, None]
        elif x in ('}', '};'): rg[st.pop()][1] = n
    return rg
def deepest(S, rg):
    """per declaration: the innermost block holding all uses, where the first use sets it"""
    out = []; N = [d[0] for d in S.D]
    for i, (n, ty, dm, ini, home) in enumerate(S.D):
        best = home; pat = re.compile(r'(?<![.>\w])%s\b' % n); a, b = rg[home]; use = [q for q in range(a, b + 1) if pat.search(S.T[q])]
        if ini or not use or any(pat.search(d[3] or '') for d in S.D if d[0] != n): out.append(home); continue
        for k, (c, d) in rg.items():
            if c <= use[0] and use[-1] <= d and c >= rg[best][0] and d <= rg[best][1] and N.count(n) == 1:
                f = S.T[use[0]].strip()
                if k == best or re.match(r'%s = ' % n, f) or '&' + n in f or dm or ty.startswith('VECTOR '): best = k
        out.append(best)
    return out
import ctypes as CT
def build_slotc():
    """the offline slot climb (slotc.c), built with gcc into ref/climb on first use"""
    import shutil, subprocess
    c = pathlib.Path(__file__).with_name('slotc.c'); dll = HERE / 'slotc.dll'
    if not dll.exists() or dll.stat().st_mtime < c.stat().st_mtime:
        gcc = shutil.which('gcc') or 'C:/Strawberry/c/bin/gcc.exe'; new = HERE / ('slotc%d.dll' % os.getpid())
        subprocess.run([gcc, '-O3', '-march=native', '-shared', '-static-libgcc', '-o', str(new), str(c)], check=True)
        try: new.replace(dll)
        except OSError: return new  # another process has it loaded
    return dll
_dll = CT.CDLL(str(build_slotc())); IP = CT.POINTER(CT.c_int)
class CM(CT.Structure): _fields_ = [('n', CT.c_int), ('np', CT.c_int), ('key', IP), ('gone', IP), ('addn', IP), ('add', IP), ('tn', CT.c_int), ('tail', IP), ('size', IP), ('grp', IP), ('ng', CT.c_int), ('cls', IP), ('wi', IP), ('wv', IP), ('nf', CT.c_int), ('fix', IP), ('ns', CT.c_int), ('at', IP), ('nl', CT.c_int), ('loc', IP), ('dyn', IP), ('r0', IP), ('sord', IP), ('par', IP)]
_dll.anneal.argtypes = [CT.POINTER(CM), IP, IP, CT.POINTER(CT.c_longlong), CT.c_double, CT.c_int, IP, IP, CT.POINTER(CT.c_longlong)]
def ia(l): l = list(l); return (CT.c_int * max(1, len(l)))(*l)
class Fit(Model):
    def __init__(s, a, t):
        s.S = S = Search(a, t, [], {}); s.rg = blocks(S); s.deep = [d[4] for d in S.D] if KEEP else deepest(S, s.rg); x = S.base(); x['scope'] = s.deep[:]; s.x = x; s.text = S.render(x)
    def load(s, a, m):
        Model.__init__(s, a, s.text, m); S = s.S; ent = {}; s.loc = {}; s.parts = {}; s.ID = {e[0]: e[1] for L, _ in m[2] for e in L}; s.NC = [{e[0] for e in L if K(e)[1] and not K(e)[0]} for L, _ in m[2]]; s.fixed = set()
        for n in dict.fromkeys(d[0] for d in S.D):
            I = [i for i, d in enumerate(S.D) if d[0] == n]; X = [x for x in s.start if x in s.names.get(n, [])]
            if len(I) == 1 and len(X) > 1:  # a struct: its parts are listed too, with the same number
                top = max(s.size.get(x, 0) for x in X); B = [x for x in X if s.size.get(x, 0) == top]
                if top > 4 and len(B) == 1: s.loc[I[0]] = B[0]; s.parts[B[0]] = [x for x in X if x != B[0]]
            elif len(X) == len(I): s.loc.update(zip(sorted(I, key=lambda i: (s.deep[i], i)), reversed(X)))
        ad = {x: i for i, x in s.loc.items()}; s.fix = [x for x in s.start if x not in ad]; s.at = {}; c = 0
        for x in s.start:
            if x in ad: s.at.setdefault(s.deep[ad[x]], c)
            else: c += 1
        pr = [n for n, x in enumerate(s.fix) if s.of.get(x) in PARAM(a) or any(x in s.names.get(p, []) for p in PARAM(a))]; s.at.setdefault(0, pr[0] if pr else len(s.fix))
        s.can = {i: [k for k in s.at if k == s.deep[i] or k == 0 or s.rg[k][0] <= s.rg[s.deep[i]][0] and s.rg[s.deep[i]][1] <= s.rg[k][1]] for i in s.loc}
        if os.environ.get('FIXSC') == '1': s.can = {i: [s.deep[i]] for i in s.loc}  # orders only, the scopes stay
        return s
    def build(s, st):
        g = {}
        for i in st[0]: g.setdefault(st[1][i], []).append(s.loc[i])  # oldest first
        ins = {}
        for k in sorted(g, reverse=True): ins.setdefault(s.at[k], []).extend(reversed(g[k]))
        out = []
        for n, x in enumerate(s.fix): out += ins.get(n, []); out.append(x)
        return out + ins.get(len(s.fix), [])
    def cmodel(s):
        X = list(dict.fromkeys(list(s.start) + s.fix + [x for A, _ in s.add for x in A] + s.tail[0])); ix = {x: i for i, x in enumerate(X)}; n = len(X); s.I = list(s.loc); s.SK = sorted(s.at); si = {k: i for i, k in enumerate(s.SK)}
        G = list(s.G); gi = {x: i for i, g in enumerate(G) for x in s.G[g][1]}; ck = {k: i for i, k in enumerate(s.cls)}; wi = []
        # a slot's class: the order inside it decides which slot it gets
        for g in G:
            w = s.G[g][0]; c = s.cls[s.big[g]]; wi.append(-1 if w is None else c.index(w) if w in c else -2)
        key = [int(256 * k.get(x, 0)) for k in s.K for x in X]; gone = [int(x in g) for _, g in s.add for x in X]; add = [ix[x] for A, _ in s.add for x in A]
        a = dict(key=key, gone=gone, addn=[len(A) for A, _ in s.add], add=add, tail=[ix[x] for x in s.tail[0]], size=[s.size.get(x, 0) for x in X], grp=[gi.get(x, -1) for x in X], cls=[ck[s.big[g]] for g in G], wi=wi, wv=[-(s.G[g][0] or 0) for g in G], fix=[ix[x] for x in s.fix], at=[s.at[k] for k in s.SK], loc=[ix[s.loc[i]] for i in s.I])
        li = {s.loc[i]: q for q, i in enumerate(s.I)}; par = [-1] * n
        for x, q in li.items():
            par[ix[x]] = q
            for y in s.parts.get(x, []):
                if y in ix: par[ix[y]] = q
        mine = {x for x in X if par[ix[x]] >= 0}; bid = {k: min([s.ID[s.loc[i]] for i in s.I if s.deep[i] == k] or [6]) for k in s.SK}; dyn = []; r0 = []
        for k_, nc in zip(s.K, s.NC):
            dyn += [int(x in mine and x in nc and x not in s.fixed) for x in X]; oth = [(s.ID[y], k_[y]) for y in nc if y not in mine and y in k_]
            for k in s.SK: r0.append(int(min([r for d, r in oth if d < bid[k]] or [max([k_[y] for y in nc if y in k_] or [max(k_.values())]) + 1])) + 1)  # behind the last single-block entry, before the constants
        a['key'] = [int(256 * (k.get(x, 0) + 1)) for k in s.K for x in X]; a.update(dyn=dyn, r0=r0, sord=sorted(range(len(s.SK)), key=lambda q: bid[s.SK[q]]), par=par)
        s.keep = {k: ia(v) for k, v in a.items()}
        c = CM(n=n, np=len(s.K), tn=len(a['tail']), ng=len(G), nf=len(a['fix']), ns=len(s.SK), nl=len(s.I), **{k: CT.cast(v, IP) for k, v in s.keep.items()}); return c, si
    def predict(s, st):
        """the score of one state, by the same code as climb"""
        c, si = s.cmodel(); _dll.one.argtypes = [CT.POINTER(CM), IP, IP]; w = {i: q for q, i in enumerate(s.I)}; return _dll.one(CT.byref(c), ia([w[i] for i in st[0]]), ia([si[st[1][i]] for i in s.I]))
    def climb(s, secs, seed, stop=0):
        if not s.loc: return s.wrong(s.build(([], {}))), 1, ([], {})
        c, si = s.cmodel(); nl = len(s.I); bo, bs, cnt = (CT.c_int * nl)(), (CT.c_int * nl)(), CT.c_longlong(); can = (CT.c_longlong * nl)(*[sum(1 << si[k] for k in s.can[i]) for i in s.I])
        v = _dll.anneal(CT.byref(c), ia(range(nl)), ia([si[s.deep[i]] for i in s.I]), can, secs, seed + 1, bo, bs, CT.byref(cnt)); st = ([s.I[k] for k in bo], {s.I[k]: s.SK[bs[k]] for k in range(nl)}); s.evals = cnt.value
        return v, cnt.value, st
    def climb_py(s, secs, seed, stop=0):
        rnd = random.Random(seed); I = list(s.loc); cur = (I[:], {i: s.deep[i] for i in I}); end = time.time() + secs; best = None; n = 0; first = True
        if not I: return s.wrong(s.build(cur)), 1, cur
        while time.time() < end:
            if not first:
                o = I[:]; rnd.shuffle(o); p = rnd.random(); cur = (o, {i: (rnd.choice(s.can[i]) if rnd.random() < p else s.deep[i]) for i in I})
            v = s.wrong(s.build(cur)); stale = 0; first = False; n += 1
            while stale < 300 and time.time() < end and v > stop:
                o, c = cur[0][:], dict(cur[1])
                for _ in range(rnd.choice((1, 1, 2, 3))):
                    r = rnd.random()
                    if r < .3: i = rnd.choice(I); c[i] = rnd.choice(s.can[i])
                    else:
                        i, j = rnd.randrange(len(o)), rnd.randrange(len(o))
                        if r < .65: o[i], o[j] = o[j], o[i]
                        else: o.insert(j, o.pop(i))
                z = s.wrong(s.build((o, c))); n += 1
                if z <= v: stale = 0 if z < v else stale + 1; cur, v = (o, c), z
                else: stale += 1
            if best is None or v < best[0]: best = (v, cur)
            if v <= stop: break
        return best[0], n, best[1]
    def source(s, st):
        x = s.S.base(); o = list(st[0]); x['order'] = o + [i for i in range(len(s.S.D)) if i not in s.loc]; x['scope'] = [st[1].get(i, s.deep[i]) for i in range(len(s.S.D))]; return s.S.render(x)
def fj(j):
    a, part, secs, seed = j; R = []
    try: F = [Fit(a, t) for _, t in part]; M = logs(a, [f.text for f in F])
    except Exception as e: return [(9999, 9999, k, repr(e)[:90]) for k, t in part]
    for (k, t), f, m in zip(part, F, M):
        if m[0] is None: R.append((9999, 9999, k, '')); continue
        sc = score(a, m[:2])
        if sc >= 200: R.append((sc, 999, k, '')); continue
        try: f.load(a, m); v, n, st = f.climb(secs, seed); R.append((sc, v, k, f.source(st)))
        except Exception as e: R.append((sc, 998, k, repr(e)[:80]))
    return R
def fit(a, V, secs=1.0, top=6, w=12, save=True, quiet=False):
    main = sys.modules['__main__']
    if hasattr(main, '__file__'): del main.__file__
    I = list(V.items()); one = len(I) == 1; n = max(1, min(12, len(I) // w + 1)); R = []; J = [(a, I, secs, k) for k in range(w)] if one else [(a, I[i:i + n], secs, 0) for i in range(0, len(I), n)]
    with concurrent.futures.ProcessPoolExecutor(w) as ex:
        for r in ex.map(fj, J): R += r
    R.sort(key=lambda r: (r[1], r[0])); T = [r for r in R[:top] if r[1] < 900]; M = [match.compile_variants(SRC, small(a), a, [r[3]])[0] for r in T]; best = None
    if not quiet: print('%x: %d spellings, %d failed, %d with other instructions' % (a, len(R), sum(r[0] == 9999 for r in R), sum(200 <= r[0] < 9999 for r in R)))
    for r, m in zip(T, M):
        v = score(a, m); print('  model %d, compiled %.3f (was %.3f)  %s' % (r[1], v, r[0], r[2]))
        if best is None or v < best[0]: best = (v, r[3])
    for r in [r for r in R if r[1] >= 900][:2]: print('  not fitted:', r[0], r[1], r[2], r[3])
    if best and save: (HERE / ('fit_%x.c' % a)).write_text('// %x\n%s\n' % (a, best[1].strip('\n')))
    return R, best
if __name__ == '__main__':
    for x in sys.argv[2:]: a = int(x, 16); fit(a, {'body': body(a)}, float(sys.argv[1]), top=3)
