# FR3-RE: notes for agents

Byte-exact decompilation of Ford Racing 3 (`fr3.exe`, Czech retail build of Dec 20 2004, md5 `71bfa823...`).
**The goal is 100% identical bytes. "Close" is not done.** A function is finished only when `tools/match.py` says OK,
which means: same instruction bytes, **every relocation pointing at the same target as the original** (calls,
globals, strings; checked through `docs/symbols.csv` and `docs/library.csv`), and the file's initialised data
(strings, constants, initialised globals) identical. A file is done when it reports `0 wrong` and no `data:` line.

## Hard rules

- **Natural code first.** Look for code a programmer would plausibly have written. If the bytes only match with a dead statement, stand-in test or cast that just moves registers or slots,
  the function counts as matching, but mark it `source uncertain` in a comment and list it in docs/uncertain-matches.md. Those are verified when everything else is done.
- **Logic before searches.** Before a big search, and whenever one stalls: ask what a programmer would have written and what each oddity in the original says about it, write that whole version first, and look at
  solved files in the same style. When every variant stops at the same score, doubt the search's filters, not the spelling. (spark.c: hours of searching, then solved by asking why every component has its own random number.)
- Never commit game files (`Versions/`, `ghidra/`, `3rdparty/`) or run StarForce-protected exes (RU `FR3.EXE`).
- Sources in `src/` must have **CRLF** line endings (`.gitattributes` enforces it; `match.py` refuses LF).
  Watcom 11.0c miscounts `#line` on LF files, which changes `__LINE__` values baked into the code.
- Don't edit `src/` with Git Bash `sed -i`: it silently turns CRLF into LF. Use Python (bytes) or the Edit tool.
- Style (zlib excepted, it stays stock): tabs, braces on their own lines, `case` labels one level inside the
  `switch` braces, no braces around a single statement, continuation lines one tab deeper than the statement.
- Per-file flags: a `// FLAGS: ...` line in a source file replaces the default flags (everything between `-zq` and
  `-i=`). Use it only with evidence. No file needs one at the moment.
- Ghidra-side scripts run with `tools/.venv-mcp/Scripts/python`; plain tools with system `python`. On macOS see the next section.
- Tools that compile more than once go through `match.parallel` (threads, all cores) and `match.compile_text` (a source
  variant in its own scratch folder, safe to run side by side); Python-heavy loops use a process pool (searchsrc.py).
- **Use `tools/searchsrc.py` for anything over a few variants**: it puts many spellings of the function into one file
  (`match.compile_variants`), about 1000 variants a second against 50 one by one. Besides `toggles` its Python file can set
  `variants = {label: text}` (generate them with itertools from `OLD`).
- `pythonw tools/monitor.py` is a window with a progress bar for every running tool (they report through `tools/jobs.py`).
- Commit with the attribution line from the session instructions. The pre-commit hook redraws the progress card.

## macOS

This section and its tools (`wccemu.py`, `wcchost.c`, `binja_*.py`, `requirements.txt`) are only needed on macOS.

- Every tool runs with `tools/.venv/bin/python` (setup in README.md); there is no `python` without that venv activated.
- `tools/wccemu.py` runs `wcc386.exe` in Unicorn; `match.py`, the search tools and the breakpoint tools (`cgtrace.py`,
  `cgtemps.py`, `mulwatch.py`) use it by themselves. No Wine, no `.venv-mcp`. Start the compiler through `match.run_compiler`.
- Plain compiles don't go through Unicorn any more but through `tools/wcchost.c`, which runs `wcc386.exe` under Rosetta 2 (some 30 times faster: a full match.py
  took 3 s instead of 48 with 4 workers, Dec 26 2026). `wccemu.py` builds it by itself (Xcode command line tools) and falls back to Unicorn without Rosetta or clang, or when it
  fails; `FR3_UNICORN=1` forces that. The breakpoint tools still need Unicorn. Both have the same KERNEL32 functions and heap: after changing one, change the
  other and run `python tools/wccemu.py --check` (all 609 objects identical on Dec 26 2026).
- The compiler always sees the repo as `Z:\fr3-re`, the same length as on Windows, and its heap is laid out as Windows does it
  (`VirtualAlloc` gives the lowest free address). Without that second part `ui_track.c` and `model.c` fell on the other side of
  the `imul`/shift edge. Checked Dec 26 2026: functions.csv and symbols.csv of a full run are identical to those from Windows.
- **Use Binary Ninja, not Ghidra**, through the app only (its MCP tools in place of `ghidra_decomp.py`), never its headless API.
  `python tools/binja_export.py --check` writes our types, prototypes and names to `scratch/binja`; the user runs
  `tools/binja_import.py` in the app to apply them (again after decompiling more). It also types the 4237 calls through function tables and
  marks float constants. `tools/binja_watcall.py`, linked into Binary Ninja's plugins folder, defines Watcom's convention: without it calls
  through tables seem to destroy ECX and EDX. `--check` compares the stack parameters with each function's `ret N`: all 6322 agreed
  on Dec 26 2026.
- Unpacking an archive over the checkout: use `ditto <folder> .` or `unzip`. Finder's "Replace" deletes the tracked files of `src/`.

## FR2 debug symbols (names and types)

`Versions/fr2-special` holds a **Ford Racing 2 PS2 preview (July 2003, SLUS_207.88)** with full `.mdebug` stabs: every
engine function name, parameter and local names, struct definitions. It's FR2 on the older `modules4` engine and
compiled by PS2 GCC, so **never copy code shape from it**: use it for names, types and file structure only.
`python tools/mdebug.py Versions/fr2-special/iso/SLUS_207.88 dump ref/fr2` writes one text file per source file plus
`ref/fr2/INDEX.txt` (git-ignored). Look up a function there before naming it. Confirmed so far: `mfile.c`
(`safe_memory_file_*`, `sgets`, `uncompress_preloaded_filedata`, `MEMORY_FILE`), the string helpers
(`safe_sprintf`/`safe_strcpy`/`safe_strcat`/`safe_wcscpy`/`safe_wcscat`, `safe_sprintf_internal_buffer[8192]`),
zlib (`Z_STREAM_STRUCT` reordered, no allocator fields; same file order as FR3 plus `compress.c`).

**Total Immersion Racing** (PS2 E3 demo, May 2002, `modules3`, game code `wsc/source`) has the same kind of symbols:
`python tools/mdebug.py Versions/TIR_E3_2002-05-19/iso/SLES_000.00 dump ref/tir`. It's two engine generations older than
FR3, so look in FR2 first and in TIR when FR2 has nothing. It does keep **every file's real path**, which FR2 mostly lost
(`/tmp/distcc_*/server_N.i`): `python tools/fr2names.py` writes `ref/fr2/NAMES.txt`, naming 150 of FR2's 389 such files
(108 of 109 right on files with a known name). Treat matches with a low function share as hints, and several FR2 files
mapping to one TIR file as a later split (`file_tag.c`).

Naming: original names where FR2 has them, then TIR's; otherwise ours in the engine's style (snake_case functions,
`UPPER_CASE` struct tags/typedefs, `initialise_`/British spelling). FR3-only code (asyncfc.c updates, memory pools)
has our names.

## Workflow for a function / file

1. Pick an object from `docs/file-map.md` (code is split into object files by zero padding; see below).
2. `python tools/disasm.py <addr> [n]` for the original, `tools/.venv-mcp/Scripts/python tools/ghidra_decomp.py <addr> [n]`
   for Ghidra's C (good for structure; Watcom register params sometimes show as `unaff_EDX`).
3. Write `src/<original path>.c` (or `src/unnamed/<our short name>.c`, e.g. `winmain.c`, when the original name is unknown; the Source column of
   `docs/file-map.md` links each object to its file). Put
   `// FUNCTION: 0x<addr>` on the line right before each function definition, **all functions of the object in
   original order** (the tool lays our `_TEXT` over the original starting at the first marker).
4. `python tools/match.py <file> -v` → statuses into `docs/functions.csv`.
   **Working on an open function: read docs/matching-guide.md first** (checklist, what solved which kind of difference, the search scripts in `tools/climb`).
5. `python tools/objdis.py <file>` counts the differing instructions of every function (lengths may differ, later functions
   aren't affected, unlike match.py's scores); with addresses it shows original and ours aligned (`!` marks differences).
6. `python tools/trysrc.py <file> <addr> "<snippet>" "<alt1>" "<alt2>" ...` compiles each source variant and prints how
   many bytes differ. Use it instead of editing by hand repeatedly.
   `python tools/searchsrc.py <file> <addr> <toggles.py>` tries random combinations of listed alternatives.
7. Still stuck? Write what was ruled out in `docs/nonmatching.md`, leave the function `nonmatching`, move on.
8. `python tools/progress.py`, commit.

## Toolchain facts (see docs/toolchain.md)

- Watcom C/C++ 11.0c (`3rdparty/watcom11c`, from `tools/get_watcom.sh`). Plain C. Flags in `tools/match.py`:
  `-5r -s -otexanhl+ -of -fp5 -zw -ei`. How each was found:
  - `-s -otexan`: block layout of the first function (`-ox`/`-os` differ).
  - `-of`: memalloc.c's log functions; only functions with stack locals get `push ebp; mov ebp,esp`.
  - `-fp5` (or `-fp6`): changes *integer* code too (loads into registers instead of memory operands):
    fixed `MFileGetc`/`MFileTell`. `-fp3`/`-fpi87` don't.
  - `-zw` (Windows target), **not** `-zu`: both stop the cg from freeing EBP as a cache register (`AddCacheRegs`
    in cg i86proc.c), which fixed `MFileGets`/`AsyncRemoveUpdate`. But `-zu` also stops the encoder flipping
    `[ebp+reg]` to `[reg+ebp]` (i86enc32.c `EA`); the exe has scale-1 `[reg+ebp]` everywhere, never `[ebp+reg]`.
    Switching to `-zw` matched game_thread and took huft_build from 1170 to 28 differing bytes.
  - `-ol+` (loop unrolling; `-ox` only gives `-ol`), found Dec 21 2026: it unrolls almost nothing, but its pass (`TwistLoop`, OW
    `loopopts.c`, then `DoProp` in `propind.c`) swaps the operands of every register add in a loop once more. It fixed four functions
    whose only difference was `lea r,[offset+base]`, and two whose source needed a swapped sum (`time = time + x`). **Searches
    recorded in docs/nonmatching.md before that date ran without it: anything with a loop is worth one more `searchsrc.py ... auto`.**
  - `-oh` (repeat optimisations): fixed register choices in memalloc.c loops and mfile.c's switch.
  - `-ei` (enums are int): zlib inflate.c's `mode` enum is stored as a dword; without it Watcom uses a byte.
  - `-5r` vs `-6r` identical so far; `-4r` breaks things.
- Compiler version: `python tools/compilers.py 3rdparty/watcom11c 3rdparty/ow10 ...` compiles everything with several
  builds. Open Watcom 1.1/1.2/1.3 change asyncfc.c by 39-88 bytes per function (ruled out); OW 1.0 matches one
  function fewer than 11.0c (zlib). The runtime library is the 11.0c beta's byte for byte (Dec 28 2026: the final 11.0c has other `mainwnt`, `excptwnt`,
  `mthread`, `trdlist`, `thredwnt`, `thrdxwnt`), so the game was probably built with the beta. Its compiler differs from the final one in one function of the code generator and hasn't been tried; its linker gives the same exe. Open Watcom 1.0 gives the same code as 11.0c for everything tested.
- Runtime library: `clib3r.lib` of the **11.0c beta** (Sep 27 2001) + `math387r.lib` (the same in both), linked as one block at `0x532c00`-`0x53f7f0`
  (`docs/library.csv`, status `library`, not counted in progress).
- `__FILE__` strings are `\modules5\...` / `\fr3\source\...`. Use `#line N "\modules5\x\y.c"` before an error
  macro when the file's real line layout isn't reconstructed yet.
- Engine error macro: `ErrorSetLocation(__FILE__, __LINE__, 0)` (0x40a580) then variadic `ErrorPrintf(fmt, ...)`
  (0x40a640, cdecl). Log: `LogPrintf(file, fmt, ...)` (0x40a860, cdecl), `LogReset(path)` (0x40a7d0).
  `StrCopyN(dst, size, src)` = 0x401b20 (game code, not the CRT).
- Object boundaries: the compiler pads between functions with no-ops (`8d 40 00`, `8d 80 00000000`, `8b c0`, `90`);
  the **linker pads between objects with zeros**. `tools/filemap_ranges.py` uses this. A function ending exactly on a
  16-byte boundary hides the boundary.
- Ghidra: the PE loader skips this exe's imports (Watcom writes VirtualSize 0, no IAT dir) and misses functions only
  reached via pointers. Always run `tools/ghidra_fixup.py` after `tools/ghidra_baseline.py`.

## Matching lessons (Watcom 11.0c) — add to this list

Worked:
- **Block placement follows the written condition.** `if (align <= 16) align = 16;` puts the assignment in line;
  the original had it after the `ret`, which `if (!(align > 16))` (or `if (a > 16) {} else ...`) reproduces.
- **Statement structure decides registers.** One expression `p = (char *)(((unsigned)mem + 0x80 + (align - 1)) &
  -align)` swapped ebx/ecx; two statements `p = mem + 0x80; p = (char *)(((unsigned)p + (align - 1)) & -align);`
  matched. Try splitting/merging statements and adding temporaries.
- **`(T *)((unsigned)p - sizeof(T))` vs `(T *)((char *)p - sizeof(T))`:** the integer form keeps an explicit
  `sub eax, 0x80` before the access; the char-pointer form folds it into a displacement (`[eax-0x7c]`).
- `-oi` is off: `memset` is called, not inlined.
- Empty stubs (`void f(void) {}` → `ret`, `return -1` → `mov eax,-1; ret`) are common PC placeholders; they match
  trivially and lots of them exist.

- **Return written first stays in line.** `if (bad1 || bad2 ...) return 0; return 1;` matched a validator where
  `if (ok && ok ...) return 1; return 0;` and `return a && b ...;` put the branches the other way round.
- An unexpected `push ebp; mov ebp,esp` + `[ebp-x]` temps means `-of` (now default), not a different source.
- Bitfield structs (`unsigned int f : n`) compile to the `shl 16; shr 20` / `or byte; and dl,9` sequences seen in
  memalloc.c; a 4-byte bitfield struct passed and returned by value travels in EAX.
- unsigned -> float goes through a 64-bit `fild` with a zero high dword; `x / 1024.0f` becomes `fmul dword [1/1024]`.

- **Flags before source.** A register-order or store-order difference in otherwise identical code is often a flag:
  run `scratch`-style sweeps (one extra flag at a time over all files, see docs/toolchain.md) before trying many
  source variants. ~60 source variants failed on `AsyncRemoveUpdate`; `-zu` (really `-zw`, see above) fixed it.
- A function that's a few bytes longer/shorter shifts every later function in the file, so their scores collapse.
  Fix the first differing function in a file first; re-check the rest after.
- `if (!FileLoad(...)) { SafeFree(...); return 0; } return file;` (error path written first) matched; the same
  lesson as the validator: the branch written first stays in line.
- Struct fields compared signed (`jle`/`jg`) are ints, not pointers (Watcom compares pointers unsigned).
- `memcpy` with a variable size is inlined (`rep movsd` + `rep movsb`) even without `-oi`; `memset` is called.

- **Temporaries change everything.** `bytes = size * count;` used three times did not match; writing `size * count`
  each time (the compiler's CSE does the rest) did. Conversely `handle = pools[n].handle; numPools++; return handle;`
  matched where `return pools[numPools++].handle;` didn't. Try both directions.
- **Statement placement around calls decides spills.** `size = *src; dst = SafeAlloc(...); src++; srcSize -= 4;`
  matched; `*src++` before the call, or the adjustments elsewhere, spilled a different value.
- **Razorworks edited zlib 1.1.3.** Start from the stock source (`zlib-1.1.3.tar.gz` from zlib.net/fossils), but
  expect changes (each one in src/zlib carries a `Razorworks:`/`zlib:` comment; keep it that way):
  `adler32` has `if (len < NMAX) k = len; else k = NMAX;` instead of the `?:` (the ternary spills through the
  stack), the stream struct is reordered, and allocation goes through the engine. zlib uses the default flags.
- zlib map: objects 7-18 are adler32, compress (only compress2), crc32, uncompr, deflate, trees, zutil, inflate,
  infblock, inftrees, infcodes, infutil, inffast (src/zlib/). `zutil.h` routes ZALLOC/ZFREE to
  `safe_malloc_aligned_memory`/`safe_free` on `zlib_memory_pool`; `zlib.h` has Razorworks' 44-byte z_stream;
  allocator-default code and `zfree` checks are removed. Everything matches.
- `tools/addmarkers.py <file> name=0xaddr ...` inserts markers; `tools/flagsweep.py <file> "<flags with {a|b}>"`
  scores a file under many flag sets; `tools/trysrc.py` accepts `@file` snippets for long functions.
- `?:` and `if`/`else` compile differently in Watcom: a ternary assignment can go through a stack temporary.
- docs/nonmatching.md has a "solved, and how" table: check it when a symptom looks familiar.

- **Byte-identical code can still be wrong.** Relocated bytes (addresses) aren't compared as bytes, so two stores
  in swapped order look identical until the relocation check sees `[x+0x14]` where the original has `[x+0x10]`.
  Under `-zw`, `s.fn = ...; s.data = ...;` (natural order) gives the original's order in asyncfc.c.
- **Globals: initialised vs not decides the section.** `int numPools = 0;` goes to `_DATA`, `int numPools;` to
  `_BSS`; the original's choice is visible from the address (`_DATA` ends at 0x59b600, `.bss` follows). Watcom
  keeps definition order inside each section, and objects' sections follow link order. Initialisers must have the
  original's values (`tempPool` starts as 0xfffcffff, an "invalid handle").
- Watcom symbol names: functions `Name_` (trailing underscore), data `_name` (leading underscore).
- **Static (file-local) data is NOT laid out in definition order** but in an order that depends on the names (some
  hash order): renaming changes it, reordering doesn't. Public globals do keep definition order. For a static
  whose name is ours, pick a name that gives the original's layout (asyncf.c `queued_files_activity`).
- **A run of independent stores comes out with the first-written store last** (`a = 0; b = 0; c = 0;` emits b, c, a).
  When stores are rotated, move the original's first store to the front of the source; for two stores, swap them.
- **FR2 signatures matter for registers:** `cancel_asynchronous_file_load(void *void_file)` with
  `async_file *file = void_file;` matched where `(async_file *file)` didn't. Use FR2's parameter types.
- **Block-scoped locals and equivalent spellings change register choice:** `if (head) { async_file *file = head; ...}`
  matched where a function-level `file` didn't; `tail = file->pred;` (equal to `tail->pred` there) fixed the last
  register. When one register differs, try equivalent expressions for nearby statements.

- **zlib macros can be functions.** deflate.c's `FLUSH_BLOCK_ONLY` is a real function `flush_block_only` (0x402fd0):
  a function "missing" in the middle of a file, with every later marker off by one, means a macro became a function.
- `a = b = const;` stores b then reloads it for a; the original's two constant stores are two statements.
- **Stack slots:** same-size temps are laid out in cg creation order (first = nearest EBP), not by declaration
  order or name; see docs/nonmatching.md (compress_block) for the rule. Block-scoped temps change it.
- **Declaration order can decide slots after all:** memcard.c's date getters (four `FILETIME` locals whose
  addresses go to API calls) matched only with one of the 24 declaration orders. Brute-force permutations with
  slotscore.py before trying anything else when address-taken locals are in the wrong slots.
