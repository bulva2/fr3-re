"""Only needed for the macOS setup, which uses Binary Ninja; for Ghidra there is ghidra_watcom.py.
Watcom's register calling convention for Binary Ninja, as `watcall`: EAX, EDX, EBX, ECX, then the stack, which the callee
cleans; only EAX is lost. binja_import.py loads this for the running session. To have it always, put this file (or a link to it) into
Binary Ninja's plugins folder (Plugins > Open Plugin Folder...). Without it a database stays readable: its prototypes say where
every parameter is, only calls through function pointers then seem to destroy ECX and EDX."""
from binaryninja import CallingConvention, Platform


class Watcall(CallingConvention):
    name = 'watcall'
    caller_saved_regs = ['eax']
    callee_saved_regs = ['ebx', 'ecx', 'edx', 'esi', 'edi', 'ebp']
    int_arg_regs = ['eax', 'edx', 'ebx', 'ecx']
    int_return_reg = 'eax'
    high_int_return_reg = 'edx'
    float_return_reg = 'st0'
    stack_adjusted_on_return = True
    arg_regs_for_varargs = False
    eligible_for_heuristics = False  # never guessed for other programs


def register():
    """The convention, registered once."""
    platform = Platform['windows-x86']
    known = {c.name: c for c in platform.calling_conventions}
    if 'watcall' not in known:
        convention = Watcall(platform.arch, 'watcall')
        platform.arch.register_calling_convention(convention)
        platform.register_calling_convention(convention)
        known['watcall'] = convention
    return known['watcall']


register()
