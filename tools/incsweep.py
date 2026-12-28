"""For a file on the imul/shift edge (docs/matching-lessons.md, "an accident of heap addresses"): adds up to three harmless includes, compiling at
the real path (its length counts), until every function has the original's bytes. Keeps the first that works, else restores the
file. Usage: python tools/incsweep.py <file>"""
import sys,re,itertools; import match,pefile,csv
src=sys.argv[1]
o=open(src,'rb').read().decode('latin-1').replace('\r\n','\n')
H=['stddef.h','string.h','math.h','vector.h','linklist.h','mounting.h','file_tag.h','rgb.h','gameflow.h','camera.h','frametime.h','soundeff.h','driver.h','stdlib.h']
have=set(re.findall(r'#include <(.*?)>',o)); H=[h for h in H if h not in have]
pe=pefile.PE('ghidra/fr3.exe',fast_load=True); img=pe.get_memory_mapped_image()
sizes={int(r['address'],16):int(r['size']) for r in csv.DictReader(open('docs/functions.csv'))}
marks=[(int(a,16),n) for a,n in match.MARK.findall(o)]
def ok(text):
    open(src,'wb').write(text.replace('\n','\r\n').encode('latin-1'))
    try: ob=match.compile_c(__import__('pathlib').Path(src).resolve())
    except SystemExit: ob=None
    if ob is None: return -1
    code,rel,pub=match.parse_obj(ob); fx={x[0]+k for x in rel for k in range(x[1])}; bad=0
    for a,n in marks:
        q=pub.get(n+'_')
        if not q: continue
        s=q[1]; bad+=any(k+s>=len(code) or (code[s+k]!=img[a-0x400000+k] and s+k not in fx) for k in range(sizes[a]))
    return bad
base=o.index('#include'); V={}
for n in (0,1,2,3):
    for c in itertools.combinations(H,n): V[c]=o[:base]+''.join('#include <%s>\n'%h for h in c)+o[base:]
end=o.index('\n\n',base)
for n in (1,2):
    for c in itertools.combinations(H,n): V[('end',)+c]=o[:end]+''.join('\n#include <%s>'%h for h in c)+o[end:]
import time,random
T=time.time(); L=list(V.items()); L.sort(key=lambda kv:len(kv[0])); n=0
try:
    for k,t in L:
        n+=1
        if time.time()-T>50: break
        if ok(t)==0: print('OK',k); break
    else: k=None
finally:
    if not(time.time()-T<=50 and k is not None and ok(V[k])==0): open(src,'wb').write(o.replace('\n','\r\n').encode('latin-1')); print('restored')
print(n,round(time.time()-T))
