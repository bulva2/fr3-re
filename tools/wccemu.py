"""Only needed on macOS: Windows runs the compiler directly, Linux through Wine.
Runs Watcom's wcc386.exe without either: the exe and its wccd386.dll are loaded into Unicorn, a
CPU emulator from pip, and the 60 or so KERNEL32 functions they import are written out below. Files are real files; the
program sees them on two drives:
    Z:\\fr3-re\\...   the repository, wherever it really is (the length of the path changes the code, see match._build_root)
    Y:\\...          everything else, Y:\\ is /
The same program with the same arguments always finds its heap at the same addresses, so the output never varies.
trace() is cgtemps.trace() for this emulator: it calls Python at given addresses of wccd386.dll.
run() has a shortcut some 40 times faster: wcchost.c does the same as this file, but the processor runs the program (through
Rosetta 2). It's built when first needed. Without Rosetta or clang, when it fails, or with FR3_UNICORN=1, the emulator does the work.
Usage: python tools/wccemu.py <wcc386 arguments, Unix paths under -i=, -fo= and the source not translated>
       python tools/wccemu.py --check [files]   compile every source both ways and compare the objects"""
import calendar, functools, hashlib, os, pathlib, struct, subprocess, sys, tempfile, threading, time
import pefile
from unicorn import Uc, UcError, UC_ARCH_X86, UC_MODE_32, UC_HOOK_CODE, UC_HOOK_INTR, UC_HOOK_MEM_INVALID
from unicorn import x86_const as x86

ROOT = pathlib.Path(__file__).resolve().parent.parent
BUILD_ROOT, OTHER = 'Z:\\fr3-re', 'Y:'
STACK, STACK_SIZE = 0x00100000, 0x00100000
STUBS, SYSTEM = 0x7ff00000, 0x7ff10000  # the API's entry points; thread block, TLS slots, last error
TLS, LAST_ERROR, GDT, TEXT = SYSTEM + 0x1000, SYSTEM + 0x1200, SYSTEM + 0x1800, SYSTEM + 0x2000
HEAP, HEAP_CHUNK = 0x01000000, 0x02000000
REGISTERS = {r: getattr(x86, f'UC_X86_REG_{r.upper()}') for r in 'eax ebx ecx edx esi edi ebp esp eip eflags'.split()}
FILE_NOT_FOUND, INVALID_HANDLE, NO_MORE_FILES, PROC_NOT_FOUND = 2, 6, 18, 127


def to_windows(path):
    path = str(path)
    if path == str(ROOT) or path.startswith(str(ROOT) + '/'):
        return BUILD_ROOT + path[len(str(ROOT)):].replace('/', '\\')
    return OTHER + path.replace('/', '\\')


def to_unix(path, cwd):
    path = path.replace('/', '\\')
    if path[1:2] != ':':
        path = cwd[:2] + path if path.startswith('\\') else cwd.rstrip('\\') + '\\' + path
    if path.lower() == BUILD_ROOT.lower() or path.lower().startswith(BUILD_ROOT.lower() + '\\'):
        return str(ROOT) + path[len(BUILD_ROOT):].replace('\\', '/')
    if path[:2].upper() == OTHER:
        return path[2:].replace('\\', '/') or '/'
    return '/nonexistent/' + path.replace('\\', '/')  # no such drive


@functools.lru_cache(None)
def load(path):
    """(image base, memory image, entry point, {name: address}, [(address of a pointer, name of the function for it)])"""
    pe = pefile.PE(path)
    base = pe.OPTIONAL_HEADER.ImageBase
    size = (pe.OPTIONAL_HEADER.SizeOfImage + 0xfff) & ~0xfff
    image = bytearray(pe.get_memory_mapped_image().ljust(size, b'\0')[:size])
    for s in pe.sections:
        if not s.PointerToRawData:  # .bss: Watcom gives it a file size, pefile then fills it with the file's header
            image[s.VirtualAddress:s.VirtualAddress + s.SizeOfRawData] = bytes(s.SizeOfRawData)
    exports = {e.name.decode(): base + e.address for e in pe.DIRECTORY_ENTRY_EXPORT.symbols} \
        if hasattr(pe, 'DIRECTORY_ENTRY_EXPORT') else {}
    return base, bytes(image), base + pe.OPTIONAL_HEADER.AddressOfEntryPoint, \
        exports, [(i.address, i.name.decode()) for d in pe.DIRECTORY_ENTRY_IMPORT for i in d.imports]


