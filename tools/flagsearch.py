"""Compile a one-function C file with many wcc386 flag sets and score its code against the original exe.
Usage: python tools/flagsearch.py <file.c> <exe> <hex address> [extra flag sets...]"""
import itertools, os, pathlib, subprocess, sys, tempfile
sys.path.insert(0, os.path.dirname(__file__))
from match import parallel  # noqa: E402
from omfmatch import modules  # noqa: E402

ROOT = pathlib.Path(__file__).resolve().parent.parent
W = ROOT / '3rdparty' / 'watcom11c'
ENV = dict(os.environ, WATCOM=str(W), INCLUDE=f'{W / "h"};{W / "h" / "nt"}',
           PATH=f'{W / "binnt"};{W / "binw"};{os.environ["PATH"]}')

def code(src, flags):
    with tempfile.TemporaryDirectory() as d:
        obj = pathlib.Path(d) / 'o.obj'
        r = subprocess.run([str(W / 'binnt' / 'wcc386.exe'), '-zq', *flags, f'-fo={obj}', os.path.abspath(src)], env=ENV, capture_output=True, text=True)
        if r.returncode:
            return None
        return b''.join(next(modules(obj.read_bytes()))[1][:1])  # first LEDATA = _TEXT of the first function

def score(mine, orig):
    """Matching bytes; our zero bytes are unrelocated fixups and match anything."""
    return sum(a == b or a == 0 for a, b in zip(mine, orig)) - abs(len(mine) - len(orig))

if __name__ == '__main__':
    src, exe, addr = sys.argv[1], open(sys.argv[2], 'rb').read(), int(sys.argv[3], 16)
    import pefile
    pe = pefile.PE(data=exe)
    img = pe.get_memory_mapped_image()
    cpu = ['-3r', '-4r', '-5r', '-6r']
    opt = ['-ox', '-otexan', '-oneatx', '-otexanr', '-otexanl', '-otexanl+', '-ot', '-os', '-oaxt', '-olinars']
    sets = [[c, '-s', o] for c, o in itertools.product(cpu, opt)] + [s.split() for s in sys.argv[4:]]
    res = []
    for f, c in zip(sets, parallel(lambda f: code(src, f), sets)):
        if c:
            o = img[addr - pe.OPTIONAL_HEADER.ImageBase:][:len(c)]
            res.append((score(c, o), len(c), ' '.join(f)))
    for s, n, f in sorted(res, reverse=True)[:12]:
        print(f'{s:5}/{n:<5} {f}')
