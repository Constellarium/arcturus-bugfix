# tools\make\e3-launcher.mak - E3 2001 English demo launcher (Launcher.exe).
!INCLUDE build\kit\drives.mak
!INCLUDE tools\make\common.mak

e3-launcher: linkq
	@echo.
	@echo ---- e3-launcher
	@if exist $(X):\build\kit\done-e3-launcher.txt del $(X):\build\kit\done-e3-launcher.txt
	@set TEMP=$(KITTEMP)
	@set TMP=$(KITTEMP)
	@set CL=
	@set _CL_=
	@set LINK=
	@set _LINK_=
	@if not exist $(X):\build\e3\Arcturus\obj mkdir $(X):\build\e3\Arcturus\obj
	@if not exist $(X):\build\e3\Arcturus\linkbin mkdir $(X):\build\e3\Arcturus\linkbin
	cd $(X):\src\Arcturus
	@set PATH=$(T):\VC6SP4\VC98\Bin;$(T):\VC6RTM\VC98\Bin;$(SYSPATH)
	@set INCLUDE=$(T):\VC6SP4\VC98\Include;$(T):\VC6RTM\VC98\Include;$(T):\mssdk\include;$(X):\src\Arcturus
	@set LIB=
	$(RUN) cl /nologo /c /O2 /ML /W3 /TP /GX /D ARC_RELEASE_KOREAN /D ARC_RELEASE_E3 /Fo$(X):\build\e3\Arcturus\obj\path_dx.obj path_dx.c
	@$(ARK) stamp obj $(X):\build\e3\Arcturus\obj\path_dx.obj
	$(RUN) cl /nologo /c /O2 /ML /W3 /TP /GX /D ARC_RELEASE_KOREAN /D ARC_RELEASE_E3 /Fo$(X):\build\e3\Arcturus\obj\winmain.obj winmain.c
	@$(ARK) stamp obj $(X):\build\e3\Arcturus\obj\winmain.obj
	$(RUN) cl /nologo /c /O2 /ML /W3 /TP /GX /D ARC_RELEASE_KOREAN /D ARC_RELEASE_E3 /Fo$(X):\build\e3\Arcturus\obj\settings.obj settings.c
	@$(ARK) stamp obj $(X):\build\e3\Arcturus\obj\settings.obj
	$(RUN) cl /nologo /c /O2 /ML /W3 /TP /GX /D ARC_RELEASE_KOREAN /D ARC_RELEASE_E3 /Fo$(X):\build\e3\Arcturus\obj\stream.obj stream.c
	@$(ARK) stamp obj $(X):\build\e3\Arcturus\obj\stream.obj
	@set PATH=$(T):\VC6RTM\VC98\Bin;$(SYSPATH)
	@set INCLUDE=$(T):\VC6RTM\VC98\Include;$(T):\mssdk\include;$(X):\src\Arcturus
	$(RUN) cl /nologo /c /O2 /ML /W3 /TP /GX /D ARC_RELEASE_KOREAN /D ARC_RELEASE_E3 /Fo$(X):\build\e3\Arcturus\obj\ini_ui.obj ini_ui.c
	@$(ARK) stamp obj $(X):\build\e3\Arcturus\obj\ini_ui.obj
	$(RUN) cl /nologo /c /O2 /ML /W3 /TP /GX /D ARC_RELEASE_KOREAN /D ARC_RELEASE_E3 /Fo$(X):\build\e3\Arcturus\obj\bmp.obj bmp.c
	@$(ARK) stamp obj $(X):\build\e3\Arcturus\obj\bmp.obj
	$(RUN) cl /nologo /c /O2 /ML /W3 /TP /GX /D ARC_RELEASE_KOREAN /D ARC_RELEASE_E3 /Fo$(X):\build\e3\Arcturus\obj\hwconfig.obj hwconfig.c
	@$(ARK) stamp obj $(X):\build\e3\Arcturus\obj\hwconfig.obj
	$(ARK) rsrc2res $(X):\prerequisites\exe\e3\Launcher.exe $(X):\build\e3\Arcturus\Arcturus.res
	copy /b /y $(X):\build\linkq\LINK.EXE $(X):\build\e3\Arcturus\linkbin\LINK.EXE
	copy /b /y $(T):\linknat\MSPDB60.DLL $(X):\build\e3\Arcturus\linkbin\MSPDB60.DLL
	copy /b /y $(T):\linknat\MSDIS110.DLL $(X):\build\e3\Arcturus\linkbin\MSDIS110.DLL
	copy /b /y $(T):\VC6RTM\VC98\Bin\CVTRES.EXE $(X):\build\e3\Arcturus\linkbin\CVTRES.EXE
	@set PATH=$(X):\build\e3\Arcturus\linkbin;$(SYSPATH)
	@set INCLUDE=
	@set LIB=$(T):\mssdk\lib;$(T):\VC6RTM\VC98\Lib
	cd $(X):\build\e3\Arcturus
	@if exist Launcher.exe del Launcher.exe
	$(RUN) LINK.EXE /nologo /SUBSYSTEM:WINDOWS /MACHINE:X86 /OPT:REF /BASE:0x400000 /MAP:Launcher.map /OUT:Launcher.exe /NODEFAULTLIB:LIBCMT $(X):\build\e3\Arcturus\obj\path_dx.obj $(X):\build\e3\Arcturus\obj\winmain.obj $(X):\build\e3\Arcturus\obj\ini_ui.obj $(X):\build\e3\Arcturus\obj\bmp.obj $(X):\build\e3\Arcturus\obj\settings.obj $(X):\build\e3\Arcturus\obj\hwconfig.obj $(X):\build\e3\Arcturus\obj\stream.obj Arcturus.res ddraw.lib dxguid.lib winmm.lib kernel32.lib user32.lib gdi32.lib advapi32.lib shell32.lib ole32.lib libc.lib libcp.lib
	$(ARK) stamp pe Launcher.exe 3A31F872
	@echo ok> $(X):\build\kit\done-e3-launcher.txt
