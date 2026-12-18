# tools\make\trial1999.mak - Korean trial game, Dec 1999 (ArcturusDx.exe).
# Run through the root Makefile (nmake trial1999), which first runs "arckit prepare":
# that maps X: (this folder) and T: (prerequisites\toolchain) and writes build\kit\drives.mak.
# Every compile and link command of this release is below, in build order.
# Generated from the reference build; keep flags and order as they are (the
# output must stay byte-identical).

!INCLUDE build\kit\drives.mak
!INCLUDE tools\make\common.mak

trial1999: linkq
	@echo.
	@echo ---- trial1999
	@if exist $(X):\build\kit\done-trial1999.txt del $(X):\build\kit\done-trial1999.txt
	@set TEMP=$(KITTEMP)
	@set TMP=$(KITTEMP)
	@set CL=
	@set _CL_=
	@set LINK=
	@set _LINK_=
	@if not exist $(X):\build\trial1999\bin mkdir $(X):\build\trial1999\bin
	@if not exist $(X):\build\trial1999\obj mkdir $(X):\build\trial1999\obj
	@if not exist $(X):\build\trial1999\arcexe-src mkdir $(X):\build\trial1999\arcexe-src
	@if not exist $(X):\build\trial1999\real mkdir $(X):\build\trial1999\real
# the compiler of this release: RTM CL 12.00.8168 with the SP3 front/back ends; LINK 8447 (patched)
	copy /b /y $(T):\VC6RTM\VC98\Bin\CL.EXE $(X):\build\trial1999\bin\CL.EXE
	copy /b /y $(T):\VC6RTM\VC98\Bin\MSPDB60.DLL $(X):\build\trial1999\bin\MSPDB60.DLL
	copy /b /y $(T):\sp3\vc98\bin\c1.dll $(X):\build\trial1999\bin\C1.DLL
	copy /b /y $(T):\sp3\vc98\bin\c1xx.dll $(X):\build\trial1999\bin\C1XX.DLL
	copy /b /y $(T):\sp3\os\system\msvcep.dll $(X):\build\trial1999\bin\C2.DLL
	copy /b /y $(T):\sp3\vc98\bin\link.exe $(X):\build\trial1999\bin\LINK.EXE
	copy /b /y $(T):\sp3\vc98\bin\cvtres.exe $(X):\build\trial1999\bin\CVTRES.EXE
	@$(ARK) check 1ce7fc463e0b85372bf729c420da8f8b0aaec023 $(X):\build\trial1999\bin\CL.EXE 9b4b7d00250effada4ec6b276b5105cacf776b46 $(X):\build\trial1999\bin\MSPDB60.DLL a9b1adc0e8cbaf8db22c08d824ed4e31ae7e2c5c $(X):\build\trial1999\bin\C1.DLL a01ae99387f9faba063f37a790255cf4dbf7ba1f $(X):\build\trial1999\bin\C1XX.DLL 8cb2e3fa34c2b5b9bfb52a46ba2218ff86136b61 $(X):\build\trial1999\bin\C2.DLL 1a3a1b2b18dcd8509305f67f8430f441d627250f $(X):\build\trial1999\bin\LINK.EXE fa3c0f07035d814b11f1d461f695d31f8f1568a3 $(X):\build\trial1999\bin\CVTRES.EXE
# Windows ignores a local msvcrt.dll, so the patched LINK (same 8447) replaces it
	copy /b /y $(X):\build\linkq\LINK.EXE $(X):\build\trial1999\bin\LINK.EXE
	@$(ARK) check 2baab8a93e315693f3557f79c7e75988c2bf1264 $(T):\VC6RTM\VC98\Lib\LIBC.LIB 71b3e7fa3afe8c4db87127acee5c5261e13c7ba7 $(T):\VC6RTM\VC98\Lib\LIBCP.LIB c1aa3076ed46f9a3750f8374d75ac059ee5188da $(T):\VC6RTM\VC98\Lib\OLDNAMES.LIB
	copy /b /y $(X):\src\ArcExe\ccontext.cpp $(X):\build\trial1999\arcexe-src\ccontext.cpp
	copy /b /y $(X):\src\ArcExe\cview.cpp $(X):\build\trial1999\arcexe-src\cview.cpp
	copy /b /y $(X):\src\ArcExe\namemap.cpp $(X):\build\trial1999\arcexe-src\namemap.cpp
	copy /b /y $(X):\src\ArcExe\fieldplayer_util.cpp $(X):\build\trial1999\arcexe-src\fieldplayer_util.cpp
