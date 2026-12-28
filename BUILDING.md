# Building fr3.exe

Windows only. The build uses the source in this repository and the original compiler. Only the icon comes from the original `fr3.exe`,
because it's the game's artwork and not in the repository.

## You need

- **Python 3.10 or newer** on the `PATH` (no extra packages)
- **Watcom C/C++ 11.0c** in `3rdparty/watcom11c`. Run this once in Git Bash:

  ```sh
  sh tools/get_watcom.sh
  ```

  It downloads the compiler from openwatcom.org and, from a public Yandex folder, the 11.0c beta of 2001 (48 MB): the original was
  linked with the beta's runtime library. The beta's installer is only unpacked, never run, and the library's checksum is verified.
  **If you ran the script before December 28, 2026, run it again**, or the exe gets the wrong runtime library.

- For the icon: your own copy of the game's `fr3.exe` (Czech retail version, md5 `71bfa8232193fa00e275925f6c32566d`) as `ghidra/fr3.exe`
  (create the folder).
  Without it the build works too, but the exe has no icon.

## Build

```bat
build.bat
```

It always builds everything from scratch, which takes a few seconds. The result is `build\fr3.exe`; `build\fr3.map` lists the
address of every function and variable.

`python tools/build.py --int` builds the international version of Oct 6 2004 into `build\int\fr3.exe`, with its icon if that game's exe is
in `ghidra/` as `fr3_int.exe`. It isn't identical yet: so far it is mostly the Czech version's code.

## Run

The exe needs the files of an installed copy of the game. Back up the game's own `fr3.exe`, copy `build\fr3.exe` in its place
and start it as administrator.

## What gets built

| | |
| --- | --- |
| `src/` | The decompiled game. |
| `link/dxguid.c`, `link/strmiids.c`, `link/dinput8.c` | The data the original took from Microsoft's libraries of the same names: DirectX's ids and input formats. |

`tools/build.py` compiles these with the original flags and links them in the original order.

## Is it identical to the original?

Yes: with your own `fr3.exe` in `ghidra/`, `build\fr3.exe` is the original byte for byte (md5 `71bfa8232193fa00e275925f6c32566d`), and
the build says so. Without it, everything but the icon is the same.

`python tools/match.py` checks the source against the original function by function; it needs your own `fr3.exe` in `ghidra/` and
the Python packages `pefile` and `capstone`.
