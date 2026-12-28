#!/bin/sh
# Fetch Watcom C/C++ 11.0c (Win32 host, 32-bit Windows target) into 3rdparty/watcom11c.
# Source: the openwatcom.org archive of Sybase's final 11.0c release (2002-12-21).
set -e
cd "$(dirname "$0")/.."
B=https://openwatcom.org/ftp/archive/11.0c/zips
D=3rdparty/watcom11c
mkdir -p "$D/_zips"
for z in core_all core_binnt core_binw c_binnt c_binw clib_hdr clib_w32 clib_a32; do
  [ -f "$D/_zips/$z.zip" ] || curl -sfL -o "$D/_zips/$z.zip" "$B/$z.zip"
  unzip -qo "$D/_zips/$z.zip" -d "$D"
done
# The game was linked with the runtime library of the 11.0c beta (September 2001), which openwatcom.org no longer has.
# A copy of its installer is in the public folder https://disk.yandex.ru/d/HuoAf4vA7LzGXg (found through doom2d.org).
# The installer isn't run: clib3r.lib is one deflate stream in it.
P=$(command -v python || command -v python3)
[ -f "$D/_zips/beta.exe" ] || curl -sfL -o "$D/_zips/beta.exe" "$(curl -sf "https://cloud-api.yandex.net/v1/disk/public/resources/download?public_key=https%3A%2F%2Fdisk.yandex.ru%2Fd%2FHuoAf4vA7LzGXg&path=%2Fwatcom-c-11.0c-b1.exe" | sed 's/.*"href":"\([^"]*\)".*/\1/')"
"$P" -I -c 'import sys, zlib, hashlib
lib = zlib.decompress(open(sys.argv[1], "rb").read()[12400006:12599510], -15)
if hashlib.md5(lib).hexdigest() != "7b8b8d6e284437325330f2c3a21fe15b":
    sys.exit("beta.exe: not the clib3r.lib expected")
open(sys.argv[2], "wb").write(lib)' "$D/_zips/beta.exe" "$D/lib386/nt/clib3r.lib"
echo "Watcom 11.0c in $D"
