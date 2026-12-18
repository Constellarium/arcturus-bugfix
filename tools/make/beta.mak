# tools\make\beta.mak - Korean Beta game, Feb 2000 (ArcturusDx.exe).
# Run through the root Makefile (nmake beta), which first runs "arckit prepare":
# that maps X: (this folder) and T: (prerequisites\toolchain) and writes build\kit\drives.mak.
# Every compile and link command of this release is below, in build order.
# Generated from the reference build; keep flags and order as they are (the
# output must stay byte-identical).

!INCLUDE build\kit\drives.mak
!INCLUDE tools\make\common.mak

beta: linkq
	@echo.
	@echo ---- beta
	@if exist $(X):\build\kit\done-beta.txt del $(X):\build\kit\done-beta.txt
	@set TEMP=$(KITTEMP)
	@set TMP=$(KITTEMP)
	@set CL=
	@set _CL_=
	@set LINK=
	@set _LINK_=
	@if not exist $(X):\build\beta\bin mkdir $(X):\build\beta\bin
	@if not exist $(X):\build\beta\obj mkdir $(X):\build\beta\obj
	@if not exist $(X):\build\beta\arcexe-src mkdir $(X):\build\beta\arcexe-src
	@if not exist $(X):\build\beta\real mkdir $(X):\build\beta\real
	@if not exist $(X):\build\beta\libtool mkdir $(X):\build\beta\libtool
	@if not exist $(X):\build\beta\fmod mkdir $(X):\build\beta\fmod
# the compiler of this release: RTM CL 12.00.8168 with the SP3 front/back ends; LINK 8447 (patched)
	copy /b /y $(T):\VC6RTM\VC98\Bin\CL.EXE $(X):\build\beta\bin\CL.EXE
	copy /b /y $(T):\VC6RTM\VC98\Bin\MSPDB60.DLL $(X):\build\beta\bin\MSPDB60.DLL
	copy /b /y $(T):\sp3\vc98\bin\c1.dll $(X):\build\beta\bin\C1.DLL
	copy /b /y $(T):\sp3\vc98\bin\c1xx.dll $(X):\build\beta\bin\C1XX.DLL
	copy /b /y $(T):\sp3\os\system\msvcep.dll $(X):\build\beta\bin\C2.DLL
	copy /b /y $(T):\sp3\vc98\bin\link.exe $(X):\build\beta\bin\LINK.EXE
	copy /b /y $(T):\sp3\vc98\bin\cvtres.exe $(X):\build\beta\bin\CVTRES.EXE
	@$(ARK) check 1ce7fc463e0b85372bf729c420da8f8b0aaec023 $(X):\build\beta\bin\CL.EXE 9b4b7d00250effada4ec6b276b5105cacf776b46 $(X):\build\beta\bin\MSPDB60.DLL a9b1adc0e8cbaf8db22c08d824ed4e31ae7e2c5c $(X):\build\beta\bin\C1.DLL a01ae99387f9faba063f37a790255cf4dbf7ba1f $(X):\build\beta\bin\C1XX.DLL 8cb2e3fa34c2b5b9bfb52a46ba2218ff86136b61 $(X):\build\beta\bin\C2.DLL 1a3a1b2b18dcd8509305f67f8430f441d627250f $(X):\build\beta\bin\LINK.EXE fa3c0f07035d814b11f1d461f695d31f8f1568a3 $(X):\build\beta\bin\CVTRES.EXE
# Windows ignores a local msvcrt.dll, so the patched LINK (same 8447) replaces it
	copy /b /y $(X):\build\linkq\LINK.EXE $(X):\build\beta\bin\LINK.EXE
	@$(ARK) check 2baab8a93e315693f3557f79c7e75988c2bf1264 $(T):\VC6RTM\VC98\Lib\LIBC.LIB 71b3e7fa3afe8c4db87127acee5c5261e13c7ba7 $(T):\VC6RTM\VC98\Lib\LIBCP.LIB c1aa3076ed46f9a3750f8374d75ac059ee5188da $(T):\VC6RTM\VC98\Lib\OLDNAMES.LIB
	copy /b /y $(T):\VC6RTM\VC98\Bin\LIB.EXE $(X):\build\beta\libtool\LIB.EXE
	copy /b /y $(T):\VC6RTM\VC98\Bin\LINK.EXE $(X):\build\beta\libtool\LINK.EXE
	copy /b /y $(T):\VC6RTM\VC98\Bin\MSPDB60.DLL $(X):\build\beta\libtool\MSPDB60.DLL
	@$(ARK) check 4cef858dfe37275d15a5057b5606cae73450004a $(X):\build\beta\libtool\LIB.EXE fba5647145a7261756d897af95ced192784cac50 $(X):\build\beta\libtool\LINK.EXE 9b4b7d00250effada4ec6b276b5105cacf776b46 $(X):\build\beta\libtool\MSPDB60.DLL
	copy /b /y $(X):\src\ArcExe\ccontext.cpp $(X):\build\beta\arcexe-src\ccontext.cpp
	copy /b /y $(X):\src\ArcExe\cview.cpp $(X):\build\beta\arcexe-src\cview.cpp
	copy /b /y $(X):\src\ArcExe\namemap.cpp $(X):\build\beta\arcexe-src\namemap.cpp
	copy /b /y $(X):\src\ArcExe\fieldplayer_util.cpp $(X):\build\beta\arcexe-src\fieldplayer_util.cpp
