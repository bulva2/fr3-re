"""calib.py <addr>...: is the slot model right for this function? Random declaration orders and scopes: the slots the model predicts against the ones the compiler really
gives. Writes calib.json; the searches refuse a function below LIMIT. Env FR3SRC, FILE, KEEP as elsewhere"""
import json
from oraclem import *
LIMIT = .8
CAL = HERE / 'calib.json'
def real(a, m):
    """the model score of the code as it was compiled"""
    from sh import shape
    return shape(a, m)
def calib(j):
    a, keep, n = j; import fit; fit.KEEP = keep
    try:
        t = text(a); f = Fit(a, t); m = logs(a, [f.text])[0]
        if m[0] is None: return a, keep, None, 'does not compile'
        if score(a, m[:2]) >= 200: return a, keep, None, 'other instructions with these scopes'
        f.load(a, m); rnd = random.Random(7); I = list(f.loc); V = []
        for _ in range(n):
            o = I[:]; rnd.shuffle(o); st = (o, {i: f.deep[i] for i in I}); V.append((f.predict(st), f.source(st)))
        ok = bad = other = 0; M = match.compile_variants(SRC, small(a), a, [x for _, x in V]); Z = [(p, x) for (p, x), q in zip(V, M) if q and score(a, q) < 200]; other = n - len(Z)
        if not Z: return a, keep, None, 'every order changes the instructions'
        for (p, x), q in zip(Z, logs(a, [x for _, x in Z])):
            try: g = Model(a, x, q); ok += g.wrong(g.start) == p; 
            except Exception: bad += 1
        return a, keep, ok / len(Z), '%d of %d orders predicted exactly, %d with other instructions, self-check %d, rule %s' % (ok, len(Z), other, f.good, f.rule)
    except Exception as e: return a, keep, None, repr(e)[:90]
def allowed(a):
    d = json.loads(CAL.read_text()) if CAL.exists() else {}; r = d.get('%x' % a); return bool(r and r[0] >= LIMIT)
if __name__ == '__main__':
    d = json.loads(CAL.read_text()) if CAL.exists() else {}; A = [int(x, 16) for x in sys.argv[1:]]; W = int(os.environ.get('W', 12)); main = sys.modules['__main__']
    from calib import calib as job_
    with concurrent.futures.ProcessPoolExecutor(W) as ex: R = list(ex.map(job_, [(a, k, 24) for a in A for k in (False, True)]))
    for a in A:
        Q = [r for r in R if r[0] == a]; b = max(Q, key=lambda r: -1 if r[2] is None else r[2]); d['%x' % a] = [b[2] or 0, b[1]]
        for r in Q: print('%x %-9s %-5s %s' % (a, 'source' if r[1] else 'innermost', '-' if r[2] is None else '%.0f%%' % (100 * r[2]), r[3]))
    CAL.write_text(json.dumps(d))
