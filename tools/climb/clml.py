import clm, os
_o=clm.work; S=clm.Search; _r=S.render; _st=S.step; _b=S.base
def base(s): x=_b(s); x['zero']=frozenset(); return x
def step(s,x,rnd,scopes=True):
    y=_st(s,x,rnd,scopes); z=set(x.get('zero',()))
    if rnd.random()<.45:
        for _ in range(rnd.choice((1,1,2))):
            i=rnd.randrange(len(s.D)); d=s.D[i]
            if not d[3] and not d[2] and not d[1].startswith('VECTOR ') and i not in s.extra: z^={i}
    y['zero']=frozenset(z); return y
def render(s,x):
    D=s.D; s.D=[[n,t,dm,(' = 0;'[:-1] if '*' in t or 'float' not in t else ' = 0.0f') if i in x.get('zero',()) else ini,h] for i,(n,t,dm,ini,h) in enumerate(D)]
    x=dict(x,split=[v and i not in x.get('zero',()) for i,v in enumerate(x['split'])])
    try: return _r(s,x)
    finally: s.D=D
def _sh(s,rnd):
    x=s.base()
    for _ in range(rnd.choice((0,1,1,2,3,5))): x=s.step(x,rnd)
    return x
def work2(j):
    S.shuffle=_sh
    if os.environ.get('ZERO'): S.base=base; S.step=step; S.render=render
    return _o(j)
