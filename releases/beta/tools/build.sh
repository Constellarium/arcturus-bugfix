#!/bin/bash
# releases/beta/tools/build.sh OUTDIR [tu.cpp ...]
#
# Build the Korean Beta tree (ArcturusDx.exe, linked 2000-02-05) with the 1999
# trial's toolchain, link a complete exe, and a second image for scoring.
# See releases/beta/BUILD.md. Adapted from releases/trial1999/tools/build.sh.
#
# Toolchain (retail Rich header: 67 x Utc12_CPP 8447, CRT 8168, DX7 import libs):
#   CL.EXE 12.00.8168 + MSPDB60.DLL  RTM (SP3 ships no CL.EXE or MSPDB60.DLL)
#   C1.DLL / C1XX.DLL 12.00.8472     SP3 CD enu/vc98/bin
#   C2.DLL 12.00.8447                SP3 CD enu/os/system/msvcep.dll (the installer
#                                    renames it to VC98\Bin\C2.DLL)
#   LINK.EXE 6.00.8447               SP3 CD enu/vc98/bin
#   headers, LIBC/LIBCP/OLDNAMES, Win32 import libs: RTM 8168 (hash-checked below)
#   DirectX 7 SDK include and import libs (/workspace/sdk/dx7). The game uses the
#   DX6-era interfaces (IDirectDraw4, IDirect3D3), but its DDRAW/DINPUT import
#   libraries are 9049 (DX7) objects, not DX6's 8034 ones: see BUILD.md.
#   fmod.lib: no period library on the box. Unless FMOD_LIB names one, build.sh makes
#   OUTDIR/fmod/fmod.lib itself: link/fmodstub.c (NOT fmod: dllexport stubs, the
#   names and argument byte counts of the 18 retail imports only) compiled with the
#   pinned CL (/Zl), then RTM LIB.EXE /DEF with RTM LINK.EXE (pinned below), so the
#   import names keep their stdcall decoration as retail imports them. The time
#   stamps LIB writes are then zeroed (tools/zero_lib_stamps.py), so fmod.lib itself
#   is byte-stable from run to run.
# The files are copied into OUTDIR/bin and checked against the SHA-1s below; the
# SP3 ones come from msvs6sp3.iso (archive.org item msvs6sp3, SHA-1 b2ca0795...).
#
# Flags: /O2 /GX /GR /ML /W3 /TP, WIN32 _WINDOWS NDEBUG _MBCS DIRECTINPUT_VERSION=0x0700
# ARC_RELEASE_BETA, and CONV (default /Gd, as the trial; see BUILD.md).
#
# What is compiled (OUTDIR/obj): every releases/beta/src/*.cpp; the src/ArcExe files
# that link as they are (arcexe_*.obj, Jewel's macros, this tree's headers); and
# link/sdk_standins.cpp (standin_*.obj, NOT original code: stand-ins for the DirectX
# sample framework so the exe links). Failures go to OUTDIR/log/failed.txt, compiler
# output to OUTDIR/log/<obj>.cl.txt. Naming TUs on the command line compiles only those.
#
# Two links of the same objects:
#   OUTDIR/real/ArcturusDx.exe   a complete exe linked like retail (relocatable: the
#                                Beta keeps .reloc; /OPT:REF)
#   OUTDIR/score/ArcturusDx.exe  .reloc kept and nothing dropped, for tools/score.py
# (The exe is never run.)
#
# Env: WINEPREFIX  a scratch copy of a VC6 Wine prefix (required; never /workspace/wine-vc6)
#      FMOD_LIB    an fmod import library to use instead of building one
#      SP3_ISO_DIR folder holding extract/enu/... from msvs6sp3.iso
#                  (default /workspace/toolsets-sp3-20261127)
#      CONV, CL_EXTRA, NOLINK=1, LINKONLY=1, FORCE=1 (link with /FORCE)
set -uo pipefail
[ $# -ge 1 ] || { sed -n 2,42p "$0"; exit 2; }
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
# The RTM CRT the link pulls in (LIB path below), checked in place.
while read -r h f; do
  [ "$(sha1sum "$RTMW/Lib/$f" | cut -c1-40)" = "$h" ] || { echo "FAILED: library pin $f"; exit 1; }
done <<LIBPINS
2baab8a93e315693f3557f79c7e75988c2bf1264 LIBC.LIB
71b3e7fa3afe8c4db87127acee5c5261e13c7ba7 LIBCP.LIB
c1aa3076ed46f9a3750f8374d75ac059ee5188da OLDNAMES.LIB
LIBPINS
# RTM LIB.EXE runs LINK.EXE /lib from its own folder: the RTM pair, for the fmod import library.
LIBT=$OUT/libtool; mkdir -p "$LIBT"
while read -r h src dst; do
  cp "$src" "$LIBT/$dst"
  [ "$(sha1sum "$LIBT/$dst" | cut -c1-40)" = "$h" ] || { echo "FAILED: toolchain pin libtool/$dst ($src)"; exit 1; }
done <<LIBTPINS
4cef858dfe37275d15a5057b5606cae73450004a $RTM/BIN/LIB.EXE LIB.EXE
fba5647145a7261756d897af95ced192784cac50 $RTM/BIN/LINK.EXE LINK.EXE
9b4b7d00250effada4ec6b276b5105cacf776b46 $RTM/MSPDB60.DLL MSPDB60.DLL
LIBTPINS
INC="$(w $DX7INC);$(w $RTMW/Include);$(w $REPO/releases/beta/src);$(w $REPO/src/ArcExe)"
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
  SRC=$REPO/releases/beta/src
  if [ $# -gt 0 ]; then
    TUS="$*"; touch "$OUT/log/failed.txt"
    for f in $TUS; do sed -i "/^$(basename "${f%.cpp}")\$/d" "$OUT/log/failed.txt"; done
  else
    TUS=$(cd "$SRC" && ls *.cpp); : > "$OUT/log/failed.txt"
  fi
  for f in $TUS; do compile "$SRC" "$(basename "$f")" "" "/D ARC_RELEASE_BETA"; done
  if [ $# -eq 0 ]; then
    # src/ArcExe files that link as they are, compiled as Jewel compiles them.
    # Copied to OUTDIR/arcexe-src first: a quoted #include looks in the including
    # file's own folder before the include path.
    mkdir -p "$OUT/arcexe-src"
    for f in ${ARCEXE_TUS:-ccontext.cpp cview.cpp namemap.cpp fieldplayer_util.cpp}; do
      cp "$REPO/src/ArcExe/$f" "$OUT/arcexe-src/$f"
      compile "$OUT/arcexe-src" "$f" arcexe_ "/D ARC_RELEASE_BETA /D ARC_RELEASE_JEWEL /D ARC_FAMILY_2001"
    done
    # Link stand-ins for the DirectX sample framework (not original code, not scored).
    compile "$REPO/releases/beta/link" sdk_standins.cpp standin_ "/D ARC_RELEASE_BETA"
  fi
fi
[ "${NOLINK:-0}" = 1 ] && exit 0
if [ -z "${FMOD_LIB:-}" ]; then
  # The fmod import library from link/fmodstub.c (see the header of this script).
  mkdir -p "$OUT/fmod"; rm -f "$OUT/fmod/fmodstub.obj" "$OUT/fmod/fmod.lib" "$OUT/fmod/fmod.exp"
  ( cd "$OUT/fmod" && env INCLUDE="$(w $RTMW/Include)" wine "$(w $BIN)\\CL.EXE" /nologo /c /O2 /Zl \
      /Fo"$(w $OUT/fmod)\\fmodstub.obj" "$(w $REPO/releases/beta/link/fmodstub.c)" 2>&1 | tr -d '\r' > "$OUT/log/fmodstub.cl.txt"
    python3 "$REPO/tools/ArcExe/zero_coff_timedate.py" fmodstub.obj >/dev/null
    wine "$(w $LIBT)\\LIB.EXE" /nologo /machine:i386 /def /out:fmod.lib fmodstub.obj 2>&1 | tr -d '\r' > "$OUT/log/fmodlib.txt" 
    python3 "$REPO/releases/beta/tools/zero_lib_stamps.py" fmod.lib >/dev/null )
  [ -f "$OUT/fmod/fmod.lib" ] || { echo "FAILED: fmod import library (log/fmodlib.txt)"; exit 1; }
  FMOD_LIB=$OUT/fmod/fmod.lib
fi
FMOD_LIB=$(realpath "$FMOD_LIB")
cd "$OUT"
[ -s log/failed.txt ] && echo "note: some TUs failed; linking what compiled"
link() {  # link NAME OPTS: NAME/ArcturusDx.exe
  mkdir -p "$1"
  { echo "/nologo /subsystem:windows /machine:I386 /incremental:no $2 /map:$1\\ArcturusDx.map /out:$1\\ArcturusDx.exe"
    if [ -f "$REPO/releases/beta/tools/link-order.txt" ]; then
      # retail's object order first (tools/link-order.txt), then the rest alphabetically;
      # both links, so the score link keeps the same COMDAT copies as the real one (round 10:
      # the folded-npos vector<string>::insert 0040B2C0 comes from tokenize.obj, as in retail)
      for n in $(grep -v '^#' "$REPO/releases/beta/tools/link-order.txt" | cut -f1); do
        [ -f "obj/$n.obj" ] && echo "obj\\$n.obj"
      done
      for o in obj/*.obj; do b=$(basename "$o" .obj)
        grep -v '^#' "$REPO/releases/beta/tools/link-order.txt" | cut -f1 | grep -qx "$b" || echo "obj\\$b.obj"; done
    else
      for o in obj/*.obj; do echo "obj\\$(basename "$o")"; done
    fi
    echo "kernel32.lib user32.lib advapi32.lib ole32.lib ddraw.lib dxguid.lib dinput.lib winmm.lib $(w "$FMOD_LIB")"
  } > "$1.rsp"
  rm -f "$1/ArcturusDx.exe"
  LIB="${LIBP_PRE:-}$(w $DX7LIB);$(w $RTMW/Lib)" WINEDLLOVERRIDES=msvcrt=n wine "$(w $BIN)\\LINK.EXE" @"$1.rsp" 2>&1 | tr -d '\r' > "log/link-$1.txt"
  if [ -f "$1/ArcturusDx.exe" ] && ! grep -q 'error LNK' "log/link-$1.txt"; then
    echo "link $1 ok: exe sha1 $(sha1sum "$1/ArcturusDx.exe" | cut -c1-40)"
  else
    echo "link $1 FAILED: $(grep -c 'error LNK' "log/link-$1.txt") errors (log/link-$1.txt)"; return 1
  fi
}
# real: a complete exe as retail is linked: .reloc kept (/fixed:no; retail characteristics
# 0x10E), a separate writable .idata after .data (/nooptidata, the undocumented LINK 6.00
# switch tools/ArcExe/link.sh uses for the same layout), unreferenced code dropped and
# identical bodies folded (/opt:ref).
# score: the same objects with .reloc kept and nothing dropped, for score.py.
# FORCE=1 adds /FORCE to both (for a tree that does not link yet).
F=; [ "${FORCE:-0}" = 1 ] && F=/force
st=0
link real "/fixed:no /nooptidata /opt:ref $F" || st=1
link score "/fixed:no /opt:noref $F" || st=1
exit $st
