# tools\make\jewel-launcher.mak - Korean Jewel Case launcher (arcturus.exe).
!INCLUDE build\kit\drives.mak
!INCLUDE tools\make\common.mak

jewel-launcher: linkq
	@echo.
	@echo ---- jewel-launcher
	@if exist $(X):\build\kit\done-jewel-launcher.txt del $(X):\build\kit\done-jewel-launcher.txt
	@set TEMP=$(KITTEMP)
	@set TMP=$(KITTEMP)
	@set CL=
	@set _CL_=
	@set LINK=
	@set _LINK_=
	@if not exist $(X):\build\jewel\Arcturus\obj mkdir $(X):\build\jewel\Arcturus\obj
	@set PATH=$(T):\VC6SP4\VC98\Bin;$(T):\VC6RTM\VC98\Bin;$(SYSPATH)
	@set INCLUDE=$(T):\VC6SP4\VC98\Include;$(T):\VC6RTM\VC98\Include;$(T):\mssdk\include;$(X):\src\Arcturus
	@set LIB=
	cd $(X):\src\Arcturus
	$(RUN) cl /nologo /c /O2 /ML /W3 /TP /GX /D ARC_RELEASE_KOREAN /Fo$(X):\build\jewel\Arcturus\obj\path_dx.obj path_dx.c
	@$(ARK) stamp obj $(X):\build\jewel\Arcturus\obj\path_dx.obj
	$(RUN) cl /nologo /c /O2 /ML /W3 /TP /GX /D ARC_RELEASE_KOREAN /Fo$(X):\build\jewel\Arcturus\obj\winmain.obj winmain.c
	@$(ARK) stamp obj $(X):\build\jewel\Arcturus\obj\winmain.obj
	$(RUN) cl /nologo /c /O2 /ML /W3 /TP /GX /D ARC_RELEASE_KOREAN /Fo$(X):\build\jewel\Arcturus\obj\ini_ui.obj ini_ui.c
	@$(ARK) stamp obj $(X):\build\jewel\Arcturus\obj\ini_ui.obj
	$(RUN) cl /nologo /c /O2 /ML /W3 /TP /GX /D ARC_RELEASE_KOREAN /Fo$(X):\build\jewel\Arcturus\obj\bmp.obj bmp.c
	@$(ARK) stamp obj $(X):\build\jewel\Arcturus\obj\bmp.obj
	$(RUN) cl /nologo /c /O2 /ML /W3 /TP /GX /D ARC_RELEASE_KOREAN /Fo$(X):\build\jewel\Arcturus\obj\settings.obj settings.c
	@$(ARK) stamp obj $(X):\build\jewel\Arcturus\obj\settings.obj
	$(RUN) cl /nologo /c /O2 /ML /W3 /TP /GX /D ARC_RELEASE_KOREAN /Fo$(X):\build\jewel\Arcturus\obj\hwconfig.obj hwconfig.c
	@$(ARK) stamp obj $(X):\build\jewel\Arcturus\obj\hwconfig.obj
	$(RUN) cl /nologo /c /O2 /ML /W3 /TP /GX /D ARC_RELEASE_KOREAN /Fo$(X):\build\jewel\Arcturus\obj\stream.obj stream.c
	@$(ARK) stamp obj $(X):\build\jewel\Arcturus\obj\stream.obj
	$(ARK) rsrc2res $(X):\prerequisites\exe\jewel\1.13\arcturus.exe $(X):\build\jewel\Arcturus\Arcturus.res
	@set PATH=$(X):\build\linkq;$(SYSPATH)
	@set INCLUDE=
	@set LIB=$(T):\DX8\lib;$(T):\VC6SP4\VC98\Lib;$(T):\VC6RTM\VC98\Lib
	cd $(X):\build\jewel\Arcturus
	@if exist launcher.exe del launcher.exe
	$(RUN) LINK.EXE /nologo /SUBSYSTEM:WINDOWS /MACHINE:X86 /OPT:REF /BASE:0x400000 /MAP:launcher.map /OUT:launcher.exe /NODEFAULTLIB:LIBCMT $(X):\build\jewel\Arcturus\obj\path_dx.obj $(X):\build\jewel\Arcturus\obj\winmain.obj $(X):\build\jewel\Arcturus\obj\ini_ui.obj $(X):\build\jewel\Arcturus\obj\bmp.obj $(X):\build\jewel\Arcturus\obj\settings.obj $(X):\build\jewel\Arcturus\obj\hwconfig.obj $(X):\build\jewel\Arcturus\obj\stream.obj Arcturus.res ddraw.lib dxguid.lib winmm.lib kernel32.lib user32.lib gdi32.lib advapi32.lib shell32.lib ole32.lib libc.lib libcp.lib
	$(ARK) stamp pe launcher.exe 3A6802E3
	$(ARK) pack $(X):\prerequisites\exe\jewel\1.13\arcturus.exe $(X):\build\jewel\Arcturus\pack
	copy /b /y launcher.exe arcturus.exe
	@if exist pack_arcturus.exe del pack_arcturus.exe
	@set PATH=$(T):\VS6\VC98\Bin;$(SYSPATH)
	@set INCLUDE=$(T):\VS6\VC98\Include
	@set LIB=$(T):\VS6\VC98\Lib
	$(RUN) cl /nologo /O2 /MT /W3 /Fo$(X):\build\jewel\Arcturus\pack_arcturus.obj /Fe$(X):\build\jewel\Arcturus\pack_arcturus.exe $(X):\tools\pack_arcturus.c
	@set PATH=$(SYSPATH)
	@set INCLUDE=
	@set LIB=
	$(RUN) pack_arcturus.exe "$(X):\build\jewel\Arcturus\arcturus.exe" "$(X):\build\jewel\Arcturus\pack" @launcher.exe images/ images/t0s0.bmp images/t0s1.bmp images/t1s0.bmp images/t1s1.bmp images/hide.bmp
	$(RUN) pack_arcturus.exe --name KWANNY "$(X):\build\jewel\Arcturus\arcturus.exe" "$(X):\build\jewel\Arcturus\pack" images/normal.bmp images/selected.bmp launcher.ini
	$(RUN) pack_arcturus.exe --check "$(X):\build\jewel\Arcturus\arcturus.exe" "$(X):\build\jewel\Arcturus\pack"
	@echo ok> $(X):\build\kit\done-jewel-launcher.txt