- `tools/slotscore.py` scores variants by wrong stack slots (byte scores mislead when only slots differ).
- `match.py` places a data segment only data points at (a string behind `static char *p = "..."`) via that pointer.

- **Uninitialised globals (BSS) layout, statics and publics alike** (Watcom C front end, csym.c `GetSymList`/`FreeSym`):
  grouped by size class (multiple-of-8 sizes first, then multiple-of-4, ...), within a class by symbol-handle blocks of
  25 (handles count every symbol incl. headers and compiler-predeclared ones; later blocks first), within a block by
  `hashpjw(name) % 241` ascending (12-bit fold, 2002 OW cscan.c; model in docs/nonmatching.md). Pick names and the
  declarations' position to get the original order; `-zw` adds predeclared symbols, so block edges move with flags.
- **BSS hash, exact:** for every character `h = (h<<4)+c; h = (h ^ (h>>12)) & 0xfff;`, then `h % 241` (checked against 600
  compiles of snd_init.c, Dec 2026; an earlier version here masked only every other step). Name candidates are cheap to rank with it.
  With it the model predicts order exactly. To move a variable into an earlier block, add an
  `extern` declaration of it near the top of the file (fontsys.c's colour globals); the definition can stay put.
- Win32 calls: `src/include/windows.h` is ours (Watcom's SDK headers aren't in the zips); `__stdcall` gives
  `_Name@N`, which match.py checks against the import thunks in `docs/imports.csv` (`tools/imports.py`).
- `switch` case blocks come out in source order; `case 0: case 1: x = 0; break; default: x = 0;` differs from a
  merged `case 0: case 1: default:` in register choice.

- **Duplicate the shared failure block.** `if (x) { ...; if (ok) return x; free(x); return 0; } free(x); return 0;`
  matched (the compiler merges the two copies); one shared `free` after the `if` spilled `x` to the stack.
- **A constant store the compiler copies into both branches** (`mov [x],0` twice) can be one statement after the
  if/else. Written in each branch, Watcom reused a register known to be zero after a loop test (db_body.c sphere list).
- `while (*p && *p != '.') p++;` and `for (...; *p && *p != '.'; p++);` give the same loop; a `break` inside differs.

- **Inline asm is `#pragma aux`, not `_asm`.** `_asm` saves EBX/ESI/EDI; a function that saves only the registers
  its asm uses was written with a pragma-aux inline (`parm [8087] [edi]` loads a float onto the FPU stack and a
  pointer into EDI before the code bytes; see fpu.c).

- **A load the compiler won't move above stores means `volatile`.** set_error_location stores two globals before
  `fild [system_ticks]` only with `extern volatile int system_ticks;` (a timer counter); otherwise the stores sink.
- **Function-scope `static` arrays go after all file-scope BSS** (as `L$n`), in definition order.
- **CONST alignment shows object boundaries:** a `double` constant is 8-aligned within its object's CONST, so
  strings that make it misaligned belong to the previous object (the FPU file's "disabled"/"enabled").
- Data only the runtime references (`_8087cw`, read by `__init_8087`) is placed through docs/library_extra.csv,
  the hand-kept addition to the generated library.csv (also holds `sprintf_`, which libsyms.py misses).

- **Headers count toward BSS layout.** Every typedef/struct/prototype in an included header takes a symbol handle, so
  adding declarations to the shared `windows.h` moved object 20's BSS blocks. Put new API groups in their own header
  (`mmsystem.h`) included only where needed, and run the full `match.py` after touching a shared header.
- A `[reg*4 + base-4]` store after `inc reg` is a 1-based array (`a[++n] = x`); readers then use `a[i + 1]`.

- **Early returns vs one return decide register allocation, not just layout.** Both CD functions only matched as
  nested `if (ok) { ... }` blocks ending in one `return 1;` (the original's shared return blocks come from that).
  Score such sweeps per function at its own address, ignoring stack offsets, or a length change hides progress.

- **A register read but never written or saved is an uninitialised local**, not a parameter (frametime.c `check` in
  EDI: Watcom saves only registers it modifies, and callers don't set EDI).
- **CONST pool order follows the control-flow shape.** Two spellings with identical code put the doubles in a
  different order; `if (bad) goto fallback; ...; } else { fallback: ... }` gave the original's order where
  `{ ...; goto done; } fallback; done:` didn't. Check the `data:` line after a function's bytes match.
- `a -= b; return a;` matched where `return a - b;` reordered the FPU stack (double locals in FPU registers).
- A 64-bit copy interleaved with float code: `ms *= 1000.0; prev.QuadPart = count.QuadPart;` (the copy written after
  the float statement) matched; so did an uglier split `prev.u.LowPart = ...; ms *= 1000.0; prev.u.HighPart = ...;`.
- **Win32 structs are 4-packed** (SDK `pshpack4.h`): a struct holding a `LARGE_INTEGER` needs `#pragma pack(4)`
  or its `__int64` member moves to +8 and the size changes (BSS size class too).

- **Externs take the definition's qualifiers.** `extern volatile int application_quitting;` made a callback load
  the flag into ECX first; plain `extern int` (as winmain.c defines it) matched. Add `volatile` only on evidence.
- Some sources aren't UTF-8 (winmain.c is latin-1): edit them as bytes or with `decode('latin-1')`.

- **Ghidra misses 5-byte `jmp` tail-call wrappers** (`int safe_fread(...) { return fread(...); }` compiles to a bare
  `jmp`). A "function" calling an address not in functions.csv, or a gap holding `e9 xx xx xx xx`, is one; add it to
  docs/functions.csv and rerun `tools/filemap_ranges.py` (the zeros after it may move an object boundary).
  A sweep (Dec 2026) added 362 such functions (referenced, 16-aligned, clean code after a ret/jmp or a switch table):
  mostly 10-byte getters, `jmp` wrappers and `ret` stubs. Unreferenced dead code in gaps may still be missing.
- Search loops are loop conditions: `for (i = 0; i < N && table[i].used; i++);` matched; `if (...) break;` didn't.
- A call written in both branches (`if (a) { ...; f(); } else { ...; f(); }`) matched where one call after the
  `if` didn't: Watcom tail-merges the copies itself, the source didn't.

- **Inline `fcos`/`fsin` mean `#pragma intrinsic(cos)`** (what Watcom's math.h does); without it Watcom calls `cos`
  and the function gets an EBP frame. `((float)cos(x) + 1.0f) * 0.5f` keeps the constants `float` (`fmul dword`);
  without the cast the expression is double and 0.5 becomes a qword constant (fader.c).
- Game code (`\fr3\source\...`) lives under `src/fr3/source/`; FR2's stabs usually have the struct and enum too.

- **A register clobbered but not saved is a parameter** (Watcom doesn't preserve parameter registers): the entity
  `create` functions that never touch their second argument still had to be declared `(int type, void *data)`.
  Same for the stack: `ret 0xc` with one stack parameter used means two more unused ones (linklist.c).
- Missed wrappers can be **2-byte short jumps** (`eb xx`) hidden in the no-op padding after a function (0x4eeb70).
  A function whose csv size runs into `8d 80 00000000` padding usually has its size wrong.

- **FR3 entity types** = FR2's `ENTITY_TYPE` enum with one FR3-only type inserted at 11: ACTION 2, CAMERA 3, CAR 4,
  DIRECTOR 5, DRIVER 6, GAMEPLAY 7, GHOST 8, MOUNTING 9, OBSTACLE 10, ? 11, SESSION 12, SOUND_EFFECT 13, TEAM 14,
  TIMER 15, TRACK 16, UPDATE 17, WORLD 18 (from the per-type function tables at 0x8db8d0 create, 0x8db9c0/0x8dba0c/
  0x8dba58 destroy). `match.py` keys symbols by name across files, so FR2's per-file `static create_entity_fn` must
  get unique names (`create_world_entity_fn`). `src/include/entity.h` has the enum, `ENTITY` and the tables: write
  `destroy_table_8db9c0[ENTITY_TYPE_ACTION] = ...`, not a scalar per entry. One function stored into three table
  entries comes out first-written-last, but scalar stand-ins (`data_8db9c8`) came out in source order: converting
  them meant reordering the stores (ac_dstry.c).

- **Oversized functions.csv entries merge objects.** An entry whose size runs over zero padding makes
  filemap_ranges.py join two objects (object 456 showed 2/9). Dec 2026 check: no entry spans zero padding any more.
  76 Ghidra entries that weren't functions (blocks of a function, mid-instruction starts, tables) were removed and their
  owners' sizes corrected. `tools/ghidra_fixup.py` would bring them back: delete the rows in asmscan.py's `BAD_ENTRIES`
  and restore the sizes from git afterwards.

- **Switch tails** (gameplay.c `initialise_gameplay_system`): when some cases jump back to one shared tail and later
  ones carry copies, look where each block sits. An `if` body placed after a later case was a `goto` to a label
  there; written in place, every case got its own copy of the tail.
- **Inline `memcpy` needs `#include <string.h>`** (intrinsic linkage); a hand-written `extern memcpy` is a call.
- **A jump table starting at 0 means the low cases are listed** (`case 0: ... case 4: case 6: break;`); with only
  cases 5..13 Watcom subtracts the minimum first (`dec eax` / `sub eax, n`) and the table is shorter.
- **`mov reg, [fn ptr]; test reg; call reg` is a local:** `function = raw->x; if (function) function();` (FR2's
  `function_with_sender` locals); `if (raw->x) raw->x()` compares memory and calls through it.

- **Guards decide block layout: early returns, not nested ifs.** Two sequential `if (f()) { ... }` blocks whose bodies
  both call something come out with the first body in line (checked on a scratch file with the project's flags);
  wrapping the pair in `if (ok) { if (ok2) { ... } } return 0;` moves the first body behind the second instead. The
  original's layout tells you which the source had: replay.c's `replay_model_user_inputs` only matched with
  `if (mode != PLAYING) return 0; if (count <= 0) return 0;` in front (196 differing instructions to 152, then 0 with
  the rest). The rule is OW `object.c`: `SortBlocks` walks chains of "best followers", and with `-ox` (which implies
  `-ob`) `Predictor` picks the follower, so the guard structure changes which block the chain reaches first.
- **A shared tail written inside the `if` as well as after it** can fix the branch polarity: Watcom merges the copies
  (`get_next_replay_frame_rate_index`, 17 instructions to 8).
- **Declaration order moves stack slots only when the declarations are separate from the assignments.** With
  `int flag_5 = expr;` the slots follow the allocator; with `int flag_5;` at the top and `flag_5 = expr;` in the body,
  permuting the declarations permutes the slots, so `searchsrc.py` over orders works (replay.c: 30 to 12 and 10 to 0
  with a neighbourhood file of swaps, 3-cycles and rotations, hill-climbed).

- **A float copied through an integer register takes a register too.** add_to_gameplay_message_list spilled the wrong
  parameter until `force` was stored as `*(int *)&dst = *(int *)&force;`. Probe: make the float `double`; if the
  registers then match, the float copy is what's in the way.

- **Database files (`\fr3\source\database\db_*.c`) share one template**; copy src/fr3/source/database/db_gearb.c.
  `initialise_X_database`: create_linked_list(name, sizeof data, destroy fn, 0,0,0,0), `load_game_tag_memory_file(pool,
  "cars\\xxx", 0, application_file_tags, 0x16b)`, `if (file_ptr->size) while (1) { int tag = get_next_file_tag(f, 2);
  switch (tag)` (tag block-scoped: with it at function scope db_comp.c needed its counters declared backwards)
  with case FILE_TAG_TYPE (-14: new element, data at `(T *)(element + 1)`, name string) and FILE_TAG_END (-11: close,
  set_linked_list_allowed_to_edit_flag(db, 0), return); the default error uses `#line N "\fr3\source\database\x.c"`.
  Tag numbers are indices into application_file_tags (0x592628). Case order doesn't change the code but does
  change stack slots (temp creation order): db_engin.c matched with cases alphabetical by tag, TYPE/END last.
  Names of the file-tag reader (object 87) are FR2's: get_next_file_tag 0x42e3c0, _int 0x42e4a0, _float 0x42e510,
  _word 0x42e650, _enum 0x42e6b0. RGB colours are byte fields {b,g,r,a}, not bitfields.

- **Hoisted argument registers tell parameter counts.** Watcom loads a later call's EDX/EBX before an earlier call
  when the earlier callee leaves them alone; a callee that takes EDX as a parameter clobbers it. db_comp.c's
  `mov edx,2` before a one-parameter lookup belonged to the next `get_next_file_tag(f, 2)`.
- **Locals that aren't address-taken can be written anywhere** (db_comp.c reset its counters after a call in the
  source, the compiler moved the stores before it). Include such statements in store-order permutations.

- **A float function's NULL early-out is `if (!p) return 0;`** when the NULL path jumps straight into the return
  conversion (`mov [tmp],eax; fld [tmp]`) with EAX known to be 0; `length = 0; if (p) {...} return length;` stores
  the 0 before the test instead (fontsys.c, twice).
- **A hoisted loop invariant in the wrong slot:** write it as a named local inside the loop (`centre_x = x1 +
  (x2 - x1) * 0.5f;`); the compiler's own hoisted temp is created at another point and lands elsewhere.
- A float call result stored to a slot nothing reads (`fstp [ebp-x]`, not `fstp st(0)`) is an assignment to an
  unused local.
- `ok = f(); n = 0; while (ok) { n++; ok = f(); }` and `if (f()) do n++; while (f());` place CSE copies of a
  repeated argument differently (the first keeps the copy on both paths, so a later `f(..., x2 - x1, ...)` reuses it).
- When our function's length differs, byte scores are noise: `trysrc.py` also prints differing instructions
  (difflib over the instruction lists, our extent from the object's symbols). Rank variants by that.

- **Prefer real headers to hand-written prototypes.** `<string.h>` doesn't inline `memset` (only `memcpy`), `<math.h>`
  gives the intrinsic `sin`/`cos`, `<debug.h>` has the error functions, `zlib.h`/`mfile.h`/`entity.h` the shared types.
  Macros take no symbol handles, so Win32 constants belong in `windows.h`; declarations (typedefs, prototypes,
  externs) are what can move BSS.
- **No `extern` of another file's function in a .c file**: put it in (or include) a header in `src/include/`. Existing ones:
  `memalloc.h`, `safemem.h`, `gamepool.h`, `safestr.h`, `files.h`, `fpu.h`, `debug.h` (errors and logs), `winmain.h` (window,
  message handlers, shutdown functions), `entity.h`, `file_tag.h`, `network.h`. An extern stays in a .c file only while one
  file uses it and its owner isn't decompiled. If a new include moves BSS, put the externs below the globals (winmain.c).
- **Before committing a new file**: `python tools/tidylocals.py <file>` moves locals into their blocks and merges
  initialisers wherever the object stays identical, then reread it for casts, duplicated statements and magic numbers.
- Unknown names follow one pattern: `func_<address>` for functions, `data_<address>` for data, `x_table_<address>`
  for per-type tables.
- **An empty case shapes the switch's compare tree.** db_track.c's surface reader compared `-13` first (unsigned)
  and looped back on it: an extra `case FILE_TAG_START: break;` reproduced it, with no other code change.
- **Where a NULL init is written moves registers for the whole function** (db_track.c `current_track = NULL;` before
  the file load swapped ECX/EDI back everywhere). Sweep its position before declaration orders.
- After adding source files, the pre-commit progress run fills file-map.md's Source column from the `// FUNCTION:`
  markers (`python tools/progress.py` by hand; `tools/filemap_ranges.py` does it too).

- **A parameter moved to another register at entry (`mov ecx, edx`) with a loop after it can be a tail call.**
  db_tyre.c's `get_tyre_sound_curve`: `if (t->x) return ...; while (!t->x) t = t->parent; return f(t, type);`
  matched; Watcom turns the self-call into a jump back past the parameter moves (the doubled test in the loop).
  Plain `-oe` inlines nothing here, not even a two-line `static` or `__inline` helper defined earlier.
- **`(float)fabs(x) * f`** where a `double` fabs result took a stack slot the original doesn't have (float slots
  shifted by one); the same goes for any double-returning intrinsic in float code.
- **Strength-reduced 2D loops (row start/end offsets as induction variables) come from flat indexing**:
  `a[0][row * N + column]`, not `a[row][column]` (db_tyre.c's tyre curve tables).

- **Global register ties.** Watcom's allocator hands out registers in savings order sorted by an unstable
  `ShellSort` (OW `bld/cg/c/cgsrtlst.c`, `regalloc.c` `AssignConflicts`): equal-savings temps are ordered by the
  whole function's conflict list. A loop that differs from an identical twin elsewhere in the function (db_tyre.c
  vertical vs camber) may be such a tie; local spellings don't move it. Check this before a long variant hunt.
  Scaled indexes (`[base+r*4]`) are folded after allocation (`BuildIndex`), so a stray `lea r,[x*4]` is a register
  choice, not a source shape. OW source: `3rdparty/ow-src` (sparse clone of open-watcom-v2, `bld/cg`).

- **Dump the register allocator's conflict list when every register is off.** uiscript.c's 2,700-byte reader had all
  registers wrong while each case looked right; the cause was a missing FR2 local (`eof`: `while (!eof)`, `eof = 1` on
  FILE_TAG_END, the file closed after the loop), found by breaking at the SortList call of SortConflicts (0x694720ea in
  wccd386.dll; node: next@0, name@8, savings@0x14; ref/uiscript-search/conf.py) and searching list edits offline. Take FR2's
  locals (stabs list them per function) before searching spellings.
- **4-byte slots of spilled locals follow the conflict order, so declaration order moves them across scopes.** The symbol
  temps near the head of cgtemps.py's list are in the order the allocator gave up on them; read it, find the list edit that
  gives the original's slots offline (`shell_sort`), then try declaration orders in every block, not just one scope at a time
  (uiscript.c: 7 -> 2 slots with four blocks reordered together; minimise a climb's result hunk by hunk, most changes are noise).
- **The source file's base name length can change the code.** With src/unnamed/netplayer.c, 5-8 letter names gave
  shift/add for `i * 0x6c`, 1-4 and 9-12 letters the original's `imul` (the directory, include and output paths make no
  difference). The tools that try variants keep the real file name (`match.compile_text`), so they agree with match.py. Swept
  over every open case in Dec 2026: no other function reacts.
- **Network code** (`\modules5\network`, objects 90-104; types in src/include/network.h, list.h): getters through the
  intrusive lists are `T *x = 0; node = func_42f120(list); if (node) x = func_42f060(node); return x;` with the 0 in the
  declaration. Reading a packet is `#define READ_INT(p) ((p) += 4, *(int *)((p) - 4))` (the original loads `[p-4]`).
- `add eax, imm; add edx, imm` in the wrong order before a call: give the first argument a local (`LIST *l = &x->list;`).
  `LIST *l` used across a loop also fixes a pointer computed before the stores (func_433e20).
- `x = time + x;` loads `time` first (`fld [time]; fadd [x]`); `x += time;` loads x first (in a loop, `-ol+` swaps them: netmac.c).
- A sum whose partial result stays in EAX: `total = a + b; total += c; total += d; return total;`, not one expression.
- `switch` with cases 1 and 2 compares with `jb`/`ja`; `cmp 1; je; cmp 2; jne` is `if / else if / else`.
- `and r, 0xffff0000; or r, 0x1fff` stored as words: a `unsigned short` bitfield pair (13 + 3 bits), the 3 cleared first.

- **A loop flag's test that is always true in our build is folded; the original may keep it.** func_433340's
  `while (!connected) { ...; if (ready) connected = yes; }` with a local `int yes = 1;` keeps `test ebx; je` and still jumps
  straight out when ready; `connected = 1` folds both. (The local becomes a constant only after the loop was analysed.)
- `x.len = x.len + 4` on a short is done in 16 bits; `{ int n = x.len + 4; x.len = n; }` keeps the `sar 16` sign extension.
- `return` with a useless `and eax, 0xffff`: the result went through an `int` local cast from `unsigned short`.
- A parameter register that is clobbered but not saved also shows up as EBX missing from the pushes (func_4331e0's third
  parameter).

- **A NULL test on a pointer that was just dereferenced** (`test byte [ebx+0x3c],1; je next; test ebx,ebx; je next`) is a
  cleared variable: `if (node) { packet = ...; if (unwanted) packet = 0; } else packet = 0; if (packet && ...)`. The compiler
  threads the jumps, so the `packet = 0` stores are gone, but they decide the block order (net.c func_430440).
- **Block order is branch prediction** (`Predictor` in OW `bld/cg/c/object.c`): between two equal successors, the one that
  calls a function is taken to be unlikely. An out-of-line body that contains calls points to an `else` with a plain store.
- `(float)ceil(x)` / `(float)fabs(x)` assigned to an int: the cast emits no code but moves stack slots (func_430220).
- **A loop's hoisted constant landing one instruction too early** means the original has a block boundary before the loop, e.g.
  a folded outer loop: `result = 0; while (result != 4) { while (f() != 4); result = 4; }` (net.c func_430a50).
- `[reg], [reg+4], ...` stores through a register holding a global's address: `WRITE_INT(p, x)` (`(p) += 4, *(int *)((p) - 4)`).
- A second packet/machine variable for each section (block-scoped) instead of one shared one fixed three functions in net.c.
- Two stack copies of one parameter (`[ebp-0x18]` and `[ebp-0x1c]`, read in turn) are FR2's `void *void_data` with a typed
  local `T *data = void_data;` (netdata.c, twice). A caller loading a register the callee ignores means an unused parameter.
- **No inline asm is known besides fpu.c** (docs/inline-asm.md, `tools/asmscan.py`; the full scan is done, don't rerun it:
  `asmscan.py 0x<address>` checks one function that won't match). `fistp`s with no `__CHP` right before them
  are plain C casts: the scheduler runs several `__CHP` calls first and the `fistp`s after. `fyl2x` is `log()`, `f2xm1` is `exp()`.
  Asm made only of ordinary instructions can't be detected.

- **List heads:** `e = head; while (e) { e = head->next; free(head); head = e; }` matched where `while (head)` didn't: a global
  tested before a loop and reread inside it was first copied to a local. Swapping two local declarations swaps EAX/EDX.
- `CLAMP` is `x < 0 ? 0 : x > max ? max : x` (ui_paint.c); with a nested `MIN(x, max)` the branches come out the other way round.

- **A case whose out-of-line blocks all sit after the last case was written last** (event.c's EVENT_TYPE_ALWAYS, although its
  in-line part comes first). Moving it took notify_mouse_event from 631 to 37 differing bytes.
- **A masked field tested twice** (`(x >> 9) << 9 == m || x & 0x1000`) that reuses the masked value is a named local; the
  inline expression moved every register of notify_keyboard_event (779 -> 6).
- Blocks of struct assignments: the source uses one order for all copies, the compiler's output differs per copy. Once one
  block's order is found, apply it everywhere (event.c: player, type, input_data, key, control_type, index).
- `if (!p) { if (!q) return; e = 0; } else e = p->e;` puts the `p->e` load out of line; `if (p) ... else if (q) ... else return;`
  doesn't.

- **`fild a; fild b; fild x; fsub st(2)`** (a range loaded before the value) is named float locals: `minimum = r.minimum;
  maximum = r.maximum; value = (x - minimum) / (maximum - minimum);` (joystick.c). Frame 8 bytes larger: those two floats.
- `x / range` used twice gives `1/range` once, then `x * (1.0f * inverse)`; writing `* (1.0f / range)` doesn't.
- A loop body placed after the `ret`, with both skip tests jumping to the increment, is `if (!a || !b) continue;`.
- Ternary temps in the wrong slots: make the outer ternary an `if`/`else` into a `result` declared first (joystick.c).
- A parameter clamped at entry and used after a call: a new local (`int length = MIN(size, N);`), not an assignment to it.

- **Only stack slots wrong and random declaration orders fail:** hill-climb order and scope together (swap/move one
  declaration, keep ties). Scoping two pointers to the loop took load_controller_database from 12 bytes to 2; swapping two
  constant stores did the rest.
  Let twin branches differ too (own locals, inverted test): that solved calculate_crossfade_volume.

- **Search combinations, not single changes** (`tools/searchsrc.py <file> <addr> <toggles.py>`, it uses all CPU cores):
  create_linked_list, get_next_text_file_word and read_raw_bin_file_tag_value each needed two or three spellings changed
  together, every one of which alone scored no better. Use it before writing a function off as a register tie.
- **An ignored call result may have been assigned** (`tag = get_next_file_tag(...)` with `tag` never read again): no code of
  its own, but it moves registers (db_track.c, together with two other changes).
- **`while (1) { if (done) break; ...` puts the code after the loop before the body**; `while (!done)` doesn't (file_uni.c).
- `return 1;` and `break;` to a shared final `return 1;` give the same instructions but other slots and registers.
- `if (!(x < 0))` and `if (x >= 0)` differ: the first keeps `test; jl` where the second becomes `setl` or swaps the branches
  (file_tag.c, twice).
- A `char` whose address is passed (`&c`), `char c[2]` and `char c[4]` get different stack slots: take FR2's type.
- An initialised local array (`char line[256] = "///..."`) is kept in `_TEXT` before the file's first function, like a
  jump table; the tools count back from the first marker to find where the object starts.
- `strcmpi` (0x534720, a jump to `stricmp`) is what the tag readers call for enum names; `stricmp` is called directly elsewhere.
- **Tag files** (`\modules5\misc`, src/include/file_tag.h): file_tag.c picks file_asc.c (text) or file_bin.c by file type.
  `get_next_file_string` (0x42e5f0) reads a whole line, `get_next_file_word` (0x42e650) one word or a quoted string; the
  database readers use the word one (it had the string name here until Dec 2026).

- **`and esp, 0xfffffff8` with `[esp]` locals in a float leaf function** comes from a float kept in memory across blocks or
  written through a pointer variable (`unsigned char *bytes = (unsigned char *)&value; bytes[0] = ...`); the cast written
  at each access (`((unsigned char *)&value)[0]`) gives plain `[ebp-4]` (iff.c `read_memory_big_endian_float`).
- **A loop whose condition calls a function and is tested before and after the body** keeps the result in a variable:
  `result = compare(x, p); while (result > 0 && i < right) { ...; result = compare(x, p); }` (sort.c, FR2's quicksort shape
  with `i, j, x, y`). The call written in the `while` condition gives an unrotated loop.
- `while (1) { c = f(); if (!c) break; s[n++] = c; } s[n++] = c;` puts the body after the `ret` (iff.c strings);
  `do { ... } while (c);` doesn't. `fistp qword` for a small value means the cast is to an unsigned type.
- A global another file reads can't be `static`, whatever our file says: dropping `static` doesn't move it.
- event.c's BSS sits on a symbol block edge: one declaration more or less in a header it includes moves its globals, so
  the rest of ev_stack.c is in ev_push.h.

- **Slots swapped in a big `switch`: shuffle the `case` order first** (db_car.c, solved in 144 compiles after 12,000 variants of
  everything else). Cases whose error macros carry `__LINE__` give the original order away; keep those fixed. Score slot
  searches by the number of slot pairs in the wrong order, not by differing instructions: one misplaced slot shifts many.
- A `/` by a constant becomes `*` by its reciprocal; an original `fdiv [0.1]` came from a product of two constant locals.
- `if`/`switch` on a field compares in memory; `mov eax,[x]; cmp eax,1` is a local (`int drive_type = ...;`).
- The structs of the car part databases are in src/fr3/source/database/car_parts.h, surface types in surface.h.

- **UI files** (`\modules5\ui`, objects 173-238; src/include/ui_object.h): FR3 links them in TIR's order, so object number
  gives the file. 173 ui_man, 174 ui_paint, 175 ui_sys, 176 uiscript/uigfx/ui_attrs; ui_sys/ui_funcs: 177 creat, 178 draw,
  179 funcs, 180 notif, 181 size, 182 flags, 183 links, 184 txt, 185 updt, 186 graph, 187 pos; 188 ui_obj; 189 area, 190-197 ar_
  creat col draw flags fns funcs graph txt; 198 basic, 199-208 ba_ creat draw flags fns funcs links notif pos size updt;
  209 graphic, 210-215 gr_ creat col draw flags funcs graph; 216 screen, 217-220 sc_ creat draw updt funcs; 221-224 bu_ creat
  draw funcs links, 225 button; 226 text, 227-232 tx_ creat draw flags fns funcs txt; 233 list, 234-238 li_ creat draw updt
  flags funcs. Functions per file mostly equal FR2's, in FR2's names; each type's `X.c` adds FR3's copy function. Files not
  decompiled yet are placed by order and function count only: check the content.
- **BSS order proves names.** Define a table in the file that owns it (not `extern`): if the original names are right, the
  hash order puts every one on its address (ui_notif.c's 6 tables, ui_links.c's 18, ui_paint.c's 4 statics, first try).
  If only the blocks of 25 split wrongly, move the group of externs within the header (ui_object.h's link tables).

- **Consecutive globals in one class of size that the hash order can't explain are one struct** (sizes group a 16-byte struct
  with the arrays). soundsys.c's minimum/maximum frequency, channels and 3D flag, and playlist.c's list/count/size/index, only
  matched as structs, and that fixed the registers of three functions that 100,000 spellings hadn't. Signs: the variables
  sit together in front of or between arrays; loops store a global at once instead of keeping it in a register; zeroing them
  comes out in source order rotated like struct fields. Check the BSS layout *before* searching spellings.
- `random_number_seed = random_number_seed * 1103515245 + 12345` written on the global is kept in a register by the compiler;
  a local copy of the seed doesn't match (playlist.c).
- DirectSound is imported by ordinal (tools/imports.py `ORDINALS`). COM objects are `x->lpVtbl->Method(x, ...)`.
- **Wrong stack slots: invert the permutation.** Slots come out as a fixed permutation of the declaration order (for a
  given set of other locals). Read our order and the original's from `MAP=1 tools/slotscore.py`, compute the permutation
  P (ours[k] = decl[P[k]]) and set decl[P[k]] = original[k]: ar_draw.c went from 9 wrong slots (hill-climb stuck) to 0 in
  two steps (address-taken locals first, then the plain ones). The resulting declaration order looks random; keep it.
- **Count FR2's locals before searching spellings.** area.c's bounded t values used a register too many until FR2's third
  local (`start_time`) was added; its declaration order (which differs per twin function) then fixed the slots.

- **Batch scores were wrong next to a big `switch` until Dec 16 2026**: `match.compile_variants` counted the next function's
  jump table as code, so every variant but the last in a file got hundreds of false differences. Anything searchsrc.py gave up on
  before that, in a file with a jump table, is worth one more run.
- **A value read from a file or an argument list goes through a local** (`value = va_arg(*args, int); fn[obj->type](obj, value);`):
  nested in the call, Watcom loads the table index before the read. This alone took set_ui_object_attributes (8,649 bytes) to
  "only stack slots differ", and most of uiscript.c.
- **Registers depend on the number of locals, not on their declaration order; slots on the order.** In a huge function one local
  more or less (ANIMATION_TYPE's `value`) moved registers in cases far away (89 -> 27 instructions). Change the count first.
- **Unused slots count locals**: a float that only goes through the FPU still has its 4 bytes, so gaps in the original's frame say
  how many such locals there are.
- Initial zeros in a second register (`xor edx,edx` for one store, `xor ebx,ebx` for three): the `x.type = 0; x.file = open();`
  pair is written before the other zeros.
- A value loaded into EDX before a call that is for the *next* call means the callee keeps EDX: `#pragma aux f parm [];` (stack
  parameters, callee pops; fpu.h's `float_to_int`), not `__stdcall`. A parameter too many in a guessed prototype shows the same way
  (func_423410: one parameter, not two).
- `if (p->x) { if (p->x) memset(...); }`: a doubled NULL test (`je` over `jne`) is in the source.
- A sum or product used several times: write it out each time; `x = y + x` loads y first; `x = a + f()` and `f() + a` differ.
- Equal `case` bodies written twice and merged cases differ in registers (uibutton.c). Full jump tables with three labels on the
  default: `case UNKNOWN: case INVALID: default:`.
- One variable reused for a second value (basic.c's `prev`) and block-scoped locals per branch (screen.c) each fixed slots.
- `head = screen; screen->next = 0; screen->prev = 0;` with the global stored first keeps immediate zeros.
- FR2's ELF keeps enums as strings: `strings Versions/fr2-special/iso/SLUS_207.88 | grep "NAME:T"`.
- Objects 240-244 are ui_draw's uibutton, uiarea, uiclip, uifont, uigraph; 176 is three files (uiscript, uigfx, ui_attrs). New
  externs in ui_object.h go below the function tables, at the type they belong to.

- **Entity types and list types have their original names in the exe** (0x5923f8, 0x592260): BONUS 2 (FR2's ACTION), SECTOR 11, TRACK 15
  (FR2's TIMER), TRIGS 16 (FR2's TRACK). This replaces the older names in the notes above. entity.h has both enums, the messages and
  the function tables; ent_data.h has each type's data struct (known members only, original sizes).
- **The list functions of every entity type are ten shared bodies** (src/fr3/source/entity/system/en_funcs/en_list/*.h, the original's own
  headers); an xx_list.c only defines its LINK_X/ROOT_X members. The whole set (163 functions) was generated from the overload functions.
- **A pointer used through a global array each time** (`update_entity[loop]` four times, not a local) shows as `mov edx,[..]; mov eax,edx`.
- **Globals kept in registers where the original stores at once**: go through a local (`succ = en->succ; first_free_entity = succ; if
  (succ) ...`, en_heap.c). `while (global) f(global)` was again `en = global; while (en) { ...; en = global; }`.
- `while ((succ = next(pred)) != 0) pred = succ;` is the loop that ends in `je out; jmp top`.
- A float written to its slot and pushed from there: two statements (`force = (float)va_arg(...); force = (float)fabs(force);`).

- **A function that matches in searchsrc.py but not in match.py** (multiplications by 0x68: `imul` against shifts) depends on the
  compiler's memory use: source path, `-i` and the number of included headers change it, extra declarations don't. One more `#include`
  that the file plausibly had fixed se_updt.c. Tried on every other open function: no effect.
- **A struct passed by value** is pushed one register at a time (`mov edx,[w]; push edx; mov esi,[z]; push esi`), and later copies of its
  members reuse those registers; four float arguments are `push [mem]` (ob_creat.c, VECTOR).
- `passed = a || b;` / `passed = a && b;` against `if (a || b) passed = 1;`: only the first matched cr_funcs.c, where some paths set 0 again.
- A one-bit field tested as `shl 4; shr 7; test` is an `unsigned char` local; `if (raw->bit)` gives `test byte`. `mov dl,[x]; shr/and;
  and edx,0xff` is an `int` local.
- `float x = f(); raw->y = x;` goes through a stack slot, `raw->y = f();` doesn't (ca_creat.c). Each such value has its own local.
- Entity data members common to mobile types: update_link 0x0, sub_type 0xc, viewpoint 0x14 (position 0x44), total_interpolant 0x64,
  interpolant 0x68, their previous values 0x6c/0x70. Attributes of create_entity() are in entity.h.

- **Director and session files (dt_updt.c, director.c, ss_dt.c, ss_updt.c) read fields into locals before comparing.**
  `mov reg,[x]; cmp reg,imm` was a `switch` (`case 1:`) or a block-scoped `int active = d->active; if (active == 1)` almost
  every time; `if (d->x == 1)` compares in memory. `int result = 1; int x = ...; if (x != 1) result = 0; return result;` is
  the original's `x == 1` getter (`mov eax,1; ... cmp edx,eax; je; xor eax,eax`).
- **A float field updated through an integer register and a stack slot is a float local:** `float t = d->x; t += time;
  d->x = t;` (two fields: two locals, both loaded first). A clamp stored through two ternary temps matched as
  `t = t < 0 ? 0 : t > max ? max : t; d->x = t;`, not stored straight into the field (slot order).
- **`push 0` scheduled before a register move means an int argument**: `start_camera_sequence`'s last parameter is an int,
  not a float `0.0f` (the push moved one instruction).
- **dt_updt.c and se_updt.c are on the imul/shift edge (header size)**: adding prototypes to director.h flipped them. Keep
  driver.c's prototypes in driver.h, and soundeff.h declares `get_director_entity` itself instead of including director.h.
  Run the soundeff and director files after touching director.h, entity.h or ent_data.h.
- **ss_dt.c is on the imul/shift edge too**: rewriting func_4ebaa0 broke get_number_of_active_directors, three functions later. After a
  function matches in searchsrc.py, run match.py on the whole file *before* committing (scratch compiles can differ from it here). `#include <stddef.h>` for NULL fixed it, as an include did in se_updt.c.
- Another session's tools can leave `_tmp*` files in a source folder and make a full match.py run report flaky failures;
  confirm a "regression" with a single-file run before chasing it.

- **Temps used within one block share stack slots** (cg temps.c `AllocNewLocal`/`ReUsableStack`): in sorted-list order each
  takes the first existing slot whose users' live ranges it doesn't overlap; temps used in two blocks and named locals get
  their own. An 8-byte slot nothing references is such a slot whose first owner vanished. frametime.c matched with one
  `double` reused across both paths and the value built as `t = a - b; t *= period; t *= 1000.0;` (fewer temps change
  the sort, so a 64-bit temp reused the right slot). `cgtemps.py` on a scratch copy shows each 8-byte temp's location.

- **A value in an unexpected register (EDI while EAX, EBX, ESI are free) that is then moved to EAX for a call is no local**: the
  expression is written twice (`if (d->player_index != -1) f(d->player_index, 1);`) and the compiler shares it
  (give_session_cars_to_computer; 20,000 spellings with a local had failed). Try "no local" next to every "one more local".
  Loaded into one register and copied to another (`mov edx,[x]; cmp edx,-1; ...; mov ebx,edx`): the test uses the expression, a
  local declared *inside* the `if` reads it again (give_car_to_player, func_4ebaa0).
- **One typed struct pointer instead of several aliases** (`void *buffer`, `int *data`, `pack = data + 1`): fixed three functions of
  save.c that differed only in spill slots. FR2's locals (`data_size`, `actual_size`) count even when they are set twice.
- **`xor ax,ax` (mask 0xffff0000) before `shr 16`**: `port = (port & 0xffff0000) >> 16;` assigned back to the parameter.
- A negated failure condition as the success test (`if (a >= b || c || d) { work } else { fail }`) swapped two registers.
- FR2's stabs tell static from global (`func x:f` static, `func x:F` global). searchsrc.py can't compile a function whose callees
  are forward-declared `static` later in the file.
- `and byte [x],0xfe; and eax,1; or ebx,eax; mov dword [x],ebx` is a 1-bit field of `unsigned int`; of `unsigned char` it stays in bytes.
- **An object's score counts every function in its address range**; a low one can just mean neighbouring files aren't written yet (dt_init.c
  before dt_list.c, mo_load.c after mo_list.c). A jump table in front of the first function marks such a file boundary.
- Run the full match.py after naming a function or global: other files may still use its `func_`/`data_` name (timeaccl.c broke six).

- **EDX (or EBX, ECX) clobbered but missing from the pushes is an unused parameter**, also in callbacks: check this before any
  search (netrac.c `draw_network_race`, 35 differing instructions to 0).
- A loop's slots or hoisted index wrong with every `for`/`while` spelling: try `if (n > 0) { do { ... } while (i < n); }`
  (savelist.c `unpack_save_list`; 40,000 variants of the `for` loop had failed).
- Two stores to the same element in a loop (0, then a constant) are bitfields assigned one by one (gamepool.c).
- The bound of a loop that fills a message is the global count, not the message's copy (netrac.c `send_*`, kept out of a register).

- **Scratch registers for `push [mem]`, `cmp [mem], 0` and constant stores come from a rover** (OW `bld/cg/intel/c/x86ldstr.c`
  `FindRegister`): it starts at EAX in each function and goes EAX, EDX, ECX, EBX, ESI, EDI, skipping live ones, one step for every
  memory operand or constant store in block order, also for those optimised away later. When only such registers are rotated,
  count the steps: the original has one memory operation more or less before the first difference, often a redundant store
  (tool.c `select_tool_tab`).
- The type name tables (0x5909bc-0x591254) and `car_group_info` are in src/unnamed/gametype.c (gametype.h), names from FR2.

- **Wrong slots or one early copy: move or duplicate statements across a branch.** wheeleff.c: a vector scale written in both branches
  (the compiler merges it) fixed emit_wheel_stream, a colour copied *before* an `if` with the other copies fixed emit_wheel_mud, an
  extra float local fixed update_wheel_smoke_strength.
- `(v).x * (scale)` gives `fld [mem]; fmul st(1)`, `scale * v.x` gives `fld st(0); fmul [mem]`. VECTOR copies are member by member.

- **Last element of a list** (draw3d.c): `if (head) { car = head; if (car->next) do car = car->next; while (car->next); } else car = 0;`
  matched; every plain `while (car->next)` reused the tested value in a register.
- **Equal `switch` cases written out separately change registers** although the compiler merges them (draw_application_track_objects:
  36 -> 2); `bias = -1.0f; f(*(unsigned int *)&bias)` gives the register-to-register constant.
- An `fld st(0)` whose copy is later dropped with `fstp st(n)` is a `double` local (`x = v.x; x -= 0.5; w.x = (float)x;`).
- A call's float argument pushed straight from the FPU in one branch each: write the call in every branch. Stored to a slot and
  pushed: a named local for each argument.

- **app3d.c (33 of 33)**: an invariant computed after the loop's first test (`1 << (...)`, the address of `array[n]`) is written
  inside the loop, not before it (`&x->view_cars[number_of_cars]`, not a pointer that is stepped).
- `fld [z]; fstp [esp]; mov reg,[x]; push reg` for two float arguments: both go through float locals.
- A call with the same constant in two registers (`mov ebx,80; mov eax,2; mov edx,ebx`) under a `switch`: the call is in every case.
- `(angle) * PI / 180.0` and `(angle) * (PI / 180.0)` can differ in the last bit of the constant, and so does folding it from a
  local (`width = 70.0f; tan(RAD(width) * 0.5)`): try these when one bit of a double is wrong.
- A stack parameter makes every later one a stack parameter too: no `__stdcall` or pragma needed for `(float x, float z, int *a)`.

- **`tools/cgtrace.py <file> <address>` shows the register allocator's queue and the stack temps** (names, savings, source lines,
  register given), read from inside wcc386. `--solve` reorders them *inside the compiler* until our code equals the original's,
  then lists the single changes to the creation order that give the same result ("one more temp created last", "without temp 22").
  0 with a moved conflict = a savings tie, fixable from the source; nothing found = not an ordering problem (block layout,
  a different expression). display_message: "one more temp created last" was `return MessageBoxA(...)` (an `int` function).
  `searchsrc.py <file> <address> auto` tries equivalent spellings from tools/autotoggles.py (declaration order, split
  initialisers, nested `&&`, `for`/`while`, swapped operands and independent stores).

- **`tools/cgtrace.py <file> <address> --ir` prints the code generator's intermediate code** (blocks, typed instructions, named
  locals and temps `name.id`, constants `#n`, indexed `[base+index*s+c]`) before register allocation and after the stack slots.
  Read from wccd386.dll: `HeadBlock` 0x6949fd28, block `next_block` +0x2c; instruction line +0x20, opcode +0x24 (OW `cgops.h`
  numbering), result +0x34, type +0x3c, operand count +0x43, operands +0x48; block id +0xbc, class +0xcc, edges +0xd8 (0x14
  each), conditionals' true/false edge +0x40. Registers by OW cgx86reg.h bits (st0-7 from 0x10000). Use it to see which temps and blocks a spelling
  creates before guessing more spellings.
  The default report also lists the values put in memory (`PutInMemory` 0x69471e00), in order with their register pass
  (-1: before the first pass). In scrltext.c most locals were spilled before pass 0 and the slots did not follow that order.
  When `--solve` reorders the stack, it also prints the creation order the source has to produce (named locals, oldest
  first), traced back through SortList; aim declaration searches at that, not at instruction counts.
- **Watcom ends a basic block every 75 IR instructions** (OW `makeblk.c` `BlkTooBig`, `INS_PER_BLOCK`), and block-local temps share
  stack slots per block, so in a long straight run of `x = read(); field = x;` the slots depend on instruction counts. ss_init.c's
  18 difficulty floats matched only with every `get_next_file_tag(f, 2)` written as `tag = get_next_file_tag(f, 2)` (dead, no code).
  A swapped `mov`/`fstp` pair in an otherwise identical run marks where a block ends.
- **A jump table can hide an object boundary**: zeros, then a table, then the first function (trigs.c at 0x4ef510). The functions
  before the zeros belong to another file (tk_updt.c); filemap_ranges.py can't see it because the gap isn't all zeros.
- `lea eax,[ebx-1]` for a switch where `dec ebx` was expected, plus a value reloaded from memory in one case: two `case` labels with
  equal bodies written out separately (trigs.c `create_trigs_entity`); merged labels gave `dec`.

- **Game screen files are a template; write all of one object at once.** ui_error/ui_ford/ui_gamef/ui_freq/ui_drsel/ui_multi
  (Dec 2026) each matched almost function for function on the first write: `initialise_ui_X_screens` (`get_screen_ui_object(L"UI\X.UI")`,
  then set_function/notify_on, then `get_ui_object` per widget and a BUTTON%d loop), `X_screen_notify_function`, `get_ui_X_screen`,
  `X_button_highlighted_function` (the menu bar's start/end positions from the highlighted object, then reset_position_time_values),
  `X_select_function` (`add_ui_data_item_int(get_ui_data_output_ptr(), id, type)` and a per-mode speech switch) and empty draw stubs.
  The file name is in the screen's `.UI` path, its event list's name or an error string; attribute lists are decoded by reading the
  pushes backwards against src/include/ui_attrs.h. What needed work: which branch is written first, cases out of source order,
  and the BSS names.
- **A struct grouping can be wrong even when the BSS order says it should be one.** ui_drsel.c's seven screen objects come out in
  an order no consistent naming (_text/_icon/_button) can produce, but making them one struct broke the one function that reads
  two of them in a row (the register order changed). They are separate globals with the nearest honest names whose hashes ascend.

- **Name a UI table by address, not by guess:** `python tools/allsyms.py` writes ref/allsyms.csv (every code and data address match.py
  knows). A single-file match.py run accepts any name for a table nothing else claimed yet; the full run then reports the clash
  in *other* files (Dec 2026: 10 functions broke). Confusing ones: 0x8c9ce0 is `fn_set_ui_object_state`, 0x8c9d40
  `fn_set_ui_object_drawable`, 0x8c9980 `fn_set_ui_object_item_number2`, 0x8c9ca0 `fn_get_ui_object_drawable`.
- **UI module numbers are `UI_MODULE_TYPES`** (src/include/ui_inter.h), named from the exe's own name table (0x5918f8, a `char *`
  array with INVALID first; its owner isn't decompiled yet). It joins "UI_MODULE_ROUND_INTRO" "UI_MODULE_COMPETITION_INTRO" into one
  string: reproduce the missing comma. The enum moved no BSS (full match.py identical, Dec 2026).
- **Game UI screens** (`\fr3\source\ui\ui_scrns\*.c`) follow FR2's screen files: `initialise_ui_X_screens`, `get_ui_X_screen`
  and static notify/highlighted/select functions (prefix them, e.g. `race_end_select_function`). ui_scrns.h declares every screen's
  initialiser and getter (still `func_` until its file is done: rename them there), ui_inter.h/ui_outpt.h the game flow side.
  A callee that pushes a register before calling on takes it as a parameter (func_4b80c0's fourth, ECX).
- **A jump table from 0 whose case 0 goes to the default's error block**: `case 0: default:` written *last* (strings stay in
  source order). Two parameters with swapped registers: an argument equal to a global after `if (obj == global)` may be `obj`
  (ui_ropt.c `func_4a3da0(screen, obj, ...)`; searchsrc.py found it in one combination run).

- **The instruction scheduler breaks ties by instruction age** (OW `inssched.c` `ScheduleIns`: stall cost, height, stallable, then
  the higher `ins->id` goes lower). When only the order of independent instructions differs (an `fmul` before or after the next
  conversion's store), change the order the source creates them: 3denvset.c's light colours matched only as
  `c.r = colour.r; ... c.a = colour.a; c.r *= intensity; ...` (conversions first, multiplies after), not `c.r = colour.r * intensity`.

- **`mov reg,[float global]; cmp reg,[float]; jg`** is an integer compare written in the source: `*(int *)&fog < *(int *)&zero`
  against float globals (fog.c, 0x5828d4 = 0.0f, 0x5828dc = 255.0f), with `return 0;` not `0.0f`.
- **`mov al,[b]; and eax,0xff` per byte of a colour, ORed with shifts:** Direct3D's `D3DCOLOR_ARGB(a, r, g, b)` with its `& 0xff`s.
- Direct3D here is **version 9** (device `GetDeviceCaps` 0x1c, `BeginScene` 0xa4, `EndScene` 0xa8, `Clear` 0xac, `SetViewport` 0xbc;
  texture `GetSurfaceLevel` 0x48; buffer `Unlock` 0x30). Graphics files declare the slots they use locally (d3d.c, textscrn.c).

- **A dead store can break a register tie.** When `cgtrace.py --solve` asks for "one more of N" (or of -1), try assigning an existing
  local something it never uses again (textscrn.c `managed = format;`, d3d.c `result = (long)device;`); new unused locals didn't
  work. **Compare `__LINE__`s of twin functions**: one more line between two errors in one twin marked where it went.
- **searchsrc.py ignores relocation targets**: a 0 found by reordering stores can still have swapped targets. Settle store orders
  with match.py afterwards (fog.c: 12 permutations, one with 0 wrong).
- A table found as separate globals in one file (`textsys_state_0..12`) and indexed in another is one array; its name decides its
  BSS place (texture_formats).

- **Watcom splits a variable into one slot per def-use web.** line16.c's Bresenham kept |dy| in four slots: `ady = dy;` at the
  top of each dx branch and `ndy = -dy;` in each dy<0 branch (function-scope locals), not a single `dy = -dy`. Which `if` branch
  is written first decided the whole block order (128 orderings searched with a generator, ref/line16/gen.py).
- A parameter move (`mov esi, edx`) that the original makes late, just before a call deep in the first block, was a local copy:
  `unsigned short pixel = colour;` used instead of the parameter.
- `a->x = a->y = 0;` (chained) instead of two stores changed the registers of code after a later call (d3dvert.c, 10 -> 5).
- 8-byte struct assignment and `memcpy` always become `movsd` through ESI/EDI here; two member copies get a hard EAX scratch
  before register allocation (`cgtrace --ir` shows `MOV key => eax`), so no temp live across them can have EAX.

- **A clamped local is assigned back to itself first**: `tuning = CLAMP(tuning, 0, 1); catchup = tuning;` against `catchup = CLAMP(tuning, ...)`
  gives the same instructions but other stack slots (cr_init.c). `cgtrace.py --solve` asking for "one more temp" meant this, and FR2's
  `player_count` local before it.
- **`mov [x],0` can be a float member set to `0.0f`**: as an int it gave the same instruction but moved an earlier, independent store
  (ui_carob.c, after 10,000 store orders had failed). Try the type of unknown members before store orders.
- **Slots of a clamp that no declaration order gives:** the macro's argument is an expression (`CLAMP((speed - 7.0f) / 75.0f, 0, 1)`), which
  the compiler keeps in a temp of its own, not in a local (bh_race.c, after 20,000 variants with a local had failed).
- **A loop's store registers off by one:** give the base, index and value their own locals together (textlist.c `merge_texture_lists`:
  `texture`, `palettes`, `index`); one or two of them did nothing. A buffer declared at function scope instead of inside the loop swaps
  the loop's induction registers (uigraphc.c), and `char *camera_name = raw->name;` before a call moved the scratch rover (ca_load.c).
- **`test eax,eax; jne; xor eax,eax; ret` after a call** (a zero the compiler knows already) is `if (f()) { ...whole body... } return 0;`; the early
  `if (!f()) return 0;` drops the `xor` (ui_cmpin.c, ui_rndin.c, sc_endfc.c).
- **Same code, but a temp in ECX instead of EBX:** the allocator reuses a register already given (`GiveBestReg`), so the order of allocation shows.
  A pixel width declared `float` instead of `int` moved three later divisors (ui_rndin.c). Splitting the locals between the function's and
  the `if`'s scope then fixed the last slots, where permuting one scope alone had stopped at 10.
- **`x / 45.0f` gives `fmul dword [1/45]`; `x * (1.0f / 45.0f)` gives a qword constant** (dt_effct.c). There a table call's result had to go
  through a local (`ENTITY *session = fn[type][list](...);`) before `active = 0;` to get the original's registers.
- `fontsys.h` is on a BSS block edge for ui_rndin.c: a prototype more in it needs one of that file's externs moved below its globals.
- **TIR names can be checked by hash order:** colour.c's 26 `sys_col_*` colours all fell on their addresses once the block edge was right
  (`debug.h` and `safestr.h` included). Rank candidates for a missing name by hash; colour.h moves app3d.c's BSS, so that file has externs.
- Long runs of independent constant stores: compare the *targets* (relocations) in order and move whole groups; adjacent groups swap far
  registers. Two equal-looking globals in the wrong order (bonus.c's lights) only need names whose hashes ascend.
- **One value kept in two registers (`mov ebx,eax; mov edi,eax`) where the original has one:** `if (a) { ...; if (f() == x) return; } g(v);` was
  `if (a) { ...; if (f() != x) g(v); } else g(v);`, the call in both branches (dt_tv.c). cgtrace asked for "one more temp", which wasn't it.
- Tests of an id whose branches lead to the same place are an error check with its body compiled out: `if (!OBJECT_3D_ID_VALID(id)) { }`.
  The `!` matters: without it the compiler drops one test more (dt_tv.c).
- `fld st(0); fmul [x]; fstp st(1)`: a value through its own float local (`alpha = c.a; alpha *= fade;`), then an int local for the store (3dskid.c).
- **ECX clobbered but not pushed, the third parameter in EBX:** a fourth, unused parameter (ui_sbar.c, 224 differing instructions to 23).
- `return &a[n++];` keeps a scaled index; `n++; return &a[n - 1];` gives `lea ecx,[eax+1]; shl eax,2` (anysound.c).
- Two compiler temps (`type * 4`) in each other's slots: move the loop counter and a pointer from the block to function scope, together
  (anysound.c, twice). Check that a searched variant still does the same thing: a 1-instruction "best" had `loop` counted twice.
- **objdis.py and searchsrc.py don't compare jump targets**, and `0 wrong` only counts relocations: a file is done when match.py says OK for
  *every* function. anysound.c's `if (p) { ...; return p; } return NULL;` differed from `return p;` at the end by one jump byte only.
- `debug.h` is on a BSS block edge for net.c, soundsys.c, event.c and vibrate.c: one more prototype in it breaks 22 functions.

- **A pointer chain tested and used in a register other than EAX** (`if (a->b->c->shape) y = a->b->c->shape->h;`) wants a
  block-scoped local per test: `{ SHAPE *shape = a->b->c->shape; if (shape) y = shape->h; }` (phy_cons.c, 23 -> 0 after the
  scratch rover, store orders and redundant stores had all failed). A function-scope local or none didn't do it.
- An address computed before an unrelated load (`lea edx,[car+0x44]` ahead of `car->interpolant`) is a pointer local assigned
  first (`position = &car->viewpoint.position;`, FR2's register local `pos`; ob_updt.c). The original's own code can have
  copy-paste slips: phy_cons.c tests `body_a`'s shape twice.
- **match.py on one file rewrites docs/symbols.csv with that file's symbols only**: run the full `python tools/match.py`
  before every commit (tidylocals.py runs single-file compiles too).

- **A savings tie between a parameter and a call result** (hscore.c `set_random_highscore_car`, ESI/EBX swapped, cgtrace: equal savings)
  broke with the random number in a block-scoped local, `random = (seed >> 16) & 0x7fff; random %= n;`. `&highscores[car_group]` written
  out at each use (no `table` local) fixed a spilled parameter in the same file: a repeated expression raises the base's savings.

- **`imul` or shifts is an accident of heap addresses** (Dec 21 2026): in a loop, constants are hoisted into temps (OW `cachecon.c`), and
  `MulToShiftAdd` (`multiply.c`, 0x6947f0ec in wccd386.dll) then tests the *temp's* `const_type`, which is the low byte of its own address.
  00 gives shifts, anything else `imul`. This is the "imul/shift edge" above: path length, headers and earlier functions move the address.
  `python tools/mulwatch.py <file>` prints the addresses. Get everything else right first, then sweep headers. searchsrc.py compiles
  at another path length, so its count for such a function can be wrong both ways. Under a debugger set `_NO_DEBUG_HEAP=1`, or addresses differ.
  **On Windows the same file can come out both ways** (Dec 26 2026): the compiler's heap has two layouts, the rare one in about 4-6% of the runs. In
  ui_track.c the temp's address ended in 38 in one and in 00 in the other, so 22 functions "broke" now and then. Run mulwatch.py some 100 times to see
  both addresses; an include that moves both away from 00 fixes it (`gf_funcs.h`, which also replaced an extern). No other file did it in 75 compiles each.
- **A local reused for a second value:** `int word = id / 32; id -= word * 32; x[word] |= 1 << id;` matched three functions of reward.c
  where a separate `bit` had failed in 1,000 variants; `strength = expr; strength = CLAMP(strength);` one in vibrate.c.
- **Operand order of comparisons sets the scratch register rover:** all of a file's tests written the same way round (`goal->a == a`) fixed
  check_goals and find_next_goal, where a mixture was 22 and 12 instructions off.
- `xor ecx, eax` after `cmp eax, imm; jne` is `x = 0` (the compiler knows both are equal): look for a variable cleared before the loop.
- `int a; ... a = 0;` after two calls instead of `int a = 0;` in the declaration moved registers through all of load_objectives. `reward = add(...);
  f(goal, level, reward, 0);` pushes the 0 after the inner call, the nested call before it.
- Take a table's real name before searching: a stand-in changes the number of symbols, and with it the order of stack slots.

- **An integer copy in ECX where ours uses EDX** (`mov ecx,[x]; mov [slot],ecx`): EDX is already taken by a value the source reads first and the
  scheduler loads later (gh_updt.c: `playback_index = ...` written before the timer). `mov eax,[eax+4]` right after a call reads the call's result.
- A minimum or clamp stored back into one of its operands (`a = MIN(a, b); x = a / 255.0f;`) moves the ternary's temp (gh_updt.c, the last 6 bytes).
- A constant loaded once and shared (`fld [0.5]; fmul st(1)` ...) is `t.x = a.x - b.x; ... t.x *= 0.5f; ...`, not `(a.x - b.x) * 0.5f`.
- searchsrc.py reporting 9999 for "unchanged" means the file around the function doesn't compile in a batch: static prototypes, or mixed CRLF/LF.

- **A test's value in a register that nothing else uses** (`mov edx,[eax+0x18]; test edx,edx; jne` to a call with only EAX set) is the
  call's second argument: `if (x->texture) f(0, x->texture);` (streak.c).
- **Many frame slots that ours lacks, or a block that splits elsewhere:** the source writes a shared expression out each time instead of
  naming it (streak.c: six vertices, each `centre.x + side.x * width + stretch.x * length`; 74 differing instructions to 7).

- **`mov ecx,[x]; test ecx,ecx` in a scratch register that later stores skip** is the rover testing a field written directly (`if (!car->x)`);
  a local for it is given EAX and shifts every scratch register after it (seconds.c, 33 differing instructions to 0). In gf_extrn.c the
  same instructions needed the local: try both, they are one edit apart.
- **Only slots wrong in a function with ten or more locals:** search scope (function, block, branch) and declaration order together, 10,000 random
  ones, then climb from the best with 1-3 changes a step (seconds.c `draw_seconds_out_icons`: 52, 13, 9, 0). The twin in drivskil.c took one climb.
- Float terms that each have an unused slot are named locals (`gate_time = n * a; ... return (time - gate_time - fifth_gate_time) * tuning;`).

- **A register saved but never used** (EBX pushed, no other trace) can come from a block the compiler dropped late: a `switch` on a local that is
  always 0 (`xor eax,eax; jmp [eax+table]`) whose unreachable `default:` holds the error macro (EBX is its third argument). The error's strings
  stay in the object's constants: read what lies in front of its floats, that also gave the file its name (dispanim.c).
- `mov eax,[float]; mov [esp],eax` for a float argument is a float local (`float time = frame_time; f(time);`), `push [mem]` the global itself.
- A run of `int x1, y1, x2, y2` and `float t, width, height` in the wrong slots: try the natural grouped order first, before random ones.
- A clear or an assignment before a block of reads may have been written after it: raceline.c's `on_line = 0;` (a zero kept in a register).
- **A zero register shared by early stores and a later loop variable** (3dobjvis.c `get_object_3d_outcode`): the loop's variables are initialised
  *before* the matrix setup, not next to the loop (44 differing instructions to 12). Reversed operands of the first of several `a + b < limit` tests, or
  an `xor` one instruction early: every sum goes through one shared `value` local (FR2's), then the declaration order fixes the slots.
- Two globals in swapped BSS order: try FR2's and TIR's names, they can differ (`visibility_view_vp` / `visibility_view_matrix`), and rank both by hash.

- **A guard's spelling can move blocks in a loop further down:** `if (!line[0]) continue;` in front of the rest of the body instead of `if (line[0]) { ... }`
  put the call of a matching command in line (trackpt.c, 52 differing instructions to 12, after 60 shapes of the loop itself had failed). Then a pointer copy
  less (`f(line, buffer)`, not `text = buffer; f(line, text)`) fixed the slots.
- **Two loops with the same counter: give the second its own variable** (trackpt.c `create_track_particle_emitters`, 33 to 0, together with the nested `if`).
- `mov [x],0; or [x],0xffffffff` is an object id's four bit fields set one by one (0xff, 0xf, 0xf, 0xffff).
- `NOSLOTS=1 searchsrc.py ...` counts every `[ebp-x]` as equal (structure first, slots later); `TOP=n` prints more than 20 variants. A function whose callees are
  `static` prototypes gives 9999 in a batch: drop the `static`s while searching.

- **A constant for the next call loaded early, in the middle of a run of stores, marks a block edge** (the 75-instruction limit). `source = f(0, 0, 0); copy(layout, source);`
  instead of the nested call shifted the count by the right amount (hudpos.c, 6 to 0). Tables of constants: generate the source from the disassembly's store order.

- **A list walk whose "end of list" block comes last** is `while (p) { if (z >= p->z) { insert; return; } else if (p->succ) p = p->succ; else { append; return; } }`: the block that
  returns first in the source, with the test inverted (3dobjbuf.c, 57 to 0 in one search over whole shapes). `if (list->head) list->head->pred = x;` right after
  `x->succ = list->head;` took a second register (ECX) that `if (x->succ)` didn't.

- **`fld1; fld [x]; fadd st(n); fstp st(n)` with 8 bytes of frame nothing uses** is a `double` constant: `x += 1.0;`, not `1.0f` (drafting.c).
- A value read through its own local before the arithmetic (`drafting = control->x - 0.25f; strength = drafting / 0.75f;`) is the "one more temp" cgtrace asks for when only a clamp's
  ternary slots are swapped (drafting.c, 6 to 0). The order of the constants in CONST says which of two independent statements was written first.
- **The order in which parameters are stored at entry** (pool, data, filename, width, data again) tells a parameter from its copy: the first store is the parameter's own home, the late one the local.

- **A loop counter that is gone from the original (only the scaled `sub eax, 4` is left)** but kept as an extra `dec` in ours: start the index from
  another local (`int last = f() - 1; for (i = last; i >= 0; i--)`; gf_main.c, 12 to 0). `mov edx,[x]; push edx` next to a `push [mem]` is an int argument between floats.

- **A constant store in the wrong scratch register plus a push too many** can be the branch order: `if (x >= -0.01 && x <= 0.01f) { ... } else y = 0.0f;`, not the zero first
  (overtake.c, together with a local for a call's argument). Slots of two clamps swapped: `float delta = game_delta_time; x -= delta;`, a block-scoped local in each.

- **Decide offline whether any declaration order can work** (clip.c `interpolate_clip_vertex`, 18 locals, minutes instead of days): the list cgtemps.py reads before
  the sort ends with the named locals in *reverse declaration order* (one entry per web), and `shell_sort` depends only on the sizes. Enumerate which local sits at which
  place, keep the layouts whose order gives the original's slots, then compile only those declaration orders. **Validate the model on a compiled variant first**: a wrong one also
  says "no solution". An 8-byte slot in the wrong half of an unused pair is the order of the statements that create the `double` temps.
- Two float stores to one struct coming out swapped (`fxch; fstp j; fstp i`), with every spelling failing: a `volatile` write of the second (clip.c). Variables of one class in
  two symbol blocks: the group that lies *behind* is declared in a header (clip.h).

- **Long runs of constant stores** (ui_init.c's 41 colour bytes): fix the order inside a group (`r, g, b, a`), then climb over the order of the groups, comparing the *targets* of the stores, not
  only the bytes. BSS names by hash: FR2's names go where their hash says, ours fill the gaps.
- After a file is done, `python tools/useheader.py <its header> <its path's end>` swaps the other files' externs for the include and reverts those it breaks.

- **`mov edx, ecx` right before a call, after `cmp ecx, 2; je; cmp ecx, 3; je; cmp ecx, 1; jne`** (ca_init.c `store_camera_group`): `if (group == 2) f(p, 2); else if (group == 3) f(p, 3); else if ...`.
  The compiler knows the register holds the constant and merges the calls; `f(p, group)` under one `||` used EDX from the start.
- `ent_data.h` must not include another header (ob_updt.c is on the edge). A file that flips to `imul`/shifts after a header change: `python tools/incsweep.py <file>` finds a harmless
  include in a second. BSS moved by a header change: move the file's last extern below its globals (vibrate.c).

- `fld st(0); fdiv [y]; ...; fxch; fstp st(2)`: a float local divided in place (`width /= screen_width; return width * (...);`, ui_calib.c), not one expression. `fdiv [10.0]` where `/ 10.0f`
  gives `fmul`: the divisor is a local constant (`float steps = 10.0f;`).
- FR2's names of a file's statics can be ranked against the BSS order before writing it (ui_calib.c: six of seven arrays at once).

- Slots of a run of MIN/MAX temps in another order: cgtrace asked for "one more temp", which was the last call's sum in its own local, declared after x, y, z (`index = first + count - 2; f(index, ...)`,
  tyremark.c, in both twins). Big arrays in another BSS block: define the ones that come last above the externs.

- **A parameter in EAX stored to a slot at entry and loaded back once for two stores** (`mov [ebp-4],eax ... mov edx,[ebp-4]`) is copied as a float: `x.colour = *(float *)&colour;` (lines3d.c, 25 to 0).
- The `random()` macro written inside both branches of an `if` gives one calculation in front of the test, with the seed's store left in each branch (speedstr.c, 64 to 0). `(1.0f / magnitude)` written at
  each use instead of an `inverse` local fixed the FPU order there. Unused-slot locals (`unsigned char r, g, b`) count in declaration order searches too.

- **objdis.py can't see a wrong block order when the `case` bodies are twins** (they differ only in a constant). Read the order from the jump table in front of the function and
  allow only the `case` orders that give it: trackupt.c had 43 with 0 differences, 7 of them right.
- **Seven hoisted loop products in each other's slots** (trackupt.c, 1,699 bytes): spellings and dead statements did nothing; which loops share a counter, and which locals sit at function,
  loop or block scope, did. Blind sampling stopped at 8 differing instructions; a climb over (counter sharing, scope moves, declaration order, `case` order) that keeps 100 different
  shapes, started again from the best of four seeds, reached 0. A loop's register swapped with the next one's: give it its own counter.
- `searchsrc.py` with `RANGE=<from>-<to>` scores one part of a long function; solve each part, then the slots of the whole.

- **Two values left in each other's slots after thousands of declaration orders** (ui_instr.c, 1,118 bytes): one temp too many. Reusing an earlier pointer for a later object (`title` for the menu's
  title too) gave 0 at once; search random orders *together with* shapes that drop or add a local. `NOSLOTS=1` first: separate `UI_OBJECT *` locals and a `graphic` local fixed the registers.
- UI screens: `push [ebp-x]` with the value just stored there is a float local for the argument; a local in a block with the code that uses it (ui_keybd.c `x_size`) moved the last slots.
- **A float result stored in a byte** (`fistp; mov al`) can have an `(int)` cast in the source: no other code, but the shared int temp changes slots (ui_high.c, 19 to 0). `x != x` is a macro given the same value
  twice. A `jne` past the end of a function whose recorded size ends in `ret` means its last block is missing from functions.csv.

- **The Direct3D globals at 0x5b36f4 are one struct** (device +0, pixel shader support flags +0x54 and +0x58; pshader.c). A separate `extern` for a global that is really a
  struct member adds an entry to the allocator's queue, and the ties fall the other way: cgtrace's "without data_x (0, line 0)" means exactly this. Try it in the open graphics cases.
- Search scripts must cut a variant's code at the original's instruction count: the padding behind a function changes with its neighbours and was counted as wrong instructions (spark.c, 97% of the right variants thrown away).
- NVIDIA's sample DXT decoder is undxtc.c almost line by line; a parameter's home stored late is a local copy of it (`image = (unsigned long)pixels;`).

- **The build path's length decides 26 functions** (reward.c, ob_ents.c, ss_dt.c; the `imul`/shift edge). Since Dec 23 2026 `match.py` handles it: the compiler always sees `<drive>:\fr3-re`
  (`_build_root`, a `subst` drive with a junction), wherever the checkout is. The length was found by testing, the original's path isn't known. Tools that start wcc386 themselves must pass
  paths through `match.win`.
- **A count reloaded after every store to the array behind it** (`mov ecx,[n]` before each of three member stores, `inc [n]` at the end) is one struct
  `{ int n; T x[N]; }` (trackini.c, twice). The BSS size class showed it too: count and array apart fell in the wrong classes.
- Symbols split over two BSS blocks: move the `extern` group within the header until the edge falls right (trackdb.h, second place tried), after the hashes fit.

- **`fld st(0)` copies later dropped by `fstp st(n)` in a run of float steps, and frame slots nothing uses:** every step is its own statement on the same variable
  (`x = packed; x /= 2047.0f; x *= 2.0 * PI; x += -PI;`), and a call's result has a local first (`angle = atan2(..); x = angle - -PI;`). `fadd [-PI]` is `+= -PI`
  (a range's minimum), not `-= PI`. The order of the doubles in CONST tells which steps were grouped by variable (matrix.c, pack/unpack_matrix_rotation).
- `fstp [t]; fadd [t]; fstp [t]` for each term is a float array built with `+=` (`t[0] = a; t[0] += b;`), not separate locals (matrix.c, vector times matrix).
- Tools that start several match.py at once set `NO_CSV=1` (useheader.py), or their writes cut docs/functions.csv short (it lost 3000 rows once: restore it from git).

- **Integer loads in the middle of a run of FPU statements** (ca_updt.c's spring): the plain float copies (`stiffness = x->a; damp = x->b; time = t;`) are written *before* the arithmetic;
  the scheduler moves them down. With them after it, every declaration order stayed at 12 differing instructions.
- Only `st(n)` numbers differ in a run of `fmul st(n)`: count the FPU stack by hand, ours multiplies by another value (ca_updt.c's shake, 18 instructions, 20,000 spellings of the wrong formula).
- A comparison of two locals that decides nothing is a clamp whose result is never used (`current_time = CLAMP(current_time, 0.0f, time_length);`).

- **Slots: read which parameter home is stored first.** psdread.c advances its file parameter and keeps the start in a local, not the other way round; that alone made the declaration search
  converge (16 to 4). Then two loads in swapped registers were `&data[i]` instead of `data + i`.
- A byte loaded and stored through a scratch register the original doesn't take from the rover: the copy goes through a local (`unsigned char pixel_data = *p++; *ptr = pixel_data;`), and
  `mov dl,[p]; movsx edx,dl` is a `signed char` local copied to an int. Separate channel loops had their own counters (psdread.c, 11 to 0).
- `cwde` after every call of a function that sign-extends already: its callers saw a prototype returning `short` (iff.h).
- **A vertex copy loop whose array pointer sits in a stack slot while ours keeps it in a register** (textpix.c, all four polygon drawers): one of the float copies is an integer copy
  (`*(int *)&destination->x = *(int *)&vertex->x;`); any one of them gives the original's registers.
- `mov eax,2; ret` repeated between merged cases, with one shared `return 0` at the end: every `case` has its own `return` (textpix.c, 22 to 0).
- **A parameter loaded into a register at entry although it's first used far below** is assigned to later (`alpha <<= 24; ... alpha = (alpha & mask) >> shift;`). `mov esi,eax; imul ebx,esi` against
  `imul ebx,eax`: the call's result is multiplied directly (`offset = y * f(texture);`), without a `pitch` local. Twin branches had different spellings: climb over one spelling per branch.

- **A value kept in ECX until a later call that doesn't seem to need it is that call's fourth parameter** (3ddraw.c `draw_3d_object`: `solid_object`, 65 to 26 differing
  instructions). Look at the callee first: it stores ECX without having set it.
- `mov eax,[id]; call f; mov edx,esi; mov ebx,[x]; call g`: the inner call's result has its own local (`db = f(id); g(db, a, b);`); nested, EBX is loaded before the inner call.
- **Equal pointer sums that come out as `mov edx,[x]; add edx,esi` in one place and `mov eax,[x]; lea edx,[eax+esi]` in another are ties** (3ddraw.c, four places in one function): write each as
  `p = base; p += n;` or `&base[n]` until each is right alone, then change the number of locals (a named copy of a field or an address, somewhere unrelated) to get them all at once.
- Climb with the declaration order, the scope and a list of spellings per statement together (seconds for functions of 200 to 300 instructions), and look at the best result's differences after each round.
- `edge` tests of three triangle sides share one set of variables; a counter kept apart for a second loop (`wheel_loop`) took a 761-instruction function from 22 to 0 (modeldbg.c).

- **A header change can break a finished file**: trackutl.c's additions to `trackdb.h` took db_track.c's `initialise_track_surface_types` from OK to 89%, its bit fields and list types repaired it. Compare
  the full run with the last one before every commit; a finished function lost there is a regression to fix first.
- **`else` or `!`:** with a big and a small branch, try both orders of the *whole* `if` before anything else; trackscn.c went from 72 to 18 differing instructions after thousands of loop spellings had done nothing.
- `NOSLOTS=<n>` (hex) for searchsrc.py ignores only the slots from `[ebp - n]` on, so the near slots can be scored without the arrays behind them.
- A loop whose counter is gone and whose bound is scaled: the count in a local before `if (n) for (...)`. A test placed out of line in front of and behind a body is a flag local (`int draw = 0; if (a) draw = 1; else if (!b) draw = 1;
  if (draw)`). A zero made by `mov ebx,edx; xor ebx,edx`: the clears are written after the constant stores (trackscn.c).
- **A parameter copied into two registers at entry** is a callback's `void *ptr` with a typed local; an int-to-float temp in the wrong slot is a call's float result in its own local (gp_misc.c).
- Two float slots swapped where no declaration order matters: `= 0.0f` in the declaration and the sum in two statements (ui_disp.c).
- Five unused frame slots were float locals behind two guards in a row (`if (!x) return NULL;`); an unused `TEXTURE **address = &texture;` broke a savings tie (trackutl.c).
- A missing `default:` can turn off strength reduction in the whole function; `do { ...; if (i >= length) break; } while (width < MAX);` puts the second test out of line; after `if (obj == button[1] && ...)` the call may use `obj` (ui_ctrls.c).
- The divisor's first value loaded before the dividend's: the divisor has its own local, one per axis. Scattered float slots next to x/y/z/w arithmetic can be one VECTOR whose address is never taken. A climb stuck on two swapped slots: a
  new seed without a start list solved it in 33 seconds (mounting.c).

- **A pointer in EDI whose `lea` sits right before its first use, where ours has EDX:** the source assigns it before earlier calls that take EDX (the scheduler moves a `lea` or a store
  down past calls). Moving `network_control = &raw->network_control;` above three calls took cr_creat.c's `update_car_network_data` from 59 to 14 and put every slot right.
- `mov edx,eax; ...; mov edx,[edx]`: the parameter's member is read last, after the reads through the other locals. `f(position)` written with four member copies, not a struct copy, when there is no `movsd`.
- objdis.py's 0 for one function can hide a longer *earlier* one: look for the function that match.py lists first as wrong. `cmp x,2; jae; cmp x,1; jne` was `if (x < 2 && x == 1)`, no `switch`.
- **A search that sets a variable twice or reads it uninitialised scores well:** tie statements that belong together into one spelling, and read the best variant before using it.
- A new type in `ent_data.h` broke four files (vibrate.c, bonus.c, ob_ents.c among them): types only one file uses stay in that file, the header gets a `char x[N]`.

- **A test in memory (`cmp [x], 0`) and a zero in ECX instead of `mov eax,[x]; test eax,eax`** was a `volatile` flag set by another thread (d3dwrap.c `create_d3d_index_buffer`,
  12 differing instructions to 0; a struct member alone gave 2). A device pointer kept in a slot over a division (`mov ecx,[device]; mov eax,[ecx]; ... idiv; push`): the division is written inside the
  call's arguments, without a local for it.

- **A value stored as 16 bits that ours reloads from its slot first** (`mov [slot],eax; mov eax,[slot]; mov [edi],ax`) is an `unsigned short` local; as `unsigned int` every spelling
  of the store kept the extra load (textuser.c `install_rgb_image`, 1 to 0, after 10,000 variants with the wrong type).
- **A tie that jumps between "one register wrong, slots right" and "registers right, two slots swapped"** (textuser.c `install_one_bit_alpha_image`): first collect variants with 0 under `NOSLOTS=1`, then
  climb on `200 * (difference without slots) + difference`, moving declarations between function, branch and row scope as well as within a block. Order alone, or either score alone, stopped at 1 and at 8. A dead `y = 0;` early in
  the function was part of it. Twins need not have the same scopes: the colour functions declare `pixels` and `pitch` per branch, the alpha ones for the whole function.
- **"N wrong" with every function OK** can be the jump table in front of a function: equal `case` groups with their labels exchanged (3dobjtex.c). Slots that no declaration order gives (offline
  model): reuse an existing local for a later value instead of a new one, it makes the temp that is missing.

- **3dcamera.c's curves are Maya's own code** (`animEngine`: `ag_zeroin2`, `polyZeroes`, `engineBezierCreate`, FR2's names): written from that structure, 19 of 22 functions matched after three rounds. The constants are
  `float` (`1.0f`), and comparisons use `(float)fabs(x)`; a plain `fabs(x)` or a `double` constant (`m > 0.0`) shows as `fld [x]; fld y; fcompp` instead of `fcomp [y]`.
- `fld [2.0]; fld x; fmul st(1)` with the 2.0 used again after a call is `float r = 2.0f * (float)atan(a / (2.0f * x)); return r;`. Two hoisted loop constants in each other's slots: the order of the plain locals (`machtol` after `r`).
- **A climb stuck on one swapped slot pair for tens of thousands of compiles is in the wrong scopes** (tracklin.c `initialise_track_racing_line`, 2,086 bytes). Restarting it from 4,000 random scope assignments
  (counters and the interpolant shared at function scope, the vectors of the second loop in one block) and scoring by *the number of variables in a wrong slot*, not by differing instructions, reached one pair
  again in ten minutes, in other scopes; the offline slot model then gave the exact declaration order for 14 of the 110 best shapes, and five of those compiled to 0.
- **Swapped operands of an `add` or `test` are the allocator's doing** (OW `386table.c`, `V_SWAP_GOOD`: the operands change places when the first has its register before the second), so they are savings ties. Force orders
  inside the compiler first (`cgtrace.Target.compile` with `('conflicts', pass, from, to)` edits, 800 orders in a minute): an `add` that no order fixes, or a `test`, has its operands the other way round *in the source*. Then, with that
  source form, look offline (`cgtemps.shell_sort` on `Function.created`) for the place where one more temp gives all the ties at once, and write the local that belongs there. parteff.c went from 45,000 failed variants to 0 in ten minutes.
- One function of the wrong length makes match.py count every later one as wrong: parteff.c said 1/26 with 24 of them right.

- **Slots wrong, instructions right: don't climb, invert.** When every variable has its own slot, two locals of the same class (equal savings, and often more) simply swap slots when their declarations
  swap. So put the *other* locals (pointers, counters) at random places, compile, read which declaration gives which slot, permute the variables so that each gets its original slot, compile again.
  trackqd.c `is_position_in_quadtree_triangle`: 500,000 variants of climbing stopped at one swapped pair, this gave 52 solutions in 45 seconds (2,000 compiles).
- **The list behind equal savings and stack slots is sorted by the number of references** (OW `dataflo.c` `RoughSortTemps`: every operand and result, weighted by loop depth, before register allocation).
  A variable in the wrong place there needs more or fewer references in the source: `centre.x = a + b; ... centre.x *= 0.5f;` instead of `centre.x = (a + b) * 0.5f;` gives the same code but put
  trackscn.c's `centre` in front of the counter (9 slots, after 26,000 variants of everything else). A tie between two clamped ranges broke with the unclamped values in locals of their own
  (`xmin_index = x_index - distance; xmin = CLAMP(xmin_index, ...);`, all four in x, z order).
- **Logical orders first** (x y z w, r g b a, min before max, x before z): the statements of all these solutions were in that order. Shuffle whole groups before single lines.
- **A block boundary with no branch: the 75-instruction limit has two halves.** `BlkTooBig` cuts a block at the first statement after 75 instructions, and `BlockTrim` (OW `blktrim.c`) joins two
  blocks again when together they have 75 or fewer. A store that comes out one place too early or late near the end of a long block is a boundary: count with `cgtrace.py --ir` (snow.c).
- **A zero or a `push` in the wrong scratch register is one memory operation more or less before it.** 3dconstr.c `construct_3d_object_using_memory`: `memory_ptr += size;` instead of
  `(char *)ptr + size`, FR2's `livery_id` local and the first sum split in two (`size = sizeof(X); size += ...`), all three together, after 60,000 variants of one at a time.
- Search scripts: a `typedef` in front of a variant is defined again by every copy in the batch and makes them all fail; put it at the top of the file. Always print how many variants didn't compile.
- **An unused frame slot plus wrong slots: give the first operand its own local** (ui_drrat.c `drrat_next_stage_time_function`: `start = f(); percentage = start + points;` took 28 differing instructions to 0
  after 5,000 orders without it). An unused *declaration* gets no slot, a float that only passes through the FPU does. Print the slot layouts of all variants instead of a score: which values share a slot says which locals are at function scope.
- **BSS names of a whole new file: search them by hash** (ui_drrat.c, 21 globals). Lists of plausible names per variable, one pattern for each min/mid/max group, and a chain of ascending hashes; the ones that
  don't fit go first into the earlier block, and moving the last externs below the globals puts the block edge there.
- **A block that sits behind the later cases of a `switch` (the second half of an `||`, an `else`): its `case` was written after them**, right before `default:` (ui_ntcre.c, two functions: the `ALTER_SETTINGS`
  case last, 22 and 10 differing instructions to 0 and 8). `lea eax,[ecx+0x20]; mov edx,[eax+0x4c]` for a list element's data is `(T *)((unsigned int)element + sizeof(LINKED_LIST_ELEMENT))`, `element + 1` folds it.
- In `if (obj == button)` the body used `obj`, not `button`, although the code loads the global again (ui_ntcre.c, the last 5 instructions; twin of the ui_ropt.c lesson).
- **An index kept next to the loop counter in its own register plus a scaled copy** (`mov edi,1; mov esi,4`, stepped inside an `if`; ui_ntlob.c) is a second counter, `if (line < N) y[line++] = ...;`, not
  `y[i + 1]`. Two loops with a different bound each: the second bound has its own local (`number`, not `count` again).
- **Two clamps in one function with only stack slots wrong** (ui_audio.c, the volume steps; 50,000 variants with `CLAMP` had failed): write the clamp out, `if (x < 0) new = 0; else { value = x; limited = value > MAX ? MAX : value; new = limited; }`,
  with named locals for some of the three values in each block. Same instructions, and the declaration order then reaches every slot layout: 15,000 random ones gave 0 for both functions in a minute.
- **The first string of a function in the wrong place in CONST although the code is right:** swap the first two `case`s in the source (ui_pccon.c, `DIK_ESCAPE` second). The code stays the same, the strings are created in source order.
- **A block boundary a few instructions off, with a dead call result stored just before it** (ui_wheel.c `set_wheel_slider_arrows`): an error check with its body compiled out (`if (!icons) { }`) near the top starts
  a new block, and the 75-instruction count begins there. Putting an empty `if` after each of the first statements in turn finds the place in one run. The last two slots were `x *= 1.0f / screen_width;` written at each use, no scale locals.
- `mov ebx,[edx]; mov ecx,edx; cmp ebx,3` (the parameter copied only after its first use): the typed copy is declared inside `if (arg)`. A whole epilogue right behind a test (`jne; pop...; ret`) was `if (value) { ... }` around the
  rest of the branch, not `if (!value) return;` (ui_wheel.c). A chain `if (a == x) r = 1; else if (b == x) r = 1; else if ...` keeps the result in EAX where `||` doesn't.
- **A global loaded once at the top, stored back once and loaded again at the end although nothing reads it** (`mov ecx,[x] ... mov [y],ecx; mov [x],ecx; ... call; mov ecx,[x]; pop ecx`)
  is the global itself used everywhere, without a local: the compiler keeps it in a register and reloads it after the calls (ui_cmpsl.c, 65 differing instructions to 2). `jmp [table]` with
  the whole range listed means the source lists every `case`, also those that do the same as `default`. Two equal cases written separately merged with a block of another `switch`, merged labels didn't.
- `cond ? a : b` on two structs passed by value: a pointer local (`RGB_COLOUR *line_colour = cond ? &a : &b;`) evaluates the condition before the arguments are pushed (ui_cmpsl.c). A call as an `&&` operand
  whose value is loaded before the next call: a nested `if` with a block-scoped local (`if (a()) { int id = b()->id; if (c() == id && ...) ... else X; } else X;`).

- **A local with an initial value that every `case` sets again** (ui_chall.c, `direction = 1;`): writing it in each case although the declaration has it already took 55 differing instructions to 11, declaration order the rest.
- `mov dword [x],1` where ours loads the 1 into a register and stores it after the next load: the scheduler moved the load between the two halves. A `volatile` write of that one store fixed it (ui_chall.c, as in clip.c);
  declaring the variable itself `volatile` broke six other functions.

- **The first difference between two twins or loops can be the order of one comparison** (ui_car.c): `car->car_group_type == car_group` instead of `car_group == car->car_group_type` was the last fix in two functions, and the
  third had it the other way round. Flip each `==` before anything else.
- **One of a loop's floats in a far slot while its neighbours are right:** it lives in one block in ours and in two in the original (block-local temps get their slots elsewhere). An empty `if (x) { }` at each place between its
  statements finds the split in one run; with the right statement form (`x = (float)floor(f()) + 5.0f;`) it took the initialiser of ui_car.c from 42 to 0.
- An `id` used in an `if` before a loop and again inside it was one variable at function scope (ui_car.c `show_cars`, 4 to 0; its `add edx, 0x20` before a call is `(T *)((unsigned int)element + sizeof(LINKED_LIST_ELEMENT))`).
- **A value that every `case` reads into a variable** (ui_rcres.c, `best_lap`): one function-scope variable (FR2's) gives one slot per use web, 415 differing instructions to 6 where block locals per case had failed.
  `lea edx,[i*4]` computed in front of an `if` is a table lookup written in both branches (`if (a) f(t[i]); else if (b && c) f(t[i]);`). The register of a `switch`'s `cmp` changed with a local moved into its block.
- **Two registers wrong at the end of one branch can come from its twin branch** (ui_rewrd.c): `graphic_positions = ...;` directly after `graphic_sizes = ...;` in the *else* branch fixed the scratch register in the `if` branch.
  Move every single line of both branches to every place in one run (200 variants) before trying dead stores.
- A constant argument loaded again and again in another register order: the same four constants as a colour struct (`colour.r = 0xff; ...`) at the top of the function (ui_rewrd.c). A load after a store where ours swaps them: the
  local whose address was passed is read as `volatile`. `if (!a && !b && !c) { ... } return 1;` against early returns decides whether the 1 is loaded again.

- **Object 311 (ui_track.c, ui_troph.c):** a statement both branches end in was written once after the `if`/`else` (4c4df0); a `switch` on a field tested just before
  uses the field both times, no local (4c7be0, 23 to 0 without slots); `x = f(); x -= c;` in two statements moves the 75-instruction block edge (4c7750); a pointer to the element
  (`link_ptr = &icons[i];`) read in one branch only gives an address computed before the test (4c6b40, 57 to 3 without slots).

- **Pairs of temps that share slots across `if` branches** (vector.c `get_2d_plane_plane_intersection`): `float temp[2];` at function scope, not `temp1` and `temp2`, and the registers then came right with a dead
  `inv = 0.0f` at the top. Two scalars had failed in every order.
- `xor edx,edx` one instruction early in an id built from a 16-bit field: `((int)x->texture & 0xffff) << 16`, the cast is what was missing (trackele.c).
- `count = 1 + count;` stays where it is written, `count++` is pushed down past the next call. A value computed first (`dy = ...`), other statements, then `*height = y1 - dy;` gives the separate `fld`.
- Before a slot search, get 0 under `NOSLOTS=1`, and score registers as well as slots: a slot-only score drifts into swapped registers.

- **Only stack slots wrong: try FR2's exact declaration order first** (`ref/fr2`; the `param x:r1` lines are locals too), together with both orders of the `if` branches. It solved
  `huft_build` (open since the start; its locals are grouped by type, and `z` is an `int`) and matrix.c's `convert_matrix_to_quaternion`, after tens of thousands of other variants.
- **The body of an `if` that the compiler drops still counts** (bh_game.c, vector.c): only its compare is left in the exe, but the variables in it get more references, which moves their
  slots, and stores nothing else reads stay. An `x87` compare or a `test` without a jump behind it is the trace. A plain dead assignment does neither.
- `closeness = CLAMP(ratio, 0.0f, 1.0f); strength = 1.0f - closeness;` and `factor = a / b; factor = MAX(0.5f, factor);`, each clamp through its own statement, with the locals split between
  function and block scope, fixed bh_game.c's `update_boost_desire`.
- A slot that no instruction reads or writes belongs at the *end* of the wanted order when it has no references; `cgtrace.py`'s wanted order can put it in the middle (vector.c).
- **A search that scores with `[ebp-x]` masked accepts a variable overwritten before it's read** (vector.c, 0 differences without slots): check that a "dead" statement is dead.
- **Many slots wrong and no spelling moves them** (gd_funcs.c `add_game_data_to_save_list`, 243 temps, 12 slots unchanged over some 11,000 variants): the order comes from OW
  `RoughSortTemps`, which runs up to three times in a row. Log the real lists instead of guessing them: break at `SortList` (0x69483a64 in wccd386.dll: EAX list, EDX link offset, EBX compare
  function; 0x69483a99: EDX the sorted list; `RoughSortTemps` compares with 0x6947390c). Keys: constant (flag 0x100 at name+0x2a), no conflict node, -savings. Run `shell_sort` for each pass and ask which
  single entry added or left out gives the original's slots, and *where in the list*. Next to the first named local it meant one more named local: `size = f() * N; g(x, size, i);` instead of the nested expression.
- `mov edx,[i]; call f; mov eax,edx; call g`: g takes `i` twice (`g(i, i)`); its first instructions show whether it reads EDX. Unused frame slot plus `lea ecx,[eax+1]`: both the float
  quotient and `next = i + 1` are named locals (gd_funcs.c).
- **What a dropped `if` body reads matters** (bh_game.c `follow_car_ahead`): reading an array at `vertex` in it fixed the slots, assignments of constants had stopped at one pair. The sort by references runs
  again after each round of dead code removal, so a slot model needs every pass; many spellings give the same variable list, solve each list once.
- **A value loaded once per FPU block (`fld [time]; fld a; fmul st(1)`) in a run of vector statements** (model.c `integrate_car_model`): a block boundary in the middle, found by putting an empty `if (x) { }` in front of each
  statement in turn; about 40 spellings of the value itself had done nothing.
- `fstp [t]; ...; fstp [t]` for two different quotients: one variable reused (`t_value = a / x; ...; t_value = a / y;`).
- **A climb over declaration order stuck at 2-4 wrong slots: one more named local, then the order** (model.c, four functions in minutes): a ratio or factor in its own local, a clamp stored in a local before it goes
  through the pointer (`float rpm = CLAMP(*p, a, b); *p = rpm;`), or FR2's local that seems unused (`gear_resistance`). Sample these spellings together with random orders.

- **model.c, Dec 24 2026:** a clamp's two temps swapped: the outer `?:` as `if`/`else` into a local. A second loop over the same array: from 4 to 9, not `4 + loop`. `CAR_STATE *car = CAR_STATE_PTR(i); x = car->setup;`
  gives `add eax, imm` where the one-line form gives `lea`. One `skid_value` for two calls (FR2's list has one local, not two) fixed the car/counter register tie.
- **The reciprocal of a divisor kept on the FPU stack** (`fstp [slot]; fdiv [slot]`, 3djoint.c): only the divisor is a local, `1.0f / determinant` is written at each use. Twins need not share declaration order or scope.
- **Look at the BSS order of a file's globals before searching its functions** (model.c): `match.py`'s "_BSS of this file at ..." lines give each one's address. A sequence that mixes sizes is a struct, and that alone fixed
  two instructions of update_super_start. Test such a change on every function at once, and climb again on those that got worse before judging it.

- **3dsubobj.c, Dec 24 2026:** a dead store to a struct member right before the real one (`p.w = point.w; p.w = 1.0f;`) emits nothing but adds one entry to the slot list; it fixed six ternary slots. Walking up a hierarchy: a separate
  pointer per level, with `this_scene` set before the loop and again at its end. Edges of BSS symbol blocks: scan the declaration's position and the set of includes together.
- **Stack slots one or two references short** (model.c's differential): *two* statements without effect on the same variable after its last use (`x = y;` twice, `x *= 1.0f;`) gave 0 where every single one had failed.
- **competit.c, Dec 24 2026:** two loops with only EBX/EDI and EBX/ECX swapped: *one* function-scope `int position`, set in both loops, fixed every register (the opposite of giving each loop its own counter, so try both). `lea edx,[eax+1]`
  where ours has `inc edx`: the struct pointer has its own local (`track = ...; f(setup, track->name);`). A second argument loaded before the inner call (`f(g(...), x[index].y)`): `g`'s result goes through a local first.
- **Dead statements lose their references before the last sort** (model.c's clutch: `force` had 8, 8, 6, then 4). Print the key of *every* pass; when the last one is short, the source needs a real use: `force = a * b; force *= 10.0f;` for `x = a * b; force = x * 10.0f;`.
  If that swaps registers, search for the tie alone (slots masked) and fit the slots of all versions that pass.
- **Check a slot model on our own compiles before searching with it** (random declaration orders, predicted against compiled). Two rules it had wrong: an 8-byte or struct variable is also listed as its 4-byte parts, and in some functions only the whole
  entry decides its slot; named locals used in a single block, with the lowest ids, come just before the constants. Only compiler temps share slots across blocks. `mov eax,[global]` looks equal once addresses are masked, so a wrong load order shows up as
  two variables that want the same slot.
- **race.c, racing.c, relay.c, vector.c, Dec 24 2026:** spills around a store that 130,000 spellings didn't move: ours called a getter once more than the original (`session = get_session_entity();` passed on). Compare the *calls* first.
  `sound = raw->sound; if (!sound) { raw->sound = start(); raw->sound = update(raw->sound, ...); } else raw->sound = update(sound, ...);` gives the jump into a shared call. `mov edx,ecx` right after loading a struct pointer: a second typed local (`car = raw;`).
  `table[i] = f(); if (table[i]) { x = table[i]; ...` fixed a register that a local in between didn't. An array member tested as a pointer (`if (setup && setup->track_name && ...)`) gives a doubled `je`. Pack/unpack functions: search the statement order
  (min/max assignments, `/=` and `*=`) together with the declaration order; order alone stopped at 4 and 13. A file boundary on a 16-byte edge is hidden in file-map.md: object 498 is racing.c and relay.c (from 0x4f44d0).
- **Three old cases solved in 20 minutes, Dec 24 2026:** float temps that the original spills to *consecutive* slots in x, y, z, w order are a local array or struct (slerp.c). Two registers swapped in an inner loop: look at which other loops share its counter,
  even far above it (tga.c, after 144 spellings of the loop itself). Only slots wrong: run `autotool.py` first, even when the notes say that no declaration order works.

- **Compiler temps can't be ordered, named locals can** (Dec 24 2026): with only slots wrong, write each `MIN`/`MAX`/`CLAMP`/`?:` through a named local (`ref/model-search/limits.py`; `NAMES=1` does it for any intermediate value).
  It solved model_clutch_system after days of declaration orders. `= 0` in the declaration of a variable that every path sets again also adds an entry to the list without code (unlock.c), but such a match is weak evidence.
- `if (!x) { ...; return; }` against `if (x) ... else ...`: try it *together with* the declaration order; either alone had failed (ui_ntgli.c). Start every climb from the best version, not from random ones (replay.c).
- A file that matches alone but not in the full run calls something by a placeholder name another file has named since (mb_intrp.c, `car_states`).

- **Vector macros are one statement** (leaves.c, Dec 24 2026): the compiler cuts a block at the first *statement* after 75 instructions. When the original cuts exactly after 4 or 8 components, each
  vector step was a macro written with commas (`((v).x += .., (v).y += .., ...)`): 187 differing instructions to 1. Worth trying on snow.c, spark.c and model.c.
- **Only the order of stores is wrong: run `tools/climb/tie.py` first.** If an empty `if` at one place gives 0, a block ends there: count the instructions per line in `cgtrace.py --ir` and find natural code with a few more or
  fewer. A constant in a named local (`drift = 0.9f;`) adds one and no code (leaves.c, solved in two runs after 5,000 blind variants).
- A second `imul`/`add` on the random seed with no use of the first value is a random number drawn and thrown away. A last `jmp` to the wrong place: the loop after an `if`/`else` belongs inside the `if`.
- **Whole new files, Dec 24 2026** (gameloop.c, gf_manag.c, appnet.c, controls.c, ui_funcs.c, 3dobjid.c, d3dstate.c): `python tools/allsyms.py`, then `python tools/cdis.py <address> <number of functions>`
  gives a short disassembly with names, strings and floats to write a file from; written straight from it with FR2's names, 70 to 90% of the functions have no differences on the first compile. `tools/bssnames.py` finds global names whose
  hashes ascend. What the rest needed, in the order worth trying:
  - `==` with its operands the other way round (`value == table[i]` against `table[i] == value`): the most common fix in d3dstate.c.
  - A parameter copied into a local first (`int zbuffer_value = zbuffer;`) when the original moves a parameter register at entry (`mov ebx, edx; mov ecx, eax`) or spills the other one of two parameters.
  - `Y *p = &table[i];` inside the `if` when the original has `mov ecx, table; add ecx, edi` after testing `[edi+table]`.
  - One loop of a run of equal loops with a counter of its own (3dobjid.c `initialise_3d_objects_info`): the registers of two *other* loops changed.
  - A float that needs an unused slot: `p = f(); x = p * width;`. A spilled int and its float copies in one shared slot are compiler temps: write `(float)width` each time, no local.
  - `y = a; y += (b - c) * s;` with the product in its own local gave the original's `faddp` where one expression didn't.
  - A jump table or an initialised struct (`{ 0xff, 0xf, 0xf, 0xffff }`) in front of the first function belongs to the object: a hidden boundary.
  - `if` with a call in both branches, `return` written in each `case`, `int type = x->type; switch (type)`.
  - `CLAMP(x, -1.0f, 1.0f)` compares with a qword -1 although the literal is a float; the upper limit as `if`/`else` into a named local fixed its slots (controls.c).
  - An address calculated from the whole index chain in every iteration means it is written out there (`array[profile][player][index].bindings[i]`), not through a pointer kept before the loop.
- After a file is done, rename its functions in all callers by address *before* the full run, and look for a guessed name that now belongs to another function (`get_object_3d_sub_object_id_from_name` had been given to 0x43db10,
  which is `get_object_3d_scene_link_type_id_from_name`: five finished functions broke until the callers were renamed too).

- **Whole new files, evening of Dec 24 2026** (camera.c, partemit.c, bh_prcv.c, car.c, 3dobjvb.c, snowdraw.c, leafdraw.c). `python tools/disasm.py <address> n`: n counts functions. New causes, most frequent first:
  - **A call's result nested as an argument is evaluated after the arguments that need no call; through a local it comes first** (3dobjvb.c, 12 calls in one function, 257 differing instructions to 85).
  - `not esi; and esi, 1` stored in a bit field is `x->visible = ~flag;`, not `!flag` (car.c). `x = x >= 0 ? 1 : -1` puts the -1 out of line.
  - The registers the compiler takes in turn (AL, BL, CL) tell the source order of two branches: the branch that has AL, BL was written first, wherever its block is (`if (!a()) ... else ...`, 3dobjvb.c 58 to 0).
  - `break` in every inner `case` and one `return NULL;` at the end, when the error blocks share one tail (3dobjvb.c `get_vertex_element`, 59 to 0); two cases there really do fall through.
  - A loop whose count is loaded once in front: `number_of_objects = x->count;` (car.c). `player <= PLAYER_TWO` against `< NUM_PLAYERS` differ (`cmp 1; jg` / `cmp 2; jge`).
  - **Dead vector components count for the 75-instruction limit** (leafdraw.c): when a block ends too late, look for a `w` (or another struct member) that is calculated and never read.
  - A parameter copied into a local first (d3dstate.c, three functions); `raw = en->data;` assigned again before a call hoists an address (camera.c); a value that ends the preceding loop's
    test again is a second `while`, not an `if` (bh_prcv.c); a `jmp` into a loop's store shows it.
  - A double constant whose last bits are wrong: the file's `PI` can be shorter (3.14159265359 in car.c).
  - `mov eax,[float]; mov [slot],eax; fld [slot]; fabs`: an integer copy into a named float.
  - Strings in front of the first one used, or a `double` 4 bytes off its alignment, mean the file defines tables that only other files read (camera.c).
  - A function with 0 differences in objdis.py can still have two stores to swapped globals: run match.py on the file before the next step (3dobjvb.c, car.c).
- **3dgeobuf.c, 3dshadow.c, Dec 24 2026:** a parameter register missing from the pushes of a function that only passes one argument on means that it takes the others as well and passes them on unchanged (EDX and
  EBX survive the call in between). `if (n >= MAX) return NULL; index = n; a[index].x = ...; n++; return &a[n - 1];` gives absolute addresses in the stores where a pointer local doesn't. A `while (p) { if (...) break; p = p->succ; }`
  puts the step out of line. A second viewport's `result` in its own local fixed the scratch registers. `python tools/bssnames.py` before the first match.py run saves a round.
- **Wrong slots or FPU order around vectors: write the calculation as whole-vector steps before searching orders** (Dec 24 2026, four functions at once). `VECTOR_SUBTRACT(difference, last, first)` in a vector of its own
  (camera.c `func_4d5a50`, 27 to 0), `movement = direction * speed + velocity; position += movement * age;` for all four components (partemit.c, 92 to 0), copy then `*=` (car.c `animate_exhaust_emitter`), `fade = MIN(..); fade *= x; alpha = fade;`
  (leafdraw.c, the missing instruction before a block edge). A full match.py run without the file that names a function shows callers that still use a placeholder.
- **model.c, Dec 26 2026 (12 to 75 of 82):**
  - **A variable used again in a later block.** One local in the wrong *group* of slots (used in several blocks against used in one) although it is written and read in the same places: the compiler sets that flag before `SplitVars` (OW `splitvar.c`)
    splits a variable into its separate uses, and the first piece keeps it. So the source used the same variable for something else further down (`circ` in model_tyre_system). It also moved a slot past `[ebp-0x80]`, which made the function
    16 bytes longer and unblocked 31 functions behind it. Print where each function starts against the original before anything else.
  - **CONST off by 4 from some place on:** a `double` without the padding ours has means that the file's constants start earlier. The strings in front were three name tables of the file's `_DATA` that only car.c reads.
  - **objdis.py's 0 hides wrong constants and wrong calls:** `-1.0` for `-5.0`, `* 0.0001904f` for `/ 5252.0f`, and two calls in swapped order all showed as equal. Read match.py's `data:` line and relocations.
  - The imul/shift edge can't be tested in a scratch folder (its longer path moves the edge). The file up to the function in question is enough, compiled at the real path.
- **Ten whole files in one night, Dec 27 2026** (line.c, circle.c, texfont.c, 3dobjdb.c, 3dclip.c, 3deffect.c, trackld.c, carsound.c, physics.c, phy_coll.c: 193 of 203 functions). Every lesson comes from one to
  three functions; the method for stack slots and the table of solved functions are in docs/matching-guide.md ("Ten new files").
  - **Scopes before orders.** "Instructions right, only slots wrong" was solved at least five times by *where* the locals are declared, after every declaration order had failed: nearly everything once at function scope, also what twin halves
    (16 and 32 bit pixels) share, and only a few in the block that uses them (draw_double_line, draw_pixel_circle, load_font, update_car_sounds, load_track). A slot model that says "impossible" means wrong scopes or a missing local.
  - **FR2's locals in FR2's order and scopes, for the structure too.** 3dobjdb.c's 7,382-byte loader sat at 43 to 64 differing instructions for hours, because four of FR2's locals were missing or merged (a count of its own for the
    camera flashes, `locator_index`, one `scene_id` for two loops). Then a generator of *only natural* variants found 535 exact ones in 100 seconds.
  - **One missing local looks like many unrelated register ties** (ten wrong orders in ten regions, same loader). Force the order inside the compiler (`cgtrace.Target.compile`): if that gives 0, only an entry of the list is missing.
  - `if (x) do { ... } while (x);` and `while (x) { ... }`: same instructions, other registers, because the step's block stands elsewhere and the scratch registers go by block order (phy_coll.c, 20 differing instructions to 0 with all five loops).
  - `while` with the step written at the early exit as well (`sample = sample->next; continue;`): 100 differing instructions to 0 (create_car_sounds).
  - `x = CLAMP(a * b, 0.0f, 1.0f)` and `x = a * b; x = CLAMP(x, ...)`: same instructions, other slots (an unnamed temp against a piece of `x`). With `a / b` the code differs too.
  - A dead `CLAMP` that leaves its compares in the exe is clamped into *itself* and never used; assigned to another variable all of it disappears.
  - `(int)(float)floor(x)`: the cast has no code but adds a temp. `#define PI 3.14159265359f` explains a qword 2*PI in comparisons next to a dword in arithmetic.
  - `fabs` counts as 69 cycles for the scheduler, and loads into EAX wait for it. A value stored and reloaded behind it was three steps on one variable: `x = a - b; x = (float)fabs(x); x *= c;` (calculate_friction).
  - A named float constant and a literal give the same instructions but another sort order (update_physics_pre_stage: one literal for four of FR2's locals). `loop < 2 ? 1 : 2` has one temp less than `(loop >= 2) + 1`.
  - Named *arithmetic* results (`offset = y * 128 + x;`) add an entry to the list of locals, named call results don't. create_font needed five at once; each alone looked useless, so run the full product, not pairs.
  - A register tie on a base pointer: test the member first, take the pointer after (`if (a[i].n) { p = &a[i]; ...`), which gives the base a third reference (initialise_track_light_flares).
  - `last = global_pointer; if (!last) ... else last->next = x;`: a named copy of a global pointer decides ties (3dclip.c, 162 to 0).
  - Integer comparison of floats through a pointer: the pointer's side comes first, `*(int *)x1 < *(int *)&viewport.x1`. Clip points are `struct { float x; float z; }`: an operand with a member offset is evaluated earlier.
  - The strings in CONST tell which branch was written first ("ab" before "wb": create_font).
  - **An open function only needs the right padded length** for the functions behind it to be checked. Look at the whole file's count after each commit: 32 bytes missing in one function made 17 finished ones "wrong".
  - **After merging files written side by side, placeholders and real names clash** (`0x.. is already X, but this code calls it func_..` in a full `match.py -v`): replace the placeholders by whole word everywhere, then run it again.
- **d3dvert.c, line16.c, Dec 27 2026:** one pointer copied between registers for no reason (`mov edx,eax; ...; mov eax,edx`) is a global read again after a block boundary that vanished later: a NULL test the compiler drops, because the pointer
  was just dereferenced (`if (slot) slot->x = 0;`). The test must have a body that rejoins; an empty `if` or `return` did nothing. Use `RANGE=` to find a condition that fixes one part, then combine. put_pixel: `int colour` *and*
  `pixels = (unsigned short *)((char *)pixels + pitch * y);` together, after 2,000 variants of either alone.
- **soundsys.c, soundeff.c, ss_creat.c, obj514.c, Dec 27 2026:** `if (a) { if (b) { ... } else x = 1; } else x = 1;` where `if (a && b) ... else x = 1;` had failed 100,000 times (registers only). A sort's `&base[offset]` and
  `&base[offset - size]` written at every use, no `cur`/`prev` locals: the slots came right at once, after 50,000 orders with them. `if (p) x = 0;` on a pointer that was just used breaks a register tie (try it at each place, but it stays `source uncertain`).
  `if (a <= b)` and `if (!(a > b))` on floats differ. `r = a < b || (...)` into an `unsigned char`, returned as `int`, gives `mov al,1; and eax,0xff`.
- **director.c, ui_load.c, Dec 27 2026:** a clamp out of line (`jl` to `xor edx,edx; jmp back`) with the value in one register and the result in another: `count = x->n; count--; number = count >= 0 ? count : 0;`, the `--` a statement of
  its own, then the declaration order. A `push 0` that ours emits before a call and the original after the last load: one of the globals stored in between is `volatile` (try each global, all 16 combinations take seconds).
- **ui_outpt.c, Dec 27 2026:** an array's address kept in a slot next to a loop that steps a pointer: no `array` local, the output pointer itself is set in the loop (`data_item = &x->a[i]; if (data_item->id == id) index = i;`) and again after it.
- **ui_cmpr.c, Dec 27 2026:** `n = f(); n--;` for `n = f() - 1;` together with a counter of its own for the second loop, written as a plain `for`: 8 differing instructions to 0 (each alone had failed; `count + 1` stays written out in both loops).
- **ui_ntser.c, Dec 27 2026:** a value calculated once in front of a loop can be calculated *inside* it in the source (`y2 = bar_height + 0.558709f;` next to `x2`): the compiler moves it out, and its slot tells (one swapped pair to 0, with
  logical declarations). Look at the twin function in another file first (ui_load.c has the same bar). Colour bytes in plain r, g, b, a order.
- **tool.c, Dec 27 2026:** `int flag = a == b;` gives `and ebx, 0xff`, `(unsigned char)(a == b)` gives `xor ebx, ebx; mov bl, cl`; each choice also moves registers far away. Two good variants that are wrong in *different* cases of a
  `switch`: combine their cases (12 and 12 to 3 to 0, after 200,000 blind ones).
- **trees.c `compress_block`, Dec 27 2026:** FR2's stabs have **line numbers**: the index of a `$LM` label in `.mdebug` is its source line (st 5, `index & 0xfffff`). Compare the gaps between statements with ours:
  extra lines show where the source had something that left no code. There it was one branch, and the test of a trace message without its body (`if (isgraph(lc)) { }`) fixed the slots after 90,000 blind variants.
- **vector.c, Dec 27 2026:** **the members of a `VECTOR` whose address isn't taken get separate slots**, w first, and other variables can lie in between (144 of 181 compiled). Scattered slots are no proof of separate floats,
  and a dead store of `y` or `w` that stays in the exe is proof of a `VECTOR`. Notes that said otherwise had led to a stand-in test. TIR's and FR2's disassembly (line numbers included) showed the step that was missing: the result is
  written back into the vector. With the right shape, six climbs of 45 seconds all reached 0; before it, nothing did.
- **3dsubobj.c, event.c, Dec 27 2026:** every seed of a climb stopping at the same number of displaced slots means the *shape* is wrong: go back to FR2's locals and line numbers and look for a statement ours has merged. There it was
  `radius = sqrt(radius); scene->radius = (float)radius;`: 12 displaced to 0 at once, and twelve invented locals went. A tie in one of several equal loops can come from the top of the function: a pointer's member read through the global
  again (`mouse_control_object[index]->events`) instead of the local. A scorer of your own must give the known count on the unchanged source before its results mean anything.
- **ui_car.c, uiscript.c, Dec 27 2026:** a register tie that 40,000 variants didn't move was the **return type of a callee in our own extern** (`unsigned char` for `int`): the allocator prefers registers it has already given out, and a
  value used only as AL doesn't count as EAX. Compare a file's externs with the definitions before searching. Last slots of a huge function: take FR2's scopes and orders in all blocks at once, then search offline for the smallest edit of the allocator's
  list (delete, insert, move, one or two at a time); it names the statement to change.
- **bh_game.c `func_4eab80`, Dec 27 2026:** **a comparison that is always true (`x >= 0` or `x < 0` on an `unsigned int`) counts as a use of `x` and leaves no code**; the same test on a signed variable leaves a `test`. Try it when a slot model asks for "one
  more use of x". How it was found: (1) change the count of every entry by one in the model with the order left free, until only one answer remains; (2) simulate *both* sorting passes from the declaration order (ids run in declaration order, scope by scope) and solve the
  scopes offline; (3) try dead statements on *that* source, where the right one gives 0 at once. Trying them on a source with the wrong scopes had shown nothing in 100,000 variants.
- **wheeleff.c `emit_wheel_smoke`, Dec 27 2026** (74 differing instructions to 0, after tens of thousands of declaration orders): the frame was 4 bytes short, and several named floats could fill the unused slot
  (velocity scale, half width, alpha strength). Each gives the right frame, only one the right order. What solved it: (1) look for spellings that keep *every instruction* but change the slots (`x = f(); size += x;`, `if (!(0.0f < x)) return;`
  for a nested `if`, a product in its own local), ignoring all that change nothing; (2) climb the declaration order again after each one, scored by frame size and displaced slots; (3) take named floats *out* again: without the
  velocity scale all used slots were right and only the unused one was missing. `if (0.0f >= x) return;` and `if (!(0.0f < x)) return;` give the same code but other slots.
- **streak.c `draw_streaks`, Dec 27 2026** (90 differing instructions to 0; open since Dec 21): **a `VECTOR` used only member by member makes the allocator sort once more** (`SplitConflicts` in OW `regalloc.c`), and the
  float to int temps (`fistp [ebp-0x18]`) then get the last slot instead of the first. As plain floats (`centre_x`, all three vectors, two weren't enough) they were first with every spelling.
  The rest was a slot model with simulated annealing over the declarations. What made it work: (1) **plant a target**: lay the locals out at random, take that as the wanted order and see if the search finds it. When it does in seconds,
  a real shape that stays at 1 is wrong, not unlucky; (2) model **every scope** (function, loop body, `if` block, nested block: each has its own place in the list, between the temps made before and after it);
  (3) the list's length is a cheap filter: one entry more or less was 3 to 6 slots worse; (4) compare a simulated list with the real one field by field before believing it.
- **spark.c `add_sparks`, Dec 28 2026** (12 wrong slots to 0, with plain macro code): the source was the obvious one, `VECTOR_SCALE` three times and once for the offset, two `VECTOR_ADD`s, a scale and `VECTOR_ADD(spark_position, origin, offset);`.
  It stayed hidden behind three mistakes in my own search. (1) **A filter that wants 0 differences in the present declaration order throws the right form away**: position = origin + offset in *one* statement changed the registers of
  `first` and `last` (5 instructions), a tie that the declarations decide. Let ties and shared conversion slots pass, and judge after the declaration search. (2) **Comparing with the slots masked accepts forms that swap two variables**: 601 of 881 "equal" forms
  were wrong, one of them stopped at "one slot left" for hours. Check that every slot of ours maps to exactly one of the original's. (3) A search has to find planted targets *with the original's order of weights*; mine found 1 in 10, and 4 in 10 once it was scored
  by that order too. **A random number of its own for each component is a macro's argument** (`VECTOR_SCALE(offset, up_part, RANDOM_FLOAT() * 0.1f)`): then the statements around it are macros as well, so write the whole function that way first.

- **Linked exe, Dec 28 2026:** the linker lays CONST, CONST2, _DATA and _BSS out object by object, so `python tools/datamap.py [segment]`
  shows gaps (variables nothing reads, or of an unknown owner: one of the two neighbours or an object between them) and overlaps (a wrong owner, struct or `const`) that match.py can't see. Run it after moving a variable: a wrong array size shows only there.
- **DirectX data, Dec 28 2026** (`link/dxguid.c`, `strmiids.c`, `dinput8.c`): Microsoft's static libraries, every id in the original's order, byte for byte equal. They must be linked as *libraries* (build.py makes them with
  wlib): as object files their segment comes before the C library's. `#pragma data_seg("X", "DATA")` gives a segment and class of its own; `-zc -nt=X` puts constant tables in a code segment behind `_TEXT`.
  A data-only file gets its link position from a `// LINK: 0x...` line. `incsweep.py` leaves the include that worked in the file: don't add it again.
- **Initialised data, Dec 28 2026: byte for byte the original's in the linked exe.** The gaps were variables nothing reads: Watcom keeps unused `const` and `static const` variables, so the source has to have them.
  `float_value_zero/one/255` (what fog.c compares with) are maths/constant.c, a data-only file FR2 and TIR have too. An added variable that moves a file's _BSS belongs to a neighbour: try each file of the gap.
- **Uninitialised data, Dec 28 2026: all sections of build/fr3.exe (`AUTO`, `.idata`, `DGROUP`, `.reloc`) are identical to the original's**. build.py also sets the original's link time and takes the icon from `ghidra/fr3.exe`, if it's there:
  then the md5 is the original's. **Every change must keep it so: run `python tools/build.py` as well as match.py before a commit and look for "Identical to the original".** The last ten gaps: a 1-based array was a 0-based one
  (`n++; a[n - 1] = x;`), a colour table indexed by a level that starts at 1, variables in the neighbour's file (a file's `_BSS` starts on 16 bytes: `lock_data` belonged to pixel.c), and variables nothing reads (named by us,
  sizes from the gap). To place one, count with dummy `extern`s how many declarations the block edge needs, then find a real header with that number.
- **Imports, Dec 28 2026:** `.idata` is byte for byte the original's. wlink writes the jump stubs in the reverse order of the `import` lines, and the DLLs follow from that; `WS2_32`, `OLEAUT32` and `DSOUND` are
  imported by ordinal (docs/imports.csv; pefile shows names for the first two, check `import_by_ordinal`). The beta's own linker writes the same exe as the final 11.0c's, apart from the link time.
- **Placing a big group of globals, Dec 28 2026** (3dobject.c, 48 variables): FR2's names give the hash order, and unread FR2 names fill the gaps. Each block of 25 must lie whole inside a run of declarations:
  move externs from above the globals to below them until every address fits. A gap of several unused ints is several variables, not an array (8 and 16 bytes are another size class),
  and an `extern` in a header gives a variable its symbol number there, so it leaves its block.
- **Every file's `_BSS` starts on 16 bytes in the original** (Dec 28 2026). The compiler does that only for a file that has seen a typedef with a `double` or an `__int64` (a struct tag or a
  prototype isn't enough), so `src/include/common.h` is forced into every file (`-fi` in match.py). It has exactly 25 declarations, one symbol block, so no file's order moves. This took the
  linked `_BSS` from 178 places out of step to 20. Nine files changed their includes for it (the imul/shift edge); after changing common.h run the full match.py several times. A shape that
  fixes one file breaks others.
- **The Direct3D globals (0x5b36f0) are one struct, `d3d` in d3d.c** (`d3dinfo.h`, Dec 28 2026). Files that declared its members as separate `extern int`s matched only with dead stores and
  searched declaration orders; with the struct, textuser.c's four image functions, textscrn.c and `func_4145c0` match as plain code, locals in logical order. **A dead store or a random-looking
  declaration order in a finished function can mean a wrong `extern`**: correct the globals first, then try the plainest source again. A scratch test that compares code must mask relocated bytes, the
  addend of a struct member is in them. The size class shows a struct's real size: `application_settings` (0x234) is alone in d3dcaps.c, a file boundary follows it, not three unknown members.
- **Shared structs, Dec 28 2026:** `python tools/sharestruct.py <file> LOCAL=SHARED@header.h ...` replaces a file's partial copy of a struct by the shared one (members mapped by offset). `CAR_ENTITY.car_model` is a
  `CAR_MODEL` (model.h), `physics` a `RIGID_BODY` (physics.h). Watcom accepts the same typedef twice, so a header can declare `typedef struct X_STRUCT X;` in advance: it also keeps the number of declarations, and with it every
  file's `_BSS`. Before searching a function that only "breaks" after a header change, look for `imul` against `shl` in its last differences: one of them moves all the stack slots, and only includes fix it, not declaration orders (hud.c).
  `python tools/headerfix.py <file>` does that search: headers that declare what the file has as `extern` first, the globals' order filtered in scratch compiles, `imul` decided at the real path.

Did not help (for the open cases in docs/nonmatching.md):
- `-ok`, `-oe=N`, `-zm`, `-zc`, `-zp*`, `-ei`, `-ri`, calling-convention and model flags: no effect, or worse.