API = {}  # name: (number of arguments, function(process, *arguments) -> eax, or the machine code itself)


def api(count):
    def add(f):
        API[f.__name__] = count, f
        return f
    return add


# Called often, or trivial: a few instructions instead of a trip to Python.
ret = lambda count, value: (count, b'\xb8' + struct.pack('<IBH', value, 0xc2, 4 * count))
API.update(
    TlsGetValue=(1, b'\x8b\x44\x24\x04\x8b\x04\x85' + struct.pack('<IBH', TLS, 0xc2, 4)),
    TlsSetValue=(2, b'\x8b\x44\x24\x04\x8b\x54\x24\x08\x89\x14\x85' + struct.pack('<IBIBH', TLS, 0xb8, 1, 0xc2, 8)),
    GetLastError=(0, b'\xa1' + struct.pack('<IB', LAST_ERROR, 0xc3)),
    GetCurrentThreadId=ret(0, 0x1a2c), GetCurrentProcessId=ret(0, 0x1a28), GetCurrentThread=ret(0, 0xfffffffe),
    WaitForSingleObject=ret(2, 0), ReleaseMutex=ret(1, 1), SetEvent=ret(1, 1), CreateMutexA=ret(3, 0x50), CreateEventA=ret(4, 0x54),
    SetConsoleCtrlHandler=ret(2, 1), SetUnhandledExceptionFilter=ret(1, 0), GetVersion=ret(0, 0x23f00206), FreeLibrary=ret(1, 1),
    TlsFree=ret(1, 1), CreateThread=ret(6, 0), SetConsoleMode=ret(2, 0), GetConsoleMode=ret(2, 0),
    ReadConsoleInputA=ret(4, 0), SetStdHandle=ret(2, 1))


@api(1)
def ExitProcess(p, code):
    p.exit(code)


@api(1)
def ExitThread(p, code):
    p.exit(code)


@api(1)
def UnhandledExceptionFilter(p, info):
    raise RuntimeError('wcc386 crashed')


@api(4)
def RtlUnwind(p, *a):
    raise RuntimeError('wcc386 crashed (RtlUnwind)')


@api(4)
def MessageBoxA(p, window, text, caption, kind):
    p.output += p.string(text) + b'\n'
    return 1


@api(0)
def GetCommandLineA(p):
    return p.text(p.command)


@api(0)
def GetEnvironmentStrings(p):
    return p.text(''.join(f'{k}={v}\0' for k, v in sorted(p.env.items(), key=lambda x: x[0].upper())))


@api(1)
def GetModuleHandleA(p, name):
    return p.modules.get(p.string(name).decode('latin-1').rsplit('\\')[-1].lower(), 0) if name else p.modules['']


@api(3)
def GetModuleFileNameA(p, module, out, size):
    path = next((path for path, base in p.modules.items() if base == module and ':' in path), p.program)
    return p.put_string(out, size, path)


@api(1)
def LoadLibraryA(p, name):
    name = p.string(name).decode('latin-1')
    if '.' not in name.rsplit('\\')[-1]:
        name += '.dll'
    known = p.modules.get(name.rsplit('\\')[-1].lower())
    if known:
        return known
    for folder in ('', p.program.rsplit('\\', 1)[0] + '\\'):
        path = to_unix(folder + name, p.cwd)
        if os.path.isfile(path):
            return p.load(path, start=True)
    return p.fail(126)


