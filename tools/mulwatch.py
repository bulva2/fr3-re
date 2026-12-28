"""Which constant multiplications in loops become shifts and adds instead of `imul`, and why (see docs/matching-lessons.md, "imul or shifts").
For each one, in compile order: source line (0: unknown), operand class (2: hoisted constant), constant, address of its temp, the
field the compiler wrongly tests (that same address) and the temp's number. An address ending in 00 gives shifts, any other `imul`.
Usage: python tools/mulwatch.py <src/file.c>"""
import sys,struct,pathlib,tempfile,os,shutil
sys.path.insert(0, os.path.dirname(__file__))
import cgtemps,match
def watch(src, home=None):
    src=pathlib.Path(src).resolve(); out=[]
    def u32(r,a): return struct.unpack('<I',r(a,4))[0]
    def at(read,c,slide):
        b=read(c.ebx,0x2c); ins=read(c.edx,0x50); 
        k=b[4]; line=0; p=c.edx
        while True:
            h=read(p,0x28)
            if h[0x24]==0x55: break
            line=struct.unpack_from('<H',h,0x20)[0]
            if line: break
            p=struct.unpack_from('<I',h,0)[0]
        val=struct.unpack_from('<i',read(u32(read,c.ebx+0x14),0x20),0x10)[0] if k==2 else struct.unpack_from('<i',b,0x10)[0]
        out.append((line,k,val,hex(c.ebx),hex(struct.unpack_from('<I',b,0x1c)[0]),struct.unpack_from('<i',b,0x24)[0] if k==2 else None))
    d=tempfile.mkdtemp()
    try:
        cgtemps.trace([match.win(match.W/'binnt'/'wcc386.exe'),*([f'-i={match.win(home)}'] if home else []),*match.flags_for(src),'-e=1000',f'-fo={match.win(pathlib.Path(d)/"o.obj")}',match.win(src)],match.win(src.parent),{**match.ENV,"_NO_DEBUG_HEAP":"1"},{0x6947f0ec:at})
    finally: shutil.rmtree(d,ignore_errors=True)
    return out
if __name__=='__main__':
    for x in watch(sys.argv[1]): print(*x)
