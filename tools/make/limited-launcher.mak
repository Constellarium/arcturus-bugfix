# tools\make\limited-launcher.mak - Korean Limited Edition launcher (arcturus.exe).
!INCLUDE build\kit\drives.mak
!INCLUDE tools\make\common.mak

limited-launcher: linkq
	@echo.
	@echo ---- limited-launcher
	@if exist $(X):\build\kit\done-limited-launcher.txt del $(X):\build\kit\done-limited-launcher.txt
	@set TEMP=$(KITTEMP)
	@set TMP=$(KITTEMP)
	@set CL=
	@set _CL_=
	@set LINK=
	@set _LINK_=
	@if not exist $(X):\build\limited\Arcturus\obj mkdir $(X):\build\limited\Arcturus\obj
	@set PATH=$(T):\VC6SP4\VC98\Bin;$(T):\VC6RTM\VC98\Bin;$(SYSPATH)
	@set INCLUDE=$(T):\VC6SP4\VC98\Include;$(T):\VC6RTM\VC98\Include;$(T):\mssdk\include;$(X):\src\Arcturus
	@set LIB=
	cd $(X):\src\Arcturus
	$(RUN) cl /nologo /c /O2 /ML /W3 /TP /GX /D ARC_RELEASE_KOREAN /Fo$(X):\build\limited\Arcturus\obj\path_dx.obj path_dx.c
	@$(ARK) stamp obj $(X):\build\limited\Arcturus\obj\path_dx.obj
	$(RUN) cl /nologo /c /O2 /ML /W3 /TP /GX /D ARC_RELEASE_KOREAN /Fo$(X):\build\limited\Arcturus\obj\winmain.obj winmain.c
	@$(ARK) stamp obj $(X):\build\limited\Arcturus\obj\winmain.obj
	$(RUN) cl /nologo /c /O2 /ML /W3 /TP /GX /D ARC_RELEASE_KOREAN /Fo$(X):\build\limited\Arcturus\obj\ini_ui.obj ini_ui.c
	@$(ARK) stamp obj $(X):\build\limited\Arcturus\obj\ini_ui.obj
	$(RUN) cl /nologo /c /O2 /ML /W3 /TP /GX /D ARC_RELEASE_KOREAN /Fo$(X):\build\limited\Arcturus\obj\bmp.obj bmp.c
	@$(ARK) stamp obj $(X):\build\limited\Arcturus\obj\bmp.obj
	$(RUN) cl /nologo /c /O2 /ML /W3 /TP /GX /D ARC_RELEASE_KOREAN /Fo$(X):\build\limited\Arcturus\obj\settings.obj settings.c
	@$(ARK) stamp obj $(X):\build\limited\Arcturus\obj\settings.obj
	$(RUN) cl /nologo /c /O2 /ML /W3 /TP /GX /D ARC_RELEASE_KOREAN /Fo$(X):\build\limited\Arcturus\obj\hwconfig.obj hwconfig.c
	@$(ARK) stamp obj $(X):\build\limited\Arcturus\obj\hwconfig.obj
	$(RUN) cl /nologo /c /O2 /ML /W3 /TP /GX /D ARC_RELEASE_KOREAN /Fo$(X):\build\limited\Arcturus\obj\stream.obj stream.c
	@$(ARK) stamp obj $(X):\build\limited\Arcturus\obj\stream.obj
	$(ARK) rsrc2res $(X):\prerequisites\exe\limited\1.13\arcturus.exe $(X):\build\limited\Arcturus\Arcturus.res
	@set PATH=$(X):\build\linkq;$(SYSPATH)
	@set INCLUDE=
	@set LIB=$(T):\DX8\lib;$(T):\VC6SP4\VC98\Lib;$(T):\VC6RTM\VC98\Lib
	cd $(X):\build\limited\Arcturus
	@if exist launcher.exe del launcher.exe
	$(RUN) LINK.EXE /nologo /SUBSYSTEM:WINDOWS /MACHINE:X86 /OPT:REF /BASE:0x400000 /MAP:launcher.map /OUT:launcher.exe /NODEFAULTLIB:LIBCMT $(X):\build\limited\Arcturus\obj\path_dx.obj $(X):\build\limited\Arcturus\obj\winmain.obj $(X):\build\limited\Arcturus\obj\ini_ui.obj $(X):\build\limited\Arcturus\obj\bmp.obj $(X):\build\limited\Arcturus\obj\settings.obj $(X):\build\limited\Arcturus\obj\hwconfig.obj $(X):\build\limited\Arcturus\obj\stream.obj Arcturus.res ddraw.lib dxguid.lib winmm.lib kernel32.lib user32.lib gdi32.lib advapi32.lib shell32.lib ole32.lib libc.lib libcp.lib
	$(ARK) stamp pe launcher.exe 3A6802E3
	$(ARK) pack $(X):\prerequisites\exe\limited\1.13\arcturus.exe $(X):\build\limited\Arcturus\pack
	copy /b /y launcher.exe arcturus.exe
	@if exist pack_arcturus.exe del pack_arcturus.exe
	@set PATH=$(T):\VS6\VC98\Bin;$(SYSPATH)
	@set INCLUDE=$(T):\VS6\VC98\Include
	@set LIB=$(T):\VS6\VC98\Lib
	$(RUN) cl /nologo /O2 /MT /W3 /Fo$(X):\build\limited\Arcturus\pack_arcturus.obj /Fe$(X):\build\limited\Arcturus\pack_arcturus.exe $(X):\tools\pack_arcturus.c
	@set PATH=$(SYSPATH)
	@set INCLUDE=
	@set LIB=
	$(RUN) pack_arcturus.exe "$(X):\build\limited\Arcturus\arcturus.exe" "$(X):\build\limited\Arcturus\pack" @launcher.exe images/ images/t0s0.bmp images/t0s1.bmp images/t1s0.bmp images/t1s1.bmp images/hide.bmp
	$(RUN) pack_arcturus.exe --name NOERROR "$(X):\build\limited\Arcturus\arcturus.exe" "$(X):\build\limited\Arcturus\pack" images/normal.bmp images/selected.bmp launcher.ini
	$(RUN) pack_arcturus.exe --check "$(X):\build\limited\Arcturus\arcturus.exe" "$(X):\build\limited\Arcturus\pack"
	@echo ok> $(X):\build\kit\done-limited-launcher.txt
