# tools\make\china-launcher.mak - China launcher (Arcturus.exe).
!INCLUDE build\kit\drives.mak
!INCLUDE tools\make\common.mak

china-launcher:
	@echo.
	@echo ---- china-launcher
	@if exist $(X):\build\kit\done-china-launcher.txt del $(X):\build\kit\done-china-launcher.txt
	@set TEMP=$(KITTEMP)
	@set TMP=$(KITTEMP)
	@set CL=
	@set _CL_=
	@set LINK=
	@set _LINK_=
	@if not exist $(X):\build\china\Arcturus\obj mkdir $(X):\build\china\Arcturus\obj
	@if not exist $(X):\build\china\Arcturus\linkbin mkdir $(X):\build\china\Arcturus\linkbin
	@set PATH=$(T):\VC6RTM\VC98\Bin;$(SYSPATH)
	@set INCLUDE=$(T):\VC6RTM\VC98\Include;$(T):\mssdk\include;$(X):\src\Arcturus
	@set LIB=
	cd $(X):\src\Arcturus
	$(RUN) cl /nologo /c /O2 /ML /W3 /TP /GX /D ARC_RELEASE_KOREAN /D ARC_RELEASE_CHINA /Fo$(X):\build\china\Arcturus\obj\path_dx.obj path_dx.c
	@$(ARK) stamp obj $(X):\build\china\Arcturus\obj\path_dx.obj
	$(RUN) cl /nologo /c /O2 /ML /W3 /TP /GX /D ARC_RELEASE_KOREAN /D ARC_RELEASE_CHINA /Fo$(X):\build\china\Arcturus\obj\winmain.obj winmain.c
	@$(ARK) stamp obj $(X):\build\china\Arcturus\obj\winmain.obj
	$(RUN) cl /nologo /c /O2 /ML /W3 /TP /GX /D ARC_RELEASE_KOREAN /D ARC_RELEASE_CHINA /Fo$(X):\build\china\Arcturus\obj\ini_ui.obj ini_ui.c
	@$(ARK) stamp obj $(X):\build\china\Arcturus\obj\ini_ui.obj
	$(RUN) cl /nologo /c /O2 /ML /W3 /TP /GX /D ARC_RELEASE_KOREAN /D ARC_RELEASE_CHINA /Fo$(X):\build\china\Arcturus\obj\bmp.obj bmp.c
	@$(ARK) stamp obj $(X):\build\china\Arcturus\obj\bmp.obj
	$(RUN) cl /nologo /c /O2 /ML /W3 /TP /GX /D ARC_RELEASE_KOREAN /D ARC_RELEASE_CHINA /Fo$(X):\build\china\Arcturus\obj\settings.obj settings.c
	@$(ARK) stamp obj $(X):\build\china\Arcturus\obj\settings.obj
	$(RUN) cl /nologo /c /O2 /ML /W3 /TP /GX /D ARC_RELEASE_KOREAN /D ARC_RELEASE_CHINA /Fo$(X):\build\china\Arcturus\obj\hwconfig.obj hwconfig.c
	@$(ARK) stamp obj $(X):\build\china\Arcturus\obj\hwconfig.obj
	$(RUN) cl /nologo /c /O2 /ML /W3 /TP /GX /D ARC_RELEASE_KOREAN /D ARC_RELEASE_CHINA /Fo$(X):\build\china\Arcturus\obj\stream.obj stream.c
	@$(ARK) stamp obj $(X):\build\china\Arcturus\obj\stream.obj
	$(ARK) rsrc2res $(X):\prerequisites\exe\china\1.13\Arcturus.exe $(X):\build\china\Arcturus\Arcturus.res
	copy /b /y $(T):\linknat\LINK.EXE $(X):\build\china\Arcturus\linkbin\LINK.EXE
	copy /b /y $(T):\linknat\MSPDB60.DLL $(X):\build\china\Arcturus\linkbin\MSPDB60.DLL
	copy /b /y $(T):\linknat\MSDIS110.DLL $(X):\build\china\Arcturus\linkbin\MSDIS110.DLL
	copy /b /y $(T):\VC6RTM\VC98\Bin\CVTRES.EXE $(X):\build\china\Arcturus\linkbin\CVTRES.EXE
	@set PATH=$(X):\build\china\Arcturus\linkbin;$(SYSPATH)
	@set INCLUDE=
	@set LIB=$(T):\mssdk\lib;$(T):\VC6RTM\VC98\Lib
	cd $(X):\build\china\Arcturus
	@if exist Arcturus.exe del Arcturus.exe
	$(RUN) LINK.EXE /nologo /SUBSYSTEM:WINDOWS /MACHINE:X86 /OPT:REF /BASE:0x400000 /MAP:Arcturus.map /OUT:Arcturus.exe /NODEFAULTLIB:LIBCMT $(X):\build\china\Arcturus\obj\path_dx.obj $(X):\build\china\Arcturus\obj\winmain.obj $(X):\build\china\Arcturus\obj\ini_ui.obj $(X):\build\china\Arcturus\obj\bmp.obj $(X):\build\china\Arcturus\obj\settings.obj $(X):\build\china\Arcturus\obj\hwconfig.obj $(X):\build\china\Arcturus\obj\stream.obj Arcturus.res ddraw.lib dxguid.lib winmm.lib kernel32.lib user32.lib gdi32.lib advapi32.lib shell32.lib ole32.lib libc.lib libcp.lib
	$(ARK) stamp pe Arcturus.exe 3E097575
	@echo ok> $(X):\build\kit\done-china-launcher.txt
