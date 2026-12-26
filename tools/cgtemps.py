"""What the compiler's code generator knows when it lays out a function's stack: runs wcc386 under the Windows debug
API, stops in `AssignOtherLocals` (OW bld/cg/c/temps.c) and reads the list of temps before the sort and their
locations after it. The slots follow from it exactly (see shell_sort()).
Usage: python tools/cgtemps.py <src/file.c> <number of the function in the file, from 0>"""
import collections, ctypes as C, ctypes.wintypes as W, os, pathlib, struct, sys
sys.path.insert(0, os.path.dirname(__file__))
import match

BASE = 0x69400000  # wccd386.dll of 11.0c; addresses below are from its disassembly
SORT, SORTED = 0x6946f0c2, 0x6946f12a  # the SortList call; after the loop that allocates
LAST_TEMP, NAMES_TEMP = 0x6949fd00, 0x6949fd0c
Temp = collections.namedtuple('Temp', 'address type size offset symbol usage location id flags')


class STARTUPINFO(C.Structure):
    _fields_ = [('cb', W.DWORD), ('a', W.LPWSTR * 3), ('b', W.DWORD * 8), ('c', W.WORD * 2), ('d', C.c_void_p), ('h', W.HANDLE * 3)]


class PROCESS_INFORMATION(C.Structure):
    _fields_ = [('hProcess', W.HANDLE), ('hThread', W.HANDLE), ('pid', W.DWORD), ('tid', W.DWORD)]


class DEBUG_EVENT(C.Structure):
    _fields_ = [('code', W.DWORD), ('pid', W.DWORD), ('tid', W.DWORD), ('pad', W.DWORD), ('u', C.c_ubyte * 160)]


class CONTEXT(C.Structure):  # WOW64_CONTEXT
    _fields_ = [('flags', W.DWORD), ('dr', W.DWORD * 6), ('fpu', C.c_ubyte * 112)] + [(r, W.DWORD) for r in
        'gs fs es ds edi esi ebx edx ecx eax ebp eip cs eflags esp ss'.split()] + [('ext', C.c_ubyte * 512)]


if os.name == 'nt':
    K = C.WinDLL('kernel32', use_last_error=True)
    K.OpenThread.restype = W.HANDLE
    K.ReadProcessMemory.argtypes = [W.HANDLE, C.c_void_p, C.c_void_p, C.c_size_t, C.c_void_p]
    K.WriteProcessMemory.argtypes = [W.HANDLE, C.c_void_p, C.c_void_p, C.c_size_t, C.c_void_p]
    K.FlushInstructionCache.argtypes = [W.HANDLE, C.c_void_p, C.c_size_t]
    K.Wow64GetThreadContext.argtypes = K.Wow64SetThreadContext.argtypes = [W.HANDLE, C.c_void_p]


