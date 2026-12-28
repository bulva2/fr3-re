<div align="center">

# FR3-RE

**A byte-exact decompilation of *Ford Racing 3* (Razorworks / Empire Interactive, 2004) for Windows.**

C source that, built with the original Watcom C/C++ 11.0c compiler, produces a `fr3.exe` identical to the Czech retail game, byte for byte.
The international version is in progress.

</div>

## Progress

<img src="docs/progress/files.svg" width="100%" alt="Decompilation progress per object file">

| Version | State |
| --- | --- |
| **Czech**, Dec 20 2004 | Done: all 6,792 game functions match, and the linked exe is identical. |
| **International**, Oct 6 2004 (also on Steam) | Started: it is built from the same source, and most functions already match. What differs between the two isn't in the source yet. |

The chart shows the Czech version. Each square is one object file of the original link, in link order; `tools/progress.py` redraws it
on every commit. A few functions match, but how their source was really written is a guess: [docs/uncertain-matches.md](docs/uncertain-matches.md).

### International version

<img src="docs/progress/int.svg" width="100%" alt="Progress of the files that differ in the international version">

Only the files that differ from the Czech version are listed; all others are right as they are. "To fix" counts the functions whose own code
differs or that the international version doesn't have. The other functions that don't match yet were only moved by one of those, or use a variable or string that sits elsewhere.
A finished file stays in the list. The data is in [`docs/int/files.csv`](docs/int/files.csv), written by `python tools/match.py --int`.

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
to [`docs/functions.csv`](docs/functions.csv), or [`docs/int/functions.csv`](docs/int/functions.csv) for the international version
(`todo` / `matching` / `nonmatching` / `library`).

## Targets

| | Czech (default) | International (`--int`) |
| --- | --- | --- |
| **File** | `fr3.exe` of the Czech retail DVD | `fr3.exe` of the EN/FR/ES/DE/IT release and of Steam |
| **Built** | **Dec 20 2004** | **Oct 6 2004** |
| **MD5** | `71bfa8232193fa00e275925f6c32566d` | `bc31685b0aced81dc68c23de45036ba6` |
| **Copy it to** | `ghidra/fr3.exe` | `ghidra/fr3_int.exe` |
| **DRM** | none | none |

Both come from the same compiler and engine:

| | |
| --- | --- |
| **Compiler** | Watcom C/C++ 11.0c, plain C, `-5r -s -otexanhl+ -of -fp5 -zw -ei` |
| **Engine** | Razorworks *modules5* (*Ford Racing 2* and *Total Immersion Racing* use older versions of it), zlib 1.1.3 |

Other known builds and how they differ: [docs/versions.md](docs/versions.md).
How the compiler and each flag were identified: [docs/toolchain.md](docs/toolchain.md).

## Repository layout

| Path | Contents |
| --- | --- |
| [`src/`](src) | Decompiled source. `modules5/` (the engine), `fr3/source/` (the game) and `zlib/` follow the original tree (from `__FILE__` strings); `unnamed/` holds objects whose file name is unknown. |
| [`link/`](link) | The data the original took from three DirectX libraries. |
| [`docs/file-map.md`](docs/file-map.md) | Every object file of the exe: address range, function count, matching count, original and our source file. |
| [`docs/functions.csv`](docs/functions.csv) | Every function with its status and score. |
| [`docs/symbols.csv`](docs/symbols.csv) | Every symbol address learned so far. |
| [`docs/int/`](docs/int) | The same tables for the international version, with the Czech address of each function. |
| [`docs/matching-guide.md`](docs/matching-guide.md) | How to work on a function that doesn't match, and what solved which kind of difference. |
| [`docs/nonmatching.md`](docs/nonmatching.md) | Notes on the hard functions: what was tried and ruled out. |
| [`tools/`](tools) | Matching, disassembly and Ghidra scripts (see below). |

Not committed: the compiler (`3rdparty/`), Ghidra and its project (`tools/ghidra_*`, `ghidra/`), and **any game files**
(`Versions/`). Bring your own copy of the game.

