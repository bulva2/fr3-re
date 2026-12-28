<div align="center">

# FR3-RE

**A byte-exact decompilation of *Ford Racing 3* (Razorworks / Empire Interactive, 2004) for Windows.**

C source that, built with the original Watcom C/C++ 11.0c compiler, produces a `fr3.exe` identical to the retail game, byte for byte.

</div>

## Progress

<img src="docs/progress/files.svg" width="100%" alt="Decompilation progress per object file">

Each square is one object file of the original link, in link order. The chart is redrawn by
`tools/progress.py` on every commit.

## Motivation 💗
Ford Racing 3 was the first PC game that I have ever played. I loved it very much and spent more time on it than I should have during my childhood.
I truly believe that everyone involved in the development process did an amazing job, and I encourage you to read the names in the credits of the amazing people who were involved.
I understand that some people might view LLM-assisted decompilation of games negatively to some degree; however, I believe that more people like me should be able to enjoy this gem from their childhood and continue playing this game for years to come on whatever future hardware there's gonna be.
This also makes the modding of the game way easier and helps people understand how the code actually works without having to guess or reverse engineer the game again.

## What "matching" means

A function counts as done only when **all** of these hold:

- its compiled instruction bytes are identical to the original's;
- every relocation (call, global, string, constant) points at the same target as in the original exe;
- the object's initialised data (strings, constants, initialised globals) is identical, in the same order.

Close isn't enough: `tools/match.py` checks each source file against the exe and writes a status for every function
to [`docs/functions.csv`](docs/functions.csv) (`todo` / `matching` / `nonmatching` / `library`).

## Target

| | |
| --- | --- |
| **File** | `fr3.exe`, retail DVD build of **Dec 20 2004** |
| **MD5** | `71bfa8232193fa00e275925f6c32566d` |
| **Compiler** | Watcom C/C++ 11.0c, plain C, `-5r -s -otexanhl+ -of -fp5 -zw -ei` |
| **Engine** | Razorworks *modules5* (shared with *Total Immersion Racing*), zlib 1.1.3 |
| **DRM** | none |

Other known builds and how they differ: [docs/versions.md](docs/versions.md).
How the compiler and each flag were identified: [docs/toolchain.md](docs/toolchain.md).

## Repository layout

| Path | Contents |
| --- | --- |
| [`src/`](src) | Decompiled source. `modules5/` and `zlib/` follow the original tree (from `__FILE__` strings); `unnamed/` holds objects whose file name is unknown. |
| [`docs/file-map.md`](docs/file-map.md) | Every object file of the exe: address range, function count, matching count, original and our source file. |
| [`docs/functions.csv`](docs/functions.csv) | Every function with its status and score. |
| [`docs/symbols.csv`](docs/symbols.csv) | Every symbol address learned so far. |
| [`docs/nonmatching.md`](docs/nonmatching.md) | Open differences and everything already ruled out. |
| [`tools/`](tools) | Matching, disassembly and Ghidra scripts (see below). |

Not committed: the compiler (`3rdparty/`), Ghidra and its project (`tools/ghidra_*`, `ghidra/`), and **any game files**
(`Versions/`). Bring your own copy of the game.

## Setup

1. **Compiler:** `sh tools/get_watcom.sh` fetches Watcom C/C++ 11.0c into `3rdparty/watcom11c`, with the runtime library of its 2001 beta.
2. **Game exe:** copy your `fr3.exe` (MD5 above) to `ghidra/fr3.exe`: `match.py` compares with it, and the build takes the icon from it.
3. **Ghidra (optional, for analysis):** Ghidra 12.2 into `tools/ghidra_12.2_PUBLIC` (JDK 25+) with the GhidraMCP 2.0
   extension, a venv at `tools/.venv-mcp` with GhidraMCP and PyGhidra, then run `tools/ghidra_watcom.py`,
   `tools/ghidra_baseline.py` and `tools/ghidra_fixup.py`.
4. **Progress hook:** `git config core.hooksPath .githooks` redraws the progress images on each commit.

### macOS

Only needed on macOS; nothing changes on Windows and Linux.

No Windows, Wine or virtual machine needed: `tools/wccemu.py` runs the original `wcc386.exe` through Rosetta 2 (with the Xcode command line
tools installed) or, some 30 times slower, in a CPU emulator (Unicorn), and `match.py` uses it by itself. A full run gives the same
`docs/functions.csv` as on Windows. After steps 1 and 2:

```sh
uv venv --python 3.13 tools/.venv
uv pip install --python tools/.venv/bin/python -r tools/requirements.txt
source tools/.venv/bin/activate        # gives the `python` of the commands below
python tools/match.py
```

For analysis with Binary Ninja instead of step 3 (any edition with a Python console): `python tools/binja_export.py` collects the
types, prototypes and names of our sources, then run `tools/binja_import.py` inside Binary Ninja (File > Run Script...). Put a link to
`tools/binja_watcall.py` into its plugins folder, so that it knows Watcom's calling convention after a restart too.

## Building the game

`build.bat` compiles and links everything into `build\fr3.exe`: see [BUILDING.md](BUILDING.md).

## Workflow

```sh
python tools/disasm.py 0x40b010 7                          # original disassembly of 7 functions
python tools/match.py src/unnamed/frametime.c -v           # compile and compare one file
python tools/objdis.py src/unnamed/frametime.c 0x40b1b0    # side-by-side diff of one function
python tools/trysrc.py <file> <addr> "<old>" "<new>"       # score source variants quickly
python tools/searchsrc.py <file> <addr> <toggles.py>       # search random combinations of variants
python tools/match.py                                      # check everything, update docs/functions.csv
python tools/match.py --int                                # the same for the international version (docs/int)
```

`--int` checks the source against the international `fr3.exe` of Oct 6 2004 (md5 `bc31685b0aced81dc68c23de45036ba6`, copied to
`ghidra/fr3_int.exe`), which isn't finished: most functions match, but its own changes aren't in the source yet.

Sources must use CRLF line endings: Watcom 11.0c miscounts `#line` on LF files, which changes `__LINE__` values baked
into the code. The matching lessons collected so far are in [`docs/matching-lessons.md`](docs/matching-lessons.md).

## Legal

This repository contains no original game files or assets, only newly written source and tools, except for
[`src/zlib`](src/zlib): an **altered** version of zlib 1.1.3, Copyright (C) 1995-1998 Jean-loup Gailly and Mark Adler, under the
[zlib license](src/zlib/README.md). You need your own copy of *Ford Racing 3* to use it. *Ford Racing 3* and related names are trademarks of their respective owners; this
project is not affiliated with or endorsed by them.