def trace(command, cwd, env, breakpoints):
    """Run `command`; at every address of breakpoints call breakpoints[address](read, context, slide). It can change the
    registers in context, and memory through read.write(address, bytes)."""
    if match.EMULATE:
        return match.wccemu.trace(command, cwd, env, breakpoints)
    si, pi = STARTUPINFO(cb=C.sizeof(STARTUPINFO)), PROCESS_INFORMATION()
    block = C.create_unicode_buffer(''.join(f'{k}={v}\0' for k, v in env.items()) + '\0')
    import subprocess
    line = C.create_unicode_buffer(subprocess.list2cmdline(command))
    if not K.CreateProcessW(None, line, None, None, False, 0x08000402, block, str(cwd), C.byref(si), C.byref(pi)):
        raise C.WinError(C.get_last_error())
    handle = W.HANDLE(pi.hProcess)

    def read(address, size):
        out = C.create_string_buffer(size)
        if not K.ReadProcessMemory(handle, address, out, size, None):
            raise C.WinError(C.get_last_error())
        return out.raw

    def write(address, data):
        K.WriteProcessMemory(handle, address, data, len(data), None)
        K.FlushInstructionCache(handle, address, len(data))

    read.write = write
    saved, stepping, slide = {}, None, 0
    event = DEBUG_EVENT()
    while K.WaitForDebugEvent(C.byref(event), 60000):
        status = 0x00010002
        if event.code == 6 and not saved:  # a DLL was loaded
            base = struct.unpack_from('<Q', bytes(event.u), 8)[0]
            try:
                stamp = read(base + 0x1000, 16)
            except OSError:
                stamp = b''
            if stamp == DLL_START:
                slide = base - BASE
                for address in breakpoints:
                    saved[address] = read(address + slide, 1)
                    write(address + slide, b'\xcc')
        elif event.code == 1:
            code = struct.unpack_from('<I', bytes(event.u))[0]
            address = struct.unpack_from('<Q', bytes(event.u), 16)[0] - slide
            if code in (0x80000003, 0x4000001f, 0x80000004, 0x4000001e):
                thread = W.HANDLE(K.OpenThread(0x1fffff, False, event.tid))
                context = CONTEXT(flags=0x10007)
                K.Wow64GetThreadContext(thread, C.byref(context))
                if address in saved:
                    if stepping is not None:  # the step ended on another breakpoint
                        write(stepping + slide, b'\xcc')
                    breakpoints[address](read, context, slide)
                    write(address + slide, saved[address])
                    context.eip = address + slide
                    context.eflags |= 0x100
                    stepping = address
                    K.Wow64SetThreadContext(thread, C.byref(context))
                elif stepping is not None:
                    write(stepping + slide, b'\xcc')
                    stepping = None
                K.CloseHandle(thread)
            else:
                status = 0x80010001
        elif event.code == 5:
            K.ContinueDebugEvent(event.pid, event.tid, status)
            K.CloseHandle(handle)
            K.CloseHandle(W.HANDLE(pi.hThread))
            break
        K.ContinueDebugEvent(event.pid, event.tid, status)


def _dll_start():
    import pefile
    pe = pefile.PE(str(match.W / 'binnt' / 'wccd386.dll'), fast_load=True)
    return pe.sections[0].get_data()[:16]


DLL_START = _dll_start()


def temps(src):
    """[(temps in list order before the sort, temps in sorted order with locations)] per function of the file."""
    src = pathlib.Path(src).resolve()
    functions = []

    def walk(read, slide, head):
        out, stop = [], struct.unpack('<I', read(LAST_TEMP + slide, 4))[0]
        while head and head != stop:
            b = read(head, 0x2c)
            out.append(Temp(head, b[5], *struct.unpack_from('<i', b, 8), *struct.unpack_from('<iI', b, 0x10), b[0x18],
                            *struct.unpack_from('<ii', b, 0x20), struct.unpack_from('<H', b, 0x2a)[0]))
            head = struct.unpack_from('<I', b)[0]
        return out

    def at_sort(read, context, slide):
        functions.append([walk(read, slide, context.eax), None])

    def at_sorted(read, context, slide):
        functions[-1][1] = walk(read, slide, struct.unpack('<I', read(NAMES_TEMP + slide, 4))[0])

    obj = src.with_suffix('.trace.obj')
    command = [match.win(match.W / 'binnt' / 'wcc386.exe'), *match.flags_for(src), f'-fo={match.win(obj)}', match.win(src)]
    trace(command, match.win(src.parent), match.ENV, {SORT: at_sort, SORTED: at_sorted})
    obj.unlink(missing_ok=True)
    return functions


def shell_sort(sizes):
    """The order SortList gives a list of temps, as indices. sizes: anything that compares like TempAllocBefore."""
    array, length = list(range(len(sizes))), len(sizes)
    gap, adjust = length, 1
    while gap != 1 or adjust:
        adjust = 1 - adjust
        gap = gap // 2 + adjust
        swap = True
        while swap:
            swap = False
            for i in range(length - gap):
                if sizes[array[i + gap]] < sizes[array[i]]:
                    array[i], array[i + gap], swap = array[i + gap], array[i], True
        if gap == 1:
            break
    return array


if __name__ == '__main__':
    before, after = temps(sys.argv[1])[int(sys.argv[2])]
    index = {t.address: n for n, t in enumerate(before)}
    print(len(before), 'temps; simulation', 'agrees' if [before[n].address for n in shell_sort([t.size for t in before])] == [t.address for t in after] else 'differs')
    for t in after:
        print(f'{index[t.address]:5} type {t.type:2} size {t.size:3} offset {t.offset:4} symbol {t.symbol:8x} usage {t.usage:02x} id {t.id:5} flags {t.flags:04x} location {t.location}')
