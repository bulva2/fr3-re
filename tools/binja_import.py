"""Only needed for the macOS setup, which uses Binary Ninja instead of Ghidra.
Run this inside Binary Ninja, with fr3.exe open: File > Run Script..., or in the Python console
    exec(open('/<path to the repo>/tools/binja_import.py').read())
It gives the open database what tools/binja_export.py collected from our sources: the structs and enums, the name and prototype
of every function (with the registers Watcom puts the parameters in), the name and type of every global, the type of every call
through a table of functions, and which numbers are constants. All of it is
ordinary user data that the database keeps: nothing to run again, except after a new export. Link binja_watcall.py into the plugins
folder, so that the calling convention is there after a restart. One Undo takes everything back.
A summary goes to scratch/binja/import.log."""
import importlib.util, json, pathlib, time
from binaryninja import Symbol, SymbolType, Type
from binaryninja.types import ArrayType, FunctionType, NamedTypeReferenceType, PointerType, StructureType

ENTRY, WHERE = 0x533122, 'scratch/binja'


def folder(view):
    """scratch/binja of the repository: next to this script, or above the open file (exec() knows no script)."""
    starts = [pathlib.Path(__file__)] if '__file__' in globals() else []
    for start in starts + [pathlib.Path(view.file.original_filename), pathlib.Path(view.file.filename)]:
        for parent in start.resolve().parents:
            if (parent / WHERE / 'fr3.json').exists():
                return parent / WHERE
    raise FileNotFoundError(f'{WHERE}/fr3.json: run tools/binja_export.py first')


def watcall(where):
    """Watcom's calling convention, from tools/binja_watcall.py unless that is installed as a plugin already."""
    spec = importlib.util.spec_from_file_location('binja_watcall', where.parents[1] / 'tools' / 'binja_watcall.py')
    module = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(module)
    return module.register()


def function_type(view, kind, offset):
    """The function type that a call through a global of type `kind` has: a pointer in it, `offset` bytes from the start."""
    while kind is not None and not isinstance(kind, FunctionType):
        if isinstance(kind, NamedTypeReferenceType):
            kind = kind.target(view)
        elif isinstance(kind, ArrayType):
            kind = kind.element_type
            offset %= kind.width or 1
        elif isinstance(kind, StructureType):
            member = kind.member_at_offset(offset)
            kind, offset = (member.type, offset - member.offset) if member else (None, 0)
        elif isinstance(kind, PointerType) and offset == 0:
            kind = kind.target
        else:
            return None
    return kind


def apply(view, where, convention):
    text, names = (where / 'fr3.h').read_text(), json.loads((where / 'fr3.json').read_text())
    parsed = view.parse_types_from_string(text)
    view.define_user_types([(name, kind) for name, kind in parsed.types.items()])
    prototypes = {str(name): kind for name, kind in parsed.functions.items()}
    variables = {str(name): kind for name, kind in parsed.variables.items()}
    count = dict.fromkeys(('types', 'functions named', 'prototypes', 'functions created', 'globals named', 'globals typed', 'calls typed',
                           'constants'), 0)
    count['types'], failed = len(parsed.types), []
    for address, name in names['functions']:
        function = view.get_function_at(address)
        if not function:
            function = view.create_user_function(address)
            count['functions created'] += 1
        if not function:
            failed.append(f'{address:#x} {name}: no function there')
            continue
        view.define_user_symbol(Symbol(SymbolType.FunctionSymbol, address, name))
        count['functions named'] += 1
        if name in prototypes:
            function.set_user_type(prototypes[name])
            count['prototypes'] += 1
        elif name in names['own']:  # nobody declares it yet, but it is the game's own code
            function.calling_convention = convention
    globals_at = {}
    for address, name, room in names['data']:
        kind = variables.get(name)
        if kind is not None and room and kind.element_type.width:  # `x[]`: as many as there is room for
            kind = Type.array(kind.element_type, max(1, room // kind.element_type.width))
        if kind is not None and kind.width:
            globals_at[address] = kind
            view.define_user_data_var(address, kind)
            count['globals typed'] += 1
        if not name.startswith('data_') or kind is not None:
            view.define_user_symbol(Symbol(SymbolType.DataSymbol, address, name))
            count['globals named'] += 1
    for start, call, table, offset, popped in names['calls']:
        function, kind = view.get_function_at(start), function_type(view, globals_at.get(table), offset)
        if function and kind is not None:
            function.set_call_type_adjustment(call, kind)
            if popped is not None:  # 0 too: Binary Ninja makes up a number for a call it doesn't know
                function.set_call_stack_adjustment(call, popped)
            count['calls typed'] += 1
    for address, kind in names['constants']:
        view.define_user_data_var(address, f'{kind} const')
        count['constants'] += 1
    return count, failed


def main(view):
    if view is None or view.entry_point != ENTRY:
        print('Open fr3.exe (the retail build of Dec 20 2004) and select its view first.')
        return
    where, start = folder(view), time.time()
    view.set_analysis_hold(True)  # or every change starts an analysis of its own
    try:
        with view.undoable_transaction():  # takes everything back when something goes wrong
            count, failed = apply(view, where, watcall(where))
    finally:
        view.set_analysis_hold(False)
    view.update_analysis()
    lines = [f'{n} {what}' for what, n in count.items()] + failed + [f'{time.time() - start:.1f} s']
    (where / 'import.log').write_text('\n'.join(lines) + '\n')
    print('\n'.join(lines[:20]) + '\nThe analysis runs now. Save the result as a database: File > Save Analysis Database.')


main(bv)  # the console's name for the open view
