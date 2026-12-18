# tools\make\rotp-launcher.mak - Romance of the Package launcher (Arcturus.exe).
!INCLUDE build\kit\drives.mak
!INCLUDE tools\make\common.mak

rotp-launcher: linkq
	@echo.
	@echo ---- rotp-launcher
	@if exist $(X):\build\kit\done-rotp-launcher.txt del $(X):\build\kit\done-rotp-launcher.txt
	@set TEMP=$(KITTEMP)
	@set TMP=$(KITTEMP)
	@set CL=
	@set _CL_=
	@set LINK=
	@set _LINK_=
	@if not exist $(X):\build\rotp\Arcturus\obj mkdir $(X):\build\rotp\Arcturus\obj
	cd $(X):\src\Arcturus
	@set PATH=$(T):\VC6SP6\VC98\Bin;$(T):\VC6RTM\VC98\Bin;$(SYSPATH)
	@set INCLUDE=$(T):\VC6SP4\VC98\Include;$(T):\VC6RTM\VC98\Include;$(T):\mssdk\include;$(X):\src\Arcturus
	@set LIB=
	$(RUN) cl /nologo /c /O2 /ML /W3 /TP /GX /D ARC_RELEASE_KOREAN /D ARC_RELEASE_ROTP /Fo$(X):\build\rotp\Arcturus\obj\path.obj path.c
	@$(ARK) stamp obj $(X):\build\rotp\Arcturus\obj\path.obj
	$(RUN) cl /nologo /c /O2 /ML /W3 /TP /GX /D ARC_RELEASE_KOREAN /D ARC_RELEASE_ROTP /Fo$(X):\build\rotp\Arcturus\obj\dx_check.obj dx_check.c
	@$(ARK) stamp obj $(X):\build\rotp\Arcturus\obj\dx_check.obj
	$(RUN) cl /nologo /c /O2 /ML /W3 /TP /GX /D ARC_RELEASE_KOREAN /D ARC_RELEASE_ROTP /Fo$(X):\build\rotp\Arcturus\obj\winmain.obj winmain.c
	@$(ARK) stamp obj $(X):\build\rotp\Arcturus\obj\winmain.obj
	$(RUN) cl /nologo /c /O2 /ML /W3 /TP /GX /D ARC_RELEASE_KOREAN /D ARC_RELEASE_ROTP /Fo$(X):\build\rotp\Arcturus\obj\settings.obj settings.c
	@$(ARK) stamp obj $(X):\build\rotp\Arcturus\obj\settings.obj
	$(RUN) cl /nologo /c /O2 /ML /W3 /TP /GX /D ARC_RELEASE_KOREAN /D ARC_RELEASE_ROTP /Fo$(X):\build\rotp\Arcturus\obj\hwconfig.obj hwconfig.c
	@$(ARK) stamp obj $(X):\build\rotp\Arcturus\obj\hwconfig.obj
	$(RUN) cl /nologo /c /O2 /ML /W3 /TP /GX /D ARC_RELEASE_KOREAN /D ARC_RELEASE_ROTP /Fo$(X):\build\rotp\Arcturus\obj\stream.obj stream.c
	@$(ARK) stamp obj $(X):\build\rotp\Arcturus\obj\stream.obj
	@set PATH=$(T):\VS6\VC98\Bin;$(SYSPATH)
	@set INCLUDE=$(T):\VS6\VC98\Include;$(T):\mssdk\include;$(X):\src\Arcturus
	$(RUN) cl /nologo /c /O2 /ML /W3 /TP /GX /D ARC_RELEASE_KOREAN /D ARC_RELEASE_ROTP /Fo$(X):\build\rotp\Arcturus\obj\ini_ui_bmp.obj ini_ui_bmp.c
	@$(ARK) stamp obj $(X):\build\rotp\Arcturus\obj\ini_ui_bmp.obj
	$(ARK) rsrc2res $(X):\prerequisites\exe\rotp\1.13\Arcturus.exe $(X):\build\rotp\Arcturus\Arcturus.res
	@set PATH=$(X):\build\linkq;$(SYSPATH)
	@set INCLUDE=
	@set LIB=$(T):\DX9\lib;$(T):\DXSDK\lib;$(T):\PSDK2003\lib;$(T):\VC6SP6;$(T):\VC6RTM\VC98\Lib
	cd $(X):\build\rotp\Arcturus
	@if exist arcturus_pe.exe del arcturus_pe.exe
	$(RUN) LINK.EXE /nologo /SUBSYSTEM:WINDOWS /MACHINE:X86 /OPT:REF /BASE:0x400000 /MAP:arcturus_pe.map /OUT:arcturus_pe.exe /NODEFAULTLIB:LIBCMT $(X):\build\rotp\Arcturus\obj\path.obj $(X):\build\rotp\Arcturus\obj\dx_check.obj $(X):\build\rotp\Arcturus\obj\winmain.obj $(X):\build\rotp\Arcturus\obj\ini_ui_bmp.obj $(X):\build\rotp\Arcturus\obj\settings.obj $(X):\build\rotp\Arcturus\obj\hwconfig.obj $(X):\build\rotp\Arcturus\obj\stream.obj Arcturus.res ddraw.lib dxguid.lib winmm.lib kernel32.lib user32.lib gdi32.lib advapi32.lib shell32.lib ole32.lib libc.lib libcp.lib
	$(ARK) stamp pe arcturus_pe.exe 41B405D5
	$(ARK) pack $(X):\prerequisites\exe\rotp\1.13\Arcturus.exe $(X):\build\rotp\Arcturus\pack
	copy /b /y arcturus_pe.exe Arcturus.exe
	@if exist pack_arcturus.exe del pack_arcturus.exe
	@set PATH=$(T):\VS6\VC98\Bin;$(SYSPATH)
	@set INCLUDE=$(T):\VS6\VC98\Include
	@set LIB=$(T):\VS6\VC98\Lib
	$(RUN) cl /nologo /O2 /MT /W3 /Fo$(X):\build\rotp\Arcturus\pack_arcturus.obj /Fe$(X):\build\rotp\Arcturus\pack_arcturus.exe $(X):\tools\pack_arcturus.c
	@set PATH=$(SYSPATH)
	@set INCLUDE=
	@set LIB=
	$(RUN) pack_arcturus.exe "$(X):\build\rotp\Arcturus\Arcturus.exe" "$(X):\build\rotp\Arcturus\pack" @arcturus.exe launcher.ini images/ images/hide.bmp images/normal.bmp images/selected.bmp images/t0s0.bmp
	$(RUN) pack_arcturus.exe --name TAIKY "$(X):\build\rotp\Arcturus\Arcturus.exe" "$(X):\build\rotp\Arcturus\pack" images/t0s1.bmp images/t1s0.bmp images/t1s1.bmp
	$(RUN) pack_arcturus.exe --check "$(X):\build\rotp\Arcturus\Arcturus.exe" "$(X):\build\rotp\Arcturus\pack"
	@echo ok> $(X):\build\kit\done-rotp-launcher.txt
