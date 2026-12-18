# tools\make\jp-cd-launcher.mak - Japan CD launcher (Arcturus.exe, lan_cd.exe).
!INCLUDE build\kit\drives.mak
!INCLUDE tools\make\common.mak

jp-cd-launcher:
	@echo.
	@echo ---- jp-cd-launcher
	@if exist $(X):\build\kit\done-jp-cd-launcher.txt del $(X):\build\kit\done-jp-cd-launcher.txt
	@set TEMP=$(KITTEMP)
	@set TMP=$(KITTEMP)
	@set CL=
	@set _CL_=
	@set LINK=
	@set _LINK_=
	@if not exist $(X):\build\jp-cd\Arcturus\obj mkdir $(X):\build\jp-cd\Arcturus\obj
	@set PATH=$(T):\VS6\VC98\Bin;$(SYSPATH)
	@set INCLUDE=$(T):\VS6\VC98\Include;$(T):\mssdk\include;$(X):\src\Arcturus
	@set LIB=
	cd $(X):\src\Arcturus
	$(RUN) cl /nologo /c /O2 /ML /W3 /TP /GX /D ARC_RELEASE_JPCD /Fo$(X):\build\jp-cd\Arcturus\obj\path_dx.obj path_dx.c
	@$(ARK) stamp obj $(X):\build\jp-cd\Arcturus\obj\path_dx.obj
	$(RUN) cl /nologo /c /O2 /ML /W3 /TP /GX /D ARC_RELEASE_JPCD /Fo$(X):\build\jp-cd\Arcturus\obj\winmain.obj winmain.c
	@$(ARK) stamp obj $(X):\build\jp-cd\Arcturus\obj\winmain.obj
	$(RUN) cl /nologo /c /O2 /ML /W3 /TP /GX /D ARC_RELEASE_JPCD /Fo$(X):\build\jp-cd\Arcturus\obj\ini_ui.obj ini_ui.c
	@$(ARK) stamp obj $(X):\build\jp-cd\Arcturus\obj\ini_ui.obj
	$(RUN) cl /nologo /c /O2 /ML /W3 /TP /GX /D ARC_RELEASE_JPCD /Fo$(X):\build\jp-cd\Arcturus\obj\bmp.obj bmp.c
	@$(ARK) stamp obj $(X):\build\jp-cd\Arcturus\obj\bmp.obj
	$(RUN) cl /nologo /c /O2 /ML /W3 /TP /GX /D ARC_RELEASE_JPCD /Fo$(X):\build\jp-cd\Arcturus\obj\settings.obj settings.c
	@$(ARK) stamp obj $(X):\build\jp-cd\Arcturus\obj\settings.obj
	$(RUN) cl /nologo /c /O2 /ML /W3 /TP /GX /D ARC_RELEASE_JPCD /Fo$(X):\build\jp-cd\Arcturus\obj\hwconfig.obj hwconfig.c
	@$(ARK) stamp obj $(X):\build\jp-cd\Arcturus\obj\hwconfig.obj
	$(RUN) cl /nologo /c /O2 /ML /W3 /TP /GX /D ARC_RELEASE_JPCD /Fo$(X):\build\jp-cd\Arcturus\obj\stream.obj stream.c
	@$(ARK) stamp obj $(X):\build\jp-cd\Arcturus\obj\stream.obj
	$(ARK) rsrc2res $(X):\prerequisites\exe\jp-cd\1.13\Arcturus.exe $(X):\build\jp-cd\Arcturus\Arcturus.res
	@set PATH=$(T):\linknat;$(SYSPATH)
	@set INCLUDE=
	@set LIB=$(T):\mssdk\lib;$(T):\VS6\VC98\Lib
	cd $(X):\build\jp-cd\Arcturus
	@if exist lan_cd.exe del lan_cd.exe
	$(RUN) LINK.EXE /nologo /SUBSYSTEM:WINDOWS /MACHINE:X86 /OPT:REF /BASE:0x400000 /MAP:lan_cd.map /OUT:lan_cd.exe /NODEFAULTLIB:LIBCMT $(X):\build\jp-cd\Arcturus\obj\path_dx.obj $(X):\build\jp-cd\Arcturus\obj\winmain.obj $(X):\build\jp-cd\Arcturus\obj\ini_ui.obj $(X):\build\jp-cd\Arcturus\obj\bmp.obj $(X):\build\jp-cd\Arcturus\obj\settings.obj $(X):\build\jp-cd\Arcturus\obj\hwconfig.obj $(X):\build\jp-cd\Arcturus\obj\stream.obj Arcturus.res ddraw.lib dxguid.lib winmm.lib kernel32.lib user32.lib gdi32.lib advapi32.lib shell32.lib ole32.lib libc.lib libcp.lib
	$(ARK) stamp pe lan_cd.exe 3EBA55BA
	$(ARK) pack $(X):\prerequisites\exe\jp-cd\1.13\Arcturus.exe $(X):\build\jp-cd\Arcturus\pack
	copy /b /y lan_cd.exe Arcturus.exe
	@if exist pack_arcturus.exe del pack_arcturus.exe
	@set PATH=$(T):\VS6\VC98\Bin;$(SYSPATH)
	@set INCLUDE=$(T):\VS6\VC98\Include
	$(RUN) cl /nologo /O2 /MT /W3 /Fo$(X):\build\jp-cd\Arcturus\pack_arcturus.obj /Fe$(X):\build\jp-cd\Arcturus\pack_arcturus.exe $(X):\tools\pack_arcturus.c
	@set PATH=$(SYSPATH)
	@set INCLUDE=
	@set LIB=
	$(RUN) pack_arcturus.exe "$(X):\build\jp-cd\Arcturus\Arcturus.exe" "$(X):\build\jp-cd\Arcturus\pack" @lan_cd.exe launcher.ini images/ images/hide.bmp images/normal.bmp images/selected.bmp images/t0s0.bmp
	$(RUN) pack_arcturus.exe --name PANGYA "$(X):\build\jp-cd\Arcturus\Arcturus.exe" "$(X):\build\jp-cd\Arcturus\pack" images/t0s1.bmp images/t1s0.bmp images/t1s1.bmp
	$(RUN) pack_arcturus.exe --check "$(X):\build\jp-cd\Arcturus\Arcturus.exe" "$(X):\build\jp-cd\Arcturus\pack"
	@echo ok> $(X):\build\kit\done-jp-cd-launcher.txt
