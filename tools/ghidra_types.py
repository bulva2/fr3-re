"""Apply the decompilation's types to a Ghidra project: structs/enums/typedefs, function prototypes (with parameter names)
and the types of globals, all taken from src/ by preprocessing every .c file with Watcom and parsing the declarations
(function bodies and initialisers removed) with Ghidra's C parser.
Usage: tools/.venv-mcp/Scripts/python tools/ghidra_types.py [project_dir] [project_name]   (defaults: ghidra fr3)
The project must not be open elsewhere. Run tools/ghidra_names.py first (prototypes go to functions by name)."""
import csv, os, re, subprocess, sys, tempfile
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

sys.path.insert(0, os.path.dirname(__file__))
import match

ROOT = match.ROOT
OUT = ROOT / 'ghidra' / 'fr3_types.h'  # the combined header, kept for inspection


def preprocess(src):
    with tempfile.TemporaryDirectory() as d:
        out = Path(d) / 'x.i'
        subprocess.run([str(match.W / 'binnt' / 'wcc386.exe'), '-zq', '-p', *match.flags_for(src)[1:-1],
                        match.flags_for(src)[-1], f'-i={src.parent}', f'-fo={out}', str(src)],
                       env=match.ENV, cwd=d, capture_output=True)
        return out.read_text(errors='replace') if out.exists() else ''


def string_end(text, i):
    """Index after the string or char literal starting at text[i]."""
    j = i + 1
    while j < len(text) and text[j] != text[i]:
        j += 2 if text[j] == '\\' else 1
    return j + 1


def balanced_end(text, i, stop):
    """Index of the first character in `stop` at bracket depth 0 from text[i] on, skipping literals."""
    depth = 0
    while i < len(text):
        c = text[i]
        if c in '"\'':
            i = string_end(text, i); continue
        if depth == 0 and c in stop:
            return i
        depth += c in '({['; depth -= c in ')}]'; i += 1
    return i


def split_top(text):
    """Top-level declarations; function bodies become ';', initialisers and K&R bodies are dropped."""
    text = re.sub(r'^[ \t]*#(?:[^\n]*\\\n)*[^\n]*', '', text, flags=re.M)  # directives, pragmas with continuations
    decls, cur, i, n = [], [], 0, len(text)
    while i < n:
        c = text[i]
        if c in '"\'':
            j = string_end(text, i); cur.append(text[i:j]); i = j; continue
        if c == '=' and text[i + 1:i + 2] != '=':  # initialiser
            i = balanced_end(text, i + 1, ',;'); continue
        if c == '{':
            head = ''.join(cur).rstrip()
            j = balanced_end(text, i + 1, '}') + 1
            if head.endswith(')'):  # function body
                decls.append(head + ';'); cur = []
            elif head.strip():  # struct/union/enum body
                cur.append(text[i:j])
            i = j; continue  # a body after K&R parameter declarations (empty head) is dropped
        cur.append(c)
        if c == ';':
            decls.append(''.join(cur)); cur = []
        i += 1
    return [' '.join(d.split()) for d in decls if d.strip() not in ('', ';')]


KEYWORDS = [(r'\b(__watcall|__near|__far|__pascal|__fortran|__syscall|__export|__loadds|__saveregs|_Packed|__inline|'
             r'inline|volatile)\b', ''), (r'\b__declspec\s*\([^)]*\)', ''), (r'\bstatic\b', ''),
            (r'\b_W?CRTLINK\b', '')]


def build_header():
    files = sorted((ROOT / 'src').rglob('*.c'))
    with ThreadPoolExecutor(os.cpu_count()) as ex:
        texts = list(ex.map(preprocess, files))
    seen, out = set(), []
    for t in texts:
        for d in split_top(t):
            for a, b in KEYWORDS:
                d = re.sub(a, b, d)
            d = d.strip()
            if d and d not in seen:
                seen.add(d); out.append(d)
    OUT.write_text('\n'.join(out) + '\n')
    print(len(files), 'files,', len(out), 'declarations ->', OUT)


