"""Post-analysis fixes for the Watcom-compiled exe in the ghidra/ project:
1. Imports: Ghidra's PE loader skips this exe's import table (Watcom writes VirtualSize 0 and no IAT directory), so the
   IAT slots get external references here, and `jmp dword ptr [IAT]` stubs become thunks of their import.
2. Win32 API signatures (stdcall) come from Ghidra's Windows type archive.
3. Known engine helpers get names and prototypes (variadic ones must be __cdecl); missing functions are created.
4. Functions Ghidra missed (reached only through pointers) are created: Watcom starts every function on a 16-byte
   boundary, so each 16-aligned spot in a gap between functions that holds code and not padding or a jump table.
5. Watcom runtime functions found by tools/libsyms.py (docs/library.csv) get their library names.
6. docs/functions.csv is rewritten from Ghidra's function list, keeping the names and statuses already in it;
   functions inside a located runtime module get status `library`.
Usage: tools/.venv-mcp/Scripts/python tools/ghidra_fixup.py"""
import csv, os
import pefile, pyghidra

os.environ.setdefault('GHIDRA_INSTALL_DIR', os.path.join(os.path.dirname(__file__), 'ghidra_12.2_PUBLIC'))
pyghidra.start()
from ghidra.app.cmd.function import ApplyFunctionDataTypesCmd
from ghidra.app.util.cparser.C import CParserUtils
from ghidra.program.model.data import FileDataTypeManager
from ghidra.program.model.data import PointerDataType
from ghidra.program.model.symbol import RefType, SourceType
from ghidra.app.services import DataTypeManagerService
from jpype import JObject
from ghidra.util.task import TaskMonitor
from java.io import File
from java.util import List as JList

KNOWN = {  # address: C prototype
    0x40a580: 'void ErrorSetLocation(char *file, int line, int flags);',
    0x40a640: 'void __cdecl ErrorPrintf(char *fmt, ...);',
    0x401010: 'void AsyncInitUpdates(void);',
    0x401030: 'void AsyncAddUpdate(void *fn, void *data);',
}

