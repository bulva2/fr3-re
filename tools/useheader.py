"""Replaces externs of names that a header in src/include declares by an #include of it, in every source file, and reverts the
files that match worse with it (symbol counts move BSS). Usage: python tools/useheader.py <header.h> <end of its owner's path>"""
import re,glob,sys,subprocess,os
sys.path.insert(0, 'tools'); import match
os.environ['NO_CSV'] = '1'  # the match.py runs below are parallel and must not all write docs/*.csv
H=sys.argv[1]; own=sys.argv[2]
h=open('src/include/'+H,'rb').read().decode('latin-1')
names=set(re.findall(r'^extern [^;(]*?\*?(\w+)(?:\[[^\]]*\])*(?:\(|;)',h,re.M))
rx=re.compile(r'^extern [^;(\n]*?\b(%s)\b(?:\[[^\]]*\])?(?:\([^\n]*\))?;[^\n]*\r\n'%'|'.join(names),re.M)
bad=lambda t:(sorted(re.findall(r'^ +[\d.]+%.*',t,re.M)),re.findall(r'(\d+) wrong|differs in (\d+)',t))
def run(p): return subprocess.run([sys.executable,'tools/match.py',p,'-v'],capture_output=True,text=True).stdout
def score(t): m=re.search(r'(\d+)/(\d+) functions matching; data differs in (\d+)',t); return (int(m[1]),-int(m[3])) if m else (-1,0)
def do(p):
    o=open(p,'rb').read(); s=o.decode('latin-1'); t=rx.sub('',s)
    if t==s: return
    k=[m.end() for m in re.finditer(r'^#include[^\n]*\n',t,re.M)][-1]
    if '<%s>'%H not in t: t=t[:k]+'#include <%s>\r\n'%H+t[k:]
    t=re.sub(r'(\r\n){3,}','\r\n\r\n',t)
    a=score(run(p)); open(p,'wb').write(t.encode('latin-1')); b=score(run(p))
    if b<a: open(p,'wb').write(o); return 'reverted '+p
    return 'ok '+p
fs=[p for p in glob.glob('src/**/*.c',recursive=True) if '_tmp' not in p and not p.replace('\\','/').endswith(own)]
for r in match.parallel(do,fs):
    if r: print(r)
