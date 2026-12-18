#!/usr/bin/env bash
# build.sh - build the Arcturus releases on Linux: the same Makefile and
# tools\make\<release>.mak as BUILD.bat, run by VC6 NMAKE under Wine.
#
#   ./build.sh                       list the editions (no menu)
#   ./build.sh status                what each edition has ready or missing
#   ./build.sh <edition>...          build those, e.g. ./build.sh jp-dvd china
#                                    (the number of the list works too: ./build.sh 1)
#   ./build.sh all                   every edition that has its files (also: A)
#   ./build.sh --version N <edition> the Nth version, when prerequisites/ holds several
#   ./build.sh --from DIR <target>   also copy needed files from DIR (a mounted
#                                    disc, an ISO mounted with mount -o loop, ...)
#   ./build.sh --no-scan <target>    do not look at mounted discs
#
# Needs only wine (and the usual coreutils: find, sha1sum, cp). Uses its own
# Wine prefix in build/wineprefix (never ~/.wine). Discs and folders are only
# read: matching files are copied into prerequisites/, nothing else.
set -u
cd "$(dirname "$0")" || exit 1
ROOT=$(pwd)
TARGETS_ALL="jp-dvd jp-dvd-game jp-dvd-launcher jp-cd jp-cd-game jp-cd-launcher limited limited-game limited-launcher jewel jewel-game jewel-launcher rotp rotp-game rotp-launcher china china-game china-launcher beta beta-game beta-setup trial1999 e3 e3-game e3-launcher all status"
VERSION=""
FROMS=()
TARGETS=()
SCAN=1
SRCS=()

usage() {
    echo "usage: ./build.sh [--from DIR]... [--no-scan] [--version N] <edition>..."
    echo "editions (the number or the name):"
    echo "  1  jp-dvd       Japan DVD (the game and its launcher)"
    echo "  2  jp-cd        Japan CD"
    echo "  3  limited      Korean Limited Edition (Jan 2001)"
    echo "  4  jewel        Jewel Case (Aug 2001)"
    echo "  5  rotp         Romance of the Package"
    echo "  6  china        China"
    echo "  7  beta         Korean Beta (Feb 2000)"
    echo "  8  trial1999    Korean Trial (Dec 1999)"
    echo "  9  e3           E3 2001 English demo"
    echo "  A  all          every edition that has its files"
    echo "also: <edition>-game, <edition>-launcher, beta-setup (one part of an edition), status (what is ready)"
    echo "Put your files in prerequisites/ (see prerequisites/README.md), or mount the discs/ISOs."
}

resolve() {
    case "$1" in
        1) echo jp-dvd ;; 2) echo jp-cd ;; 3) echo limited ;; 4) echo jewel ;; 5) echo rotp ;;
        6) echo china ;; 7) echo beta ;; 8) echo trial1999 ;; 9) echo e3 ;;
        a|A) echo all ;; launcher) echo jp-dvd-launcher ;;
        *) echo "$1" ;;
    esac
}

while [ $# -gt 0 ]; do
    case "$1" in
        --from) [ $# -ge 2 ] || { usage; exit 1; }; FROMS+=("$2"); shift 2 ;;
        --from=*) FROMS+=("${1#--from=}"); shift ;;
        --no-scan) SCAN=0; shift ;;
        --version) [ $# -ge 2 ] || { usage; exit 1; }; VERSION="$2"; shift 2 ;;
        -h|--help|--list|-l) usage; exit 0 ;;
        *) t=$(resolve "$1")
           case " $TARGETS_ALL " in
               *" $t "*) TARGETS+=("$t") ;;
               *) echo "unknown edition: $1"; usage; exit 1 ;;
           esac; shift ;;
    esac
