# Toolchain

## Compiler: Watcom C/C++ 11.0c

`tools/get_watcom.sh` fetches it into `3rdparty/watcom11c` (not committed) from the
[openwatcom.org archive](https://openwatcom.org/ftp/archive/11.0c/) of Sybase's last release (2002-12-21).

Evidence that this is the exact compiler:

- The exe's runtime string, `WATCOM C/C++32 Run-Time system. (c) Copyright by Sybase, Inc. 1988-2000`, is the one in
  11.0c's `clib3r.lib`. Open Watcom 1.x says "Open Watcom ... 1988-2002".
- `python tools/omfmatch.py ghidra/fr3.exe 3rdparty/watcom11c/lib386/nt/clib3r.lib`: **123 runtime modules** appear
  byte-for-byte in the exe (relocations as wildcards), plus 10 of `math387r.lib`. The stack-convention `clib3s.lib`
  matches only 17 (the hand-written assembly both share).
- **The runtime is the 11.0c beta's** (`watcom-c-11.0c-b1.exe`, 2001-09-27; Dec 28 2026). The final `clib3r.lib` has six other modules (`mainwnt`,
  `excptwnt`, `mthread`, `trdlist`, `thredwnt`, `thrdxwnt`); with the beta's, all runtime code links to the original's addresses. Open Watcom 1.0-1.3 share
  25 to 37 of the 172 modules checked. `tools/get_watcom.sh` takes the library from the beta's installer. The beta's `math387r.lib` has the same code as the final one.
- The first game function, `AsyncAddUpdate` (`0x401030`, `\modules5\system\asyncfc.c`), rebuilt in
  [src/modules5/system/asyncfc.c](../src/modules5/system/asyncfc.c) compiles to the original's exact 144 bytes; the only 3 differing bytes are relocation addends.

## Flags

| Flag | Meaning | Evidence |
| --- | --- | --- |
| register convention (`-3r`..`-6r`) | args in EAX, EDX, EBX, ECX | `clib3r` matches, `clib3s` doesn't; game code takes args in EAX/EDX |
| `-s` | no stack-overflow checks | no `__CHK` calls in prologues |
| `-ot` + `-o...` (`-otexan` = `-oneatx` = `-oaxt` here) | optimise for time | `-ox`/`-os` give a different block layout; `-ot` sets give the original's 144 bytes |
| `-of` | stack frame when a function has stack locals | memalloc.c log functions |
| `-fp5` | Pentium FPU scheduling (also changes integer code) | mfile.c `MFileGetc`, `MFileTell` |
| `-zu` | SS != DS: EBP never used as a data pointer | mfile.c `MFileGets`, asyncfc.c register/store order |
| `-ol+` | loop unrolling | operand order of register adds in loops: en_list.c, netpac.c, replay.c, ui_cmode.c, netmac.c |
| `-oh` | repeat optimisations | memalloc.c loop registers, mfile.c `MFileSeek` |
| x87 FPU, `math387r` | inline 387 code | `math387r.lib` matches |

Not yet pinned: `-5r` vs `-6r`, `-fp5` vs `-fp6`, `-zp` (structure packing).

Compiler version: Open Watcom 1.1-1.3 ruled out by `tools/compilers.py` (asyncfc.c changes by 39-88 bytes per
function); Open Watcom 1.0 generates identical code to 11.0c for everything tested, but the linked runtime is the 11.0c beta's. They need a float- and
struct-heavy function. `python tools/flagsearch.py <file.c> ghidra/fr3.exe <address> ["extra flags" ...]` compiles a
one-function file with many flag sets and ranks them against the original.

Error macro seen everywhere: `ErrorSetLocation(__FILE__, __LINE__, 0)` (`0x40a580`) then a variadic
`ErrorPrintf(fmt, ...)` (`0x40a640`, stack arguments). File names are `\modules5\...` / `\fr3\source\...`.

## Ghidra

`python tools/ghidra_watcom.py` adds a "Watcom" compiler spec to Ghidra 12.2 whose default convention is
`__watcall` (args EAX, EDX, EBX, ECX, then stack; callee pops; result in EAX, EDX:EAX or ST0; only EAX clobbered).
`tools/ghidra_baseline.py` imports with it (`x86:LE:32:default`, compiler `watcom`). Then run
`tools/ghidra_fixup.py`: Ghidra's PE loader skips this exe's import table (Watcom writes VirtualSize 0 for every
section and no IAT directory), so the script creates the 105 imports, turns the `jmp [IAT]` stubs into thunks, applies
Win32 signatures and names known helpers. Variadic functions such as `ErrorPrintf` must be `__cdecl`; add them to
its `KNOWN` table.