# compile
	@set PATH=$(SYSPATH)
	@set INCLUDE=$(T):\mssdk\include;$(T):\VC6RTM\VC98\Include;$(X):\releases\beta\src;$(X):\src\ArcExe
	@set LIB=
	cd $(X):\releases\beta\src
	$(RUN) $(X):\build\beta\bin\CL.EXE /nologo /c /O2 /Gd /GX /GR /ML /W3 /TP /D WIN32 /D _WINDOWS /D NDEBUG /D _MBCS /D DIRECTINPUT_VERSION=0x0700 /D ARC_RELEASE_BETA /FAs /Fa$(X):\build\beta\obj\CCaption.asm /Fo$(X):\build\beta\obj\CCaption.obj $(X):\releases\beta\src\CCaption.cpp
	@$(ARK) stamp obj $(X):\build\beta\obj\CCaption.obj
	$(RUN) $(X):\build\beta\bin\CL.EXE /nologo /c /O2 /Gd /GX /GR /ML /W3 /TP /D WIN32 /D _WINDOWS /D NDEBUG /D _MBCS /D DIRECTINPUT_VERSION=0x0700 /D ARC_RELEASE_BETA /FAs /Fa$(X):\build\beta\obj\CMenu.asm /Fo$(X):\build\beta\obj\CMenu.obj $(X):\releases\beta\src\CMenu.cpp
	@$(ARK) stamp obj $(X):\build\beta\obj\CMenu.obj
	$(RUN) $(X):\build\beta\bin\CL.EXE /nologo /c /O2 /Gd /GX /GR /ML /W3 /TP /D WIN32 /D _WINDOWS /D NDEBUG /D _MBCS /D DIRECTINPUT_VERSION=0x0700 /D ARC_RELEASE_BETA /FAs /Fa$(X):\build\beta\obj\CMp3.asm /Fo$(X):\build\beta\obj\CMp3.obj $(X):\releases\beta\src\CMp3.cpp
	@$(ARK) stamp obj $(X):\build\beta\obj\CMp3.obj
	$(RUN) $(X):\build\beta\bin\CL.EXE /nologo /c /O2 /Gd /GX /GR /ML /W3 /TP /D WIN32 /D _WINDOWS /D NDEBUG /D _MBCS /D DIRECTINPUT_VERSION=0x0700 /D ARC_RELEASE_BETA /FAs /Fa$(X):\build\beta\obj\act_res.asm /Fo$(X):\build\beta\obj\act_res.obj $(X):\releases\beta\src\act_res.cpp
	@$(ARK) stamp obj $(X):\build\beta\obj\act_res.obj
	$(RUN) $(X):\build\beta\bin\CL.EXE /nologo /c /O2 /Gd /GX /GR /ML /W3 /TP /D WIN32 /D _WINDOWS /D NDEBUG /D _MBCS /D DIRECTINPUT_VERSION=0x0700 /D ARC_RELEASE_BETA /FAs /Fa$(X):\build\beta\obj\actor2d.asm /Fo$(X):\build\beta\obj\actor2d.obj $(X):\releases\beta\src\actor2d.cpp
	@$(ARK) stamp obj $(X):\build\beta\obj\actor2d.obj
	$(RUN) $(X):\build\beta\bin\CL.EXE /nologo /c /O2 /Gd /GX /GR /ML /W3 /TP /D WIN32 /D _WINDOWS /D NDEBUG /D _MBCS /D DIRECTINPUT_VERSION=0x0700 /D ARC_RELEASE_BETA /FAs /Fa$(X):\build\beta\obj\actor3d.asm /Fo$(X):\build\beta\obj\actor3d.obj $(X):\releases\beta\src\actor3d.cpp
	@$(ARK) stamp obj $(X):\build\beta\obj\actor3d.obj
	$(RUN) $(X):\build\beta\bin\CL.EXE /nologo /c /O2 /Gd /GX /GR /ML /W3 /TP /D WIN32 /D _WINDOWS /D NDEBUG /D _MBCS /D DIRECTINPUT_VERSION=0x0700 /D ARC_RELEASE_BETA /FAs /Fa$(X):\build\beta\obj\actor_draw.asm /Fo$(X):\build\beta\obj\actor_draw.obj $(X):\releases\beta\src\actor_draw.cpp
	@$(ARK) stamp obj $(X):\build\beta\obj\actor_draw.obj
	$(RUN) $(X):\build\beta\bin\CL.EXE /nologo /c /O2 /Gd /GX /GR /ML /W3 /TP /D WIN32 /D _WINDOWS /D NDEBUG /D _MBCS /D DIRECTINPUT_VERSION=0x0700 /D ARC_RELEASE_BETA /FAs /Fa$(X):\build\beta\obj\animkeys.asm /Fo$(X):\build\beta\obj\animkeys.obj $(X):\releases\beta\src\animkeys.cpp
	@$(ARK) stamp obj $(X):\build\beta\obj\animkeys.obj
	$(RUN) $(X):\build\beta\bin\CL.EXE /nologo /c /O2 /Gd /GX /GR /ML /W3 /TP /D WIN32 /D _WINDOWS /D NDEBUG /D _MBCS /D DIRECTINPUT_VERSION=0x0700 /D ARC_RELEASE_BETA /FAs /Fa$(X):\build\beta\obj\arcturus3dactor.asm /Fo$(X):\build\beta\obj\arcturus3dactor.obj $(X):\releases\beta\src\arcturus3dactor.cpp
	@$(ARK) stamp obj $(X):\build\beta\obj\arcturus3dactor.obj
	$(RUN) $(X):\build\beta\bin\CL.EXE /nologo /c /O2 /Gd /GX /GR /ML /W3 /TP /D WIN32 /D _WINDOWS /D NDEBUG /D _MBCS /D DIRECTINPUT_VERSION=0x0700 /D ARC_RELEASE_BETA /FAs /Fa$(X):\build\beta\obj\arcturus_actor.asm /Fo$(X):\build\beta\obj\arcturus_actor.obj $(X):\releases\beta\src\arcturus_actor.cpp
	@$(ARK) stamp obj $(X):\build\beta\obj\arcturus_actor.obj
	$(RUN) $(X):\build\beta\bin\CL.EXE /nologo /c /O2 /Gd /GX /GR /ML /W3 /TP /D WIN32 /D _WINDOWS /D NDEBUG /D _MBCS /D DIRECTINPUT_VERSION=0x0700 /D ARC_RELEASE_BETA /FAs /Fa$(X):\build\beta\obj\arcturus_context.asm /Fo$(X):\build\beta\obj\arcturus_context.obj $(X):\releases\beta\src\arcturus_context.cpp
	@$(ARK) stamp obj $(X):\build\beta\obj\arcturus_context.obj
	$(RUN) $(X):\build\beta\bin\CL.EXE /nologo /c /O2 /Gd /GX /GR /ML /W3 /TP /D WIN32 /D _WINDOWS /D NDEBUG /D _MBCS /D DIRECTINPUT_VERSION=0x0700 /D ARC_RELEASE_BETA /FAs /Fa$(X):\build\beta\obj\arcturus_frame.asm /Fo$(X):\build\beta\obj\arcturus_frame.obj $(X):\releases\beta\src\arcturus_frame.cpp
	@$(ARK) stamp obj $(X):\build\beta\obj\arcturus_frame.obj
	$(RUN) $(X):\build\beta\bin\CL.EXE /nologo /c /O2 /Gd /GX /GR /ML /W3 /TP /D WIN32 /D _WINDOWS /D NDEBUG /D _MBCS /D DIRECTINPUT_VERSION=0x0700 /D ARC_RELEASE_BETA /FAs /Fa$(X):\build\beta\obj\audio.asm /Fo$(X):\build\beta\obj\audio.obj $(X):\releases\beta\src\audio.cpp
	@$(ARK) stamp obj $(X):\build\beta\obj\audio.obj
	$(RUN) $(X):\build\beta\bin\CL.EXE /nologo /c /O2 /Gd /GX /GR /ML /W3 /TP /D WIN32 /D _WINDOWS /D NDEBUG /D _MBCS /D DIRECTINPUT_VERSION=0x0700 /D ARC_RELEASE_BETA /FAs /Fa$(X):\build\beta\obj\battle_actor.asm /Fo$(X):\build\beta\obj\battle_actor.obj $(X):\releases\beta\src\battle_actor.cpp
	@$(ARK) stamp obj $(X):\build\beta\obj\battle_actor.obj
	$(RUN) $(X):\build\beta\bin\CL.EXE /nologo /c /O2 /Gd /GX /GR /ML /W3 /TP /D WIN32 /D _WINDOWS /D NDEBUG /D _MBCS /D DIRECTINPUT_VERSION=0x0700 /D ARC_RELEASE_BETA /FAs /Fa$(X):\build\beta\obj\battle_effect.asm /Fo$(X):\build\beta\obj\battle_effect.obj $(X):\releases\beta\src\battle_effect.cpp
	@$(ARK) stamp obj $(X):\build\beta\obj\battle_effect.obj
	$(RUN) $(X):\build\beta\bin\CL.EXE /nologo /c /O2 /Gd /GX /GR /ML /W3 /TP /D WIN32 /D _WINDOWS /D NDEBUG /D _MBCS /D DIRECTINPUT_VERSION=0x0700 /D ARC_RELEASE_BETA /FAs /Fa$(X):\build\beta\obj\battle_enemy.asm /Fo$(X):\build\beta\obj\battle_enemy.obj $(X):\releases\beta\src\battle_enemy.cpp
	@$(ARK) stamp obj $(X):\build\beta\obj\battle_enemy.obj
	$(RUN) $(X):\build\beta\bin\CL.EXE /nologo /c /O2 /Gd /GX /GR /ML /W3 /TP /D WIN32 /D _WINDOWS /D NDEBUG /D _MBCS /D DIRECTINPUT_VERSION=0x0700 /D ARC_RELEASE_BETA /FAs /Fa$(X):\build\beta\obj\battle_frame.asm /Fo$(X):\build\beta\obj\battle_frame.obj $(X):\releases\beta\src\battle_frame.cpp
	@$(ARK) stamp obj $(X):\build\beta\obj\battle_frame.obj
	$(RUN) $(X):\build\beta\bin\CL.EXE /nologo /c /O2 /Gd /GX /GR /ML /W3 /TP /D WIN32 /D _WINDOWS /D NDEBUG /D _MBCS /D DIRECTINPUT_VERSION=0x0700 /D ARC_RELEASE_BETA /FAs /Fa$(X):\build\beta\obj\battle_menu.asm /Fo$(X):\build\beta\obj\battle_menu.obj $(X):\releases\beta\src\battle_menu.cpp
	@$(ARK) stamp obj $(X):\build\beta\obj\battle_menu.obj
	$(RUN) $(X):\build\beta\bin\CL.EXE /nologo /c /O2 /Gd /GX /GR /ML /W3 /TP /D WIN32 /D _WINDOWS /D NDEBUG /D _MBCS /D DIRECTINPUT_VERSION=0x0700 /D ARC_RELEASE_BETA /FAs /Fa$(X):\build\beta\obj\battle_player.asm /Fo$(X):\build\beta\obj\battle_player.obj $(X):\releases\beta\src\battle_player.cpp
	@$(ARK) stamp obj $(X):\build\beta\obj\battle_player.obj
	$(RUN) $(X):\build\beta\bin\CL.EXE /nologo /c /O2 /Gd /GX /GR /ML /W3 /TP /D WIN32 /D _WINDOWS /D NDEBUG /D _MBCS /D DIRECTINPUT_VERSION=0x0700 /D ARC_RELEASE_BETA /FAs /Fa$(X):\build\beta\obj\bgm.asm /Fo$(X):\build\beta\obj\bgm.obj $(X):\releases\beta\src\bgm.cpp
	@$(ARK) stamp obj $(X):\build\beta\obj\bgm.obj
	$(RUN) $(X):\build\beta\bin\CL.EXE /nologo /c /O2 /Gd /GX /GR /ML /W3 /TP /D WIN32 /D _WINDOWS /D NDEBUG /D _MBCS /D DIRECTINPUT_VERSION=0x0700 /D ARC_RELEASE_BETA /FAs /Fa$(X):\build\beta\obj\c3dcontext.asm /Fo$(X):\build\beta\obj\c3dcontext.obj $(X):\releases\beta\src\c3dcontext.cpp
	@$(ARK) stamp obj $(X):\build\beta\obj\c3dcontext.obj
	$(RUN) $(X):\build\beta\bin\CL.EXE /nologo /c /O2 /Gd /GX /GR /ML /W3 /TP /D WIN32 /D _WINDOWS /D NDEBUG /D _MBCS /D DIRECTINPUT_VERSION=0x0700 /D ARC_RELEASE_BETA /FAs /Fa$(X):\build\beta\obj\c3dframe.asm /Fo$(X):\build\beta\obj\c3dframe.obj $(X):\releases\beta\src\c3dframe.cpp
	@$(ARK) stamp obj $(X):\build\beta\obj\c3dframe.obj
	$(RUN) $(X):\build\beta\bin\CL.EXE /nologo /c /O2 /Gd /GX /GR /ML /W3 /TP /D WIN32 /D _WINDOWS /D NDEBUG /D _MBCS /D DIRECTINPUT_VERSION=0x0700 /D ARC_RELEASE_BETA /FAs /Fa$(X):\build\beta\obj\c3dview.asm /Fo$(X):\build\beta\obj\c3dview.obj $(X):\releases\beta\src\c3dview.cpp
	@$(ARK) stamp obj $(X):\build\beta\obj\c3dview.obj
	$(RUN) $(X):\build\beta\bin\CL.EXE /nologo /c /O2 /Gd /GX /GR /ML /W3 /TP /D WIN32 /D _WINDOWS /D NDEBUG /D _MBCS /D DIRECTINPUT_VERSION=0x0700 /D ARC_RELEASE_BETA /FAs /Fa$(X):\build\beta\obj\carcturusview.asm /Fo$(X):\build\beta\obj\carcturusview.obj $(X):\releases\beta\src\carcturusview.cpp
	@$(ARK) stamp obj $(X):\build\beta\obj\carcturusview.obj
	$(RUN) $(X):\build\beta\bin\CL.EXE /nologo /c /O2 /Gd /GX /GR /ML /W3 /TP /D WIN32 /D _WINDOWS /D NDEBUG /D _MBCS /D DIRECTINPUT_VERSION=0x0700 /D ARC_RELEASE_BETA /FAs /Fa$(X):\build\beta\obj\cframe.asm /Fo$(X):\build\beta\obj\cframe.obj $(X):\releases\beta\src\cframe.cpp
	@$(ARK) stamp obj $(X):\build\beta\obj\cframe.obj
	$(RUN) $(X):\build\beta\bin\CL.EXE /nologo /c /O2 /Gd /GX /GR /ML /W3 /TP /D WIN32 /D _WINDOWS /D NDEBUG /D _MBCS /D DIRECTINPUT_VERSION=0x0700 /D ARC_RELEASE_BETA /FAs /Fa$(X):\build\beta\obj\crc2d.asm /Fo$(X):\build\beta\obj\crc2d.obj $(X):\releases\beta\src\crc2d.cpp
	@$(ARK) stamp obj $(X):\build\beta\obj\crc2d.obj
	$(RUN) $(X):\build\beta\bin\CL.EXE /nologo /c /O2 /Gd /GX /GR /ML /W3 /TP /D WIN32 /D _WINDOWS /D NDEBUG /D _MBCS /D DIRECTINPUT_VERSION=0x0700 /D ARC_RELEASE_BETA /FAs /Fa$(X):\build\beta\obj\d3denum.asm /Fo$(X):\build\beta\obj\d3denum.obj $(X):\releases\beta\src\d3denum.cpp
	@$(ARK) stamp obj $(X):\build\beta\obj\d3denum.obj
	$(RUN) $(X):\build\beta\bin\CL.EXE /nologo /c /O2 /Gd /GX /GR /ML /W3 /TP /D WIN32 /D _WINDOWS /D NDEBUG /D _MBCS /D DIRECTINPUT_VERSION=0x0700 /D ARC_RELEASE_BETA /FAs /Fa$(X):\build\beta\obj\decal.asm /Fo$(X):\build\beta\obj\decal.obj $(X):\releases\beta\src\decal.cpp
	@$(ARK) stamp obj $(X):\build\beta\obj\decal.obj
	$(RUN) $(X):\build\beta\bin\CL.EXE /nologo /c /O2 /Gd /GX /GR /ML /W3 /TP /D WIN32 /D _WINDOWS /D NDEBUG /D _MBCS /D DIRECTINPUT_VERSION=0x0700 /D ARC_RELEASE_BETA /FAs /Fa$(X):\build\beta\obj\device.asm /Fo$(X):\build\beta\obj\device.obj $(X):\releases\beta\src\device.cpp
	@$(ARK) stamp obj $(X):\build\beta\obj\device.obj
	$(RUN) $(X):\build\beta\bin\CL.EXE /nologo /c /O2 /Gd /GX /GR /ML /W3 /TP /D WIN32 /D _WINDOWS /D NDEBUG /D _MBCS /D DIRECTINPUT_VERSION=0x0700 /D ARC_RELEASE_BETA /FAs /Fa$(X):\build\beta\obj\effects.asm /Fo$(X):\build\beta\obj\effects.obj $(X):\releases\beta\src\effects.cpp
	@$(ARK) stamp obj $(X):\build\beta\obj\effects.obj
	$(RUN) $(X):\build\beta\bin\CL.EXE /nologo /c /O2 /Gd /GX /GR /ML /W3 /TP /D WIN32 /D _WINDOWS /D NDEBUG /D _MBCS /D DIRECTINPUT_VERSION=0x0700 /D ARC_RELEASE_BETA /FAs /Fa$(X):\build\beta\obj\field_frame.asm /Fo$(X):\build\beta\obj\field_frame.obj $(X):\releases\beta\src\field_frame.cpp
	@$(ARK) stamp obj $(X):\build\beta\obj\field_frame.obj
	$(RUN) $(X):\build\beta\bin\CL.EXE /nologo /c /O2 /Gd /GX /GR /ML /W3 /TP /D WIN32 /D _WINDOWS /D NDEBUG /D _MBCS /D DIRECTINPUT_VERSION=0x0700 /D ARC_RELEASE_BETA /FAs /Fa$(X):\build\beta\obj\field_model.asm /Fo$(X):\build\beta\obj\field_model.obj $(X):\releases\beta\src\field_model.cpp
	@$(ARK) stamp obj $(X):\build\beta\obj\field_model.obj
	$(RUN) $(X):\build\beta\bin\CL.EXE /nologo /c /O2 /Gd /GX /GR /ML /W3 /TP /D WIN32 /D _WINDOWS /D NDEBUG /D _MBCS /D DIRECTINPUT_VERSION=0x0700 /D ARC_RELEASE_BETA /FAs /Fa$(X):\build\beta\obj\field_script.asm /Fo$(X):\build\beta\obj\field_script.obj $(X):\releases\beta\src\field_script.cpp
	@$(ARK) stamp obj $(X):\build\beta\obj\field_script.obj
	$(RUN) $(X):\build\beta\bin\CL.EXE /nologo /c /O2 /Gd /GX /GR /ML /W3 /TP /D WIN32 /D _WINDOWS /D NDEBUG /D _MBCS /D DIRECTINPUT_VERSION=0x0700 /D ARC_RELEASE_BETA /FAs /Fa$(X):\build\beta\obj\field_warp.asm /Fo$(X):\build\beta\obj\field_warp.obj $(X):\releases\beta\src\field_warp.cpp
	@$(ARK) stamp obj $(X):\build\beta\obj\field_warp.obj
	$(RUN) $(X):\build\beta\bin\CL.EXE /nologo /c /O2 /Gd /GX /GR /ML /W3 /TP /D WIN32 /D _WINDOWS /D NDEBUG /D _MBCS /D DIRECTINPUT_VERSION=0x0700 /D ARC_RELEASE_BETA /FAs /Fa$(X):\build\beta\obj\fieldzone.asm /Fo$(X):\build\beta\obj\fieldzone.obj $(X):\releases\beta\src\fieldzone.cpp
	@$(ARK) stamp obj $(X):\build\beta\obj\fieldzone.obj
	$(RUN) $(X):\build\beta\bin\CL.EXE /nologo /c /O2 /Gd /GX /GR /ML /W3 /TP /D WIN32 /D _WINDOWS /D NDEBUG /D _MBCS /D DIRECTINPUT_VERSION=0x0700 /D ARC_RELEASE_BETA /FAs /Fa$(X):\build\beta\obj\filestream.asm /Fo$(X):\build\beta\obj\filestream.obj $(X):\releases\beta\src\filestream.cpp
	@$(ARK) stamp obj $(X):\build\beta\obj\filestream.obj
	$(RUN) $(X):\build\beta\bin\CL.EXE /nologo /c /O2 /Gd /GX /GR /ML /W3 /TP /D WIN32 /D _WINDOWS /D NDEBUG /D _MBCS /D DIRECTINPUT_VERSION=0x0700 /D ARC_RELEASE_BETA /FAs /Fa$(X):\build\beta\obj\gamedata.asm /Fo$(X):\build\beta\obj\gamedata.obj $(X):\releases\beta\src\gamedata.cpp
	@$(ARK) stamp obj $(X):\build\beta\obj\gamedata.obj
	$(RUN) $(X):\build\beta\bin\CL.EXE /nologo /c /O2 /Gd /GX /GR /ML /W3 /TP /D WIN32 /D _WINDOWS /D NDEBUG /D _MBCS /D DIRECTINPUT_VERSION=0x0700 /D ARC_RELEASE_BETA /FAs /Fa$(X):\build\beta\obj\ground.asm /Fo$(X):\build\beta\obj\ground.obj $(X):\releases\beta\src\ground.cpp
	@$(ARK) stamp obj $(X):\build\beta\obj\ground.obj
	$(RUN) $(X):\build\beta\bin\CL.EXE /nologo /c /O2 /Gd /GX /GR /ML /W3 /TP /D WIN32 /D _WINDOWS /D NDEBUG /D _MBCS /D DIRECTINPUT_VERSION=0x0700 /D ARC_RELEASE_BETA /FAs /Fa$(X):\build\beta\obj\input.asm /Fo$(X):\build\beta\obj\input.obj $(X):\releases\beta\src\input.cpp
	@$(ARK) stamp obj $(X):\build\beta\obj\input.obj
	$(RUN) $(X):\build\beta\bin\CL.EXE /nologo /c /O2 /Gd /GX /GR /ML /W3 /TP /D WIN32 /D _WINDOWS /D NDEBUG /D _MBCS /D DIRECTINPUT_VERSION=0x0700 /D ARC_RELEASE_BETA /FAs /Fa$(X):\build\beta\obj\macro_actor.asm /Fo$(X):\build\beta\obj\macro_actor.obj $(X):\releases\beta\src\macro_actor.cpp
	@$(ARK) stamp obj $(X):\build\beta\obj\macro_actor.obj
	$(RUN) $(X):\build\beta\bin\CL.EXE /nologo /c /O2 /Gd /GX /GR /ML /W3 /TP /D WIN32 /D _WINDOWS /D NDEBUG /D _MBCS /D DIRECTINPUT_VERSION=0x0700 /D ARC_RELEASE_BETA /FAs /Fa$(X):\build\beta\obj\macro_frame.asm /Fo$(X):\build\beta\obj\macro_frame.obj $(X):\releases\beta\src\macro_frame.cpp
	@$(ARK) stamp obj $(X):\build\beta\obj\macro_frame.obj
	$(RUN) $(X):\build\beta\bin\CL.EXE /nologo /c /O2 /Gd /GX /GR /ML /W3 /TP /D WIN32 /D _WINDOWS /D NDEBUG /D _MBCS /D DIRECTINPUT_VERSION=0x0700 /D ARC_RELEASE_BETA /FAs /Fa$(X):\build\beta\obj\macrores.asm /Fo$(X):\build\beta\obj\macrores.obj $(X):\releases\beta\src\macrores.cpp
	@$(ARK) stamp obj $(X):\build\beta\obj\macrores.obj
	$(RUN) $(X):\build\beta\bin\CL.EXE /nologo /c /O2 /Gd /GX /GR /ML /W3 /TP /D WIN32 /D _WINDOWS /D NDEBUG /D _MBCS /D DIRECTINPUT_VERSION=0x0700 /D ARC_RELEASE_BETA /FAs /Fa$(X):\build\beta\obj\math3d.asm /Fo$(X):\build\beta\obj\math3d.obj $(X):\releases\beta\src\math3d.cpp
	@$(ARK) stamp obj $(X):\build\beta\obj\math3d.obj
	$(RUN) $(X):\build\beta\bin\CL.EXE /nologo /c /O2 /Gd /GX /GR /ML /W3 /TP /D WIN32 /D _WINDOWS /D NDEBUG /D _MBCS /D DIRECTINPUT_VERSION=0x0700 /D ARC_RELEASE_BETA /FAs /Fa$(X):\build\beta\obj\menus.asm /Fo$(X):\build\beta\obj\menus.obj $(X):\releases\beta\src\menus.cpp
	@$(ARK) stamp obj $(X):\build\beta\obj\menus.obj
	$(RUN) $(X):\build\beta\bin\CL.EXE /nologo /c /O2 /Gd /GX /GR /ML /W3 /TP /D WIN32 /D _WINDOWS /D NDEBUG /D _MBCS /D DIRECTINPUT_VERSION=0x0700 /D ARC_RELEASE_BETA /FAs /Fa$(X):\build\beta\obj\mesh.asm /Fo$(X):\build\beta\obj\mesh.obj $(X):\releases\beta\src\mesh.cpp
	@$(ARK) stamp obj $(X):\build\beta\obj\mesh.obj
	$(RUN) $(X):\build\beta\bin\CL.EXE /nologo /c /O2 /Gd /GX /GR /ML /W3 /TP /D WIN32 /D _WINDOWS /D NDEBUG /D _MBCS /D DIRECTINPUT_VERSION=0x0700 /D ARC_RELEASE_BETA /FAs /Fa$(X):\build\beta\obj\model_res.asm /Fo$(X):\build\beta\obj\model_res.obj $(X):\releases\beta\src\model_res.cpp
	@$(ARK) stamp obj $(X):\build\beta\obj\model_res.obj
	$(RUN) $(X):\build\beta\bin\CL.EXE /nologo /c /O2 /Gd /GX /GR /ML /W3 /TP /D WIN32 /D _WINDOWS /D NDEBUG /D _MBCS /D DIRECTINPUT_VERSION=0x0700 /D ARC_RELEASE_BETA /FAs /Fa$(X):\build\beta\obj\picklist.asm /Fo$(X):\build\beta\obj\picklist.obj $(X):\releases\beta\src\picklist.cpp
	@$(ARK) stamp obj $(X):\build\beta\obj\picklist.obj
	$(RUN) $(X):\build\beta\bin\CL.EXE /nologo /c /O2 /Gd /GX /GR /ML /W3 /TP /D WIN32 /D _WINDOWS /D NDEBUG /D _MBCS /D DIRECTINPUT_VERSION=0x0700 /D ARC_RELEASE_BETA /FAs /Fa$(X):\build\beta\obj\player.asm /Fo$(X):\build\beta\obj\player.obj $(X):\releases\beta\src\player.cpp
	@$(ARK) stamp obj $(X):\build\beta\obj\player.obj
	$(RUN) $(X):\build\beta\bin\CL.EXE /nologo /c /O2 /Gd /GX /GR /ML /W3 /TP /D WIN32 /D _WINDOWS /D NDEBUG /D _MBCS /D DIRECTINPUT_VERSION=0x0700 /D ARC_RELEASE_BETA /FAs /Fa$(X):\build\beta\obj\rc.asm /Fo$(X):\build\beta\obj\rc.obj $(X):\releases\beta\src\rc.cpp
	@$(ARK) stamp obj $(X):\build\beta\obj\rc.obj
	$(RUN) $(X):\build\beta\bin\CL.EXE /nologo /c /O2 /Gd /GX /GR /ML /W3 /TP /D WIN32 /D _WINDOWS /D NDEBUG /D _MBCS /D DIRECTINPUT_VERSION=0x0700 /D ARC_RELEASE_BETA /FAs /Fa$(X):\build\beta\obj\res_pal.asm /Fo$(X):\build\beta\obj\res_pal.obj $(X):\releases\beta\src\res_pal.cpp
	@$(ARK) stamp obj $(X):\build\beta\obj\res_pal.obj
	$(RUN) $(X):\build\beta\bin\CL.EXE /nologo /c /O2 /Gd /GX /GR /ML /W3 /TP /D WIN32 /D _WINDOWS /D NDEBUG /D _MBCS /D DIRECTINPUT_VERSION=0x0700 /D ARC_RELEASE_BETA /FAs /Fa$(X):\build\beta\obj\res_spr.asm /Fo$(X):\build\beta\obj\res_spr.obj $(X):\releases\beta\src\res_spr.cpp
	@$(ARK) stamp obj $(X):\build\beta\obj\res_spr.obj
	$(RUN) $(X):\build\beta\bin\CL.EXE /nologo /c /O2 /Gd /GX /GR /ML /W3 /TP /D WIN32 /D _WINDOWS /D NDEBUG /D _MBCS /D DIRECTINPUT_VERSION=0x0700 /D ARC_RELEASE_BETA /FAs /Fa$(X):\build\beta\obj\res_world.asm /Fo$(X):\build\beta\obj\res_world.obj $(X):\releases\beta\src\res_world.cpp
	@$(ARK) stamp obj $(X):\build\beta\obj\res_world.obj
	$(RUN) $(X):\build\beta\bin\CL.EXE /nologo /c /O2 /Gd /GX /GR /ML /W3 /TP /D WIN32 /D _WINDOWS /D NDEBUG /D _MBCS /D DIRECTINPUT_VERSION=0x0700 /D ARC_RELEASE_BETA /FAs /Fa$(X):\build\beta\obj\resmgr.asm /Fo$(X):\build\beta\obj\resmgr.obj $(X):\releases\beta\src\resmgr.cpp
	@$(ARK) stamp obj $(X):\build\beta\obj\resmgr.obj
	$(RUN) $(X):\build\beta\bin\CL.EXE /nologo /c /O2 /Gd /GX /GR /ML /W3 /TP /D WIN32 /D _WINDOWS /D NDEBUG /D _MBCS /D DIRECTINPUT_VERSION=0x0700 /D ARC_RELEASE_BETA /FAs /Fa$(X):\build\beta\obj\scene_manager.asm /Fo$(X):\build\beta\obj\scene_manager.obj $(X):\releases\beta\src\scene_manager.cpp
	@$(ARK) stamp obj $(X):\build\beta\obj\scene_manager.obj
	$(RUN) $(X):\build\beta\bin\CL.EXE /nologo /c /O2 /Gd /GX /GR /ML /W3 /TP /D WIN32 /D _WINDOWS /D NDEBUG /D _MBCS /D DIRECTINPUT_VERSION=0x0700 /D ARC_RELEASE_BETA /FAs /Fa$(X):\build\beta\obj\script.asm /Fo$(X):\build\beta\obj\script.obj $(X):\releases\beta\src\script.cpp
	@$(ARK) stamp obj $(X):\build\beta\obj\script.obj
	$(RUN) $(X):\build\beta\bin\CL.EXE /nologo /c /O2 /Gd /GX /GR /ML /W3 /TP /D WIN32 /D _WINDOWS /D NDEBUG /D _MBCS /D DIRECTINPUT_VERSION=0x0700 /D ARC_RELEASE_BETA /FAs /Fa$(X):\build\beta\obj\shared.asm /Fo$(X):\build\beta\obj\shared.obj $(X):\releases\beta\src\shared.cpp
	@$(ARK) stamp obj $(X):\build\beta\obj\shared.obj
	$(RUN) $(X):\build\beta\bin\CL.EXE /nologo /c /O2 /Gd /GX /GR /ML /W3 /TP /D WIN32 /D _WINDOWS /D NDEBUG /D _MBCS /D DIRECTINPUT_VERSION=0x0700 /D ARC_RELEASE_BETA /FAs /Fa$(X):\build\beta\obj\startup.asm /Fo$(X):\build\beta\obj\startup.obj $(X):\releases\beta\src\startup.cpp
	@$(ARK) stamp obj $(X):\build\beta\obj\startup.obj
	$(RUN) $(X):\build\beta\bin\CL.EXE /nologo /c /O2 /Gd /GX /GR /ML /W3 /TP /D WIN32 /D _WINDOWS /D NDEBUG /D _MBCS /D DIRECTINPUT_VERSION=0x0700 /D ARC_RELEASE_BETA /FAs /Fa$(X):\build\beta\obj\texcache.asm /Fo$(X):\build\beta\obj\texcache.obj $(X):\releases\beta\src\texcache.cpp
	@$(ARK) stamp obj $(X):\build\beta\obj\texcache.obj
	$(RUN) $(X):\build\beta\bin\CL.EXE /nologo /c /O2 /Gd /GX /GR /ML /W3 /TP /D WIN32 /D _WINDOWS /D NDEBUG /D _MBCS /D DIRECTINPUT_VERSION=0x0700 /D ARC_RELEASE_BETA /FAs /Fa$(X):\build\beta\obj\textres.asm /Fo$(X):\build\beta\obj\textres.obj $(X):\releases\beta\src\textres.cpp
	@$(ARK) stamp obj $(X):\build\beta\obj\textres.obj
	$(RUN) $(X):\build\beta\bin\CL.EXE /nologo /c /O2 /Gd /GX /GR /ML /W3 /TP /D WIN32 /D _WINDOWS /D NDEBUG /D _MBCS /D DIRECTINPUT_VERSION=0x0700 /D ARC_RELEASE_BETA /FAs /Fa$(X):\build\beta\obj\texture.asm /Fo$(X):\build\beta\obj\texture.obj $(X):\releases\beta\src\texture.cpp
	@$(ARK) stamp obj $(X):\build\beta\obj\texture.obj
	$(RUN) $(X):\build\beta\bin\CL.EXE /nologo /c /O2 /Gd /GX /GR /ML /W3 /TP /D WIN32 /D _WINDOWS /D NDEBUG /D _MBCS /D DIRECTINPUT_VERSION=0x0700 /D ARC_RELEASE_BETA /FAs /Fa$(X):\build\beta\obj\title.asm /Fo$(X):\build\beta\obj\title.obj $(X):\releases\beta\src\title.cpp
	@$(ARK) stamp obj $(X):\build\beta\obj\title.obj
	$(RUN) $(X):\build\beta\bin\CL.EXE /nologo /c /O2 /Gd /GX /GR /ML /W3 /TP /D WIN32 /D _WINDOWS /D NDEBUG /D _MBCS /D DIRECTINPUT_VERSION=0x0700 /D ARC_RELEASE_BETA /FAs /Fa$(X):\build\beta\obj\tokenize.asm /Fo$(X):\build\beta\obj\tokenize.obj $(X):\releases\beta\src\tokenize.cpp
	@$(ARK) stamp obj $(X):\build\beta\obj\tokenize.obj
	$(RUN) $(X):\build\beta\bin\CL.EXE /nologo /c /O2 /Gd /GX /GR /ML /W3 /TP /D WIN32 /D _WINDOWS /D NDEBUG /D _MBCS /D DIRECTINPUT_VERSION=0x0700 /D ARC_RELEASE_BETA /FAs /Fa$(X):\build\beta\obj\ui_desktop.asm /Fo$(X):\build\beta\obj\ui_desktop.obj $(X):\releases\beta\src\ui_desktop.cpp
	@$(ARK) stamp obj $(X):\build\beta\obj\ui_desktop.obj
	$(RUN) $(X):\build\beta\bin\CL.EXE /nologo /c /O2 /Gd /GX /GR /ML /W3 /TP /D WIN32 /D _WINDOWS /D NDEBUG /D _MBCS /D DIRECTINPUT_VERSION=0x0700 /D ARC_RELEASE_BETA /FAs /Fa$(X):\build\beta\obj\ui_pane.asm /Fo$(X):\build\beta\obj\ui_pane.obj $(X):\releases\beta\src\ui_pane.cpp
	@$(ARK) stamp obj $(X):\build\beta\obj\ui_pane.obj
	$(RUN) $(X):\build\beta\bin\CL.EXE /nologo /c /O2 /Gd /GX /GR /ML /W3 /TP /D WIN32 /D _WINDOWS /D NDEBUG /D _MBCS /D DIRECTINPUT_VERSION=0x0700 /D ARC_RELEASE_BETA /FAs /Fa$(X):\build\beta\obj\ui_tab.asm /Fo$(X):\build\beta\obj\ui_tab.obj $(X):\releases\beta\src\ui_tab.cpp
	@$(ARK) stamp obj $(X):\build\beta\obj\ui_tab.obj
	$(RUN) $(X):\build\beta\bin\CL.EXE /nologo /c /O2 /Gd /GX /GR /ML /W3 /TP /D WIN32 /D _WINDOWS /D NDEBUG /D _MBCS /D DIRECTINPUT_VERSION=0x0700 /D ARC_RELEASE_BETA /FAs /Fa$(X):\build\beta\obj\ui_text.asm /Fo$(X):\build\beta\obj\ui_text.obj $(X):\releases\beta\src\ui_text.cpp
	@$(ARK) stamp obj $(X):\build\beta\obj\ui_text.obj
	$(RUN) $(X):\build\beta\bin\CL.EXE /nologo /c /O2 /Gd /GX /GR /ML /W3 /TP /D WIN32 /D _WINDOWS /D NDEBUG /D _MBCS /D DIRECTINPUT_VERSION=0x0700 /D ARC_RELEASE_BETA /FAs /Fa$(X):\build\beta\obj\ui_widgets.asm /Fo$(X):\build\beta\obj\ui_widgets.obj $(X):\releases\beta\src\ui_widgets.cpp
	@$(ARK) stamp obj $(X):\build\beta\obj\ui_widgets.obj
	$(RUN) $(X):\build\beta\bin\CL.EXE /nologo /c /O2 /Gd /GX /GR /ML /W3 /TP /D WIN32 /D _WINDOWS /D NDEBUG /D _MBCS /D DIRECTINPUT_VERSION=0x0700 /D ARC_RELEASE_BETA /FAs /Fa$(X):\build\beta\obj\vfs.asm /Fo$(X):\build\beta\obj\vfs.obj $(X):\releases\beta\src\vfs.cpp
	@$(ARK) stamp obj $(X):\build\beta\obj\vfs.obj
	$(RUN) $(X):\build\beta\bin\CL.EXE /nologo /c /O2 /Gd /GX /GR /ML /W3 /TP /D WIN32 /D _WINDOWS /D NDEBUG /D _MBCS /D DIRECTINPUT_VERSION=0x0700 /D ARC_RELEASE_BETA /FAs /Fa$(X):\build\beta\obj\villager.asm /Fo$(X):\build\beta\obj\villager.obj $(X):\releases\beta\src\villager.cpp
	@$(ARK) stamp obj $(X):\build\beta\obj\villager.obj
	$(RUN) $(X):\build\beta\bin\CL.EXE /nologo /c /O2 /Gd /GX /GR /ML /W3 /TP /D WIN32 /D _WINDOWS /D NDEBUG /D _MBCS /D DIRECTINPUT_VERSION=0x0700 /D ARC_RELEASE_BETA /FAs /Fa$(X):\build\beta\obj\wave.asm /Fo$(X):\build\beta\obj\wave.obj $(X):\releases\beta\src\wave.cpp
	@$(ARK) stamp obj $(X):\build\beta\obj\wave.obj
	$(RUN) $(X):\build\beta\bin\CL.EXE /nologo /c /O2 /Gd /GX /GR /ML /W3 /TP /D WIN32 /D _WINDOWS /D NDEBUG /D _MBCS /D DIRECTINPUT_VERSION=0x0700 /D ARC_RELEASE_BETA /FAs /Fa$(X):\build\beta\obj\window.asm /Fo$(X):\build\beta\obj\window.obj $(X):\releases\beta\src\window.cpp
	@$(ARK) stamp obj $(X):\build\beta\obj\window.obj
	cd $(X):\build\beta\arcexe-src
	$(RUN) $(X):\build\beta\bin\CL.EXE /nologo /c /O2 /Gd /GX /GR /ML /W3 /TP /D WIN32 /D _WINDOWS /D NDEBUG /D _MBCS /D DIRECTINPUT_VERSION=0x0700 /D ARC_RELEASE_BETA /D ARC_RELEASE_JEWEL /D ARC_FAMILY_2001 /FAs /Fa$(X):\build\beta\obj\arcexe_ccontext.asm /Fo$(X):\build\beta\obj\arcexe_ccontext.obj $(X):\build\beta\arcexe-src\ccontext.cpp
	@$(ARK) stamp obj $(X):\build\beta\obj\arcexe_ccontext.obj
	$(RUN) $(X):\build\beta\bin\CL.EXE /nologo /c /O2 /Gd /GX /GR /ML /W3 /TP /D WIN32 /D _WINDOWS /D NDEBUG /D _MBCS /D DIRECTINPUT_VERSION=0x0700 /D ARC_RELEASE_BETA /D ARC_RELEASE_JEWEL /D ARC_FAMILY_2001 /FAs /Fa$(X):\build\beta\obj\arcexe_cview.asm /Fo$(X):\build\beta\obj\arcexe_cview.obj $(X):\build\beta\arcexe-src\cview.cpp
	@$(ARK) stamp obj $(X):\build\beta\obj\arcexe_cview.obj
	$(RUN) $(X):\build\beta\bin\CL.EXE /nologo /c /O2 /Gd /GX /GR /ML /W3 /TP /D WIN32 /D _WINDOWS /D NDEBUG /D _MBCS /D DIRECTINPUT_VERSION=0x0700 /D ARC_RELEASE_BETA /D ARC_RELEASE_JEWEL /D ARC_FAMILY_2001 /FAs /Fa$(X):\build\beta\obj\arcexe_namemap.asm /Fo$(X):\build\beta\obj\arcexe_namemap.obj $(X):\build\beta\arcexe-src\namemap.cpp
	@$(ARK) stamp obj $(X):\build\beta\obj\arcexe_namemap.obj
	$(RUN) $(X):\build\beta\bin\CL.EXE /nologo /c /O2 /Gd /GX /GR /ML /W3 /TP /D WIN32 /D _WINDOWS /D NDEBUG /D _MBCS /D DIRECTINPUT_VERSION=0x0700 /D ARC_RELEASE_BETA /D ARC_RELEASE_JEWEL /D ARC_FAMILY_2001 /FAs /Fa$(X):\build\beta\obj\arcexe_fieldplayer_util.asm /Fo$(X):\build\beta\obj\arcexe_fieldplayer_util.obj $(X):\build\beta\arcexe-src\fieldplayer_util.cpp
	@$(ARK) stamp obj $(X):\build\beta\obj\arcexe_fieldplayer_util.obj
	cd $(X):\releases\beta\link
	$(RUN) $(X):\build\beta\bin\CL.EXE /nologo /c /O2 /Gd /GX /GR /ML /W3 /TP /D WIN32 /D _WINDOWS /D NDEBUG /D _MBCS /D DIRECTINPUT_VERSION=0x0700 /D ARC_RELEASE_BETA /FAs /Fa$(X):\build\beta\obj\standin_sdk_standins.asm /Fo$(X):\build\beta\obj\standin_sdk_standins.obj $(X):\releases\beta\link\sdk_standins.cpp
	@$(ARK) stamp obj $(X):\build\beta\obj\standin_sdk_standins.obj