with pyghidra.open_program('ghidra/fr3.exe', project_location='ghidra', project_name='fr3', analyze=False) as api:
    prog = api.getCurrentProgram()
    fm, listing, refs = prog.getFunctionManager(), prog.getListing(), prog.getReferenceManager()
    space = prog.getAddressFactory().getDefaultAddressSpace()
    tx = prog.startTransaction('fr3 fixup')
    try:
        pe = pefile.PE('ghidra/fr3.exe')
        ext_at = {}
        for e in pe.DIRECTORY_ENTRY_IMPORT:
            for imp in e.imports:
                name = imp.name.decode() if imp.name else f'Ordinal_{imp.ordinal}'
                slot = space.getAddress(imp.address)
                loc = prog.getExternalManager().addExtFunction(e.dll.decode().upper(), name, None, SourceType.IMPORTED)
                listing.clearCodeUnits(slot, slot.add(3), False)
                listing.createData(slot, PointerDataType())
                refs.addExternalReference(slot, e.dll.decode().upper(), name, None, SourceType.IMPORTED, 0, RefType.DATA)
                prog.getSymbolTable().createLabel(slot, '__imp_' + name, SourceType.IMPORTED)
                ext_at[imp.address] = loc.getFunction()
        thunks = 0
        for fn in fm.getFunctions(True):
            ins = listing.getInstructionAt(fn.getEntryPoint())
            if ins is None or ins.getMnemonicString() != 'JMP' or fn.getBody().getNumAddresses() != 6:
                continue
            for r in refs.getReferencesFrom(ins.getAddress()):
                efn = ext_at.get(r.getToAddress().getOffset())
                if efn:
                    fn.setThunkedFunction(efn)
                    thunks += 1
        print(thunks, 'import thunks linked')

        archive = File(os.environ['GHIDRA_INSTALL_DIR'] + '/Ghidra/Features/Base/data/typeinfo/win32/windows_vs12_32.gdt')
        dtm = FileDataTypeManager.openFileArchive(archive, False)
        ApplyFunctionDataTypesCmd(JList.of(dtm), None, SourceType.ANALYSIS, True, True).applyTo(prog, TaskMonitor.DUMMY)
        dtm.close()

        for addr, proto in KNOWN.items():
            fn = fm.getFunctionAt(space.getAddress(addr))
            if fn is None:
                from ghidra.app.cmd.disassemble import DisassembleCommand
                from ghidra.app.cmd.function import CreateFunctionCmd
                DisassembleCommand(space.getAddress(addr), None, True).applyTo(prog)
                CreateFunctionCmd(space.getAddress(addr)).applyTo(prog)
                fn = fm.getFunctionAt(space.getAddress(addr))
            sig = CParserUtils.parseSignature(JObject(None, DataTypeManagerService), prog, proto)
            from ghidra.app.cmd.function import ApplyFunctionSignatureCmd
            ApplyFunctionSignatureCmd(fn.getEntryPoint(), sig, SourceType.USER_DEFINED).applyTo(prog)
            fn.setName(sig.getName(), SourceType.USER_DEFINED)
        print(len(KNOWN), 'helpers named')

        from ghidra.app.cmd.disassemble import DisassembleCommand
        from ghidra.app.cmd.function import CreateFunctionCmd
        mem = prog.getMemory()
        text = mem.getBlock('AUTO')
        lo, hi = text.getStart().getOffset(), text.getEnd().getOffset()
        def is_pad(b):
            return b in (0x00, 0x90, 0x8d, 0x8b)  # zeros, nop, lea r,[r+0], mov r,r
        created = 1
        total_new = 0
        while created:
            created = 0
            ends = sorted((f.getEntryPoint().getOffset(), f.getBody().getMaxAddress().getOffset() + 1)
                          for f in fm.getFunctions(True) if not f.isExternal() and lo <= f.getEntryPoint().getOffset() <= hi)
            for (s0, e0), (s1, _) in zip(ends, ends[1:]):
                a = (e0 + 15) & ~15
                while a < s1:
                    b = [mem.getByte(space.getAddress(a + k)) & 0xff for k in range(8)]
                    word = b[0] | b[1] << 8 | b[2] << 16 | b[3] << 24
                    at = space.getAddress(a)
                    if not is_pad(b[0]) and not (lo <= word <= hi) and fm.getFunctionContaining(at) is None \
                            and listing.getDefinedDataAt(at) is None:
                        if listing.getInstructionAt(at) is None:
                            DisassembleCommand(at, None, True).applyTo(prog)
                        if CreateFunctionCmd(space.getAddress(a)).applyTo(prog):
                            created += 1
                            break
                    a += 16
            total_new += created
        print(total_new, 'missed functions created')

        lib = list(csv.DictReader(open('docs/library.csv')))
        for r in lib:
            fn = fm.getFunctionAt(space.getAddress(int(r['address'], 16)))
            if fn and fn.getName().startswith('FUN_'):
                fn.setName(r['name'].rstrip('_'), SourceType.IMPORTED)
        lib_ranges = {(int(r['module_start'], 16), int(r['module_end'], 16)) for r in lib}
        # The runtime is one block (wcstombs is its last function): what Ghidra finds in it is library code, and what
        # follows it (a table of 16-byte records, then the import stubs) is not code at all.
        END_OF_CODE = 0x53f8b0
        lib_ranges.add((0x532c00, END_OF_CODE))

        old = {r['address']: r for r in csv.DictReader(open('docs/functions.csv'))} if os.path.exists('docs/functions.csv') else {}
        with open('docs/functions.csv', 'w', newline='') as f:
            w = csv.writer(f)
            w.writerow(['address', 'size', 'name', 'status', 'score'])
            for fn in fm.getFunctions(True):
                if fn.isThunk() or fn.isExternal() or fn.getEntryPoint().getOffset() >= END_OF_CODE:
                    continue
                a = f'0x{fn.getEntryPoint().getOffset():08x}'
                o = old.get(a, {})
                keep = o.get('status', 'todo') not in ('todo', 'library')
                ea = fn.getEntryPoint().getOffset()
                status = o['status'] if keep else ('library' if any(s <= ea < e for s, e in lib_ranges) else 'todo')
                w.writerow([a, fn.getBody().getNumAddresses(), o['name'] if keep else fn.getName(), status,
                            o.get('score', '') if keep else ''])
        print(fm.getFunctionCount(), 'functions in docs/functions.csv')
    finally:
        prog.endTransaction(tx, True)
