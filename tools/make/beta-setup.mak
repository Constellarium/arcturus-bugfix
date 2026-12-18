# tools\make\beta-setup.mak - Korean Beta SetUp.exe.
!INCLUDE build\kit\drives.mak
!INCLUDE tools\make\common.mak

beta-setup: linkq
	@echo.
	@echo ---- beta-setup
	@if exist $(X):\build\kit\done-beta-setup.txt del $(X):\build\kit\done-beta-setup.txt
	@set TEMP=$(KITTEMP)
	@set TMP=$(KITTEMP)
	@set CL=
	@set _CL_=
	@set LINK=
	@set _LINK_=
	@if not exist $(X):\build\beta\SetUp\bin mkdir $(X):\build\beta\SetUp\bin
	@if not exist $(X):\build\beta\SetUp\libtool mkdir $(X):\build\beta\SetUp\libtool
	@if not exist $(X):\build\beta\SetUp\obj mkdir $(X):\build\beta\SetUp\obj
	@if not exist $(X):\build\beta\SetUp\fmod mkdir $(X):\build\beta\SetUp\fmod
	copy /b /y $(T):\VC6RTM\VC98\Bin\CL.EXE $(X):\build\beta\SetUp\bin\CL.EXE
	copy /b /y $(T):\VC6RTM\VC98\Bin\MSPDB60.DLL $(X):\build\beta\SetUp\bin\MSPDB60.DLL
	copy /b /y $(T):\sp3\vc98\bin\c1.dll $(X):\build\beta\SetUp\bin\C1.DLL
	copy /b /y $(T):\sp3\vc98\bin\c1xx.dll $(X):\build\beta\SetUp\bin\C1XX.DLL
	copy /b /y $(T):\sp3\os\system\msvcep.dll $(X):\build\beta\SetUp\bin\C2.DLL
	copy /b /y $(T):\sp3\vc98\bin\cvtres.exe $(X):\build\beta\SetUp\bin\CVTRES.EXE
	copy /b /y $(X):\build\linkq\LINK.EXE $(X):\build\beta\SetUp\bin\LINK.EXE
	copy /b /y $(T):\VC6RTM\VC98\Bin\LIB.EXE $(X):\build\beta\SetUp\libtool\LIB.EXE
	copy /b /y $(T):\VC6RTM\VC98\Bin\LINK.EXE $(X):\build\beta\SetUp\libtool\LINK.EXE
	copy /b /y $(T):\VC6RTM\VC98\Bin\MSPDB60.DLL $(X):\build\beta\SetUp\libtool\MSPDB60.DLL
	@set PATH=$(X):\build\beta\SetUp\bin;$(SYSPATH)
	@set INCLUDE=$(T):\sp3\vc98\mfc\include;$(T):\mssdk\include;$(T):\VC6RTM\VC98\Include
	@set LIB=
	cd $(X):\src\SetUp
	@if exist $(X):\build\beta\SetUp\obj\SetUp.pch del $(X):\build\beta\SetUp\obj\SetUp.pch
	$(RUN) CL.EXE /nologo /c /MT /W3 /GX /O2 /D WIN32 /D NDEBUG /D _WINDOWS /D _MBCS /Fp$(X):\build\beta\SetUp\obj\SetUp.pch /Ycstdafx.h /Fo$(X):\build\beta\SetUp\obj\StdAfx.obj StdAfx.cpp
	@$(ARK) stamp obj $(X):\build\beta\SetUp\obj\StdAfx.obj
	$(RUN) CL.EXE /nologo /c /MT /W3 /GX /O2 /D WIN32 /D NDEBUG /D _WINDOWS /D _MBCS /Fp$(X):\build\beta\SetUp\obj\SetUp.pch /Yustdafx.h /Fo$(X):\build\beta\SetUp\obj\AudioSetupDlg.obj AudioSetupDlg.cpp
	@$(ARK) stamp obj $(X):\build\beta\SetUp\obj\AudioSetupDlg.obj
	$(RUN) CL.EXE /nologo /c /MT /W3 /GX /O2 /D WIN32 /D NDEBUG /D _WINDOWS /D _MBCS /Fo$(X):\build\beta\SetUp\obj\D3DEnum.obj D3DEnum.cpp
	@$(ARK) stamp obj $(X):\build\beta\SetUp\obj\D3DEnum.obj
	$(RUN) CL.EXE /nologo /c /MT /W3 /GX /O2 /D WIN32 /D NDEBUG /D _WINDOWS /D _MBCS /Fo$(X):\build\beta\SetUp\obj\D3DUtil.obj D3DUtil.cpp
	@$(ARK) stamp obj $(X):\build\beta\SetUp\obj\D3DUtil.obj
	$(RUN) CL.EXE /nologo /c /MT /W3 /GX /O2 /D WIN32 /D NDEBUG /D _WINDOWS /D _MBCS /Fp$(X):\build\beta\SetUp\obj\SetUp.pch /Yustdafx.h /Fo$(X):\build\beta\SetUp\obj\KeySetupDlg.obj KeySetupDlg.cpp
	@$(ARK) stamp obj $(X):\build\beta\SetUp\obj\KeySetupDlg.obj
	$(RUN) CL.EXE /nologo /c /MT /W3 /GX /O2 /D WIN32 /D NDEBUG /D _WINDOWS /D _MBCS /Fp$(X):\build\beta\SetUp\obj\SetUp.pch /Yustdafx.h /Fo$(X):\build\beta\SetUp\obj\SetUp.obj SetUp.cpp
	@$(ARK) stamp obj $(X):\build\beta\SetUp\obj\SetUp.obj
	$(RUN) CL.EXE /nologo /c /MT /W3 /GX /O2 /D WIN32 /D NDEBUG /D _WINDOWS /D _MBCS /Fp$(X):\build\beta\SetUp\obj\SetUp.pch /Yustdafx.h /Fo$(X):\build\beta\SetUp\obj\SetUpDlg.obj SetUpDlg.cpp
	@$(ARK) stamp obj $(X):\build\beta\SetUp\obj\SetUpDlg.obj
	$(RUN) CL.EXE /nologo /c /MT /W3 /GX /O2 /D WIN32 /D NDEBUG /D _WINDOWS /D _MBCS /Fp$(X):\build\beta\SetUp\obj\SetUp.pch /Yustdafx.h /Fo$(X):\build\beta\SetUp\obj\VideoSetupDlg.obj VideoSetupDlg.cpp
	@$(ARK) stamp obj $(X):\build\beta\SetUp\obj\VideoSetupDlg.obj
	$(ARK) rsrc2res $(X):\prerequisites\exe\beta\SetUp.exe $(X):\build\beta\SetUp\SetUp.res
	@set INCLUDE=$(T):\VC6RTM\VC98\Include
	cd $(X):\build\beta\SetUp\fmod
	$(RUN) $(X):\build\beta\SetUp\bin\CL.EXE /nologo /c /O2 /Zl /Fo$(X):\build\beta\SetUp\fmod\fmodstub.obj $(X):\releases\beta\Arcturus\fmodstub.c
	@$(ARK) stamp obj $(X):\build\beta\SetUp\fmod\fmodstub.obj
	$(RUN) $(X):\build\beta\SetUp\libtool\LINK.EXE /nologo /dll /noentry /link50compat /machine:i386 /def:$(X):\releases\beta\Arcturus\fmod.def /out:fmod.dll fmodstub.obj
	@$(ARK) stamp lib $(X):\build\beta\SetUp\fmod\fmod.lib
	@set INCLUDE=
	@set LIB=$(T):\sp3\vc98\mfc\lib;$(T):\sp3\vc98\lib;$(T):\mssdk\lib;$(T):\VC6RTM\VC98\Lib
	cd $(X):\build\beta\SetUp
	@if exist SetUp.exe del SetUp.exe
	$(RUN) $(X):\build\beta\SetUp\bin\LINK.EXE /nologo /subsystem:windows /incremental:no /machine:I386 /map:SetUp.map /out:SetUp.exe $(X):\build\beta\SetUp\obj\AudioSetupDlg.obj $(X):\build\beta\SetUp\obj\D3DEnum.obj $(X):\build\beta\SetUp\obj\D3DUtil.obj $(X):\build\beta\SetUp\obj\KeySetupDlg.obj $(X):\build\beta\SetUp\obj\SetUp.obj $(X):\build\beta\SetUp\obj\SetUpDlg.obj $(X):\build\beta\SetUp\obj\StdAfx.obj $(X):\build\beta\SetUp\obj\VideoSetupDlg.obj SetUp.res ddraw.lib dxguid.lib $(X):\build\beta\SetUp\fmod\fmod.lib
	$(ARK) stamp pe SetUp.exe 389C61E4
	@echo ok> $(X):\build\kit\done-beta-setup.txt
