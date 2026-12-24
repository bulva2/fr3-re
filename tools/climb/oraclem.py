"""oracle.py <secs> <addr>...: what would have to be different in the compiler's list of variables for the original's stack slots?
Works backwards, without source changes: edits the recorded list (an entry more, like an existing one; an entry less; an entry ranked like another), climbs over the
declaration orders and scopes for each edit with slotc.dll, singles first, then pairs of the best singles. Env FR3SRC, FILE=<variant.c>, W=<workers>"""
import os, sys, collections, itertools
from fit import *
def text(a):
    p = os.environ.get('FILE'); return pathlib.Path(p).read_text().split('\n', 1)[1].strip('\n') + '\n' if p else body(a)
_F = {}
def loaded(a):
    if a not in _F:
        f = Fit(a, text(a)); m = logs(a, [f.text])[0]; _F[a] = (f, m)
    f, m = _F[a]; g = copy.copy(f); g.load(a, m); return g
def sig(f, x): return tuple(k.get(x) for k in f.K) + (f.size.get(x, 0),)
def kinds(f):
    """one entry for each combination of keys and size"""
    d = {}
    for x in f.start: d.setdefault(sig(f, x), x)
    return d
def edit(f, E):
    for e in E:
        if e[0] == 'add':  # one more entry like e[2], at place e[1] of the first list
            _, at, s = e; y = 'P%d' % len(f.size); like = kinds(f).get(tuple(s)); 
            if like is None: return None
            for k in f.K:
                if like in k: k[y] = k[like]
            f.K = f.K; f.size[y] = s[-1]
            if not s[-1]: f.size.pop(y)
            f.fix.insert(at, y); f.at = {b: p + (p > at) for b, p in f.at.items()}
            for _, g in f.add:
                if like in g: g.add(y)
        elif e[0] == 'late':  # one more entry that comes in with pass e[1]
            _, p, at, s = e; y = 'P%d' % len(f.size); like = kinds(f).get(tuple(s))
            if like is None: return None
            f.size[y] = s[-1]
            if p == len(f.K): f.tail[0].insert(min(at, len(f.tail[0])), y)
            else:
                for q in range(p, len(f.K)):
                    if like in f.K[q]: f.K[q][y] = f.K[q][like]
                f.add[p][0].insert(min(at, len(f.add[p][0])), y)
        elif e[0] == 'drop':
            x = f.fix[e[1]]; f.fix.pop(e[1]); f.at = {b: p - (p > e[1]) for b, p in f.at.items()}; f.size.pop(x, None)
            for _, g in f.add: g.discard(x)
            for g in f.G.values():
                if x in g[1]: g[1].remove(x)
        elif e[0] == 'rank':  # an entry of the fixed part ranked by e[2] places higher
            x = f.fix[e[1]]
            for k in f.K:
                if x in k: k[x] += e[2]
    f.G = {k: v for k, v in f.G.items() if v[1]}; f.all = [g for g in f.all if g in f.G]; f.cls = {}
    for g in f.all: f.cls.setdefault(f.big[g], []).append(g)
    return f
def fresh(a):
    g = loaded(a); g.K = [dict(k) for k in g.K]; g.add = [(list(x), set(y)) for x, y in g.add]; g.tail = (list(g.tail[0]), None); g.size = dict(g.size); g.fix = list(g.fix); g.at = dict(g.at); g.G = {k: [v[0], list(v[1])] for k, v in g.G.items()}; return g
def oj(j):
    a, part, secs, seed = j; R = []
    for E in part:
        try:
            f = edit(fresh(a), E)
            if f is None: continue
            v, n, st = f.climb(secs, seed); R.append((v, E, [f.S.D[i][0] for i in st[0]]))
        except Exception as e: R.append((997, E, repr(e)[:80]))
    return R
def name(f, x): return '%s(%s)' % (f.of.get(x), ','.join(str(v) for v in sig(f, x)))
def tell(f, E):
    o = []
    for e in E:
        if e[0] == 'add': o.append('one more like %s before %s' % (e[2], name(f, f.fix[e[1]]) if e[1] < len(f.fix) else 'the end'))
        elif e[0] == 'late': o.append('one more in pass %d at %d like %s' % (e[1], e[2], e[3]))
        elif e[0] == 'drop': o.append('without %s' % name(f, f.fix[e[1]]))
        else: o.append('%s ranked %+.1f' % (name(f, f.fix[e[1]]), e[2]))
    return ' AND '.join(o)
def singles(f):
    ks = list(kinds(f)); E = [(('add', at, s),) for at in range(len(f.fix) + 1) for s in ks]
    E += [(('late', p, at, s),) for p in range(1, len(f.K) + 1) for s in ks for at in range(0, (len(f.add[p][0]) if p < len(f.K) else len(f.tail[0])) + 1, 1)]
    E += [(('drop', i),) for i in range(len(f.fix))] + [(('rank', i, d),) for i in range(len(f.fix)) for d in (-2, -1, -.5, .5, 1, 2)]; return E