@api(2)
def GetProcAddress(p, module, name):
    name = p.string(name).decode('latin-1') if name > 0xffff else name
    found = p.exports.get(module, {}).get(name) or (p.stubs.get(name) if module == p.modules['kernel32.dll'] else None)
    return found or p.fail(PROC_NOT_FOUND)


@api(0)
def TlsAlloc(p):
    p.tls += 1
    return p.tls - 1


@api(4)
def VirtualAlloc(p, address, size, kind, protect):
    return address & ~0xfff if address else p.allocate(size)


@api(3)
def VirtualFree(p, address, size, kind):
    if kind & 0x8000:  # MEM_RELEASE
        p.heap.pop(address, None)
    return 1


@api(3)
def VirtualQuery(p, address, out, size):
    page = address & ~0xfff
    base, end = next(((a, e) for a, e in [*p.regions, *p.heap.items()] if a <= page < e), (page, page + 0x1000))
    p.uc.mem_write(out, struct.pack('<7I', page, base, 4, end - page, 0x1000, 4, 0x20000)[:size])
    return min(size, 28)


@api(1)
def GlobalMemoryStatus(p, out):  # what 64-bit Windows tells a 32-bit program when there is plenty
    p.uc.mem_write(out, struct.pack('<8I', 32, 50, *[0x7fffffff] * 4, 0x7ffe0000, 0x7f000000))
    return 0


@api(2)
def GetCPInfo(p, page, out):
    p.uc.mem_write(out, struct.pack('<I', 1) + b'?\0' + bytes(12))
    return 1


@api(1)
def GetLocalTime(p, out):
    t = time.localtime()
    p.uc.mem_write(out, struct.pack('<8H', t.tm_year, t.tm_mon, (t.tm_wday + 1) % 7, t.tm_mday, t.tm_hour, t.tm_min, t.tm_sec, 0))
    return 0


