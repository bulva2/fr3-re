"""Write every symbol address match.py knows (code and data, from all source files) to ref/allsyms.csv: address,name,file.
Use it to name a table or global a new file references (the UI's fn_* tables: their hash-ordered BSS addresses don't follow
ui_object.h). Runs a full match.py pass (docs/ files get updated as usual).
Usage: python tools/allsyms.py"""
import atexit, os, sys
sys.path.insert(0, os.path.dirname(__file__))
import match

instances = []
_init = match.Symbols.__init__


def init(self):
    _init(self)
    instances.append(self)


match.Symbols.__init__ = init


@atexit.register
def dump():
    syms = instances[-1]
    out = match.ROOT / 'ref' / 'allsyms.csv'
    out.parent.mkdir(exist_ok=True)
    with open(out, 'w') as f:
        for name, addr in sorted(syms.addr.items(), key=lambda x: x[1]):
            f.write('0x%08x,%s,%s\n' % (addr, name, syms.where.get(name)))


sys.argv = sys.argv[:1]
match.main()
