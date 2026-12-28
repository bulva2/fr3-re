# Building fr3.exe

Windows only. The build uses only the source in this repository and the original compiler, nothing from the original `fr3.exe`.

## You need

- **Python 3.10 or newer** on the `PATH` (no extra packages)
- **Watcom C/C++ 11.0c** in `3rdparty/watcom11c`. Run this once in Git Bash:

  ```sh
  sh tools/get_watcom.sh
  ```

## Build

```bat
build.bat
```

It always builds everything from scratch, which takes a few seconds. The result is `build\fr3.exe`; `build\fr3.map` lists the
address of every function and variable.

## Run

The exe needs the files of an installed copy of the game. Back up the game's own `fr3.exe`, copy `build\fr3.exe` in its place
and start it as administrator.

## What gets built

| | |
| --- | --- |
| `src/` | The decompiled game. |
| `link/globals.c` | Variables whose original source file isn't known yet. Each one moves to its file in `src/` once that is found. |
| `link/directx.c` | Interface ids and input formats that the original took from Microsoft's DirectX libraries. |

`tools/build.py` compiles these with the original flags and links them in the original order.

## Is it identical to the original?

Not yet. Every function and every file's data match on their own, but the linked exe differs: the variables still in
`link/globals.c` sit at other addresses, the DirectX tables are in another section, the runtime library's modules and the imports
are in another order, and the icon is missing. `python tools/match.py` checks the source against the original function by function; it needs your own `fr3.exe` in `ghidra/` and
the Python packages `pefile` and `capstone`.