@api(1)
def GetTimeZoneInformation(p, out):
    p.uc.mem_write(out, struct.pack('<i', time.timezone // 60) + bytes(168))
    return 0


FILETIME_1970 = 116444736000000000


@api(2)
def FileTimeToLocalFileTime(p, source, out):
    t = struct.unpack('<Q', p.uc.mem_read(source, 8))[0]
    p.uc.mem_write(out, struct.pack('<Q', t + time.localtime(max(0, (t - FILETIME_1970) // 10 ** 7)).tm_gmtoff * 10 ** 7))
    return 1


@api(2)
def LocalFileTimeToFileTime(p, source, out):
    t = struct.unpack('<Q', p.uc.mem_read(source, 8))[0]
    p.uc.mem_write(out, struct.pack('<Q', t - time.localtime(max(0, (t - FILETIME_1970) // 10 ** 7)).tm_gmtoff * 10 ** 7))
    return 1


@api(3)
def FileTimeToDosDateTime(p, source, date, clock):
    t = time.gmtime(max(315532800, (struct.unpack('<Q', p.uc.mem_read(source, 8))[0] - FILETIME_1970) // 10 ** 7))
    p.uc.mem_write(date, struct.pack('<H', t.tm_year - 1980 << 9 | t.tm_mon << 5 | t.tm_mday))
    p.uc.mem_write(clock, struct.pack('<H', t.tm_hour << 11 | t.tm_min << 5 | t.tm_sec // 2))
    return 1


@api(3)
def DosDateTimeToFileTime(p, date, clock, out):
    t = calendar.timegm(((date >> 9 & 127) + 1980, date >> 5 & 15, date & 31, clock >> 11 & 31, clock >> 5 & 63, (clock & 31) * 2))
    p.uc.mem_write(out, struct.pack('<Q', t * 10 ** 7 + FILETIME_1970))
    return 1


@api(1)
def GetStdHandle(p, which):
    return {0xfffffff6: 0x10, 0xfffffff5: 0x14, 0xfffffff4: 0x18}.get(which, 0xffffffff)


@api(1)
def GetFileType(p, handle):
    return 1 if handle in p.files else 3  # disk or pipe


@api(7)
def CreateFileA(p, name, access, share, security, how, flags, template):
    path = p.path(name)
    mode = os.O_RDWR if access & 0x40000000 and access & 0x80000000 else os.O_WRONLY if access & 0x40000000 else os.O_RDONLY
    mode |= {1: os.O_CREAT | os.O_EXCL, 2: os.O_CREAT | os.O_TRUNC, 3: 0, 4: os.O_CREAT, 5: os.O_TRUNC}[how]
    try:
        if os.path.isdir(path):
            return p.fail(5, 0xffffffff)
        file = os.open(path, mode, 0o644)
    except FileExistsError:
        return p.fail(80, 0xffffffff)
    except OSError:
        return p.fail(FILE_NOT_FOUND, 0xffffffff)
    p.handle += 4
    p.files[p.handle] = file
    return p.handle


@api(1)
def CloseHandle(p, handle):
    if handle in p.files:
        os.close(p.files.pop(handle))
    return 1


@api(5)
def ReadFile(p, handle, buffer, size, done, overlapped):
    if handle not in p.files:
        return p.fail(INVALID_HANDLE)
    data = os.read(p.files[handle], size)
    p.uc.mem_write(buffer, data)
    p.uc.mem_write(done, struct.pack('<I', len(data)))
    return 1


@api(5)
def WriteFile(p, handle, buffer, size, done, overlapped):
    data = bytes(p.uc.mem_read(buffer, size)) if size else b''
    if handle in (0x14, 0x18):
        p.output += data
    elif handle not in p.files:
        return p.fail(INVALID_HANDLE)
    elif size:
        os.write(p.files[handle], data)
    else:  # writing nothing cuts the file off here
        os.ftruncate(p.files[handle], os.lseek(p.files[handle], 0, os.SEEK_CUR))
    p.uc.mem_write(done, struct.pack('<I', size))
    return 1


@api(4)
def SetFilePointer(p, handle, distance, high, origin):
    if handle not in p.files:
        return p.fail(INVALID_HANDLE, 0xffffffff)
    try:
        return os.lseek(p.files[handle], struct.unpack('<i', struct.pack('<I', distance))[0], origin)
    except OSError:
        return p.fail(131, 0xffffffff)


@api(1)
def DeleteFileA(p, name):
    try:
        os.unlink(p.path(name))
        return 1
    except OSError:
        return p.fail(FILE_NOT_FOUND)


@api(1)
def GetFileAttributesA(p, name):
    path = p.path(name)
    return 0x10 if os.path.isdir(path) else 0x20 if os.path.exists(path) else p.fail(FILE_NOT_FOUND, 0xffffffff)


@api(4)
def GetFullPathNameA(p, name, size, out, last):
    name = p.string(name).decode('latin-1').replace('/', '\\')
    drive, rest = (name[:2], name[2:]) if name[1:2] == ':' else (p.cwd[:2], name)
    parts = [] if rest.startswith('\\') else p.cwd[2:].split('\\')
    path = []
    for part in parts + rest.split('\\'):
        if part == '..':
            del path[-1:]
        elif part not in ('', '.'):
            path.append(part)
    full = drive + '\\' + '\\'.join(path)
    if last:
        p.uc.mem_write(last, struct.pack('<I', out + full.rindex('\\') + 1 if path else 0))
    return p.put_string(out, size, full)


@api(2)
def GetCurrentDirectoryA(p, size, out):
    return p.put_string(out, size, p.cwd)


@api(1)
def SetCurrentDirectoryA(p, name):
    if not os.path.isdir(p.path(name)):
        return p.fail(FILE_NOT_FOUND)
    p.cwd = to_windows(os.path.normpath(p.path(name)))
    return 1


def found(p, out, path):
    s = os.stat(path)
    when = struct.pack('<Q', int(s.st_mtime) * 10 ** 7 + FILETIME_1970)
    name = os.path.basename(path).encode('latin-1', 'replace')[:259]
    p.uc.mem_write(out, struct.pack('<I', 0x10 if os.path.isdir(path) else 0x20) + when * 3 +
                   struct.pack('<4I', s.st_size >> 32, s.st_size & 0xffffffff, 0, 0) + name.ljust(260, b'\0') + bytes(14))


@api(2)
def FindFirstFileA(p, name, out):
    import fnmatch
    folder, pattern = os.path.split(p.path(name))
    try:
        names = [n for n in sorted(os.listdir(folder)) if fnmatch.fnmatch(n.lower(), pattern.lower())] \
            if set(pattern) & set('*?') else [pattern] * os.path.exists(p.path(name))
    except OSError:
        names = []
    if not names:
        return p.fail(FILE_NOT_FOUND, 0xffffffff)
    found(p, out, os.path.join(folder, names[0]))
    p.handle += 4
    p.searches[p.handle] = [os.path.join(folder, n) for n in names[1:]]
    return p.handle


@api(2)
def FindNextFileA(p, handle, out):
    if not p.searches.get(handle):
        return p.fail(NO_MORE_FILES)
    found(p, out, p.searches[handle].pop(0))
    return 1


@api(1)
def FindClose(p, handle):
    p.searches.pop(handle, None)
    return 1


class Context:
    """The registers at a breakpoint, by name; what a breakpoint changes is written back."""


class Process:
    def __init__(self, command, cwd, env, breakpoints=None):
        self.uc = uc = Uc(UC_ARCH_X86, UC_MODE_32)
        self.command, self.cwd, self.env, self.program = subprocess.list2cmdline(command), str(cwd), env, command[0]
        self.breakpoints = breakpoints or {}
        self.output, self.exit_code, self.error = b'', None, None
        self.files, self.searches, self.exports, self.handle, self.tls = {}, {}, {}, 0x100, 0
        self.regions, self.mapped, self.text_at = [(STACK, STACK + STACK_SIZE)], HEAP, TEXT
        self.heap = {}  # start: end of what VirtualAlloc gave out
        self.modules = {'kernel32.dll': STUBS, 'user32.dll': STUBS + 1}
        uc.mem_map(STACK, STACK_SIZE)
        uc.mem_map(STUBS, 0x10000)
        uc.mem_map(SYSTEM, 0x10000)
        self.stubs, self.numbers = {}, []
        for n, (name, (count, body)) in enumerate(API.items()):
            self.stubs[name] = STUBS + 0x100 + n * 0x20
            self.numbers.append((name, count, body))  # else: mov eax, n; int 2eh; ret 4 * count
            code = body if isinstance(body, bytes) else struct.pack('<BIBBBH', 0xb8, n, 0xcd, 0x2e, 0xc2, 4 * count)
            uc.mem_write(self.stubs[name], code)
        uc.mem_write(SYSTEM, struct.pack('<7I', 0xffffffff, STACK + STACK_SIZE, STACK, 0, 0, 0, SYSTEM))
        # FS can only be set through a descriptor, and once there is one the other segments need theirs: 32-bit, 0 to 4 GB.
        gdt = b'\0' * 8 + b''.join(struct.pack('<HHBBBB', 0xffff, base & 0xffff, base >> 16 & 0xff, kind, 0xcf, base >> 24)
                                   for base, kind in ((0, 0x9b), (0, 0x93), (SYSTEM, 0x93)))
        uc.mem_write(GDT, gdt)
        uc.reg_write(x86.UC_X86_REG_GDTR, (0, GDT, len(gdt) - 1, 0))
        for register, selector in (('CS', 0x08), ('SS', 0x10), ('DS', 0x10), ('ES', 0x10), ('FS', 0x18)):
            uc.reg_write(getattr(x86, f'UC_X86_REG_{register}'), selector)
        uc.reg_write(x86.UC_X86_REG_ESP, STACK + STACK_SIZE - 0x100)
        uc.hook_add(UC_HOOK_INTR, self.call)
        uc.hook_add(UC_HOOK_MEM_INVALID, self.invalid)

    def load(self, path, start=False):
        """Map a program or DLL. `start`: we are inside LoadLibrary, its entry point runs before that returns."""
        base, image, entry, exports, imports = load(path)
        name = to_windows(path)
        self.uc.mem_map(base, len(image))
        self.uc.mem_write(base, image)
        self.regions.append((base, base + len(image)))
        self.exports[base], self.modules[name], self.modules[name.rsplit('\\')[-1].lower()] = exports, base, base
        for at, function in imports:
            if function not in self.stubs:
                raise RuntimeError(f'{path} needs {function}, which wccemu.py does not have')
            self.uc.mem_write(at, struct.pack('<I', self.stubs[function]))
        if path.lower().endswith('wccd386.dll'):
            for address in self.breakpoints:
                self.uc.hook_add(UC_HOOK_CODE, self.breakpoint, begin=address, end=address)
        if start:  # DllMain(base, DLL_PROCESS_ATTACH, 0), returning to code that finishes the LoadLibrary call
            esp = self.uc.reg_read(x86.UC_X86_REG_ESP)
            back = self.text(b'\xb8' + struct.pack('<IBH', base, 0xc2, 4))
            self.uc.reg_write(x86.UC_X86_REG_ESP, esp - 16)
            self.uc.mem_write(esp - 16, struct.pack('<4I', back, base, 1, 0))
            self.jump = entry
        return base if start else entry

    def call(self, uc, number, _):
        if number != 0x2e:
            raise RuntimeError(f'wcc386: interrupt {number:#x} at {uc.reg_read(x86.UC_X86_REG_EIP):#x}')
        name, count, body = self.numbers[uc.reg_read(x86.UC_X86_REG_EAX)]
        self.jump = None
        result = body(self, *struct.unpack(f'<{count}I', uc.mem_read(uc.reg_read(x86.UC_X86_REG_ESP) + 4, 4 * count)))
        uc.reg_write(x86.UC_X86_REG_EAX, (result or 0) & 0xffffffff)
        if self.jump:
            uc.reg_write(x86.UC_X86_REG_EIP, self.jump)

    def invalid(self, uc, access, address, size, value, _):
        self.error = f'wcc386: bad memory access {address:#x} at {uc.reg_read(x86.UC_X86_REG_EIP):#x}'
        return False

    def breakpoint(self, uc, address, size, _):
        context = Context()
        before = {r: uc.reg_read(n) for r, n in REGISTERS.items()}
        context.__dict__.update(before)

        def read(at, count):
            try:
                return bytes(uc.mem_read(at, count))
            except UcError as e:
                raise OSError(f'{at:#x}: {e}')
        read.write = lambda at, data: uc.mem_write(at, bytes(data))
        self.breakpoints[address](read, context, 0)
        for r, n in REGISTERS.items():
            if getattr(context, r) != before[r]:
                uc.reg_write(n, getattr(context, r) & 0xffffffff)

    def allocate(self, size):
        """The lowest free place, in steps of 64 KB, as Windows does it: Watcom's heap keeps its blocks in address order, so a
        block that comes back at another address changes the addresses of everything allocated later."""
        size, at = (size + 0xfff) & ~0xfff, HEAP
        for start in sorted(self.heap):
            if at + size <= start:
                break
            at = (self.heap[start] + 0xffff) & ~0xffff
        while at + size > self.mapped:
            self.uc.mem_map(self.mapped, HEAP_CHUNK)
            self.mapped += HEAP_CHUNK
        self.uc.mem_write(at, bytes(size))
        self.heap[at] = at + size
        return at

    def text(self, data):
        """Put a string where the program can read it."""
        data = (data if isinstance(data, bytes) else data.encode('latin-1')) + b'\0'
        at, self.text_at = self.text_at, (self.text_at + len(data) + 15) & ~15
        self.uc.mem_write(at, data)
        return at

    def string(self, at):
        out = b''
        while b'\0' not in out:
            out += self.uc.mem_read(at + len(out), 64 - (at + len(out)) % 64)
        return out[:out.index(b'\0')]

    def put_string(self, out, size, text):
        data = text.encode('latin-1') + b'\0'
        if len(data) > size:
            return len(data)
        self.uc.mem_write(out, data)
        return len(data) - 1

    def path(self, at):
        return to_unix(self.string(at).decode('latin-1'), self.cwd)

    def fail(self, code, result=0):
        self.uc.mem_write(LAST_ERROR, struct.pack('<I', code))
        return result

    def exit(self, code):
        self.exit_code = code
        self.uc.emu_stop()

    def run(self):
        entry = self.load(to_unix(self.program, self.cwd))
        self.modules[''] = load(to_unix(self.program, self.cwd))[0]
        try:
            self.uc.emu_start(entry, 0xffffffff)
        except UcError as e:
            raise RuntimeError(self.error or f'wcc386: {e} at {self.uc.reg_read(x86.UC_X86_REG_EIP):#x}')
        finally:
            for file in self.files.values():
                os.close(file)
        return self.exit_code


HOST_SOURCE = pathlib.Path(__file__).resolve().parent / 'wcchost.c'
# Linked high up, with everything below 2 GB reserved: that's where the program and its heap have to be.
HOST_BUILD = ['clang', '-arch', 'x86_64', '-O2', '-w', '-Wl,-pagezero_size,0x1000', '-Wl,-no_pie', '-Wl,-image_base,0x200000000',
              '-Wl,-segaddr,LOW,0x1000']


@functools.lru_cache(None)
def host_program():
    """The built wcchost.c, or None where that can't be had."""
    if sys.platform != 'darwin' or os.environ.get('FR3_UNICORN'):
        return None
    name = 'wcchost-' + hashlib.md5(HOST_SOURCE.read_bytes() + repr(HOST_BUILD).encode()).hexdigest()[:12]
    program = HOST_SOURCE.parent / '__pycache__' / name
    if not program.exists():
        try:
            if subprocess.run(['xcode-select', '-p'], capture_output=True).returncode:
                return None  # calling clang without the command line tools opens a window
            program.parent.mkdir(exist_ok=True)
            with tempfile.TemporaryDirectory(dir=program.parent) as d:
                built = pathlib.Path(d) / name
                if subprocess.run([*HOST_BUILD, '-o', built, HOST_SOURCE], capture_output=True).returncode:
                    return None
                os.replace(built, program)
        except OSError:
            return None
    return program


def number(x):
    return struct.pack('<I', x)


def packed(s):
    s = s if isinstance(s, bytes) else s.encode('latin-1')
    return number(len(s)) + s


@functools.lru_cache(None)
def host_setup(program):
    """What a new host has to know: the API's stubs and the images of the program and its DLL (see wcchost.c)."""
    names = list(API)
    out = packed(str(ROOT).encode()) + number(len(names))
    for name in names:
        count, body = API[name]
        out += packed(name) + number(count) + packed(body if isinstance(body, bytes) else b'')
    folder = program.rsplit('\\', 1)[0]
    files = [program, *(f'{folder}\\{f}' for f in os.listdir(to_unix(folder, '')) if f.lower() == 'wccd386.dll')]
    out += number(len(files))
    for file in files:
        path = to_unix(file, '')
        base, image, entry, exports, imports = load(path)
        sections = [(base + s.VirtualAddress, (max(s.Misc_VirtualSize, s.SizeOfRawData) + 0xfff) & ~0xfff, s.Characteristics)
                    for s in pefile.PE(path, fast_load=True).sections]
        out += packed(file) + number(base) + number(entry) + packed(image)
        out += number(len(sections)) + b''.join(struct.pack('<3I', *s) for s in sections)
        out += number(len(imports)) + b''.join(struct.pack('<2I', at, names.index(name)) for at, name in imports)
        out += number(len(exports)) + b''.join(packed(name) + number(at) for name, at in exports.items())
    return out


hosts, hosts_lock = {}, threading.Lock()  # (process id, program): idle hosts. A forked child must not talk to its parent's.


def run_native(command, cwd, env):
    """(exit code, output) from a host, or None: then it's the emulator's turn."""
    if not host_program():
        return None
    with hosts_lock:
        idle = hosts.setdefault((os.getpid(), command[0]), [])
        host = idle.pop() if idle else None
    try:
        if not host:
            setup = host_setup(command[0])
            host = subprocess.Popen([host_program()], stdin=subprocess.PIPE, stdout=subprocess.PIPE,
                                    stderr=None if os.environ.get('FR3_HOST_DEBUG') else subprocess.DEVNULL)
            host.stdin.write(setup)
        variables = ''.join(f'{k}={v}\0' for k, v in sorted(env.items(), key=lambda x: x[0].upper()))
        host.stdin.write(packed(subprocess.list2cmdline(command)) + packed(command[0]) + packed(str(cwd)) + packed(variables))
        host.stdin.flush()
        reply = host.stdout.read(8)
        if len(reply) == 8:
            code, size = struct.unpack('<2I', reply)
            output = host.stdout.read(size)
            with hosts_lock:
                idle.append(host)
            return code, output
    except (OSError, ValueError):  # no Rosetta, or the host is gone
        pass
    if host:
        host.kill()
        host.wait()
    return None


def run(command, cwd, env):
    """subprocess.run() for a Windows command line whose paths come from to_windows()."""
    native = run_native(command, cwd, env)
    if native:
        return subprocess.CompletedProcess(command, native[0], native[1].decode('latin-1').replace('\r\n', '\n'), '')
    p = Process(command, cwd, env)
    code = p.run()
    return subprocess.CompletedProcess(command, code, p.output.decode('latin-1').replace('\r\n', '\n'), '')


def trace(command, cwd, env, breakpoints):
    """See cgtemps.trace(): breakpoints[address](read, context, slide) at each address; slide is always 0 here."""
    Process(command, cwd, env, breakpoints).run()


def check(files):
    """Compile files natively and in the emulator; the objects and messages have to be the same."""
    import match

    def both(src):
        folder, results = to_windows(src.parent), []
        with tempfile.TemporaryDirectory() as d:
            obj = pathlib.Path(d) / 'o.obj'
            command = [to_windows(match.W / 'binnt' / 'wcc386.exe'), *match.flags_for(src), '-e=1000', f'-fo={to_windows(obj)}', to_windows(src)]
            for native in (True, False):
                start = time.perf_counter()
                if native:
                    code, output = run_native(command, folder, match.ENV) or (None, b'')
                else:
                    p = Process(command, folder, match.ENV)
                    code, output = p.run(), p.output
                seconds = time.perf_counter() - start
                results.append(((code, output, obj.read_bytes() if obj.exists() else None), seconds))
                obj.unlink(missing_ok=True)
        if results[0][0] != results[1][0]:
            print(f'{src.relative_to(ROOT)}: DIFFERENT' if results[0][0][0] is not None else f'{src.relative_to(ROOT)}: not compiled natively')
        return results[0][0] == results[1][0], results[0][1], results[1][1]

    results = match.parallel(both, files)
    print(f'{sum(r[0] for r in results)} of {len(results)} objects identical; '
          f'{sum(r[1] for r in results):.1f} s natively, {sum(r[2] for r in results):.1f} s in the emulator')
    return all(r[0] for r in results)


if __name__ == '__main__':
    import match
    if sys.argv[1:2] == ['--check']:
        sources = [pathlib.Path(f).resolve() for f in sys.argv[2:]] or \
            sorted(f for f in (ROOT / 'src').rglob('*.c') if not f.parent.name.startswith('_tmp'))
        sys.exit(not check(sources))
    result = run([to_windows(match.W / 'binnt' / 'wcc386.exe'), *sys.argv[1:]], to_windows(os.getcwd()), match.ENV)
    print(result.stdout, end='')
    sys.exit(result.returncode)