# fmod import library from a stub
	cd $(X):\build\beta\fmod
	@if exist fmodstub.obj del fmodstub.obj
	@if exist fmod.lib del fmod.lib
	@if exist fmod.exp del fmod.exp
	@set INCLUDE=$(T):\VC6RTM\VC98\Include
	$(RUN) $(X):\build\beta\bin\CL.EXE /nologo /c /O2 /Zl /Fo$(X):\build\beta\fmod\fmodstub.obj $(X):\releases\beta\link\fmodstub.c
	@$(ARK) stamp obj $(X):\build\beta\fmod\fmodstub.obj
	@set INCLUDE=
	$(RUN) $(X):\build\beta\libtool\LIB.EXE /nologo /machine:i386 /def /out:fmod.lib fmodstub.obj
	@$(ARK) stamp lib fmod.lib
# link
	@set LIB=$(T):\mssdk\lib;$(T):\VC6RTM\VC98\Lib
	cd $(X):\build\beta
	@if exist real\ArcturusDx.exe del real\ArcturusDx.exe
	$(RUN) $(X):\build\beta\bin\LINK.EXE @<<real.rsp
/nologo /subsystem:windows /machine:I386 /incremental:no /fixed:no /nooptidata /opt:ref  /map:real\ArcturusDx.map /out:real\ArcturusDx.exe
obj\arcexe_ccontext.obj
obj\filestream.obj
obj\cframe.obj
obj\scene_manager.obj
obj\arcexe_fieldplayer_util.obj
obj\resmgr.obj
obj\tokenize.obj
obj\arcexe_cview.obj
obj\vfs.obj
obj\actor2d.obj
obj\actor3d.obj
obj\animkeys.obj
obj\c3dcontext.obj
obj\c3dframe.obj
obj\mesh.obj
obj\math3d.obj
obj\c3dview.obj
obj\window.obj
obj\act_res.obj
obj\ground.obj
obj\res_pal.obj
obj\res_world.obj
obj\model_res.obj
obj\res_spr.obj
obj\macrores.obj
obj\script.obj
obj\textres.obj
obj\wave.obj
obj\CMp3.obj
obj\device.obj
obj\d3denum.obj
obj\texture.obj
obj\decal.obj
obj\texcache.obj
obj\bgm.obj
obj\input.obj
obj\rc.obj
obj\crc2d.obj
obj\audio.obj
obj\shared.obj
obj\arcturus_actor.obj
obj\arcturus3dactor.obj
obj\effects.obj
obj\actor_draw.obj
obj\arcturus_context.obj
obj\arcturus_frame.obj
obj\picklist.obj
obj\carcturusview.obj
obj\battle_actor.obj
obj\battle_effect.obj
obj\battle_enemy.obj
obj\battle_menu.obj
obj\battle_player.obj
obj\battle_frame.obj
obj\CCaption.obj
obj\CMenu.obj
obj\ui_text.obj
obj\fieldzone.obj
obj\ui_pane.obj
obj\macro_actor.obj
obj\field_script.obj
obj\macro_frame.obj
obj\startup.obj
obj\menus.obj
obj\player.obj
obj\gamedata.obj
obj\ui_tab.obj
obj\title.obj
obj\ui_desktop.obj
obj\ui_widgets.obj
obj\villager.obj
obj\arcexe_namemap.obj
obj\field_frame.obj
obj\field_model.obj
obj\field_warp.obj
obj\standin_sdk_standins.obj
kernel32.lib user32.lib advapi32.lib ole32.lib ddraw.lib dxguid.lib dinput.lib winmm.lib $(X):\build\beta\fmod\fmod.lib
<<KEEP
	$(ARK) stamp pe real\ArcturusDx.exe 0
	@echo ok> $(X):\build\kit\done-beta.txt

