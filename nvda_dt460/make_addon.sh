#!/bin/bash
# make_addon.sh NAME "DESCRIPTION" VERSION DLL DIC OUT.nvda-addon
# Packs the NVDA add-on: synthDrivers/NAME.py (from synthdriver.py), and synthDrivers/NAME/ with dectalk.dll,
# the dictionary and dthost.exe (built here from dthost.c with the same llvm-mingw as build_dt460.sh).
set -e; cd "$(dirname "$0")"; HERE=$(pwd)
NAME=$1; DESC=$2; VER=$3; DLL=$4; DIC=$5; OUT=$6
CC=${CC:-$HERE/../toolchain/llvm-mingw-20241119-msvcrt-ubuntu-20.04-x86_64/bin/i686-w64-mingw32-clang}
W=$(mktemp -d); trap 'rm -rf $W' EXIT
mkdir -p $W/synthDrivers/$NAME
$CC -O2 -s -o $W/synthDrivers/$NAME/dthost.exe dthost.c -luser32 -Wl,--no-insert-timestamp
cp "$DLL" $W/synthDrivers/$NAME/dectalk.dll; cp "$DIC" $W/synthDrivers/$NAME/$(basename "$DIC")
sed -e "s/@NAME@/$NAME/" -e "s/@DESCRIPTION@/$DESC/" synthdriver.py > $W/synthDrivers/$NAME.py
cat > $W/manifest.ini <<M
name = $NAME
summary = "$DESC"
version = $VER
description = "$DESC for NVDA. The engine runs in its own 32-bit helper program, so it works with 64-bit NVDA (2026.1 and later) and with 32-bit NVDA."
author = "dgomez42"
url = https://github.com/dgomez42
minimumNVDAVersion = 2023.2.0
lastTestedNVDAVersion = 2026.1.0
M
rm -f "$OUT"; (cd $W && zip -qrX "$OUT" manifest.ini synthDrivers)
echo "made $OUT"