# compile
	@set PATH=$(SYSPATH)
	@set INCLUDE=$(T):\mssdk\include;$(T):\VC6RTM\VC98\Include;$(X):\releases\trial1999\src;$(X):\src\ArcExe
	@set LIB=
	cd $(X):\releases\trial1999\src
	$(RUN) $(X):\build\trial1999\bin\CL.EXE /nologo /c /O2 /Gd /GX /GR /ML /W3 /TP /D WIN32 /D _WINDOWS /D NDEBUG /D _MBCS /D DIRECTINPUT_VERSION=0x0700 /D ARC_RELEASE_TRIAL1999 /FAs /Fa$(X):\build\trial1999\obj\act_res.asm /Fo$(X):\build\trial1999\obj\act_res.obj $(X):\releases\trial1999\src\act_res.cpp
	@$(ARK) stamp obj $(X):\build\trial1999\obj\act_res.obj
	$(RUN) $(X):\build\trial1999\bin\CL.EXE /nologo /c /O2 /Gd /GX /GR /ML /W3 /TP /D WIN32 /D _WINDOWS /D NDEBUG /D _MBCS /D DIRECTINPUT_VERSION=0x0700 /D ARC_RELEASE_TRIAL1999 /FAs /Fa$(X):\build\trial1999\obj\actor2d.asm /Fo$(X):\build\trial1999\obj\actor2d.obj $(X):\releases\trial1999\src\actor2d.cpp
	@$(ARK) stamp obj $(X):\build\trial1999\obj\actor2d.obj
	$(RUN) $(X):\build\trial1999\bin\CL.EXE /nologo /c /O2 /Gd /GX /GR /ML /W3 /TP /D WIN32 /D _WINDOWS /D NDEBUG /D _MBCS /D DIRECTINPUT_VERSION=0x0700 /D ARC_RELEASE_TRIAL1999 /FAs /Fa$(X):\build\trial1999\obj\actor3d.asm /Fo$(X):\build\trial1999\obj\actor3d.obj $(X):\releases\trial1999\src\actor3d.cpp
	@$(ARK) stamp obj $(X):\build\trial1999\obj\actor3d.obj
	$(RUN) $(X):\build\trial1999\bin\CL.EXE /nologo /c /O2 /Gd /GX /GR /ML /W3 /TP /D WIN32 /D _WINDOWS /D NDEBUG /D _MBCS /D DIRECTINPUT_VERSION=0x0700 /D ARC_RELEASE_TRIAL1999 /FAs /Fa$(X):\build\trial1999\obj\actor_draw.asm /Fo$(X):\build\trial1999\obj\actor_draw.obj $(X):\releases\trial1999\src\actor_draw.cpp
	@$(ARK) stamp obj $(X):\build\trial1999\obj\actor_draw.obj
	$(RUN) $(X):\build\trial1999\bin\CL.EXE /nologo /c /O2 /Gd /GX /GR /ML /W3 /TP /D WIN32 /D _WINDOWS /D NDEBUG /D _MBCS /D DIRECTINPUT_VERSION=0x0700 /D ARC_RELEASE_TRIAL1999 /FAs /Fa$(X):\build\trial1999\obj\animkeys.asm /Fo$(X):\build\trial1999\obj\animkeys.obj $(X):\releases\trial1999\src\animkeys.cpp
	@$(ARK) stamp obj $(X):\build\trial1999\obj\animkeys.obj
	$(RUN) $(X):\build\trial1999\bin\CL.EXE /nologo /c /O2 /Gd /GX /GR /ML /W3 /TP /D WIN32 /D _WINDOWS /D NDEBUG /D _MBCS /D DIRECTINPUT_VERSION=0x0700 /D ARC_RELEASE_TRIAL1999 /FAs /Fa$(X):\build\trial1999\obj\arcturus3dactor.asm /Fo$(X):\build\trial1999\obj\arcturus3dactor.obj $(X):\releases\trial1999\src\arcturus3dactor.cpp
	@$(ARK) stamp obj $(X):\build\trial1999\obj\arcturus3dactor.obj
	$(RUN) $(X):\build\trial1999\bin\CL.EXE /nologo /c /O2 /Gd /GX /GR /ML /W3 /TP /D WIN32 /D _WINDOWS /D NDEBUG /D _MBCS /D DIRECTINPUT_VERSION=0x0700 /D ARC_RELEASE_TRIAL1999 /FAs /Fa$(X):\build\trial1999\obj\arcturus_actor.asm /Fo$(X):\build\trial1999\obj\arcturus_actor.obj $(X):\releases\trial1999\src\arcturus_actor.cpp
	@$(ARK) stamp obj $(X):\build\trial1999\obj\arcturus_actor.obj
	$(RUN) $(X):\build\trial1999\bin\CL.EXE /nologo /c /O2 /Gd /GX /GR /ML /W3 /TP /D WIN32 /D _WINDOWS /D NDEBUG /D _MBCS /D DIRECTINPUT_VERSION=0x0700 /D ARC_RELEASE_TRIAL1999 /FAs /Fa$(X):\build\trial1999\obj\arcturus_context.asm /Fo$(X):\build\trial1999\obj\arcturus_context.obj $(X):\releases\trial1999\src\arcturus_context.cpp
	@$(ARK) stamp obj $(X):\build\trial1999\obj\arcturus_context.obj
	$(RUN) $(X):\build\trial1999\bin\CL.EXE /nologo /c /O2 /Gd /GX /GR /ML /W3 /TP /D WIN32 /D _WINDOWS /D NDEBUG /D _MBCS /D DIRECTINPUT_VERSION=0x0700 /D ARC_RELEASE_TRIAL1999 /FAs /Fa$(X):\build\trial1999\obj\arcturus_frame.asm /Fo$(X):\build\trial1999\obj\arcturus_frame.obj $(X):\releases\trial1999\src\arcturus_frame.cpp
	@$(ARK) stamp obj $(X):\build\trial1999\obj\arcturus_frame.obj
	$(RUN) $(X):\build\trial1999\bin\CL.EXE /nologo /c /O2 /Gd /GX /GR /ML /W3 /TP /D WIN32 /D _WINDOWS /D NDEBUG /D _MBCS /D DIRECTINPUT_VERSION=0x0700 /D ARC_RELEASE_TRIAL1999 /FAs /Fa$(X):\build\trial1999\obj\audio.asm /Fo$(X):\build\trial1999\obj\audio.obj $(X):\releases\trial1999\src\audio.cpp
	@$(ARK) stamp obj $(X):\build\trial1999\obj\audio.obj
	$(RUN) $(X):\build\trial1999\bin\CL.EXE /nologo /c /O2 /Gd /GX /GR /ML /W3 /TP /D WIN32 /D _WINDOWS /D NDEBUG /D _MBCS /D DIRECTINPUT_VERSION=0x0700 /D ARC_RELEASE_TRIAL1999 /FAs /Fa$(X):\build\trial1999\obj\battle_actor.asm /Fo$(X):\build\trial1999\obj\battle_actor.obj $(X):\releases\trial1999\src\battle_actor.cpp
	@$(ARK) stamp obj $(X):\build\trial1999\obj\battle_actor.obj
	$(RUN) $(X):\build\trial1999\bin\CL.EXE /nologo /c /O2 /Gd /GX /GR /ML /W3 /TP /D WIN32 /D _WINDOWS /D NDEBUG /D _MBCS /D DIRECTINPUT_VERSION=0x0700 /D ARC_RELEASE_TRIAL1999 /FAs /Fa$(X):\build\trial1999\obj\battle_effect.asm /Fo$(X):\build\trial1999\obj\battle_effect.obj $(X):\releases\trial1999\src\battle_effect.cpp
	@$(ARK) stamp obj $(X):\build\trial1999\obj\battle_effect.obj
	$(RUN) $(X):\build\trial1999\bin\CL.EXE /nologo /c /O2 /Gd /GX /GR /ML /W3 /TP /D WIN32 /D _WINDOWS /D NDEBUG /D _MBCS /D DIRECTINPUT_VERSION=0x0700 /D ARC_RELEASE_TRIAL1999 /FAs /Fa$(X):\build\trial1999\obj\battle_enemy.asm /Fo$(X):\build\trial1999\obj\battle_enemy.obj $(X):\releases\trial1999\src\battle_enemy.cpp
	@$(ARK) stamp obj $(X):\build\trial1999\obj\battle_enemy.obj
	$(RUN) $(X):\build\trial1999\bin\CL.EXE /nologo /c /O2 /Gd /GX /GR /ML /W3 /TP /D WIN32 /D _WINDOWS /D NDEBUG /D _MBCS /D DIRECTINPUT_VERSION=0x0700 /D ARC_RELEASE_TRIAL1999 /FAs /Fa$(X):\build\trial1999\obj\battle_frame.asm /Fo$(X):\build\trial1999\obj\battle_frame.obj $(X):\releases\trial1999\src\battle_frame.cpp
	@$(ARK) stamp obj $(X):\build\trial1999\obj\battle_frame.obj
	$(RUN) $(X):\build\trial1999\bin\CL.EXE /nologo /c /O2 /Gd /GX /GR /ML /W3 /TP /D WIN32 /D _WINDOWS /D NDEBUG /D _MBCS /D DIRECTINPUT_VERSION=0x0700 /D ARC_RELEASE_TRIAL1999 /FAs /Fa$(X):\build\trial1999\obj\battle_menu.asm /Fo$(X):\build\trial1999\obj\battle_menu.obj $(X):\releases\trial1999\src\battle_menu.cpp
	@$(ARK) stamp obj $(X):\build\trial1999\obj\battle_menu.obj
	$(RUN) $(X):\build\trial1999\bin\CL.EXE /nologo /c /O2 /Gd /GX /GR /ML /W3 /TP /D WIN32 /D _WINDOWS /D NDEBUG /D _MBCS /D DIRECTINPUT_VERSION=0x0700 /D ARC_RELEASE_TRIAL1999 /FAs /Fa$(X):\build\trial1999\obj\battle_player.asm /Fo$(X):\build\trial1999\obj\battle_player.obj $(X):\releases\trial1999\src\battle_player.cpp
	@$(ARK) stamp obj $(X):\build\trial1999\obj\battle_player.obj
	$(RUN) $(X):\build\trial1999\bin\CL.EXE /nologo /c /O2 /Gd /GX /GR /ML /W3 /TP /D WIN32 /D _WINDOWS /D NDEBUG /D _MBCS /D DIRECTINPUT_VERSION=0x0700 /D ARC_RELEASE_TRIAL1999 /FAs /Fa$(X):\build\trial1999\obj\c3dcontext.asm /Fo$(X):\build\trial1999\obj\c3dcontext.obj $(X):\releases\trial1999\src\c3dcontext.cpp
	@$(ARK) stamp obj $(X):\build\trial1999\obj\c3dcontext.obj
	$(RUN) $(X):\build\trial1999\bin\CL.EXE /nologo /c /O2 /Gd /GX /GR /ML /W3 /TP /D WIN32 /D _WINDOWS /D NDEBUG /D _MBCS /D DIRECTINPUT_VERSION=0x0700 /D ARC_RELEASE_TRIAL1999 /FAs /Fa$(X):\build\trial1999\obj\c3dframe.asm /Fo$(X):\build\trial1999\obj\c3dframe.obj $(X):\releases\trial1999\src\c3dframe.cpp
	@$(ARK) stamp obj $(X):\build\trial1999\obj\c3dframe.obj
	$(RUN) $(X):\build\trial1999\bin\CL.EXE /nologo /c /O2 /Gd /GX /GR /ML /W3 /TP /D WIN32 /D _WINDOWS /D NDEBUG /D _MBCS /D DIRECTINPUT_VERSION=0x0700 /D ARC_RELEASE_TRIAL1999 /FAs /Fa$(X):\build\trial1999\obj\c3dview.asm /Fo$(X):\build\trial1999\obj\c3dview.obj $(X):\releases\trial1999\src\c3dview.cpp
	@$(ARK) stamp obj $(X):\build\trial1999\obj\c3dview.obj
	$(RUN) $(X):\build\trial1999\bin\CL.EXE /nologo /c /O2 /Gd /GX /GR /ML /W3 /TP /D WIN32 /D _WINDOWS /D NDEBUG /D _MBCS /D DIRECTINPUT_VERSION=0x0700 /D ARC_RELEASE_TRIAL1999 /FAs /Fa$(X):\build\trial1999\obj\carcturusview.asm /Fo$(X):\build\trial1999\obj\carcturusview.obj $(X):\releases\trial1999\src\carcturusview.cpp
	@$(ARK) stamp obj $(X):\build\trial1999\obj\carcturusview.obj
	$(RUN) $(X):\build\trial1999\bin\CL.EXE /nologo /c /O2 /Gd /GX /GR /ML /W3 /TP /D WIN32 /D _WINDOWS /D NDEBUG /D _MBCS /D DIRECTINPUT_VERSION=0x0700 /D ARC_RELEASE_TRIAL1999 /FAs /Fa$(X):\build\trial1999\obj\cframe.asm /Fo$(X):\build\trial1999\obj\cframe.obj $(X):\releases\trial1999\src\cframe.cpp
	@$(ARK) stamp obj $(X):\build\trial1999\obj\cframe.obj
	$(RUN) $(X):\build\trial1999\bin\CL.EXE /nologo /c /O2 /Gd /GX /GR /ML /W3 /TP /D WIN32 /D _WINDOWS /D NDEBUG /D _MBCS /D DIRECTINPUT_VERSION=0x0700 /D ARC_RELEASE_TRIAL1999 /FAs /Fa$(X):\build\trial1999\obj\crc2d.asm /Fo$(X):\build\trial1999\obj\crc2d.obj $(X):\releases\trial1999\src\crc2d.cpp
	@$(ARK) stamp obj $(X):\build\trial1999\obj\crc2d.obj
	$(RUN) $(X):\build\trial1999\bin\CL.EXE /nologo /c /O2 /Gd /GX /GR /ML /W3 /TP /D WIN32 /D _WINDOWS /D NDEBUG /D _MBCS /D DIRECTINPUT_VERSION=0x0700 /D ARC_RELEASE_TRIAL1999 /FAs /Fa$(X):\build\trial1999\obj\decal.asm /Fo$(X):\build\trial1999\obj\decal.obj $(X):\releases\trial1999\src\decal.cpp
	@$(ARK) stamp obj $(X):\build\trial1999\obj\decal.obj
	$(RUN) $(X):\build\trial1999\bin\CL.EXE /nologo /c /O2 /Gd /GX /GR /ML /W3 /TP /D WIN32 /D _WINDOWS /D NDEBUG /D _MBCS /D DIRECTINPUT_VERSION=0x0700 /D ARC_RELEASE_TRIAL1999 /FAs /Fa$(X):\build\trial1999\obj\effects.asm /Fo$(X):\build\trial1999\obj\effects.obj $(X):\releases\trial1999\src\effects.cpp
	@$(ARK) stamp obj $(X):\build\trial1999\obj\effects.obj
	$(RUN) $(X):\build\trial1999\bin\CL.EXE /nologo /c /O2 /Gd /GX /GR /ML /W3 /TP /D WIN32 /D _WINDOWS /D NDEBUG /D _MBCS /D DIRECTINPUT_VERSION=0x0700 /D ARC_RELEASE_TRIAL1999 /FAs /Fa$(X):\build\trial1999\obj\field_frame.asm /Fo$(X):\build\trial1999\obj\field_frame.obj $(X):\releases\trial1999\src\field_frame.cpp
	@$(ARK) stamp obj $(X):\build\trial1999\obj\field_frame.obj
	$(RUN) $(X):\build\trial1999\bin\CL.EXE /nologo /c /O2 /Gd /GX /GR /ML /W3 /TP /D WIN32 /D _WINDOWS /D NDEBUG /D _MBCS /D DIRECTINPUT_VERSION=0x0700 /D ARC_RELEASE_TRIAL1999 /FAs /Fa$(X):\build\trial1999\obj\field_script.asm /Fo$(X):\build\trial1999\obj\field_script.obj $(X):\releases\trial1999\src\field_script.cpp
	@$(ARK) stamp obj $(X):\build\trial1999\obj\field_script.obj
	$(RUN) $(X):\build\trial1999\bin\CL.EXE /nologo /c /O2 /Gd /GX /GR /ML /W3 /TP /D WIN32 /D _WINDOWS /D NDEBUG /D _MBCS /D DIRECTINPUT_VERSION=0x0700 /D ARC_RELEASE_TRIAL1999 /FAs /Fa$(X):\build\trial1999\obj\field_warp.asm /Fo$(X):\build\trial1999\obj\field_warp.obj $(X):\releases\trial1999\src\field_warp.cpp
	@$(ARK) stamp obj $(X):\build\trial1999\obj\field_warp.obj
	$(RUN) $(X):\build\trial1999\bin\CL.EXE /nologo /c /O2 /Gd /GX /GR /ML /W3 /TP /D WIN32 /D _WINDOWS /D NDEBUG /D _MBCS /D DIRECTINPUT_VERSION=0x0700 /D ARC_RELEASE_TRIAL1999 /FAs /Fa$(X):\build\trial1999\obj\fieldzone.asm /Fo$(X):\build\trial1999\obj\fieldzone.obj $(X):\releases\trial1999\src\fieldzone.cpp
	@$(ARK) stamp obj $(X):\build\trial1999\obj\fieldzone.obj
	$(RUN) $(X):\build\trial1999\bin\CL.EXE /nologo /c /O2 /Gd /GX /GR /ML /W3 /TP /D WIN32 /D _WINDOWS /D NDEBUG /D _MBCS /D DIRECTINPUT_VERSION=0x0700 /D ARC_RELEASE_TRIAL1999 /FAs /Fa$(X):\build\trial1999\obj\filestream.asm /Fo$(X):\build\trial1999\obj\filestream.obj $(X):\releases\trial1999\src\filestream.cpp
	@$(ARK) stamp obj $(X):\build\trial1999\obj\filestream.obj
	$(RUN) $(X):\build\trial1999\bin\CL.EXE /nologo /c /O2 /Gd /GX /GR /ML /W3 /TP /D WIN32 /D _WINDOWS /D NDEBUG /D _MBCS /D DIRECTINPUT_VERSION=0x0700 /D ARC_RELEASE_TRIAL1999 /FAs /Fa$(X):\build\trial1999\obj\gamedata.asm /Fo$(X):\build\trial1999\obj\gamedata.obj $(X):\releases\trial1999\src\gamedata.cpp
	@$(ARK) stamp obj $(X):\build\trial1999\obj\gamedata.obj
	$(RUN) $(X):\build\trial1999\bin\CL.EXE /nologo /c /O2 /Gd /GX /GR /ML /W3 /TP /D WIN32 /D _WINDOWS /D NDEBUG /D _MBCS /D DIRECTINPUT_VERSION=0x0700 /D ARC_RELEASE_TRIAL1999 /FAs /Fa$(X):\build\trial1999\obj\ground.asm /Fo$(X):\build\trial1999\obj\ground.obj $(X):\releases\trial1999\src\ground.cpp
	@$(ARK) stamp obj $(X):\build\trial1999\obj\ground.obj
	$(RUN) $(X):\build\trial1999\bin\CL.EXE /nologo /c /O2 /Gd /GX /GR /ML /W3 /TP /D WIN32 /D _WINDOWS /D NDEBUG /D _MBCS /D DIRECTINPUT_VERSION=0x0700 /D ARC_RELEASE_TRIAL1999 /FAs /Fa$(X):\build\trial1999\obj\input.asm /Fo$(X):\build\trial1999\obj\input.obj $(X):\releases\trial1999\src\input.cpp
	@$(ARK) stamp obj $(X):\build\trial1999\obj\input.obj
	$(RUN) $(X):\build\trial1999\bin\CL.EXE /nologo /c /O2 /Gd /GX /GR /ML /W3 /TP /D WIN32 /D _WINDOWS /D NDEBUG /D _MBCS /D DIRECTINPUT_VERSION=0x0700 /D ARC_RELEASE_TRIAL1999 /FAs /Fa$(X):\build\trial1999\obj\macro_actor.asm /Fo$(X):\build\trial1999\obj\macro_actor.obj $(X):\releases\trial1999\src\macro_actor.cpp
	@$(ARK) stamp obj $(X):\build\trial1999\obj\macro_actor.obj
	$(RUN) $(X):\build\trial1999\bin\CL.EXE /nologo /c /O2 /Gd /GX /GR /ML /W3 /TP /D WIN32 /D _WINDOWS /D NDEBUG /D _MBCS /D DIRECTINPUT_VERSION=0x0700 /D ARC_RELEASE_TRIAL1999 /FAs /Fa$(X):\build\trial1999\obj\macro_frame.asm /Fo$(X):\build\trial1999\obj\macro_frame.obj $(X):\releases\trial1999\src\macro_frame.cpp
	@$(ARK) stamp obj $(X):\build\trial1999\obj\macro_frame.obj
	$(RUN) $(X):\build\trial1999\bin\CL.EXE /nologo /c /O2 /Gd /GX /GR /ML /W3 /TP /D WIN32 /D _WINDOWS /D NDEBUG /D _MBCS /D DIRECTINPUT_VERSION=0x0700 /D ARC_RELEASE_TRIAL1999 /FAs /Fa$(X):\build\trial1999\obj\macrores.asm /Fo$(X):\build\trial1999\obj\macrores.obj $(X):\releases\trial1999\src\macrores.cpp
	@$(ARK) stamp obj $(X):\build\trial1999\obj\macrores.obj
	$(RUN) $(X):\build\trial1999\bin\CL.EXE /nologo /c /O2 /Gd /GX /GR /ML /W3 /TP /D WIN32 /D _WINDOWS /D NDEBUG /D _MBCS /D DIRECTINPUT_VERSION=0x0700 /D ARC_RELEASE_TRIAL1999 /FAs /Fa$(X):\build\trial1999\obj\math3d.asm /Fo$(X):\build\trial1999\obj\math3d.obj $(X):\releases\trial1999\src\math3d.cpp
	@$(ARK) stamp obj $(X):\build\trial1999\obj\math3d.obj
	$(RUN) $(X):\build\trial1999\bin\CL.EXE /nologo /c /O2 /Gd /GX /GR /ML /W3 /TP /D WIN32 /D _WINDOWS /D NDEBUG /D _MBCS /D DIRECTINPUT_VERSION=0x0700 /D ARC_RELEASE_TRIAL1999 /FAs /Fa$(X):\build\trial1999\obj\menus.asm /Fo$(X):\build\trial1999\obj\menus.obj $(X):\releases\trial1999\src\menus.cpp
	@$(ARK) stamp obj $(X):\build\trial1999\obj\menus.obj
	$(RUN) $(X):\build\trial1999\bin\CL.EXE /nologo /c /O2 /Gd /GX /GR /ML /W3 /TP /D WIN32 /D _WINDOWS /D NDEBUG /D _MBCS /D DIRECTINPUT_VERSION=0x0700 /D ARC_RELEASE_TRIAL1999 /FAs /Fa$(X):\build\trial1999\obj\mesh.asm /Fo$(X):\build\trial1999\obj\mesh.obj $(X):\releases\trial1999\src\mesh.cpp
	@$(ARK) stamp obj $(X):\build\trial1999\obj\mesh.obj
	$(RUN) $(X):\build\trial1999\bin\CL.EXE /nologo /c /O2 /Gd /GX /GR /ML /W3 /TP /D WIN32 /D _WINDOWS /D NDEBUG /D _MBCS /D DIRECTINPUT_VERSION=0x0700 /D ARC_RELEASE_TRIAL1999 /FAs /Fa$(X):\build\trial1999\obj\model_res.asm /Fo$(X):\build\trial1999\obj\model_res.obj $(X):\releases\trial1999\src\model_res.cpp
	@$(ARK) stamp obj $(X):\build\trial1999\obj\model_res.obj
	$(RUN) $(X):\build\trial1999\bin\CL.EXE /nologo /c /O2 /Gd /GX /GR /ML /W3 /TP /D WIN32 /D _WINDOWS /D NDEBUG /D _MBCS /D DIRECTINPUT_VERSION=0x0700 /D ARC_RELEASE_TRIAL1999 /FAs /Fa$(X):\build\trial1999\obj\picklist.asm /Fo$(X):\build\trial1999\obj\picklist.obj $(X):\releases\trial1999\src\picklist.cpp
	@$(ARK) stamp obj $(X):\build\trial1999\obj\picklist.obj
	$(RUN) $(X):\build\trial1999\bin\CL.EXE /nologo /c /O2 /Gd /GX /GR /ML /W3 /TP /D WIN32 /D _WINDOWS /D NDEBUG /D _MBCS /D DIRECTINPUT_VERSION=0x0700 /D ARC_RELEASE_TRIAL1999 /FAs /Fa$(X):\build\trial1999\obj\player.asm /Fo$(X):\build\trial1999\obj\player.obj $(X):\releases\trial1999\src\player.cpp
	@$(ARK) stamp obj $(X):\build\trial1999\obj\player.obj
	$(RUN) $(X):\build\trial1999\bin\CL.EXE /nologo /c /O2 /Gd /GX /GR /ML /W3 /TP /D WIN32 /D _WINDOWS /D NDEBUG /D _MBCS /D DIRECTINPUT_VERSION=0x0700 /D ARC_RELEASE_TRIAL1999 /FAs /Fa$(X):\build\trial1999\obj\rc.asm /Fo$(X):\build\trial1999\obj\rc.obj $(X):\releases\trial1999\src\rc.cpp
	@$(ARK) stamp obj $(X):\build\trial1999\obj\rc.obj
	$(RUN) $(X):\build\trial1999\bin\CL.EXE /nologo /c /O2 /Gd /GX /GR /ML /W3 /TP /D WIN32 /D _WINDOWS /D NDEBUG /D _MBCS /D DIRECTINPUT_VERSION=0x0700 /D ARC_RELEASE_TRIAL1999 /FAs /Fa$(X):\build\trial1999\obj\res_pal.asm /Fo$(X):\build\trial1999\obj\res_pal.obj $(X):\releases\trial1999\src\res_pal.cpp
	@$(ARK) stamp obj $(X):\build\trial1999\obj\res_pal.obj
	$(RUN) $(X):\build\trial1999\bin\CL.EXE /nologo /c /O2 /Gd /GX /GR /ML /W3 /TP /D WIN32 /D _WINDOWS /D NDEBUG /D _MBCS /D DIRECTINPUT_VERSION=0x0700 /D ARC_RELEASE_TRIAL1999 /FAs /Fa$(X):\build\trial1999\obj\res_spr.asm /Fo$(X):\build\trial1999\obj\res_spr.obj $(X):\releases\trial1999\src\res_spr.cpp
	@$(ARK) stamp obj $(X):\build\trial1999\obj\res_spr.obj
	$(RUN) $(X):\build\trial1999\bin\CL.EXE /nologo /c /O2 /Gd /GX /GR /ML /W3 /TP /D WIN32 /D _WINDOWS /D NDEBUG /D _MBCS /D DIRECTINPUT_VERSION=0x0700 /D ARC_RELEASE_TRIAL1999 /FAs /Fa$(X):\build\trial1999\obj\res_world.asm /Fo$(X):\build\trial1999\obj\res_world.obj $(X):\releases\trial1999\src\res_world.cpp
	@$(ARK) stamp obj $(X):\build\trial1999\obj\res_world.obj
	$(RUN) $(X):\build\trial1999\bin\CL.EXE /nologo /c /O2 /Gd /GX /GR /ML /W3 /TP /D WIN32 /D _WINDOWS /D NDEBUG /D _MBCS /D DIRECTINPUT_VERSION=0x0700 /D ARC_RELEASE_TRIAL1999 /FAs /Fa$(X):\build\trial1999\obj\resmgr.asm /Fo$(X):\build\trial1999\obj\resmgr.obj $(X):\releases\trial1999\src\resmgr.cpp
	@$(ARK) stamp obj $(X):\build\trial1999\obj\resmgr.obj
	$(RUN) $(X):\build\trial1999\bin\CL.EXE /nologo /c /O2 /Gd /GX /GR /ML /W3 /TP /D WIN32 /D _WINDOWS /D NDEBUG /D _MBCS /D DIRECTINPUT_VERSION=0x0700 /D ARC_RELEASE_TRIAL1999 /FAs /Fa$(X):\build\trial1999\obj\scene_manager.asm /Fo$(X):\build\trial1999\obj\scene_manager.obj $(X):\releases\trial1999\src\scene_manager.cpp
	@$(ARK) stamp obj $(X):\build\trial1999\obj\scene_manager.obj
	$(RUN) $(X):\build\trial1999\bin\CL.EXE /nologo /c /O2 /Gd /GX /GR /ML /W3 /TP /D WIN32 /D _WINDOWS /D NDEBUG /D _MBCS /D DIRECTINPUT_VERSION=0x0700 /D ARC_RELEASE_TRIAL1999 /FAs /Fa$(X):\build\trial1999\obj\script.asm /Fo$(X):\build\trial1999\obj\script.obj $(X):\releases\trial1999\src\script.cpp
	@$(ARK) stamp obj $(X):\build\trial1999\obj\script.obj
	$(RUN) $(X):\build\trial1999\bin\CL.EXE /nologo /c /O2 /Gd /GX /GR /ML /W3 /TP /D WIN32 /D _WINDOWS /D NDEBUG /D _MBCS /D DIRECTINPUT_VERSION=0x0700 /D ARC_RELEASE_TRIAL1999 /FAs /Fa$(X):\build\trial1999\obj\shared.asm /Fo$(X):\build\trial1999\obj\shared.obj $(X):\releases\trial1999\src\shared.cpp
	@$(ARK) stamp obj $(X):\build\trial1999\obj\shared.obj
	$(RUN) $(X):\build\trial1999\bin\CL.EXE /nologo /c /O2 /Gd /GX /GR /ML /W3 /TP /D WIN32 /D _WINDOWS /D NDEBUG /D _MBCS /D DIRECTINPUT_VERSION=0x0700 /D ARC_RELEASE_TRIAL1999 /FAs /Fa$(X):\build\trial1999\obj\spr_mgr.asm /Fo$(X):\build\trial1999\obj\spr_mgr.obj $(X):\releases\trial1999\src\spr_mgr.cpp
	@$(ARK) stamp obj $(X):\build\trial1999\obj\spr_mgr.obj
	$(RUN) $(X):\build\trial1999\bin\CL.EXE /nologo /c /O2 /Gd /GX /GR /ML /W3 /TP /D WIN32 /D _WINDOWS /D NDEBUG /D _MBCS /D DIRECTINPUT_VERSION=0x0700 /D ARC_RELEASE_TRIAL1999 /FAs /Fa$(X):\build\trial1999\obj\startup.asm /Fo$(X):\build\trial1999\obj\startup.obj $(X):\releases\trial1999\src\startup.cpp
	@$(ARK) stamp obj $(X):\build\trial1999\obj\startup.obj
	$(RUN) $(X):\build\trial1999\bin\CL.EXE /nologo /c /O2 /Gd /GX /GR /ML /W3 /TP /D WIN32 /D _WINDOWS /D NDEBUG /D _MBCS /D DIRECTINPUT_VERSION=0x0700 /D ARC_RELEASE_TRIAL1999 /FAs /Fa$(X):\build\trial1999\obj\textres.asm /Fo$(X):\build\trial1999\obj\textres.obj $(X):\releases\trial1999\src\textres.cpp
	@$(ARK) stamp obj $(X):\build\trial1999\obj\textres.obj
	$(RUN) $(X):\build\trial1999\bin\CL.EXE /nologo /c /O2 /Gd /GX /GR /ML /W3 /TP /D WIN32 /D _WINDOWS /D NDEBUG /D _MBCS /D DIRECTINPUT_VERSION=0x0700 /D ARC_RELEASE_TRIAL1999 /FAs /Fa$(X):\build\trial1999\obj\texture.asm /Fo$(X):\build\trial1999\obj\texture.obj $(X):\releases\trial1999\src\texture.cpp
	@$(ARK) stamp obj $(X):\build\trial1999\obj\texture.obj
	$(RUN) $(X):\build\trial1999\bin\CL.EXE /nologo /c /O2 /Gd /GX /GR /ML /W3 /TP /D WIN32 /D _WINDOWS /D NDEBUG /D _MBCS /D DIRECTINPUT_VERSION=0x0700 /D ARC_RELEASE_TRIAL1999 /FAs /Fa$(X):\build\trial1999\obj\title.asm /Fo$(X):\build\trial1999\obj\title.obj $(X):\releases\trial1999\src\title.cpp
	@$(ARK) stamp obj $(X):\build\trial1999\obj\title.obj
	$(RUN) $(X):\build\trial1999\bin\CL.EXE /nologo /c /O2 /Gd /GX /GR /ML /W3 /TP /D WIN32 /D _WINDOWS /D NDEBUG /D _MBCS /D DIRECTINPUT_VERSION=0x0700 /D ARC_RELEASE_TRIAL1999 /FAs /Fa$(X):\build\trial1999\obj\tokenize.asm /Fo$(X):\build\trial1999\obj\tokenize.obj $(X):\releases\trial1999\src\tokenize.cpp
	@$(ARK) stamp obj $(X):\build\trial1999\obj\tokenize.obj
	$(RUN) $(X):\build\trial1999\bin\CL.EXE /nologo /c /O2 /Gd /GX /GR /ML /W3 /TP /D WIN32 /D _WINDOWS /D NDEBUG /D _MBCS /D DIRECTINPUT_VERSION=0x0700 /D ARC_RELEASE_TRIAL1999 /FAs /Fa$(X):\build\trial1999\obj\ui_desktop.asm /Fo$(X):\build\trial1999\obj\ui_desktop.obj $(X):\releases\trial1999\src\ui_desktop.cpp
	@$(ARK) stamp obj $(X):\build\trial1999\obj\ui_desktop.obj
	$(RUN) $(X):\build\trial1999\bin\CL.EXE /nologo /c /O2 /Gd /GX /GR /ML /W3 /TP /D WIN32 /D _WINDOWS /D NDEBUG /D _MBCS /D DIRECTINPUT_VERSION=0x0700 /D ARC_RELEASE_TRIAL1999 /FAs /Fa$(X):\build\trial1999\obj\ui_tab.asm /Fo$(X):\build\trial1999\obj\ui_tab.obj $(X):\releases\trial1999\src\ui_tab.cpp
	@$(ARK) stamp obj $(X):\build\trial1999\obj\ui_tab.obj
	$(RUN) $(X):\build\trial1999\bin\CL.EXE /nologo /c /O2 /Gd /GX /GR /ML /W3 /TP /D WIN32 /D _WINDOWS /D NDEBUG /D _MBCS /D DIRECTINPUT_VERSION=0x0700 /D ARC_RELEASE_TRIAL1999 /FAs /Fa$(X):\build\trial1999\obj\ui_text.asm /Fo$(X):\build\trial1999\obj\ui_text.obj $(X):\releases\trial1999\src\ui_text.cpp
	@$(ARK) stamp obj $(X):\build\trial1999\obj\ui_text.obj
	$(RUN) $(X):\build\trial1999\bin\CL.EXE /nologo /c /O2 /Gd /GX /GR /ML /W3 /TP /D WIN32 /D _WINDOWS /D NDEBUG /D _MBCS /D DIRECTINPUT_VERSION=0x0700 /D ARC_RELEASE_TRIAL1999 /FAs /Fa$(X):\build\trial1999\obj\ui_widgets.asm /Fo$(X):\build\trial1999\obj\ui_widgets.obj $(X):\releases\trial1999\src\ui_widgets.cpp
	@$(ARK) stamp obj $(X):\build\trial1999\obj\ui_widgets.obj
	$(RUN) $(X):\build\trial1999\bin\CL.EXE /nologo /c /O2 /Gd /GX /GR /ML /W3 /TP /D WIN32 /D _WINDOWS /D NDEBUG /D _MBCS /D DIRECTINPUT_VERSION=0x0700 /D ARC_RELEASE_TRIAL1999 /FAs /Fa$(X):\build\trial1999\obj\vfs.asm /Fo$(X):\build\trial1999\obj\vfs.obj $(X):\releases\trial1999\src\vfs.cpp
	@$(ARK) stamp obj $(X):\build\trial1999\obj\vfs.obj
	$(RUN) $(X):\build\trial1999\bin\CL.EXE /nologo /c /O2 /Gd /GX /GR /ML /W3 /TP /D WIN32 /D _WINDOWS /D NDEBUG /D _MBCS /D DIRECTINPUT_VERSION=0x0700 /D ARC_RELEASE_TRIAL1999 /FAs /Fa$(X):\build\trial1999\obj\villager.asm /Fo$(X):\build\trial1999\obj\villager.obj $(X):\releases\trial1999\src\villager.cpp
	@$(ARK) stamp obj $(X):\build\trial1999\obj\villager.obj
	$(RUN) $(X):\build\trial1999\bin\CL.EXE /nologo /c /O2 /Gd /GX /GR /ML /W3 /TP /D WIN32 /D _WINDOWS /D NDEBUG /D _MBCS /D DIRECTINPUT_VERSION=0x0700 /D ARC_RELEASE_TRIAL1999 /FAs /Fa$(X):\build\trial1999\obj\window.asm /Fo$(X):\build\trial1999\obj\window.obj $(X):\releases\trial1999\src\window.cpp
	@$(ARK) stamp obj $(X):\build\trial1999\obj\window.obj
	cd $(X):\build\trial1999\arcexe-src
	$(RUN) $(X):\build\trial1999\bin\CL.EXE /nologo /c /O2 /Gd /GX /GR /ML /W3 /TP /D WIN32 /D _WINDOWS /D NDEBUG /D _MBCS /D DIRECTINPUT_VERSION=0x0700 /D ARC_RELEASE_TRIAL1999 /D ARC_RELEASE_JEWEL /D ARC_FAMILY_2001 /FAs /Fa$(X):\build\trial1999\obj\arcexe_ccontext.asm /Fo$(X):\build\trial1999\obj\arcexe_ccontext.obj $(X):\build\trial1999\arcexe-src\ccontext.cpp
	@$(ARK) stamp obj $(X):\build\trial1999\obj\arcexe_ccontext.obj
	$(RUN) $(X):\build\trial1999\bin\CL.EXE /nologo /c /O2 /Gd /GX /GR /ML /W3 /TP /D WIN32 /D _WINDOWS /D NDEBUG /D _MBCS /D DIRECTINPUT_VERSION=0x0700 /D ARC_RELEASE_TRIAL1999 /D ARC_RELEASE_JEWEL /D ARC_FAMILY_2001 /FAs /Fa$(X):\build\trial1999\obj\arcexe_cview.asm /Fo$(X):\build\trial1999\obj\arcexe_cview.obj $(X):\build\trial1999\arcexe-src\cview.cpp
	@$(ARK) stamp obj $(X):\build\trial1999\obj\arcexe_cview.obj
	$(RUN) $(X):\build\trial1999\bin\CL.EXE /nologo /c /O2 /Gd /GX /GR /ML /W3 /TP /D WIN32 /D _WINDOWS /D NDEBUG /D _MBCS /D DIRECTINPUT_VERSION=0x0700 /D ARC_RELEASE_TRIAL1999 /D ARC_RELEASE_JEWEL /D ARC_FAMILY_2001 /FAs /Fa$(X):\build\trial1999\obj\arcexe_namemap.asm /Fo$(X):\build\trial1999\obj\arcexe_namemap.obj $(X):\build\trial1999\arcexe-src\namemap.cpp
	@$(ARK) stamp obj $(X):\build\trial1999\obj\arcexe_namemap.obj
	$(RUN) $(X):\build\trial1999\bin\CL.EXE /nologo /c /O2 /Gd /GX /GR /ML /W3 /TP /D WIN32 /D _WINDOWS /D NDEBUG /D _MBCS /D DIRECTINPUT_VERSION=0x0700 /D ARC_RELEASE_TRIAL1999 /D ARC_RELEASE_JEWEL /D ARC_FAMILY_2001 /FAs /Fa$(X):\build\trial1999\obj\arcexe_fieldplayer_util.asm /Fo$(X):\build\trial1999\obj\arcexe_fieldplayer_util.obj $(X):\build\trial1999\arcexe-src\fieldplayer_util.cpp
	@$(ARK) stamp obj $(X):\build\trial1999\obj\arcexe_fieldplayer_util.obj
	cd $(X):\releases\trial1999\link
	$(RUN) $(X):\build\trial1999\bin\CL.EXE /nologo /c /O2 /Gd /GX /GR /ML /W3 /TP /D WIN32 /D _WINDOWS /D NDEBUG /D _MBCS /D DIRECTINPUT_VERSION=0x0700 /D ARC_RELEASE_TRIAL1999 /FAs /Fa$(X):\build\trial1999\obj\standin_sdk_standins.asm /Fo$(X):\build\trial1999\obj\standin_sdk_standins.obj $(X):\releases\trial1999\link\sdk_standins.cpp
	@$(ARK) stamp obj $(X):\build\trial1999\obj\standin_sdk_standins.obj
