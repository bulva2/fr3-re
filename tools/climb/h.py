import sys, os, re, itertools
R = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
os.chdir(R)
for p in (os.path.join(R, 'tools', 'climb'), os.path.join(R, 'tools')): sys.path.insert(0,p)
os.environ['NO_CSV']='1'
def setup(src):
    os.environ['FR3SRC']=src
    import var, sh, clm
    for M in (var, sh, clm):
        for G in (globals(), sys._getframe(1).f_globals): G.update({k:v for k,v in vars(M).items() if not k.startswith('__')})
def go(a, V, top=12, show=True, pre=''):
    """V: {label:text}; prints best by (diff without slots, score)"""
    import concurrent.futures as cf
    X=list(V.items()); out=[]
    def f(i):
        P=X[i:i+24]; M=match.compile_variants(SRC, small(a).replace('// FUNCTION', pre+'// FUNCTION',1), a, [t for _,t in P]); return [(score(a,m) if m else 9999, k, t) for (k,t),m in zip(P,M)]
    with cf.ThreadPoolExecutor(int(os.environ.get('W','4'))) as ex:
        for r in ex.map(f, range(0,len(X),24)): out+=r
    out.sort(key=lambda r:r[0])
    if show:
        print(len(X),'variants,',sum(r[0]==9999 for r in out),'failed'); 
        for r in out[:top]: print('  %.3f  %s'%(r[0],str(r[1])[:200]))
    return out



def put_src(src, a, new):
    p=pathlib.Path(R)/src; raw=p.read_bytes().decode('latin-1').replace('\r\n','\n'); old=body(a).strip('\n')
    assert raw.count(old)==1, raw.count(old)
    p.write_bytes(raw.replace(old,new.strip('\n')).replace('\n','\r\n').encode('latin-1')); print('written',src)
def show(a,t,pre=''):
    m=match.compile_variants(SRC, small(a).replace('// FUNCTION', pre+'// FUNCTION',1), a, [t])[0]; d,mp,ops,O,N=shape(a,m)
    print(d,'slots',{hex(k):hex(v) for k,v in mp.items() if k!=v})
    for op,i,j,k,l in ops: print('  ',op,[x[0] for x in O[i:j]],'|',[x[0] for x in N[k:l]],'  after',O[i-1][0])