if __name__ == '__main__':
    build_header()
    proj_dir, proj_name = (sys.argv[1:3] + ['ghidra', 'fr3'][len(sys.argv[1:3]):])[:2]
    import pyghidra
    os.environ.setdefault('GHIDRA_INSTALL_DIR', str(ROOT / 'tools' / 'ghidra_12.2_PUBLIC'))
    pyghidra.start()
    from ghidra.app.util.cparser.C import CParser
    from ghidra.app.cmd.function import ApplyFunctionSignatureCmd
    from ghidra.program.model.data import DataTypeConflictHandler, FunctionDefinitionDataType
    from ghidra.program.model.symbol import SourceType
    from ghidra.program.model.data import DataUtilities
    from ghidra.util.task import TaskMonitor
    from ghidra.program.model.data import StandAloneDataTypeManager, TypeDef
    from java.util import ArrayList as JArrayList
    from ghidra.program.model.lang import CompilerSpecID

    with pyghidra.open_program(str(ROOT / 'ghidra' / 'fr3.exe'), project_location=proj_dir, project_name=proj_name,
                               analyze=False) as api:
        prog = api.getCurrentProgram()
        dtm, fm, st = prog.getDataTypeManager(), prog.getFunctionManager(), prog.getSymbolTable()
        addr = prog.getAddressFactory().getDefaultAddressSpace().getAddress
        if str(prog.getCompilerSpec().getCompilerSpecID()) != 'watcom':  # imported as 'windows': no __watcall there
            prog.setLanguage(prog.getLanguage(), CompilerSpecID('watcom'), False, TaskMonitor.DUMMY)
            dtm = prog.getDataTypeManager()
        tx = prog.startTransaction('fr3 types')
        n = {'types': 0, 'protos': 0, 'globals': 0, 'parse_errors': 0, 'apply_errors': 0}
        try:
            parser = CParser(dtm, True, None)
            # one declaration at a time, so a declaration the parser can't read costs only itself
            for d in OUT.read_text().splitlines():
                try:
                    parser.parse(d + '\n')
                except BaseException:
                    n['parse_errors'] += 1
            n['types'] = dtm.getDataTypeCount(True)
            protos = parser.getFunctions()
            for f in fm.getFunctions(True):
                fd = protos.get(f.getName())
                if fd is None:
                    continue
                if fd.hasVarArgs():  # Watcom passes variadic arguments on the stack, caller pops
                    fd.setCallingConvention('__cdecl')
                elif fd.getCallingConventionName() in ('unknown', 'default'):
                    fd.setCallingConvention('__watcall')  # registers EAX, EDX, EBX, ECX
                cmd = ApplyFunctionSignatureCmd(f.getEntryPoint(), fd, SourceType.USER_DEFINED)
                if cmd.applyTo(prog, TaskMonitor.DUMMY):
                    n['protos'] += 1
                else:
                    n['apply_errors'] += 1
            # globals: the parser keeps no variable declarations, so each one is parsed again as a typedef of the
            # same name in a scratch manager (keeping those typedefs out of the program) and the typedef's type applied
            scratch = StandAloneDataTypeManager('globals')
            stx = scratch.startTransaction('globals')
            gparser = CParser(scratch, True, [dtm])
            for d in OUT.read_text().splitlines():
                if d.startswith('typedef') or re.search(r'\}\s*;$|^(struct|union|enum)\s+\w+\s*;$', d):  # no variable
                    continue
                try:
                    gparser.parse('typedef ' + re.sub(r'^extern\s+', '', d) + '\n')
                except BaseException:
                    pass
            for r in csv.DictReader(open(ROOT / 'docs' / 'symbols.csv')):
                if r['kind'] != 'data':
                    continue
                name = r['name'][1:] if r['name'].startswith('_') else r['name']
                found = JArrayList()
                scratch.findDataTypes(name, found)
                td = next((x for x in found if isinstance(x, TypeDef) and x.getName() == name), None)
                if td is None or td.getDataType().getLength() <= 0:  # unknown, or an array of unknown size
                    continue
                try:
                    DataUtilities.createData(prog, addr(int(r['address'], 16)), dtm.resolve(td.getDataType(), None), -1,
                                             DataUtilities.ClearDataMode.CLEAR_ALL_CONFLICT_DATA)
                    n['globals'] += 1
                except BaseException:
                    n['apply_errors'] += 1
            scratch.endTransaction(stx, True)
        finally:
            prog.endTransaction(tx, True)
        print(n)
