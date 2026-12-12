#!/bin/bash
# build_dt460.sh - builds DECtalk.dll (32-bit Windows, US English) from this tree.
#
#   ./build_dt460.sh [--rate 11|10] [--nws]
#
#   Canadian DECtalk (canadian branch): DECtalk 4.60 R008 phoneme tables, Canadian text normalization
#   (canada_norm.c: postal codes, provinces, metric units, dates), "zed", Canadian raising, Canadian dictionary
#   (dic_dt460/dtalk_ca.dic, installed as dtalk_us.dic)
#   --rate 10      10 kHz output (default 11 kHz)
#   --nws          the NWS (NOAA weather radio) build: its own timing, pauses and text rules, with the
#                  regular 4.60 intonation (add XDEFS=-DNWS_INTONATION for the original NWS intonation)
#
# Every build has the 4.60 text parser, intonation, timing and transitions; the voices from the DECtalk user
# guide; exact A = 440 Hz singing with smooth glides; the classic (4.41) source tilt, so high sung notes are not
# smoothed; the classic breathiness (BR) and laryngealization (LA) ranges; and the phoneme-entry and crash fixes.
# See README.md. Output: out_dt460/ca[_nws]/<rate> kHz/DECtalk.dll + dtalk_us.dic (dtalk_nws_us.dic for NWS).
#
# Needs Linux x86_64 (or WSL/Docker), curl or wget, tar with xz, sha256sum. Downloads llvm-mingw 20241119
# once into ./toolchain unless CC is set to an llvm-mingw i686-w64-mingw32-clang. The build is reproducible.
set -e
cd "$(dirname "$0")"; HERE=$(pwd)
RATE=11; NWS=
while [ $# -gt 0 ]; do
	case $1 in
	--rate) RATE=$2; shift;;
	--nws) NWS=1;;
	*) echo "unknown argument $1"; exit 1;;
	esac; shift
done
case $RATE in 11|10) ;; *) echo "--rate must be 11 or 10"; exit 1;; esac

PKG=llvm-mingw-20241119-msvcrt-ubuntu-20.04-x86_64
SUM=2f95b908ea8a34710b1432b2d948c188018805348c0cc03904d535ee1b6e768a
if [ -z "$CC" ]; then
	if [ ! -x toolchain/$PKG/bin/i686-w64-mingw32-clang ]; then
		mkdir -p toolchain
		URL=https://github.com/mstorsjo/llvm-mingw/releases/download/20241119/$PKG.tar.xz
		echo "Downloading $URL"
		if command -v curl >/dev/null; then curl -fL --retry 3 -o toolchain/$PKG.tar.xz "$URL"; else wget -O toolchain/$PKG.tar.xz "$URL"; fi
		echo "$SUM  toolchain/$PKG.tar.xz" | sha256sum -c - || { echo "toolchain checksum mismatch"; exit 1; }
		(cd toolchain && tar xJf $PKG.tar.xz && rm -f $PKG.tar.xz)
	fi
	CC=$HERE/toolchain/$PKG/bin/i686-w64-mingw32-clang
fi

NAME=ca${NWS:+_nws}
OUT="$HERE/out_dt460/$NAME/$RATE kHz"; W=$(mktemp -d); trap 'rm -rf "$W"' EXIT
mkdir -p "$OUT" "$W/obj"

# The sources use mixed-case file names and lower-case #includes: build from a lower-case copy.
mkdir -p "$W/src"; cp -r dapi/src/. "$W/src"; cp dectalkf.h "$W/src"
(cd "$W/src" && find . -depth -mindepth 1 | while read -r p; do b=$(basename "$p"); l=$(echo "$b" | tr A-Z a-z)
	[ "$b" = "$l" ] || mv "$p" "$(dirname "$p")/$l"; done)
find "$W/src" -type f \( -name '*.c' -o -name '*.h' -o -name '*.tab' \) -print0 | xargs -0 perl -pi -e 's{^(\s*#\s*include\s*")([^"]+)(")}{$1.lc($2).$3}e; s{\\}{/}g if /^\s*#\s*include/;'

DEFS="-DNDEBUG -DWIN32 -D_WINDOWS -Di386 -DBLD_DECTALK_DLL -DSTATIC_BUILD -DACNA -DENGLISH -DENGLISH_US"
DEFS="$DEFS -DCLASSIC -DDTUSB_LIBGAIN -DHSFIX_WIDE -DSING_STYLE=12 -DGLIDEFIX -DA440CAL=cal_gfix_hc2_$RATE"
[ $RATE = 10 ] && DEFS="$DEFS -DRATE10K"
DEFS="$DEFS -DCANADA"; DIC=dtalk_ca.dic
[ -n "$NWS" ] && DEFS="$DEFS -DNWSNOAA"
DEFS="$DEFS $XDEFS"
CFLAGS="-x c -O2 -w -fcommon -fgnu89-inline -fno-strict-aliasing -fwrapv -ffile-prefix-map=$W/= -D__USE_MINGW_ANSI_STDIO=0 -D_int64=__int64"
CFLAGS="$CFLAGS -Wno-error=int-conversion -Wno-error=implicit-function-declaration -Wno-error=incompatible-pointer-types -Wno-error=incompatible-function-pointer-types -Wno-error=implicit-int -Wno-error=return-type"
INC="-I. -I.. -Iapi -Icmd -Ilts -Iph -Ivtm -Ikernel -Int -Iinclude -Iprotos"

cd "$W/src"
FAIL=0
for f in $(grep -v '^#' "$HERE/sources_dt460.txt"); do
	o="$W/obj/$(echo "$f" | tr '/.' '__').o"
	if ! "$CC" -c $CFLAGS $DEFS $INC "$f" -o "$o" 2>"$o.log"; then echo "compile failed: $f"; head -5 "$o.log"; FAIL=1; fi
done
[ $FAIL = 0 ] || exit 1
grep -v '^;' dectalk460.def > "$W/obj/dectalk.def"
"$CC" -shared -o "$OUT/DECtalk.dll" $(ls "$W"/obj/*.o | LC_ALL=C sort) "$W/obj/dectalk.def" \
	-lwinmm -luser32 -ladvapi32 -lole32 -Wl,--image-base,0x10000000 -Wl,--no-insert-timestamp -Wl,--build-id=none
DN=dtalk_us.dic; [ -n "$NWS" ] && DN=dtalk_nws_us.dic	# the NWS build opens DTALK_NWS_US.DIC
rm -f "$OUT"/*.dic; cp "$HERE/dic_dt460/$DIC" "$OUT/$DN"
echo "built out_dt460/$NAME/$RATE kHz/DECtalk.dll $(sha256sum "$OUT/DECtalk.dll" | cut -c1-16)"
