"""Apply what the decompilation knows to a Ghidra project: function names and match status (docs/functions.csv),
global names and each symbol's source file (docs/symbols.csv). Watcom decoration (`name_`, `_name`) is stripped.
Usage: tools/.venv-mcp/Scripts/python tools/ghidra_names.py [project_dir] [project_name]
(default: the ghidra/fr3 project; it must not be open elsewhere, e.g. by the headless ghidra MCP server)."""
import csv, os, sys
import pyghidra

os.environ.setdefault('GHIDRA_INSTALL_DIR', os.path.join(os.path.dirname(__file__), 'ghidra_12.2_PUBLIC'))
pyghidra.start()
from ghidra.program.model.listing import CodeUnit
from ghidra.program.model.symbol import SourceType

proj_dir, proj_name = (sys.argv[1:3] + ['ghidra', 'fr3'][len(sys.argv[1:3]):])[:2]
funcs = list(csv.DictReader(open('docs/functions.csv')))
syms = list(csv.DictReader(open('docs/symbols.csv')))

with pyghidra.open_program('ghidra/fr3.exe', project_location=proj_dir, project_name=proj_name, analyze=False) as api:
    prog = api.getCurrentProgram()
    fm, st, listing = prog.getFunctionManager(), prog.getSymbolTable(), prog.getListing()
    addr = prog.getAddressFactory().getDefaultAddressSpace().getAddress
    tx = prog.startTransaction('fr3 names')
    n = {'fn': 0, 'data': 0, 'err': 0}
    try:
        src = {int(s['address'], 16): s['first seen'] for s in syms}
        for r in funcs:
            a = addr(int(r['address'], 16))
            fn = fm.getFunctionAt(a) or api.createFunction(a, None)
            if fn is None:
                continue
            if r['name'] and not r['name'].startswith('FUN_'):
                try:
                    fn.setName(r['name'], SourceType.USER_DEFINED)
                    n['fn'] += 1
                except Exception:
                    n['err'] += 1
            note = r['status'] + (' ' + r['score'] if r['score'] else '')
            s = src.get(int(r['address'], 16))
            fn.setComment(note + ('\n' + s if s else ''))
        for s in syms:
            if s['kind'] != 'data' or '@' in s['name']:
                continue
            a = addr(int(s['address'], 16))
            try:
                st.createLabel(a, s['name'][1:] if s['name'].startswith('_') else s['name'], SourceType.USER_DEFINED).setPrimary()
                listing.setComment(a, CodeUnit.PLATE_COMMENT, s['first seen'])
                n['data'] += 1
            except Exception:
                n['err'] += 1
    finally:
        prog.endTransaction(tx, True)
    print(n)
