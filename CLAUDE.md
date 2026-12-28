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

## Two versions

- The Czech exe is the default target and must always stay identical. `--int` (`match.py`, `build.py`; or `FR3_VERSION=int`) means the international exe of Oct 6 2004: `ghidra/fr3_int.exe`, tables in `docs/int/`, output in `build/int/`.
- **A file that differs has its own copy in `src/int/`, under the same path**, as plain code: no version blocks anywhere. It takes the place of the normal file for `--int`
  (`match.sources()`), and the Czech build never sees it. A rename or fix in a file that has a copy must be made in both. Changed headers are in `src/int/inc` (not `include`:
  the path must be as long as `src/include`, otherwise reward.c's `imul`s flip).
- **`// FUNCTION:` markers always hold the Czech address**, in `src/int/` too; the `czech` column of `docs/int/functions.csv` translates it. A function that only the international
  exe has is marked `// FUNCTION_INT: 0x<its address there>` (then run versionmap.py).
- `tools/versionmap.py` rebuilds `docs/int/` from the two exes (keeps statuses; run it after changing docs/functions.csv's addresses or sizes).
- `disasm.py`, `objdis.py`, `trysrc.py` and `searchsrc.py` take `--int` too. Addresses given to them and printed by them (RANGE too) are then the
  international exe's, as `match.py --int` prints them; `disasm.py --int` shows the Czech one next to it. The other tools only know the Czech exe.
- **Both linked exes are identical to their originals since Dec 28 2026: keep both so** (`match.py`, `match.py --int`, `build.py`, `build.py --int` before a commit).
- `docs/int/files.csv` (written by `match.py --int`, drawn as `docs/progress/int.svg`) lists the files that differ. `changed` = functions whose
  own code differs. Files that only disagree with a wrong file about a variable's address aren't listed.
- match.py lays a file out from its first function, so one function of another length makes all later ones in the file fail too.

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

## Matching lessons

**All lessons are in docs/matching-lessons.md: grep it for the symptom (`imul`, `BSS`, `slot`, `volatile`, a file name) before working on a function, and add new ones there, not here**
(this file is loaded into every session, keep it under 40,000 characters). The ones that apply to every change:

- **The linked exe is byte for byte the original's; every change must keep it so.** Before a commit run the full `python tools/match.py` *and* `python tools/build.py` ("Identical to the original").
- **match.py on one file rewrites docs/symbols.csv with that file's symbols only**: the full run restores it. A script that needs the original's addresses reads `git show HEAD:docs/symbols.csv`,
  otherwise it compares a file with itself.
- **A header change can break finished files**: every declaration in an included header takes a symbol handle, which moves the order of uninitialised globals (blocks of 25, then a hash of the name) and can flip
  `imul` to shifts. `ent_data.h` must not include other headers. `tools/headerfix.py`, `incsweep.py` and `edgescan.py` repair files, `tools/bssnames.py` finds names.
- **Statics in the wrong order:** count first. Add n dummy `extern`s in front of each group, see which numbers give the layout, then reach that number with prototypes and a real header (3dsubobj.c: seconds, after
  3,842 blind placements).
- **No `extern` of another file's function in a .c file** if a header can declare it. Correct the types of globals and externs before searching spellings: a wrong one shows up as a register or slot tie.
- Take FR2's locals, scopes and declaration order first; write whole-vector steps and macros the way a programmer would; `NOSLOTS=1` first, slots later.
- Unknown names: `func_<address>`, `data_<address>`, `x_table_<address>`. Before committing a new file: `python tools/tidylocals.py <file>`.
- Some sources aren't UTF-8 (winmain.c is latin-1): edit them as bytes.
