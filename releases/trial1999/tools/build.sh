#!/bin/bash
# releases/trial1999/tools/build.sh OUTDIR [tu.cpp ...]
#
# Build the 1999 trial tree with its own toolchain, link a complete exe, and a
# second image for scoring against ArcturusDx.exe. See releases/trial1999/BUILD.md.
#
# Toolchain (retail Rich header: 64 x Utc12_CPP 8447, CRT 8168, DX7 import libs):
#   CL.EXE 12.00.8168 + MSPDB60.DLL  RTM (SP3 ships no CL.EXE or MSPDB60.DLL)
#   C1.DLL / C1XX.DLL 12.00.8472     SP3 CD enu/vc98/bin
#   C2.DLL 12.00.8447                SP3 CD enu/os/system/msvcep.dll (the installer
#                                    renames it to VC98\Bin\C2.DLL)
#   LINK.EXE 6.00.8447               SP3 CD enu/vc98/bin
#   headers, LIBC/LIBCP/OLDNAMES, Win32 import libs: RTM 8168
#   DirectX 7 SDK include and import libs (/workspace/sdk/dx7)
# The files are copied into OUTDIR/bin and checked against the SHA-1s below; the
# SP3 ones come from msvs6sp3.iso (archive.org item msvs6sp3, SHA-1 b2ca0795...).
#
# Flags: /O2 /GX /GR /ML /W3 /TP, WIN32 _WINDOWS NDEBUG _MBCS DIRECTINPUT_VERSION=0x0700
# ARC_RELEASE_TRIAL1999, and CONV (default /Gd; the 2001+ releases use /Gr, but /Gd
# matches more of the trial, see BUILD.md).
#
# What is compiled (OUTDIR/obj): every releases/trial1999/src/*.cpp; the shared-tus.txt
# files that link as they are (arcexe_*.obj: Jewel's macros, this tree's headers; vfs.cpp
# rsm_camera.cpp and scene_manager.cpp are replaced by the trial's own src/vfs.cpp,
# src/math3d.cpp and src/scene_manager.cpp); and
# link/sdk_standins.cpp (standin_*.obj, NOT original code: stand-ins for the DX7 sample
# framework so the exe links). Failures go to OUTDIR/log/failed.txt, compiler output to
# OUTDIR/log/<obj>.cl.txt. Naming TUs on the command line compiles only those trial TUs.
#
# Two links of the same objects:
#   OUTDIR/real/ArcturusDx.exe   a complete exe, linked like retail (/FIXED, /OPT:REF)
#   OUTDIR/score/ArcturusDx.exe  .reloc kept and nothing dropped, for tools/score.py
# (The exe is never run: the framework stand-ins make it stop at start-up.)
#
# Env: WINEPREFIX  a scratch copy of a VC6 Wine prefix (required; never /workspace/wine-vc6)
#      SP3_ISO_DIR folder holding extract/enu/... from msvs6sp3.iso
#                  (default /workspace/toolsets-sp3-20261127)
#      CONV, CL_EXTRA, NOLINK=1, LINKONLY=1, FORCE=1 (link with /FORCE)
set -uo pipefail
[ $# -ge 1 ] || { sed -n 2,39p "$0"; exit 2; }
OUT=$(realpath -m "$1"); shift
REPO=$(cd "$(dirname "$0")/../../.." && pwd)
: "${WINEPREFIX:?set WINEPREFIX to a scratch prefix copy}"
case "$(realpath -m "$WINEPREFIX")" in /workspace/wine-vc6|/workspace/wine-vc6/*|/workspace/tmp/jewel-shared-tools/*)
  echo "FAILED: refusing shared prefix $WINEPREFIX"; exit 2;; esac
export WINEPREFIX WINEARCH=win32 WINEDEBUG=-all
w(){ echo "Z:$(echo "$1" | tr / '\\')"; }
RTM=/workspace/toolsets/vc6-rtm-8168
RTMW=/workspace/toolsets/vc6-rtm-8168-vc98/VC98     # long-name aliases for the 8.3 headers
SP3=${SP3_ISO_DIR:-/workspace/toolsets-sp3-20261127}/extract/enu
DX7INC=/workspace/sdk/dx7/iso/DXF/include
DX7LIB=/workspace/sdk/dx7/lib
BIN=$OUT/bin; mkdir -p "$BIN" "$OUT/obj" "$OUT/log"
while read -r h src dst; do
  cp "$src" "$BIN/$dst"
  [ "$(sha1sum "$BIN/$dst" | cut -c1-40)" = "$h" ] || { echo "FAILED: toolchain pin $dst ($src)"; exit 1; }
done <<PINS
1ce7fc463e0b85372bf729c420da8f8b0aaec023 $RTM/BIN/CL.EXE CL.EXE
9b4b7d00250effada4ec6b276b5105cacf776b46 $RTM/MSPDB60.DLL MSPDB60.DLL
a9b1adc0e8cbaf8db22c08d824ed4e31ae7e2c5c $SP3/vc98/bin/c1.dll C1.DLL
a01ae99387f9faba063f37a790255cf4dbf7ba1f $SP3/vc98/bin/c1xx.dll C1XX.DLL
8cb2e3fa34c2b5b9bfb52a46ba2218ff86136b61 $SP3/os/system/msvcep.dll C2.DLL
1a3a1b2b18dcd8509305f67f8430f441d627250f $SP3/vc98/bin/link.exe LINK.EXE
fa3c0f07035d814b11f1d461f695d31f8f1568a3 $SP3/vc98/bin/cvtres.exe CVTRES.EXE
63a4fcd64ecea975c1b91de04702c68a9f2a3c7d $WINEPREFIX/drive_c/linknat/msvcrt.dll msvcrt.dll
PINS
INC="$(w $DX7INC);$(w $RTMW/Include);$(w $REPO/releases/trial1999/src);$(w $REPO/src/ArcExe)"
CONV=${CONV:-/Gd}
COMMON="/nologo /c /O2 $CONV /GX /GR /ML /W3 /TP /D WIN32 /D _WINDOWS /D NDEBUG /D _MBCS /D DIRECTINPUT_VERSION=0x0700 ${CL_EXTRA:-}"
# compile DIR FILE PREFIX DEFS
compile() {
  local dir=$1 f=$2 o=$3$(basename "${2%.cpp}") defs=$4 out
  rm -f "$OUT/obj/$o.obj"
  out=$(cd "$dir" && env INCLUDE="$INC" wine "$(w $BIN)\\CL.EXE" $COMMON $defs /FAs /Fa"$(w $OUT/obj)\\$o.asm" /Fo"$(w $OUT/obj)\\$o.obj" "$(w "$dir/$f")" 2>&1 | tr -d '\r')
  printf '%s\n' "$out" > "$OUT/log/$o.cl.txt"
  if [ -f "$OUT/obj/$o.obj" ] && ! grep -q ' error ' <<<"$out"; then
    python3 "$REPO/tools/ArcExe/zero_coff_timedate.py" "$OUT/obj/$o.obj" >/dev/null
    echo "ok   $o"
  else
    rm -f "$OUT/obj/$o.obj"; echo "FAIL $o ($(grep -c ' error ' <<<"$out") errors)"; echo "$o" >> "$OUT/log/failed.txt"
  fi
}
if [ "${LINKONLY:-0}" != 1 ]; then
  : > "$OUT/log/failed.txt"
  SRC=$REPO/releases/trial1999/src
  if [ $# -gt 0 ]; then TUS="$*"; else TUS=$(cd "$SRC" && ls *.cpp); fi
  for f in $TUS; do compile "$SRC" "$(basename "$f")" "" "/D ARC_RELEASE_TRIAL1999"; done
  if [ $# -eq 0 ]; then
    # The shared-tus.txt files that link as they are (nothing in them clashes
    # with the trial's own classes), compiled as Jewel compiles them. The rest
    # of the shared functions are copied into src/shared.cpp.
    # They are copied to OUTDIR/arcexe-src first: a quoted #include looks in the
    # including file's own folder before the include path, so compiled in place
    # they would see src/ArcExe's headers instead of this tree's.
    mkdir -p "$OUT/arcexe-src"
    for f in ccontext.cpp cview.cpp namemap.cpp fieldplayer_util.cpp; do
      cp "$REPO/src/ArcExe/$f" "$OUT/arcexe-src/$f"
      compile "$OUT/arcexe-src" "$f" arcexe_ "/D ARC_RELEASE_TRIAL1999 /D ARC_RELEASE_JEWEL /D ARC_FAMILY_2001"
    done
    # Link stand-ins for the DX7 sample framework (not original code, not scored).
    compile "$REPO/releases/trial1999/link" sdk_standins.cpp standin_ "/D ARC_RELEASE_TRIAL1999"
  fi
fi
[ "${NOLINK:-0}" = 1 ] && exit 0
cd "$OUT"
[ -s log/failed.txt ] && echo "note: some TUs failed; linking what compiled"
link() {  # link NAME OPTS: NAME/ArcturusDx.exe
  mkdir -p "$1"
  { echo "/nologo /subsystem:windows /machine:I386 /incremental:no $2 /map:$1\\ArcturusDx.map /out:$1\\ArcturusDx.exe"
    for o in obj/*.obj; do echo "obj\\$(basename "$o")"; done
    echo "kernel32.lib user32.lib ole32.lib ddraw.lib dxguid.lib dinput.lib dsound.lib winmm.lib"
  } > "$1.rsp"
  rm -f "$1/ArcturusDx.exe"
  LIB="${LIBP_PRE:-}$(w $DX7LIB);$(w $RTMW/Lib)" WINEDLLOVERRIDES=msvcrt=n wine "$(w $BIN)\\LINK.EXE" @"$1.rsp" 2>&1 | tr -d '\r' > "log/link-$1.txt"
  if [ -f "$1/ArcturusDx.exe" ] && ! grep -q 'error LNK' "log/link-$1.txt"; then
    echo "link $1 ok: exe sha1 $(sha1sum "$1/ArcturusDx.exe" | cut -c1-40)"
  else
    echo "link $1 FAILED: $(grep -c 'error LNK' "log/link-$1.txt") errors (log/link-$1.txt)"; return 1
  fi
}
# real: a complete exe as retail is linked (/FIXED, unreferenced code dropped).
# score: the same objects with .reloc kept and nothing dropped, for score.py.
# FORCE=1 adds /FORCE to both (for a tree that does not link yet).
F=; [ "${FORCE:-0}" = 1 ] && F=/force
st=0
link real "/fixed /opt:ref $F" || st=1
link score "/fixed:no /opt:noref $F" || st=1
exit $st
