# Arcturus decomp - NMAKE makefile (VC6 NMAKE 6.00, any copy).
#
# From a command prompt in this folder:
#   <path>\NMAKE.EXE jp-dvd                build one edition (Japan DVD: the game and its launcher)
#   <path>\NMAKE.EXE jp-dvd-game           the Japan DVD game only
#   <path>\NMAKE.EXE jp-dvd-launcher       the Japan DVD launcher only
#   <path>\NMAKE.EXE all                   build every edition that has its files
#   <path>\NMAKE.EXE                       same as "all"
#   <path>\NMAKE.EXE jp-dvd FROM=E:\discs  also copy needed files from that folder
#   <path>\NMAKE.EXE limited VERSION=2     the 2nd version, when several are in prerequisites\
#   <path>\NMAKE.EXE scan [FROM=...]       sort prerequisites, then copy what is still missing from discs/ISOs
# Editions: jp-dvd jp-cd limited jewel rotp china beta trial1999 e3 (tools\kit\editions.txt).
# Each edition except trial1999 builds its game and its launcher together, into the
# same output folder; the launcher is skipped (one line) if its own files are missing.
# <edition>-game and <edition>-launcher (beta-setup for the Korean Beta) build one part.
# BUILD.bat is the menu in front of this makefile; build.sh runs it under Wine.
#
# Each release target runs, in order:
#   1. helper   compile build\kit\arckit.exe (when it is missing or older than its
#               sources) with a VC6 compiler from prerequisites\ (or straight from a
#               mounted VS6 CD1) - tools\kit\helper.cmd
#   2. prepare  copy needed files from mounted discs/ISOs and FROM (read-only, copy
#               only), sort prerequisites\ by SHA-1, check the release, map X: and T:
#               with subst, write build\kit\drives.mak; stops with the list of
#               discs/folders to copy if something is missing
#   3. tools\make\<release>.mak   every compile and link command of the release
#   4. finish   results table (SHA-1 against the retail files), unmap the drives

ARK = build\kit\arckit.exe
HELPERSRC = tools\kit\arckit.c tools\kit\sort.c tools\kit\pe.c tools\kit\sha1.c tools\kit\util.c tools\kit\kit.h tools\kit\kw.h

all: do-all

helper: build\kit\arckit.exe

build\kit\arckit.exe: $(HELPERSRC)
	@cmd /c tools\kit\helper.cmd "$(FROM)"

status: helper
	@$(ARK) status .

scan: helper
	@$(ARK) scan . "$(FROM)"

do-all: helper
	@$(ARK) prepare . all "$(FROM)"
	-@if exist build\kit\ready-jp-dvd-launcher.txt cmd /c tools\kit\submake.cmd jp-dvd-launcher
	-@if exist build\kit\ready-jp-dvd.txt cmd /c tools\kit\submake.cmd jp-dvd
	-@if exist build\kit\ready-jp-cd-launcher.txt cmd /c tools\kit\submake.cmd jp-cd-launcher
	-@if exist build\kit\ready-jp-cd.txt cmd /c tools\kit\submake.cmd jp-cd
	-@if exist build\kit\ready-rotp-launcher.txt cmd /c tools\kit\submake.cmd rotp-launcher
	-@if exist build\kit\ready-rotp.txt cmd /c tools\kit\submake.cmd rotp
	-@if exist build\kit\ready-jewel-launcher.txt cmd /c tools\kit\submake.cmd jewel-launcher
	-@if exist build\kit\ready-jewel.txt cmd /c tools\kit\submake.cmd jewel
	-@if exist build\kit\ready-china-launcher.txt cmd /c tools\kit\submake.cmd china-launcher
	-@if exist build\kit\ready-china.txt cmd /c tools\kit\submake.cmd china
	-@if exist build\kit\ready-limited-launcher.txt cmd /c tools\kit\submake.cmd limited-launcher
	-@if exist build\kit\ready-limited.txt cmd /c tools\kit\submake.cmd limited
	-@if exist build\kit\ready-beta-setup.txt cmd /c tools\kit\submake.cmd beta-setup
	-@if exist build\kit\ready-beta.txt cmd /c tools\kit\submake.cmd beta
	-@if exist build\kit\ready-trial1999.txt cmd /c tools\kit\submake.cmd trial1999
	-@if exist build\kit\ready-e3-launcher.txt cmd /c tools\kit\submake.cmd e3-launcher
	-@if exist build\kit\ready-e3.txt cmd /c tools\kit\submake.cmd e3
	@$(ARK) finish . all