done
[ ${#TARGETS[@]} -gt 0 ] || { usage; exit 0; }
mkdir -p build/kit
command -v wine > build/kit/which-wine.txt 2>&1 || { echo "wine is not installed (it is the only thing this script needs)."; exit 1; }

# ---- 0. the discs/ISOs and --from folders to read ------------------------------
SRCS=(${FROMS[@]+"${FROMS[@]}"})
if [ $SCAN -eq 1 ]; then
    U=${USER:-$(id -un)}
    for d in /run/media/"$U"/* /media/"$U"/* /media/* /mnt/*; do
        [ -d "$d" ] || continue
        case "$d" in /media/"$U"|/mnt/wsl|/mnt/wslg) continue ;; esac
        SRCS+=("$d")
    done
fi

# ---- the private Wine prefix, X: and T: ---------------------------------------
export WINEPREFIX="$ROOT/build/wineprefix"
export WINEDEBUG=${WINEDEBUG:--all}
# no Mono/Gecko install prompts in the private prefix; everything else stays default
if [ ! -f "$WINEPREFIX/system.reg" ]; then
    echo "Creating the Wine prefix build/wineprefix ..."
    mkdir -p "$WINEPREFIX"
    WINEDLLOVERRIDES="mscoree,mshtml=" wineboot -i > "$ROOT/build/wineboot.log" 2>&1
fi
mkdir -p "$WINEPREFIX/dosdevices" prerequisites/toolchain
# X: shows this folder and T: shows prerequisites/toolchain (what subst does on Windows)
ln -sfn "$ROOT" "$WINEPREFIX/dosdevices/x:"
ln -sfn "$ROOT/prerequisites/toolchain" "$WINEPREFIX/dosdevices/t:"
# The VC6 tools load their own DLLs (MSPDB60.DLL, MSDIS110.DLL, C1/C1XX/C2) from
# their folders in prerequisites/; msvcrt.dll is Wine's builtin (no native copy is
# shipped or needed: the kit's patched LINK carries its own qsort).
export WINEDLLOVERRIDES="msvcrt=b;mscoree,mshtml="
# Windows paths through Z: (the prefix's view of /), not through X:
winp() { local p; p=$(printf '%s' "$1" | tr '/' '\\'); printf 'Z:%s' "$p"; }
WROOT=$(winp "$(pwd -P)")
TEMPW='X:\build\tmp\AppData\Local\Temp'
mkdir -p build/tmp/AppData/Local/Temp

# NMAKE.EXE: in prerequisites/ (a copy set aside in safe-to-delete/ only when
# there is no other), else on a mounted disc
find_nm() {
    local n
    n=$(find prerequisites -path prerequisites/safe-to-delete -prune -o -type f -iname nmake.exe -print 2> "$ROOT/build/kit/find-nmake.err" | head -n 1)
    [ -n "$n" ] || n=$(find prerequisites -type f -iname nmake.exe -print 2>> "$ROOT/build/kit/find-nmake.err" | head -n 1)
    printf '%s' "$n"
}
pick_nm() {
    NM=$(find_nm)
    if [ -z "$NM" ]; then
        for s in ${SRCS[@]+"${SRCS[@]}"}; do
            [ -n "$s" ] && [ -d "$s" ] || continue
            NM=$(find "$s" -maxdepth 4 -type f -ipath '*/vc98/bin/nmake.exe' -print 2> "$ROOT/build/kit/find-nmake.err" | head -n 1)
            [ -n "$NM" ] && break
        done
    fi
    if [ -n "$NM" ] && [ ! -f prerequisites/nmake/NMAKE.EXE ]; then
        case "$NM" in prerequisites/*) ;; *)
            # keep a copy, so the next build works without the disc
            mkdir -p prerequisites/nmake && cp "$NM" prerequisites/nmake/NMAKE.EXE && chmod u+w prerequisites/nmake/NMAKE.EXE
            NM=prerequisites/nmake/NMAKE.EXE ;;
        esac
    fi
    [ -n "$NM" ] || return 1
    NM=$(cd "$(dirname "$NM")" && pwd -P)/$(basename "$NM")
    WNM=$(winp "$NM")
    # (a small batch file, so no quotes have to pass through wine's command line)
    printf '@echo off\r\ncd /d "%s"\r\nset TEMP=%s\r\nset TMP=%s\r\nset "ARCKIT_NMAKE=%s"\r\n"%%ARCKIT_NMAKE%%" /nologo %%1 VERSION=%%2\r\nexit /b %%ERRORLEVEL%%\r\n' \
        "$WROOT" "$TEMPW" "$TEMPW" "$WNM" > build/kit/wine-make.cmd
    return 0
}

# ---- 1. file what is already in prerequisites/ --------------------------------
# The build helper sorts prerequisites/ by SHA-1 before any disc is read, so a
# disc copy is only made for what is still missing after that.
if pick_nm; then
    echo "1. Sorting prerequisites/ by SHA-1 ..."
    wine cmd /c "$WROOT\\build\\kit\\wine-make.cmd" helper ""
    if [ -f build/kit/arckit.exe ]; then
        printf '@echo off\r\ncd /d "%s"\r\nbuild\\kit\\arckit.exe sort .\r\nexit /b %%ERRORLEVEL%%\r\n' "$WROOT" > build/kit/wine-sort.cmd
        wine cmd /c "$WROOT\\build\\kit\\wine-sort.cmd"
    else
        echo "   (the build helper could not be compiled yet; the files are sorted after the disc copy)"
    fi
    echo
fi

# ---- 2. copy still missing files from mounted discs/ISOs and --from folders ----
# Catalog rows: SHA-1, size, place (tools/kit/toolchain.txt: under
# prerequisites/toolchain; exes.txt: prerequisites/exe/<release>/<version>/<name>). Only files
# whose size is a needed size are hashed; a match is copied to its place.
declare -A WANT=()      # sha1 -> places still missing (newline separated)
declare -A SIZES=()
load_wants() {
    local sha size p1 p2 dest
    while IFS=$'\t' read -r sha size p1 p2 p3 _; do
        case "$sha" in \#*|"") continue ;; esac
        [ ${#sha} -eq 40 ] || continue
        if [ "$1" = tools ]; then dest="prerequisites/toolchain/${p1//\\//}"
        else
            [ "${p3%$'\r'}" = yes ] || continue   # only the game executables that are build targets
            dest="prerequisites/${p1//\\//}/$p2"
        fi
        dest=${dest%$'\r'}
        if [ -f "$dest" ] && [ "$(wc -c < "$dest")" -eq "$size" ]; then continue; fi
        WANT[$sha]+="$dest"$'\n'
        SIZES[$size]=1
    done < "$2"
}
scan_dir() {
    local src=$1 n=0 c=0 f sha dest args=()
    [ ${#WANT[@]} -gt 0 ] || return 0
    for s in "${!SIZES[@]}"; do args+=(-o -size "${s}c"); done
    while IFS= read -r -d '' f; do
        n=$((n + 1))
        sha=$(sha1sum < "$f") || continue
        sha=${sha%% *}
        [ -n "${WANT[$sha]+x}" ] || continue
        while IFS= read -r dest; do
            [ -n "$dest" ] || continue
            mkdir -p "$(dirname "$dest")"
            # cp only reads the source; discs give read-only files, so make the copy writable
            if cp "$f" "$dest" && chmod u+w "$dest"; then c=$((c + 1)); fi
        done <<< "${WANT[$sha]}"
        unset "WANT[$sha]"
        [ ${#WANT[@]} -gt 0 ] || break
    done < <(find "$src" -type f \( "${args[@]:1}" \) -print0 2> "$ROOT/build/kit/scan-find.err")
    echo "   $src: $n file(s) checked, $c copied"
}
if [ $SCAN -eq 1 ] || [ ${#FROMS[@]} -gt 0 ]; then
    mkdir -p build/kit prerequisites/toolchain
    echo "2. Copying still missing files from discs/ISOs (read-only, copy only) ..."
    load_wants tools tools/kit/toolchain.txt
    load_wants exes tools/kit/exes.txt
    if [ ${#WANT[@]} -eq 0 ]; then
        echo "   prerequisites/ already has every file; nothing to copy"
    elif [ ${#SRCS[@]} -eq 0 ]; then
        echo "   no mounted disc or ISO found (and no --from folder)"
    fi
    for s in ${SRCS[@]+"${SRCS[@]}"}; do
        [ ${#WANT[@]} -gt 0 ] || break
        [ -d "$s" ] || { echo "   not a folder: $s"; continue; }
        a=$(cd "$s" && pwd -P)
        case "$ROOT/" in "$a"/*) echo "   $s: skipped (this folder is on it)"; continue ;; esac
        scan_dir "$a"
    done
    echo
fi

if [ ! -f "${NM:-}" ] && ! pick_nm; then
    echo "No NMAKE.EXE in prerequisites/ or on a mounted disc. It is in VC98\\BIN on"
    echo "Visual Studio 6.0 CD1: mount the CD/ISO or copy that VC98 folder into prerequisites/."
    exit 1
fi
echo "Using NMAKE: $NM"

# ---- 3. run the Makefile once per target -------------------------------------
# (its prepare step sorts again: it files what the disc copy brought and moves
# leftover folders to prerequisites/safe-to-delete/)
RC=0
for t in "${TARGETS[@]}"; do
    # the sorter may have filed a prerequisites/ NMAKE.EXE into
    # prerequisites/toolchain/: find it again
    if [ ! -f "$NM" ]; then
        NM=$(find_nm)
        [ -n "$NM" ] || { echo "NMAKE.EXE is no longer in prerequisites/."; exit 1; }
        pick_nm
    fi
    wine cmd /c "$WROOT\\build\\kit\\wine-make.cmd" "$t" "$VERSION"
    r=$?
    [ $r -eq 0 ] || RC=$r
done
exit $RC
