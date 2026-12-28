# Ford Racing 3 versions

Developer: Razorworks (engine "modules5", shared with *Total Immersion Racing*). Publisher: Empire Interactive, 2004.
Every `fr3.exe` is **plain C** built with **Watcom C/C++ 11.0c** (runtime string "WATCOM C/C++32 Run-Time system ...
1988-2000", WLINK 2.18, sections `AUTO`/`DGROUP`/`.bss`). Helper DLLs (`getkey.dll`, `moviesys.dll`) are MSVC 7.0
(VS.NET 2002, build 9466) and ship with `msvcr70.dll`. The exes keep 230 `__FILE__` paths: [source-files.txt](source-files.txt).

Build date/time comes from the `__DATE__`/`__TIME__` string inside the exe (UK local time); timestamp is the PE header (UTC).

| Version | fr3.exe build | PE timestamp | md5 | DRM |
| --- | --- | --- | --- | --- |
| **Retail DVD, 2006 re-release (target)** | **Dec 20 2004 15:50:31** | 2004-12-20 15:52:53 | `71bfa8232193fa00e275925f6c32566d` | none |
| Multi-language ISO, 2006 re-release | Oct 06 2004 17:35:42 | 2004-10-06 16:38:10 | `bc31685b0aced81dc68c23de45036ba6` | none |
| Steam (files dated Dec 22 2019) | Oct 06 2004 17:35:42 | same file as the ISO | `bc31685b0aced81dc68c23de45036ba6` | none (no Steam stub) |
| EN NoCD | Oct 06 2004 15:56:54 | 2004-10-06 14:59:16 | `a457c9c6a598ebefc17fd6b878b175e8` | originally **SafeDisc** (unwrapped) |
| RU disc, Nov 2004 | unknown (encrypted) | 1996-04-14 (fake) | `b0ebc94edc7295c995790669d5256d7a` | **StarForce 3** |

### Prototypes (other platforms)

| Build | Platform / compiler | Build date | Symbols |
| --- | --- | --- | --- |
| `SLES_527.20` (PAL, VER 1.00) | PS2, MIPS ELF (EE GCC), same `../modules5/...` sources | Aug 19 2004 | none |
| `SLES_527.20` (PAL, VER 1.01, review code) | PS2, as above but a release-style build: the `__FILE__` paths and most error texts are gone | Sep 30 2004 (disc) | none |
| `default.xbe` | Xbox, MSVC 7.1 / XDK 5849, linked as `G:\fr3\fr3.exe` | Oct 27 2004 16:39:41 | none |
| `default.xbe` (review code) | Xbox, MSVC / XDK 5849, LIBCMT, linked as `F:\fr3\fr3.exe` | Oct 1 2004 11:03:51 | none |
| FR2 `fr2.exe` (PC preview) | PC, WLINK 2.18 (`AUTO`/`DGROUP`), so Watcom like FR3 | Jul 22 2003 | none; code and data **encrypted** (`stxt774`/`stxt371` sections, entropy 8.0, 60-day trial; `getkey.dll` only plays WMV movies): useless statically, never run it |

The Oct 1 Xbox build adds ~160 strings retail lacks (Xbox Live, shaders, a few `func (): ...` error texts); it has no
symbols and MSVC code shape, so it only helps naming. The Sep 30 PS2 build helps even less: it has nothing the
Aug 19 one lacks except a few `anims\` paths and a newer Logitech library. No PC exe carries debug info either. Names come from `__FILE__` paths, strings, and the Ford Racing 2 PS2 preview's
debug symbols (see CLAUDE.md).

### Other games on the same engine

| Build | Engine | Symbols |
| --- | --- | --- |
| **Total Immersion Racing**, PS2 E3 demo, `SLES_000.00`, May 19 2002 | `modules3`, game code in `wsc/source` | **full `.mdebug` stabs** (705 files, 4704 function names, 2066 of them not in FR2) and a linker map, `MAIN.MAP` |
| Ford Racing 2, PS2 preview, `SLUS_207.88`, July 2003 | `modules4`, game code in `fr2/source` | full `.mdebug` stabs (5442 function names) |

FR2 is closer to FR3, so its names and types come first. TIR adds two things: real file names (distcc hid FR2's behind
`/tmp/distcc_*/server_N.i`; `tools/fr2names.py` maps them back) and names for code FR2 dropped or renamed.
`Ford Racing 2 Preview July.rar` is the same archive as the one inside `fr-2-preview-jul282003.zip`.

## Differences

- **NoCD vs multi-language ISO**: same code. Only 228 bytes differ (timestamps, build-time string, zeroed import
  hints, the cracker's tag): a separate link of the same source made ~1h40m earlier, the one that was wrapped in
  SafeDisc for the first 2004 release.
- **Steam vs multi-language ISO**: `fr3.exe`, `getkey.dll`, `moviesys.dll`, `msvcr70.dll` byte-identical, so no
  new code. Compared with the target's install it has an `intro_pc.wmv` intro, one `FONTS/` set (no CZECH/RUSSIA
  folders) and different `LANGUAGE/TLATE_*.DAT` and `CONFIG/str_*.dll` files (not compared with the ISO's data).
- **Target vs multi-language ISO**: a newer build (2.5 months later), same file size, entry point moved
  (0x132ea2 -> 0x133122), real code changes, plus updated fonts, videos and language files. The full list: [version-differences.md](version-differences.md).

## Target

The Dec 20 2004 build: the newest code and no DRM. It ships every language, selected at runtime. The Oct 6 2004 build
(international, md5 `bc31685b0aced81dc68c23de45036ba6`, the same file on Steam) is the secondary target: `match.py --int` and `build.py --int`
compare with `ghidra/fr3_int.exe` and use the files in `src/int/` in place of the ones with the same path in `src/`. `python tools/versionmap.py` finds the Czech functions
in it and writes the tables in `docs/int/`. `docs/int/files.csv` lists the files that differ.
Both linked exes are identical to their originals (the international one since Dec 28 2026).

## Running the target (Windows 11)

The game runs on Windows 11 as is, but must run **as administrator**: at startup it opens `HKLM\Software` with
`KEY_ALL_ACCESS` and otherwise stops with `PROJECT:119: Failed to open software registry key`. No registry values are
needed. Saves go to `SAVEDATA/` next to the exe.