# Japan DVD: the launcher is built together with the game, into output\jp-dvd. If the
# launcher's own files are missing it is skipped (one line) and the game is still built.
jp-dvd: helper
	@$(ARK) prepare . jp-dvd "$(FROM)" "$(VERSION)"
	-@if exist build\kit\ready-jp-dvd-launcher.txt cmd /c tools\kit\submake.cmd jp-dvd-launcher
	-@if exist build\kit\ready-jp-dvd.txt cmd /c tools\kit\submake.cmd jp-dvd
	@$(ARK) finish . jp-dvd "$(VERSION)"

jp-dvd-game: helper
	@$(ARK) prepare . jp-dvd-game "$(FROM)" "$(VERSION)"
	-@if exist build\kit\ready-jp-dvd.txt cmd /c tools\kit\submake.cmd jp-dvd
	@$(ARK) finish . jp-dvd-game "$(VERSION)"

jp-dvd-launcher: helper
	@$(ARK) prepare . jp-dvd-launcher "$(FROM)"
	-@cmd /c tools\kit\submake.cmd jp-dvd-launcher
	@$(ARK) finish . jp-dvd-launcher

jp-cd: helper
	@$(ARK) prepare . jp-cd "$(FROM)" "$(VERSION)"
	-@if exist build\kit\ready-jp-cd-launcher.txt cmd /c tools\kit\submake.cmd jp-cd-launcher
	-@if exist build\kit\ready-jp-cd.txt cmd /c tools\kit\submake.cmd jp-cd
	@$(ARK) finish . jp-cd "$(VERSION)"

jp-cd-game: helper
	@$(ARK) prepare . jp-cd-game "$(FROM)" "$(VERSION)"
	-@if exist build\kit\ready-jp-cd.txt cmd /c tools\kit\submake.cmd jp-cd
	@$(ARK) finish . jp-cd-game "$(VERSION)"

jp-cd-launcher: helper
	@$(ARK) prepare . jp-cd-launcher "$(FROM)"
	-@cmd /c tools\kit\submake.cmd jp-cd-launcher
	@$(ARK) finish . jp-cd-launcher

rotp: helper
	@$(ARK) prepare . rotp "$(FROM)" "$(VERSION)"
	-@if exist build\kit\ready-rotp-launcher.txt cmd /c tools\kit\submake.cmd rotp-launcher
	-@if exist build\kit\ready-rotp.txt cmd /c tools\kit\submake.cmd rotp
	@$(ARK) finish . rotp "$(VERSION)"

rotp-game: helper
	@$(ARK) prepare . rotp-game "$(FROM)" "$(VERSION)"
	-@if exist build\kit\ready-rotp.txt cmd /c tools\kit\submake.cmd rotp
	@$(ARK) finish . rotp-game "$(VERSION)"

rotp-launcher: helper
	@$(ARK) prepare . rotp-launcher "$(FROM)"
	-@cmd /c tools\kit\submake.cmd rotp-launcher
	@$(ARK) finish . rotp-launcher

jewel: helper
	@$(ARK) prepare . jewel "$(FROM)" "$(VERSION)"
	-@if exist build\kit\ready-jewel-launcher.txt cmd /c tools\kit\submake.cmd jewel-launcher
	-@if exist build\kit\ready-jewel.txt cmd /c tools\kit\submake.cmd jewel
	@$(ARK) finish . jewel "$(VERSION)"

