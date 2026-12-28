# Building Ford Racing 3

This guide takes you from an empty folder to a working `fr3.exe`. Two versions of the game can be built from this repository, and both
come out identical to the original, byte for byte:

| | Czech version | International version |
| --- | --- | --- |
| **Original** | Czech retail DVD, built Dec 20 2004 | English/French/German/Italian/Spanish release and Steam, built Oct 6 2004 |
| **Command** | `.\build.bat` | `.\build.bat --int` |
| **Result** | `build\fr3.exe` | `build\int\fr3.exe` |
| **Your original exe goes to** | `ghidra\fr3.exe` | `ghidra\fr3_int.exe` |
| **Its md5** | `71bfa8232193fa00e275925f6c32566d` | `bc31685b0aced81dc68c23de45036ba6` |

Not sure which one to build? Take the one that matches your copy of the game. If you have it on Steam, that's the international one.
What the versions do differently: [docs/version-differences.md](docs/version-differences.md).

## Before you start

You need:

- **Windows.** The original linker only runs there. (On macOS you can check the source, but not build the game: see [README.md](README.md#macos).)
- **[Python](https://www.python.org/downloads/) 3.10 or newer.** Tick *Add python.exe to PATH* in its installer. No extra packages are needed.
- **[Git for Windows](https://git-scm.com/download/win).** It comes with *Git Bash*, which you need once, in step 2.
- **Your own copy of the game.** The build works without it, but the exe then has no icon, and you need the game's files to play.

## Step 1: Get the source

```bat
git clone https://github.com/bulva2/fr3-re.git
cd fr3-re
```

## Step 2: Get the compiler

The game was made with Watcom C/C++ 11.0c, a compiler from 2002, and only that one gives the same bytes. A script downloads it. Open
**Git Bash** in the folder of the repository (right-click in the folder, *Open Git Bash here*) and run:

```sh
sh tools/get_watcom.sh
```

You do this only once, for both versions. Nothing gets installed on your computer: everything lands in `3rdparty\watcom11c`.

<details>
<summary>What exactly does it download?</summary>

The compiler comes from openwatcom.org. The original was linked with the runtime library of the 11.0c beta of 2001, so the script also gets
that beta (48 MB) from a public Yandex folder. The beta's installer is never run: the script only takes the library out of it, and checks
that its checksum is right.

If you ran the script before December 28, 2026, run it again, or you get the wrong runtime library.
</details>

## Step 3: Copy your original exe (optional)

Make a folder named `ghidra` in the repository and copy the game's `fr3.exe` into it:

- from the Czech version as `ghidra\fr3.exe`
- from the international version as `ghidra\fr3_int.exe` (mind the other name)

You only need the one for the version you build. It's used for two things: the build takes the **icon** from it, because that is the game's
artwork and can't be in the repository, and it tells you whether your exe is **identical**.

## Step 4: Build

Open a terminal in the repository's folder and run one of these:

```bat
.\build.bat
```

```bat
.\build.bat --int
```

The first builds the Czech version, the second the international one. Each compiles everything from scratch and takes well under a minute. At the
end you should see:

```
Compiling 623 files...
Linking...
Identical to the original, md5 71bfa8232193fa00e275925f6c32566d
build\fr3.exe, 1,773,056 bytes, 15 s
```

The two versions don't get in each other's way, so you can build both.

## Step 5: Play

The exe is only the program. The cars, tracks and sounds come from an installed copy of the game:

1. Go to the folder where the game is installed and **keep a copy of its `fr3.exe`**.
2. Copy your new exe there in its place.
3. Start it **as administrator** (right-click, *Run as administrator*). The game needs that to open its registry key.

**Use each exe with its own version of the game.** They look for their fonts in different folders (`FONTS\CZECH` and `FONTS`), and neither
installation has the other's.

## If something goes wrong

| You see | What to do |
| --- | --- |
| `wlink.exe not found: run "sh tools/get_watcom.sh" first` | The compiler is missing: do step 2. |
| `'python' is not recognized`, or the Microsoft Store opens | Python isn't on the `PATH`. Install it again with *Add python.exe to PATH* ticked, then open a new terminal. |
| `No icon: ghidra\fr3.exe is missing.` | Not an error: the exe works, but has no icon. For the icon do step 3. |
| `No icon: ghidra\fr3.exe is another version.` | The exe in `ghidra` isn't the one from the table at the top. Check that you didn't swap the two names. |
| `needs CRLF line endings` | An editor or a script saved a source file with Linux line endings. The compiler counts lines wrongly in those. Save it with CRLF. |
| No line `Identical to the original` | Normal if you changed the code or have no original exe in `ghidra`. Otherwise run step 2 again. |
| The game says `Failed to open software registry key` | Start it as administrator. |

## Changing the code

Edit the files in `src\` and build again. One thing to know: a file that differs between the versions exists **twice**. The international
version uses the copy in `src\int\`, under the same path, and the Czech one never looks there. To change such a file in both versions, change both.

To see which functions still match the original after a change:

```bat
python -m pip install pefile capstone
python tools\match.py
python tools\match.py --int
```

These compare the code function by function and need the original exe from step 3.

## What the build does

`tools\build.py` compiles everything in `src\` with the flags of the original, links it in the original order, sets the original's date and
adds the icon. The three files in `link\` hold data that the original took from Microsoft's DirectX libraries (ids and input formats).
Next to the exe you find `fr3.map`, which lists the address of every function and variable.
