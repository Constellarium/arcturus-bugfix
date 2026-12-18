# tools\make\jp-dvd-launcher.mak - Japan DVD launcher (Arcturus.exe, lan_dvd.exe).
# Run through the root Makefile (nmake jp-dvd-launcher), which first runs "arckit prepare":
# that maps X: (this folder) and T: (prerequisites\toolchain) and writes build\kit\drives.mak.
# Every compile and link command of this release is below, in build order.
# Generated from the reference build; keep flags and order as they are (the
# output must stay byte-identical).

!INCLUDE build\kit\drives.mak
!INCLUDE tools\make\common.mak

jp-dvd-launcher:
	@echo.
	@echo ---- jp-dvd-launcher
	@if exist $(X):\build\kit\done-jp-dvd-launcher.txt del $(X):\build\kit\done-jp-dvd-launcher.txt
	@set TEMP=$(KITTEMP)
	@set TMP=$(KITTEMP)
	@set CL=
	@set _CL_=
	@set LINK=
	@set _LINK_=
	@if not exist $(X):\build\jp-dvd\Arcturus\obj mkdir $(X):\build\jp-dvd\Arcturus\obj
# compile (flags per file from releases\jp-dvd\Arcturus\flags_cpp_ml.txt)
	@set PATH=$(T):\VS6\VC98\Bin;$(SYSPATH)
	@set INCLUDE=$(T):\VS6\VC98\Include;$(T):\mssdk\include;$(X):\src\Arcturus
	@set LIB=
	cd $(X):\src\Arcturus
	$(RUN) cl /nologo /c /O2 /ML /W3 /TP /GX /Fo$(X):\build\jp-dvd\Arcturus\obj\path_dx.obj path_dx.c
	@$(ARK) stamp obj $(X):\build\jp-dvd\Arcturus\obj\path_dx.obj
	$(RUN) cl /nologo /c /O2 /ML /W3 /TP /GX /Fo$(X):\build\jp-dvd\Arcturus\obj\winmain.obj winmain.c
	@$(ARK) stamp obj $(X):\build\jp-dvd\Arcturus\obj\winmain.obj
	$(RUN) cl /nologo /c /O2 /ML /W3 /TP /GX /Fo$(X):\build\jp-dvd\Arcturus\obj\ini_ui.obj ini_ui.c
	@$(ARK) stamp obj $(X):\build\jp-dvd\Arcturus\obj\ini_ui.obj
	$(RUN) cl /nologo /c /O2 /ML /W3 /TP /GX /Fo$(X):\build\jp-dvd\Arcturus\obj\bmp.obj bmp.c
	@$(ARK) stamp obj $(X):\build\jp-dvd\Arcturus\obj\bmp.obj
	$(RUN) cl /nologo /c /O2 /ML /W3 /TP /GX /Fo$(X):\build\jp-dvd\Arcturus\obj\settings.obj settings.c
	@$(ARK) stamp obj $(X):\build\jp-dvd\Arcturus\obj\settings.obj
	$(RUN) cl /nologo /c /O2 /ML /W3 /TP /GX /Fo$(X):\build\jp-dvd\Arcturus\obj\hwconfig.obj hwconfig.c
	@$(ARK) stamp obj $(X):\build\jp-dvd\Arcturus\obj\hwconfig.obj
	$(RUN) cl /nologo /c /O2 /ML /W3 /TP /GX /Fo$(X):\build\jp-dvd\Arcturus\obj\stream.obj stream.c
	@$(ARK) stamp obj $(X):\build\jp-dvd\Arcturus\obj\stream.obj
# resources from your own Arcturus.exe
	$(ARK) rsrc2res $(X):\prerequisites\exe\jp-dvd\1.13\Arcturus.exe $(X):\build\jp-dvd\Arcturus\Arcturus.res
# link with the stock LINK 6.00.8447 (Windows msvcrt.dll gives the XP-family qsort it needs)
	@set PATH=$(T):\linknat;$(SYSPATH)
	@set INCLUDE=
	@set LIB=$(T):\mssdk\lib;$(T):\VS6\VC98\Lib
	cd $(X):\build\jp-dvd\Arcturus
	@if exist lan_dvd.exe del lan_dvd.exe
	$(RUN) LINK.EXE /nologo /SUBSYSTEM:WINDOWS /MACHINE:X86 /OPT:REF /BASE:0x400000 /MAP:lan_dvd.map /OUT:lan_dvd.exe /NODEFAULTLIB:LIBCMT $(X):\build\jp-dvd\Arcturus\obj\path_dx.obj $(X):\build\jp-dvd\Arcturus\obj\winmain.obj $(X):\build\jp-dvd\Arcturus\obj\ini_ui.obj $(X):\build\jp-dvd\Arcturus\obj\bmp.obj $(X):\build\jp-dvd\Arcturus\obj\settings.obj $(X):\build\jp-dvd\Arcturus\obj\hwconfig.obj $(X):\build\jp-dvd\Arcturus\obj\stream.obj Arcturus.res ddraw.lib dxguid.lib winmm.lib kernel32.lib user32.lib gdi32.lib advapi32.lib shell32.lib ole32.lib libc.lib libcp.lib
# the retail link time stamp
	$(ARK) stamp pe lan_dvd.exe 3EBA5AFD
# the pack entries (launcher.ini and images) come from your own launcher
	$(ARK) pack $(X):\prerequisites\exe\jp-dvd\1.13\Arcturus.exe $(X):\build\jp-dvd\Arcturus\pack
	copy /b /y lan_dvd.exe Arcturus.exe
	@if exist pack_arcturus.exe del pack_arcturus.exe
	@set PATH=$(T):\VS6\VC98\Bin;$(SYSPATH)
	@set INCLUDE=$(T):\VS6\VC98\Include
	$(RUN) cl /nologo /O2 /MT /W3 /Fo$(X):\build\jp-dvd\Arcturus\pack_arcturus.obj /Fe$(X):\build\jp-dvd\Arcturus\pack_arcturus.exe $(X):\tools\pack_arcturus.c
	@set PATH=$(SYSPATH)
	@set INCLUDE=
	@set LIB=
	$(RUN) pack_arcturus.exe "$(X):\build\jp-dvd\Arcturus\Arcturus.exe" "$(X):\build\jp-dvd\Arcturus\pack" @lan_dvd.exe launcher.ini images/ images/hide.bmp images/normal.bmp images/selected.bmp images/t0s0.bmp
	$(RUN) pack_arcturus.exe --name PANGYA "$(X):\build\jp-dvd\Arcturus\Arcturus.exe" "$(X):\build\jp-dvd\Arcturus\pack" images/t0s1.bmp images/t1s0.bmp images/t1s1.bmp
	$(RUN) pack_arcturus.exe --check "$(X):\build\jp-dvd\Arcturus\Arcturus.exe" "$(X):\build\jp-dvd\Arcturus\pack"
	@echo ok> $(X):\build\kit\done-jp-dvd-launcher.txt