# link
	@set INCLUDE=
	@set LIB=$(T):\mssdk\lib;$(T):\VC6RTM\VC98\Lib
	cd $(X):\build\trial1999
	@if exist real\ArcturusDx.exe del real\ArcturusDx.exe
	$(RUN) $(X):\build\trial1999\bin\LINK.EXE @<<real.rsp
/nologo /subsystem:windows /machine:I386 /incremental:no /fixed /opt:ref  /map:real\ArcturusDx.map /out:real\ArcturusDx.exe
obj\act_res.obj
obj\actor2d.obj
obj\actor3d.obj
obj\actor_draw.obj
obj\animkeys.obj
obj\arcexe_ccontext.obj
obj\arcexe_cview.obj
obj\arcexe_fieldplayer_util.obj
obj\arcexe_namemap.obj
obj\arcturus3dactor.obj
obj\arcturus_actor.obj
obj\arcturus_context.obj
obj\arcturus_frame.obj
obj\audio.obj
obj\battle_actor.obj
obj\battle_effect.obj
obj\battle_enemy.obj
obj\battle_frame.obj
obj\battle_menu.obj
obj\battle_player.obj
obj\c3dcontext.obj
obj\c3dframe.obj
obj\c3dview.obj
obj\carcturusview.obj
obj\cframe.obj
obj\crc2d.obj
obj\decal.obj
obj\effects.obj
obj\field_frame.obj
obj\field_script.obj
obj\field_warp.obj
obj\fieldzone.obj
obj\filestream.obj
obj\gamedata.obj
obj\ground.obj
obj\input.obj
obj\macro_actor.obj
obj\macro_frame.obj
obj\macrores.obj
obj\math3d.obj
obj\menus.obj
obj\mesh.obj
obj\model_res.obj
obj\picklist.obj
obj\player.obj
obj\rc.obj
obj\res_pal.obj
obj\res_spr.obj
obj\res_world.obj
obj\resmgr.obj
obj\scene_manager.obj
obj\script.obj
obj\shared.obj
obj\spr_mgr.obj
obj\standin_sdk_standins.obj
obj\startup.obj
obj\textres.obj
obj\texture.obj
obj\title.obj
obj\tokenize.obj
obj\ui_desktop.obj
obj\ui_tab.obj
obj\ui_text.obj
obj\ui_widgets.obj
obj\vfs.obj
obj\villager.obj
obj\window.obj
kernel32.lib user32.lib ole32.lib ddraw.lib dxguid.lib dinput.lib dsound.lib winmm.lib
<<KEEP
	$(ARK) stamp pe real\ArcturusDx.exe 0
	@echo ok> $(X):\build\kit\done-trial1999.txt