jewel-game: helper
	@$(ARK) prepare . jewel-game "$(FROM)" "$(VERSION)"
	-@if exist build\kit\ready-jewel.txt cmd /c tools\kit\submake.cmd jewel
	@$(ARK) finish . jewel-game "$(VERSION)"

jewel-launcher: helper
	@$(ARK) prepare . jewel-launcher "$(FROM)"
	-@cmd /c tools\kit\submake.cmd jewel-launcher
	@$(ARK) finish . jewel-launcher

china: helper
	@$(ARK) prepare . china "$(FROM)" "$(VERSION)"
	-@if exist build\kit\ready-china-launcher.txt cmd /c tools\kit\submake.cmd china-launcher
	-@if exist build\kit\ready-china.txt cmd /c tools\kit\submake.cmd china
	@$(ARK) finish . china "$(VERSION)"

china-game: helper
	@$(ARK) prepare . china-game "$(FROM)" "$(VERSION)"
	-@if exist build\kit\ready-china.txt cmd /c tools\kit\submake.cmd china
	@$(ARK) finish . china-game "$(VERSION)"

china-launcher: helper
	@$(ARK) prepare . china-launcher "$(FROM)"
	-@cmd /c tools\kit\submake.cmd china-launcher
	@$(ARK) finish . china-launcher

limited: helper
	@$(ARK) prepare . limited "$(FROM)" "$(VERSION)"
	-@if exist build\kit\ready-limited-launcher.txt cmd /c tools\kit\submake.cmd limited-launcher
	-@if exist build\kit\ready-limited.txt cmd /c tools\kit\submake.cmd limited
	@$(ARK) finish . limited "$(VERSION)"

limited-game: helper
	@$(ARK) prepare . limited-game "$(FROM)" "$(VERSION)"
	-@if exist build\kit\ready-limited.txt cmd /c tools\kit\submake.cmd limited
	@$(ARK) finish . limited-game "$(VERSION)"

limited-launcher: helper
	@$(ARK) prepare . limited-launcher "$(FROM)"
	-@cmd /c tools\kit\submake.cmd limited-launcher
	@$(ARK) finish . limited-launcher

beta: helper
	@$(ARK) prepare . beta "$(FROM)" "$(VERSION)"
	-@if exist build\kit\ready-beta-setup.txt cmd /c tools\kit\submake.cmd beta-setup
	-@if exist build\kit\ready-beta.txt cmd /c tools\kit\submake.cmd beta
	@$(ARK) finish . beta "$(VERSION)"

beta-game: helper
	@$(ARK) prepare . beta-game "$(FROM)" "$(VERSION)"
	-@if exist build\kit\ready-beta.txt cmd /c tools\kit\submake.cmd beta
	@$(ARK) finish . beta-game "$(VERSION)"

beta-setup: helper
	@$(ARK) prepare . beta-setup "$(FROM)"
	-@cmd /c tools\kit\submake.cmd beta-setup
	@$(ARK) finish . beta-setup

trial1999: helper
	@$(ARK) prepare . trial1999 "$(FROM)" "$(VERSION)"
	-@cmd /c tools\kit\submake.cmd trial1999
	@$(ARK) finish . trial1999 "$(VERSION)"

e3: helper
	@$(ARK) prepare . e3 "$(FROM)" "$(VERSION)"
	-@if exist build\kit\ready-e3-launcher.txt cmd /c tools\kit\submake.cmd e3-launcher
	-@if exist build\kit\ready-e3.txt cmd /c tools\kit\submake.cmd e3
	@$(ARK) finish . e3 "$(VERSION)"

e3-game: helper
	@$(ARK) prepare . e3-game "$(FROM)" "$(VERSION)"
	-@if exist build\kit\ready-e3.txt cmd /c tools\kit\submake.cmd e3
	@$(ARK) finish . e3-game "$(VERSION)"

e3-launcher: helper
	@$(ARK) prepare . e3-launcher "$(FROM)"
	-@cmd /c tools\kit\submake.cmd e3-launcher
	@$(ARK) finish . e3-launcher
