# zlib 1.1.3, altered

This folder is **not the original zlib**. It's zlib 1.1.3 (July 9th, 1998) by Jean-loup Gailly and Mark Adler, altered to match the copy
that Razorworks modified and compiled into *Ford Racing 3*. Don't use it as a general-purpose zlib, and don't report its bugs to
the zlib authors: the original is at <https://zlib.net>.

Every altered file says so below its copyright notice, and the changed places have a `Razorworks:` or `zlib:` comment. In short:

- `z_stream` is reordered and has no `zalloc`, `zfree` and `opaque`; memory comes from the game engine's pools (`zlib.h`, `zutil.h`, `zutil.c`, `deflate.c`, `inflate.c`);
- `compress()` is removed, `FLUSH_BLOCK_ONLY` is a function instead of a macro;
- a few statements are written differently to compile to the game's exact code;
- `// FUNCTION: 0x...` comments give each function's address in `fr3.exe`.

When you change a file here, keep its copyright notice, and mark the change in the file.

## License

The zlib license, also at the top of [`zlib.h`](zlib.h):

```
  Copyright (C) 1995-1998 Jean-loup Gailly and Mark Adler

  This software is provided 'as-is', without any express or implied
  warranty.  In no event will the authors be held liable for any damages
  arising from the use of this software.

  Permission is granted to anyone to use this software for any purpose,
  including commercial applications, and to alter it and redistribute it
  freely, subject to the following restrictions:

  1. The origin of this software must not be misrepresented; you must not
     claim that you wrote the original software. If you use this software
     in a product, an acknowledgment in the product documentation would be
     appreciated but is not required.
  2. Altered source versions must be plainly marked as such, and must not be
     misrepresented as being the original software.
  3. This notice may not be removed or altered from any source distribution.

  Jean-loup Gailly        Mark Adler
  jloup@gzip.org          madler@alumni.caltech.edu
```
