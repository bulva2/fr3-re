import sys,os
ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__)))); sys.path[:0] = [os.path.join(ROOT, 'tools', 'climb'), os.path.join(ROOT, 'tools')]
os.chdir(ROOT); os.environ['FR3SRC']=os.environ.get('FR3SRC') or sys.argv[1]
from clm import *
from autoc import auto
# grun.py <src> <addr> <secs> <base file or -> <extra choices .py or ->
if __name__=='__main__':
    a=int(sys.argv[2],16); b=body(a) if sys.argv[4]=='-' else open(sys.argv[4]).read().split('\n',1)[1].strip('\n')+'\n'
    ch,ex=([],{}) if os.environ.get('NOAUTO') else auto(b); ch=list(ch)
    if sys.argv[5]!='-':
        g={'b':b,'re':re,'itertools':__import__('itertools')}; exec(open(sys.argv[5]).read(),g); b=g['b']; mine=g['ch']; ex.update(g.get('ex',{}))
        ch=[c for c in ch if c[0] in b and not any(c[0] in o or o in c[0] for o,_ in mine)]+mine
    print(len(ch),'choice sites,',sum(len(c[1]) for c in ch),'alternatives',flush=True)
    if os.environ.get('NEAR'):
        import clm, clml; clm.work=clml.work2
    r=run(a,ch,ex,float(sys.argv[3]),int(os.environ.get('W', 4)),src=b)