## Setup

1. **Compiler:** `sh tools/get_watcom.sh` fetches Watcom C/C++ 11.0c into `3rdparty/watcom11c`, with the runtime library of its 2001 beta.
2. **Python** 3.10 or newer, with the packages the tools need: `python -m pip install pefile capstone`.
3. **Game exe:** copy your `fr3.exe` to `ghidra/` under the name given in [Targets](#targets): `match.py` compares with it, and the build
   takes the icon from it. One version is enough to work on that version.
4. **Ghidra (optional, for analysis):** Ghidra 12.2 into `tools/ghidra_12.2_PUBLIC` (JDK 25+) with the GhidraMCP 2.0
   extension, a venv at `tools/.venv-mcp` with GhidraMCP and PyGhidra, then run `tools/ghidra_watcom.py`,
   `tools/ghidra_baseline.py` and `tools/ghidra_fixup.py`.
5. **Progress hook:** `git config core.hooksPath .githooks` redraws the progress chart and `docs/file-map.md` on each commit.

### macOS

Only needed on macOS; nothing changes on Windows and Linux.

No Windows, Wine or virtual machine needed: `tools/wccemu.py` runs the original `wcc386.exe` through Rosetta 2 (with the Xcode command line
tools installed) or, some 30 times slower, in a CPU emulator (Unicorn), and `match.py` uses it by itself. A full run gives the same
`docs/functions.csv` as on Windows. The game can't be linked there, only checked. In place of step 2:

```sh
uv venv --python 3.13 tools/.venv
uv pip install --python tools/.venv/bin/python -r tools/requirements.txt
source tools/.venv/bin/activate        # gives the `python` of the commands below
python tools/match.py
```

For analysis with Binary Ninja instead of step 4 (any edition with a Python console): `python tools/binja_export.py` collects the
types, prototypes and names of our sources, then run `tools/binja_import.py` inside Binary Ninja (File > Run Script...). Put a link to
`tools/binja_watcall.py` into its plugins folder, so that it knows Watcom's calling convention after a restart too.

## Building the game

On Windows, `build.bat` compiles and links everything into `build\fr3.exe`: see [BUILDING.md](BUILDING.md).
`python tools/build.py --int` builds the international version into `build\int\fr3.exe`; it links, but isn't identical yet.

## Workflow

```sh
python tools/disasm.py 0x40b010 7                          # original disassembly of 7 functions
python tools/match.py src/unnamed/frametime.c -v           # compile and compare one file
python tools/objdis.py src/unnamed/frametime.c 0x40b1b0    # side-by-side diff of one function
python tools/trysrc.py <file> <addr> "<old>" "<new>"       # score source variants quickly
python tools/searchsrc.py <file> <addr> <toggles.py>       # search random combinations of variants
python tools/match.py                                      # check everything, update docs/functions.csv
```

With `--int` at the end, each of these works on the international version instead. Addresses are then the international exe's, as
`match.py --int` prints them. The `// FUNCTION:` markers in `src/` always hold the Czech ones; `disasm.py --int` prints both. Code
that differs between the versions goes into `#ifdef FR3_INT` blocks, or, where a file differs a lot, into its own copy in `src/int/`.

Sources must use CRLF line endings: Watcom 11.0c miscounts `#line` on LF files, which changes `__LINE__` values baked
into the code. The matching lessons collected so far are in [`docs/matching-lessons.md`](docs/matching-lessons.md).

## Legal

This repository contains no original game files or assets, only newly written source and tools, except for
[`src/zlib`](src/zlib): an **altered** version of zlib 1.1.3, Copyright (C) 1995-1998 Jean-loup Gailly and Mark Adler, under the
[zlib license](src/zlib/README.md). You need your own copy of *Ford Racing 3* to use it. *Ford Racing 3* and related names are trademarks of their respective owners; this
project is not affiliated with or endorsed by them.
