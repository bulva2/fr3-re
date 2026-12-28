"""Repairs a file whose multiplications flipped between shifts and `imul` (docs/matching-lessons.md): tries dropping includes nothing in the file uses,
plus at most [max extra] others, until the constants with these indexes (order of tools/mulwatch.py, class 2 only) have an address ending in 00.
Usage: python tools/edgedrop.py <src/file.c> <index,index> [seconds, default 40] [max extra, default 1]"""
import sys,re,itertools,random,time; sys.path.insert(0,'tools')
from pathlib import Path
from concurrent.futures import ThreadPoolExecutor
import match,mulwatch
from edgescan import PLATFORM
src=Path(sys.argv[1]); idx=[int(x) for x in sys.argv[2].split(',')]; S=float(sys.argv[3]) if len(sys.argv)>3 else 40; X=int(sys.argv[4]) if len(sys.argv)>4 else 1
t=src.read_bytes().decode('latin1').replace('\r\n','\n'); I=re.findall(r'(?m)^#include <([^>]+)>\n',t)
body=re.sub(r'(?m)^#include.*\n','',t); words=set(re.findall(r'\w+',body))
def names(h):
    p=Path('src/include')/h
    if not p.exists(): return None
    s=p.read_text('latin1'); s=re.sub(r'/\*.*?\*/','',s,flags=re.S)
    return set(re.findall(r'\b(\w+)\(',s))|set(re.findall(r'#define (\w+)',s))|set(re.findall(r'\} (\w+);',s))|set(re.findall(r'(?m)^\t([A-Z]\w+)',s))|set(re.findall(r'(?m)^extern [^(\n]*?\b(\w+)(?:\[\w*\])*;',s))
idle=[h for h in I if names(h) is not None and not names(h)&words]; print('unused:',*idle)
H=[p.name for p in sorted(Path('src/include').glob('*.h')) if p.name not in I and p.name not in PLATFORM]
J=[(d,a) for n in range(X+1) for k in range(len(idle)+1) for d in itertools.combinations(idle,k) for a in itertools.combinations(H,n)]
random.seed(1); small=[j for j in J if len(j[1])<2]; rest=[j for j in J if len(j[1])>1]; random.shuffle(rest); J=small+rest[:4000]
end=time.time()+S; at=[m.end() for m in re.finditer(r'(?m)^#include [^\n]*\n',t)][-1]
def one(j):
    if time.time()>end: return None
    d,a=j; s=t[:at]+''.join(f'#include <{h}>\n' for h in a)+t[at:]
    for h in d: s=s.replace(f'#include <{h}>\n','')
    with match.scratch_copy(src,s) as c: f=[x[3][-2:] for x in mulwatch.watch(c,src.resolve().parent) if x[1]==2]
    return len(f)>max(idx) and all(f[i]=='00' for i in idx)
with ThreadPoolExecutor(10) as p: r=list(p.map(one,J))
print(sum(x is not None for x in r),'tried of',len(J))
for j,x in zip(J,r):
    if x: print('drop',*j[0],'| add',*j[1])
