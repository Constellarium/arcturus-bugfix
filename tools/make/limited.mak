# tools\make\limited.mak - Korean Jan 2001 game (ArcExe.exe).
# Run through the root Makefile (nmake limited), which first runs "arckit prepare":
# that maps X: (this folder) and T: (prerequisites\toolchain) and writes build\kit\drives.mak.
# Every compile and link command of this release is below, in build order.
# Generated from the reference build; keep flags and order as they are (the
# output must stay byte-identical).

!INCLUDE build\kit\drives.mak
!INCLUDE tools\make\common.mak

limited: linkq
	@echo.
	@echo ---- limited
	@if exist $(X):\build\kit\done-limited.txt del $(X):\build\kit\done-limited.txt
	@set TEMP=$(KITTEMP)
	@set TMP=$(KITTEMP)
	@set CL=
	@set _CL_=
	@set LINK=
	@set _LINK_=
	@if not exist $(X):\build\limited\ArcExe\include mkdir $(X):\build\limited\ArcExe\include
	@if not exist $(X):\build\limited\ArcExe\obj mkdir $(X):\build\limited\ArcExe\obj
	@if not exist $(X):\build\limited\ArcExe\link mkdir $(X):\build\limited\ArcExe\link
# the Dinkumware <fstream> fix (tools/ArcExe/build.sh does it with sed)
	$(ARK) fstream $(T):\VC6RTM\VC98\Include\FSTREAM $(X):\build\limited\ArcExe\include\FSTREAM
# precompiled header
	@set PATH=$(T):\VC6SP4\VC98\Bin;$(T):\VC6RTM\VC98\Bin;$(SYSPATH)
	@set INCLUDE=$(X):\build\limited\ArcExe\include;$(T):\DXSDK\include;$(T):\VC6SP4\VC98\Include;$(T):\VC6RTM\VC98\Include;$(X):\src\ArcExe
	@set LIB=
	cd $(X):\tools\ArcExe\pch
	$(RUN) cl /nologo /c /O2 /Gr /GX /GR /ML /W3 /TP /D WIN32 /D _WINDOWS /D NDEBUG /D _MBCS /D DIRECTINPUT_VERSION=0x0700 /D ARC_RELEASE_LIMITED /D ARC_FAMILY_2001 /Ycarcexe_pch.h /Fp$(X):\build\limited\ArcExe\obj\arcexe_pch.pch /Fo$(X):\build\limited\ArcExe\obj\arcexe_pch.obj arcexe_pch.cpp
# translation units (per-file flags come from the "// build flags" lines in src\ArcExe)
	@set LIB=$(T):\VC6RTM\VC98\Lib
	cd $(X):\src\ArcExe
	$(RUN) cl /nologo /c /O2 /Gr /Yc /Fp..\..\build\limited\ArcExe\obj\act_res.pch /GX /GR /ML /W3 /TP /D WIN32 /D _WINDOWS /D NDEBUG /D _MBCS /D DIRECTINPUT_VERSION=0x0700 /D ARC_RELEASE_LIMITED /D ARC_FAMILY_2001 /FAs /Fa$(X):\build\limited\ArcExe\obj\act_res.asm /Fo$(X):\build\limited\ArcExe\obj\act_res.obj act_res.cpp
	@$(ARK) stamp obj $(X):\build\limited\ArcExe\obj\act_res.obj
	$(RUN) cl /nologo /c /O2 /Gr /I$(X):\tools\ArcExe\pch /FIarcexe_pch.h /Yuarcexe_pch.h /Fp$(X):\build\limited\ArcExe\obj\arcexe_pch.pch /GX /GR /ML /W3 /TP /D WIN32 /D _WINDOWS /D NDEBUG /D _MBCS /D DIRECTINPUT_VERSION=0x0700 /D ARC_RELEASE_LIMITED /D ARC_FAMILY_2001 /FAs /Fa$(X):\build\limited\ArcExe\obj\arcturus_context.asm /Fo$(X):\build\limited\ArcExe\obj\arcturus_context.obj arcturus_context.cpp
	@$(ARK) stamp obj $(X):\build\limited\ArcExe\obj\arcturus_context.obj
	$(RUN) cl /nologo /c /O2 /Gr /I$(X):\tools\ArcExe\pch /FIarcexe_pch.h /Yuarcexe_pch.h /Fp$(X):\build\limited\ArcExe\obj\arcexe_pch.pch /GX /GR /ML /W3 /TP /D WIN32 /D _WINDOWS /D NDEBUG /D _MBCS /D DIRECTINPUT_VERSION=0x0700 /D ARC_RELEASE_LIMITED /D ARC_FAMILY_2001 /FAs /Fa$(X):\build\limited\ArcExe\obj\arcturus_frame.asm /Fo$(X):\build\limited\ArcExe\obj\arcturus_frame.obj arcturus_frame.cpp
	@$(ARK) stamp obj $(X):\build\limited\ArcExe\obj\arcturus_frame.obj
	$(RUN) cl /nologo /c /O2 /Gr /I$(X):\tools\ArcExe\pch /FIarcexe_pch.h /Yuarcexe_pch.h /Fp$(X):\build\limited\ArcExe\obj\arcexe_pch.pch /GX /GR /ML /W3 /TP /D WIN32 /D _WINDOWS /D NDEBUG /D _MBCS /D DIRECTINPUT_VERSION=0x0700 /D ARC_RELEASE_LIMITED /D ARC_FAMILY_2001 /FAs /Fa$(X):\build\limited\ArcExe\obj\audio.asm /Fo$(X):\build\limited\ArcExe\obj\audio.obj audio.cpp
	@$(ARK) stamp obj $(X):\build\limited\ArcExe\obj\audio.obj
	$(RUN) cl /nologo /c /O2 /Gr /I$(X):\tools\ArcExe\pch /FIarcexe_pch.h /Yuarcexe_pch.h /Fp$(X):\build\limited\ArcExe\obj\arcexe_pch.pch /GX /GR /ML /W3 /TP /D WIN32 /D _WINDOWS /D NDEBUG /D _MBCS /D DIRECTINPUT_VERSION=0x0700 /D ARC_RELEASE_LIMITED /D ARC_FAMILY_2001 /FAs /Fa$(X):\build\limited\ArcExe\obj\audio_dialog.asm /Fo$(X):\build\limited\ArcExe\obj\audio_dialog.obj audio_dialog.cpp
	@$(ARK) stamp obj $(X):\build\limited\ArcExe\obj\audio_dialog.obj
	$(RUN) cl /nologo /c /O2 /Gr /I$(X):\tools\ArcExe\pch /FIarcexe_pch.h /Yuarcexe_pch.h /Fp$(X):\build\limited\ArcExe\obj\arcexe_pch.pch /GX /GR /ML /W3 /TP /D WIN32 /D _WINDOWS /D NDEBUG /D _MBCS /D DIRECTINPUT_VERSION=0x0700 /D ARC_RELEASE_LIMITED /D ARC_FAMILY_2001 /FAs /Fa$(X):\build\limited\ArcExe\obj\audio_res.asm /Fo$(X):\build\limited\ArcExe\obj\audio_res.obj audio_res.cpp
	@$(ARK) stamp obj $(X):\build\limited\ArcExe\obj\audio_res.obj
	$(RUN) cl /nologo /c /O2 /Gr /I$(X):\tools\ArcExe\pch /FIarcexe_pch.h /Yuarcexe_pch.h /Fp$(X):\build\limited\ArcExe\obj\arcexe_pch.pch /GX /GR /ML /W3 /TP /D WIN32 /D _WINDOWS /D NDEBUG /D _MBCS /D DIRECTINPUT_VERSION=0x0700 /D ARC_RELEASE_LIMITED /D ARC_FAMILY_2001 /FAs /Fa$(X):\build\limited\ArcExe\obj\avi_player.asm /Fo$(X):\build\limited\ArcExe\obj\avi_player.obj avi_player.cpp
	@$(ARK) stamp obj $(X):\build\limited\ArcExe\obj\avi_player.obj
	$(RUN) cl /nologo /c /O2 /Gr /I$(X):\tools\ArcExe\pch /FIarcexe_pch.h /Yuarcexe_pch.h /Fp$(X):\build\limited\ArcExe\obj\arcexe_pch.pch /GX /GR /ML /W3 /TP /D WIN32 /D _WINDOWS /D NDEBUG /D _MBCS /D DIRECTINPUT_VERSION=0x0700 /D ARC_RELEASE_LIMITED /D ARC_FAMILY_2001 /FAs /Fa$(X):\build\limited\ArcExe\obj\battle_ai.asm /Fo$(X):\build\limited\ArcExe\obj\battle_ai.obj battle_ai.cpp
	@$(ARK) stamp obj $(X):\build\limited\ArcExe\obj\battle_ai.obj
	$(RUN) cl /nologo /c /O2 /Gr /I$(X):\tools\ArcExe\pch /FIarcexe_pch.h /Yuarcexe_pch.h /Fp$(X):\build\limited\ArcExe\obj\arcexe_pch.pch /GX /GR /ML /W3 /TP /D WIN32 /D _WINDOWS /D NDEBUG /D _MBCS /D DIRECTINPUT_VERSION=0x0700 /D ARC_RELEASE_LIMITED /D ARC_FAMILY_2001 /FAs /Fa$(X):\build\limited\ArcExe\obj\battle_base.asm /Fo$(X):\build\limited\ArcExe\obj\battle_base.obj battle_base.cpp
	@$(ARK) stamp obj $(X):\build\limited\ArcExe\obj\battle_base.obj
	$(RUN) cl /nologo /c /O2 /Gr /I$(X):\tools\ArcExe\pch /FIarcexe_pch.h /Yuarcexe_pch.h /Fp$(X):\build\limited\ArcExe\obj\arcexe_pch.pch /GX /GR /ML /W3 /TP /D WIN32 /D _WINDOWS /D NDEBUG /D _MBCS /D DIRECTINPUT_VERSION=0x0700 /D ARC_RELEASE_LIMITED /D ARC_FAMILY_2001 /FAs /Fa$(X):\build\limited\ArcExe\obj\battle_enemy.asm /Fo$(X):\build\limited\ArcExe\obj\battle_enemy.obj battle_enemy.cpp
	@$(ARK) stamp obj $(X):\build\limited\ArcExe\obj\battle_enemy.obj
	$(RUN) cl /nologo /c /O2 /Gr /I$(X):\tools\ArcExe\pch /FIarcexe_pch.h /Yuarcexe_pch.h /Fp$(X):\build\limited\ArcExe\obj\arcexe_pch.pch /GX /GR /ML /W3 /TP /D WIN32 /D _WINDOWS /D NDEBUG /D _MBCS /D DIRECTINPUT_VERSION=0x0700 /D ARC_RELEASE_LIMITED /D ARC_FAMILY_2001 /FAs /Fa$(X):\build\limited\ArcExe\obj\battle_enemy3d_1.asm /Fo$(X):\build\limited\ArcExe\obj\battle_enemy3d_1.obj battle_enemy3d_1.cpp
	@$(ARK) stamp obj $(X):\build\limited\ArcExe\obj\battle_enemy3d_1.obj
	$(RUN) cl /nologo /c /O2 /Gr /I$(X):\tools\ArcExe\pch /FIarcexe_pch.h /Yuarcexe_pch.h /Fp$(X):\build\limited\ArcExe\obj\arcexe_pch.pch /GX /GR /ML /W3 /TP /D WIN32 /D _WINDOWS /D NDEBUG /D _MBCS /D DIRECTINPUT_VERSION=0x0700 /D ARC_RELEASE_LIMITED /D ARC_FAMILY_2001 /FAs /Fa$(X):\build\limited\ArcExe\obj\battle_enemy3d_2.asm /Fo$(X):\build\limited\ArcExe\obj\battle_enemy3d_2.obj battle_enemy3d_2.cpp
	@$(ARK) stamp obj $(X):\build\limited\ArcExe\obj\battle_enemy3d_2.obj
	$(RUN) cl /nologo /c /O2 /Gr /I$(X):\tools\ArcExe\pch /FIarcexe_pch.h /Yuarcexe_pch.h /Fp$(X):\build\limited\ArcExe\obj\arcexe_pch.pch /GX /GR /ML /W3 /TP /D WIN32 /D _WINDOWS /D NDEBUG /D _MBCS /D DIRECTINPUT_VERSION=0x0700 /D ARC_RELEASE_LIMITED /D ARC_FAMILY_2001 /FAs /Fa$(X):\build\limited\ArcExe\obj\battle_event.asm /Fo$(X):\build\limited\ArcExe\obj\battle_event.obj battle_event.cpp
	@$(ARK) stamp obj $(X):\build\limited\ArcExe\obj\battle_event.obj
	$(RUN) cl /nologo /c /O2 /Gr /I$(X):\tools\ArcExe\pch /FIarcexe_pch.h /Yuarcexe_pch.h /Fp$(X):\build\limited\ArcExe\obj\arcexe_pch.pch /GX /GR /ML /W3 /TP /D WIN32 /D _WINDOWS /D NDEBUG /D _MBCS /D DIRECTINPUT_VERSION=0x0700 /D ARC_RELEASE_LIMITED /D ARC_FAMILY_2001 /FAs /Fa$(X):\build\limited\ArcExe\obj\battle_formula.asm /Fo$(X):\build\limited\ArcExe\obj\battle_formula.obj battle_formula.cpp
	@$(ARK) stamp obj $(X):\build\limited\ArcExe\obj\battle_formula.obj
	$(RUN) cl /nologo /c /O2 /Gr /I$(X):\tools\ArcExe\pch /FIarcexe_pch.h /Yuarcexe_pch.h /Fp$(X):\build\limited\ArcExe\obj\arcexe_pch.pch /GX /GR /ML /W3 /TP /D WIN32 /D _WINDOWS /D NDEBUG /D _MBCS /D DIRECTINPUT_VERSION=0x0700 /D ARC_RELEASE_LIMITED /D ARC_FAMILY_2001 /FAs /Fa$(X):\build\limited\ArcExe\obj\battle_item.asm /Fo$(X):\build\limited\ArcExe\obj\battle_item.obj battle_item.cpp
	@$(ARK) stamp obj $(X):\build\limited\ArcExe\obj\battle_item.obj
	$(RUN) cl /nologo /c /O2 /Gr /I$(X):\tools\ArcExe\pch /FIarcexe_pch.h /Yuarcexe_pch.h /Fp$(X):\build\limited\ArcExe\obj\arcexe_pch.pch /GX /GR /ML /W3 /TP /D WIN32 /D _WINDOWS /D NDEBUG /D _MBCS /D DIRECTINPUT_VERSION=0x0700 /D ARC_RELEASE_LIMITED /D ARC_FAMILY_2001 /FAs /Fa$(X):\build\limited\ArcExe\obj\battle_magic.asm /Fo$(X):\build\limited\ArcExe\obj\battle_magic.obj battle_magic.cpp
	@$(ARK) stamp obj $(X):\build\limited\ArcExe\obj\battle_magic.obj
	$(RUN) cl /nologo /c /O2 /Gr /I$(X):\tools\ArcExe\pch /FIarcexe_pch.h /Yuarcexe_pch.h /Fp$(X):\build\limited\ArcExe\obj\arcexe_pch.pch /GX /GR /ML /W3 /TP /D WIN32 /D _WINDOWS /D NDEBUG /D _MBCS /D DIRECTINPUT_VERSION=0x0700 /D ARC_RELEASE_LIMITED /D ARC_FAMILY_2001 /FAs /Fa$(X):\build\limited\ArcExe\obj\battle_object.asm /Fo$(X):\build\limited\ArcExe\obj\battle_object.obj battle_object.cpp
	@$(ARK) stamp obj $(X):\build\limited\ArcExe\obj\battle_object.obj
	$(RUN) cl /nologo /c /O2 /Gr /I$(X):\tools\ArcExe\pch /FIarcexe_pch.h /Yuarcexe_pch.h /Fp$(X):\build\limited\ArcExe\obj\arcexe_pch.pch /GX /GR /ML /W3 /TP /D WIN32 /D _WINDOWS /D NDEBUG /D _MBCS /D DIRECTINPUT_VERSION=0x0700 /D ARC_RELEASE_LIMITED /D ARC_FAMILY_2001 /FAs /Fa$(X):\build\limited\ArcExe\obj\battle_player.asm /Fo$(X):\build\limited\ArcExe\obj\battle_player.obj battle_player.cpp
	@$(ARK) stamp obj $(X):\build\limited\ArcExe\obj\battle_player.obj
	$(RUN) cl /nologo /c /O2 /Gr /I$(X):\tools\ArcExe\pch /FIarcexe_pch.h /Yuarcexe_pch.h /Fp$(X):\build\limited\ArcExe\obj\arcexe_pch.pch /GX /GR /ML /W3 /TP /D WIN32 /D _WINDOWS /D NDEBUG /D _MBCS /D DIRECTINPUT_VERSION=0x0700 /D ARC_RELEASE_LIMITED /D ARC_FAMILY_2001 /FAs /Fa$(X):\build\limited\ArcExe\obj\battle_result.asm /Fo$(X):\build\limited\ArcExe\obj\battle_result.obj battle_result.cpp
	@$(ARK) stamp obj $(X):\build\limited\ArcExe\obj\battle_result.obj
	$(RUN) cl /nologo /c /O2 /Gr /I$(X):\tools\ArcExe\pch /FIarcexe_pch.h /Yuarcexe_pch.h /Fp$(X):\build\limited\ArcExe\obj\arcexe_pch.pch /GX /GR /ML /W3 /TP /D WIN32 /D _WINDOWS /D NDEBUG /D _MBCS /D DIRECTINPUT_VERSION=0x0700 /D ARC_RELEASE_LIMITED /D ARC_FAMILY_2001 /FAs /Fa$(X):\build\limited\ArcExe\obj\battle_skill.asm /Fo$(X):\build\limited\ArcExe\obj\battle_skill.obj battle_skill.cpp
	@$(ARK) stamp obj $(X):\build\limited\ArcExe\obj\battle_skill.obj
	$(RUN) cl /nologo /c /O2 /Gr /I$(X):\tools\ArcExe\pch /FIarcexe_pch.h /Yuarcexe_pch.h /Fp$(X):\build\limited\ArcExe\obj\arcexe_pch.pch /GX /GR /ML /W3 /TP /D WIN32 /D _WINDOWS /D NDEBUG /D _MBCS /D DIRECTINPUT_VERSION=0x0700 /D ARC_RELEASE_LIMITED /D ARC_FAMILY_2001 /FAs /Fa$(X):\build\limited\ArcExe\obj\battle_summon.asm /Fo$(X):\build\limited\ArcExe\obj\battle_summon.obj battle_summon.cpp
	@$(ARK) stamp obj $(X):\build\limited\ArcExe\obj\battle_summon.obj
	$(RUN) cl /nologo /c /O2 /Gr /I$(X):\tools\ArcExe\pch /FIarcexe_pch.h /Yuarcexe_pch.h /Fp$(X):\build\limited\ArcExe\obj\arcexe_pch.pch /GX /GR /ML /W3 /TP /D WIN32 /D _WINDOWS /D NDEBUG /D _MBCS /D DIRECTINPUT_VERSION=0x0700 /D ARC_RELEASE_LIMITED /D ARC_FAMILY_2001 /FAs /Fa$(X):\build\limited\ArcExe\obj\battle_ui.asm /Fo$(X):\build\limited\ArcExe\obj\battle_ui.obj battle_ui.cpp
	@$(ARK) stamp obj $(X):\build\limited\ArcExe\obj\battle_ui.obj
	$(RUN) cl /nologo /c /O2 /Gr /I$(X):\tools\ArcExe\pch /FIarcexe_pch.h /Yuarcexe_pch.h /Fp$(X):\build\limited\ArcExe\obj\arcexe_pch.pch /GX /GR /ML /W3 /TP /D WIN32 /D _WINDOWS /D NDEBUG /D _MBCS /D DIRECTINPUT_VERSION=0x0700 /D ARC_RELEASE_LIMITED /D ARC_FAMILY_2001 /FAs /Fa$(X):\build\limited\ArcExe\obj\battle_ui_ai.asm /Fo$(X):\build\limited\ArcExe\obj\battle_ui_ai.obj battle_ui_ai.cpp
	@$(ARK) stamp obj $(X):\build\limited\ArcExe\obj\battle_ui_ai.obj
	$(RUN) cl /nologo /c /O2 /Gr /I$(X):\tools\ArcExe\pch /FIarcexe_pch.h /Yuarcexe_pch.h /Fp$(X):\build\limited\ArcExe\obj\arcexe_pch.pch /GX /GR /ML /W3 /TP /D WIN32 /D _WINDOWS /D NDEBUG /D _MBCS /D DIRECTINPUT_VERSION=0x0700 /D ARC_RELEASE_LIMITED /D ARC_FAMILY_2001 /FAs /Fa$(X):\build\limited\ArcExe\obj\c2dactor.asm /Fo$(X):\build\limited\ArcExe\obj\c2dactor.obj c2dactor.cpp
	@$(ARK) stamp obj $(X):\build\limited\ArcExe\obj\c2dactor.obj
	$(RUN) cl /nologo /c /O2 /Gr /I$(X):\tools\ArcExe\pch /FIarcexe_pch.h /Yuarcexe_pch.h /Fp$(X):\build\limited\ArcExe\obj\arcexe_pch.pch /GX /GR /ML /W3 /TP /D WIN32 /D _WINDOWS /D NDEBUG /D _MBCS /D DIRECTINPUT_VERSION=0x0700 /D ARC_RELEASE_LIMITED /D ARC_FAMILY_2001 /FAs /Fa$(X):\build\limited\ArcExe\obj\c3dactor.asm /Fo$(X):\build\limited\ArcExe\obj\c3dactor.obj c3dactor.cpp
	@$(ARK) stamp obj $(X):\build\limited\ArcExe\obj\c3dactor.obj
	$(RUN) cl /nologo /c /O2 /Gr /I$(X):\tools\ArcExe\pch /FIarcexe_pch.h /Yuarcexe_pch.h /Fp$(X):\build\limited\ArcExe\obj\arcexe_pch.pch /GX /GR /ML /W3 /TP /D WIN32 /D _WINDOWS /D NDEBUG /D _MBCS /D DIRECTINPUT_VERSION=0x0700 /D ARC_RELEASE_LIMITED /D ARC_FAMILY_2001 /FAs /Fa$(X):\build\limited\ArcExe\obj\c3dcontext.asm /Fo$(X):\build\limited\ArcExe\obj\c3dcontext.obj c3dcontext.cpp
	@$(ARK) stamp obj $(X):\build\limited\ArcExe\obj\c3dcontext.obj
	$(RUN) cl /nologo /c /O2 /Gr /I$(X):\tools\ArcExe\pch /FIarcexe_pch.h /Yuarcexe_pch.h /Fp$(X):\build\limited\ArcExe\obj\arcexe_pch.pch /GX /GR /ML /W3 /TP /D WIN32 /D _WINDOWS /D NDEBUG /D _MBCS /D DIRECTINPUT_VERSION=0x0700 /D ARC_RELEASE_LIMITED /D ARC_FAMILY_2001 /FAs /Fa$(X):\build\limited\ArcExe\obj\c3dfieldmodel.asm /Fo$(X):\build\limited\ArcExe\obj\c3dfieldmodel.obj c3dfieldmodel.cpp
	@$(ARK) stamp obj $(X):\build\limited\ArcExe\obj\c3dfieldmodel.obj
	$(RUN) cl /nologo /c /O2 /Gr /I$(X):\tools\ArcExe\pch /FIarcexe_pch.h /Yuarcexe_pch.h /Fp$(X):\build\limited\ArcExe\obj\arcexe_pch.pch /GX /GR /ML /W3 /TP /D WIN32 /D _WINDOWS /D NDEBUG /D _MBCS /D DIRECTINPUT_VERSION=0x0700 /D ARC_RELEASE_LIMITED /D ARC_FAMILY_2001 /FAs /Fa$(X):\build\limited\ArcExe\obj\c3dframe.asm /Fo$(X):\build\limited\ArcExe\obj\c3dframe.obj c3dframe.cpp
	@$(ARK) stamp obj $(X):\build\limited\ArcExe\obj\c3dframe.obj
	$(RUN) cl /nologo /c /O2 /Gr /I$(X):\tools\ArcExe\pch /FIarcexe_pch.h /Yuarcexe_pch.h /Fp$(X):\build\limited\ArcExe\obj\arcexe_pch.pch /GX /GR /ML /W3 /TP /D WIN32 /D _WINDOWS /D NDEBUG /D _MBCS /D DIRECTINPUT_VERSION=0x0700 /D ARC_RELEASE_LIMITED /D ARC_FAMILY_2001 /FAs /Fa$(X):\build\limited\ArcExe\obj\c3dview.asm /Fo$(X):\build\limited\ArcExe\obj\c3dview.obj c3dview.cpp
	@$(ARK) stamp obj $(X):\build\limited\ArcExe\obj\c3dview.obj
	$(RUN) cl /nologo /c /O2 /Gr /I$(X):\tools\ArcExe\pch /FIarcexe_pch.h /Yuarcexe_pch.h /Fp$(X):\build\limited\ArcExe\obj\arcexe_pch.pch /GX /GR /ML /W3 /TP /D WIN32 /D _WINDOWS /D NDEBUG /D _MBCS /D DIRECTINPUT_VERSION=0x0700 /D ARC_RELEASE_LIMITED /D ARC_FAMILY_2001 /FAs /Fa$(X):\build\limited\ArcExe\obj\camera_state.asm /Fo$(X):\build\limited\ArcExe\obj\camera_state.obj camera_state.cpp
	@$(ARK) stamp obj $(X):\build\limited\ArcExe\obj\camera_state.obj
	$(RUN) cl /nologo /c /O2 /Gr /I$(X):\tools\ArcExe\pch /FIarcexe_pch.h /Yuarcexe_pch.h /Fp$(X):\build\limited\ArcExe\obj\arcexe_pch.pch /GX /GR /ML /W3 /TP /D WIN32 /D _WINDOWS /D NDEBUG /D _MBCS /D DIRECTINPUT_VERSION=0x0700 /D ARC_RELEASE_LIMITED /D ARC_FAMILY_2001 /FAs /Fa$(X):\build\limited\ArcExe\obj\carcturusview.asm /Fo$(X):\build\limited\ArcExe\obj\carcturusview.obj carcturusview.cpp
	@$(ARK) stamp obj $(X):\build\limited\ArcExe\obj\carcturusview.obj
	$(RUN) cl /nologo /c /O2 /Gr /I$(X):\tools\ArcExe\pch /FIarcexe_pch.h /Yuarcexe_pch.h /Fp$(X):\build\limited\ArcExe\obj\arcexe_pch.pch /GX /GR /ML /W3 /TP /D WIN32 /D _WINDOWS /D NDEBUG /D _MBCS /D DIRECTINPUT_VERSION=0x0700 /D ARC_RELEASE_LIMITED /D ARC_FAMILY_2001 /FAs /Fa$(X):\build\limited\ArcExe\obj\ccontext.asm /Fo$(X):\build\limited\ArcExe\obj\ccontext.obj ccontext.cpp
	@$(ARK) stamp obj $(X):\build\limited\ArcExe\obj\ccontext.obj
	$(RUN) cl /nologo /c /O2 /Gr /I$(X):\tools\ArcExe\pch /FIarcexe_pch.h /Yuarcexe_pch.h /Fp$(X):\build\limited\ArcExe\obj\arcexe_pch.pch /GX /GR /ML /W3 /TP /D WIN32 /D _WINDOWS /D NDEBUG /D _MBCS /D DIRECTINPUT_VERSION=0x0700 /D ARC_RELEASE_LIMITED /D ARC_FAMILY_2001 /FAs /Fa$(X):\build\limited\ArcExe\obj\cframe.asm /Fo$(X):\build\limited\ArcExe\obj\cframe.obj cframe.cpp
	@$(ARK) stamp obj $(X):\build\limited\ArcExe\obj\cframe.obj
	$(RUN) cl /nologo /c /O2 /Gr /I$(X):\tools\ArcExe\pch /FIarcexe_pch.h /Yuarcexe_pch.h /Fp$(X):\build\limited\ArcExe\obj\arcexe_pch.pch /GX /GR /ML /W3 /TP /D WIN32 /D _WINDOWS /D NDEBUG /D _MBCS /D DIRECTINPUT_VERSION=0x0700 /D ARC_RELEASE_LIMITED /D ARC_FAMILY_2001 /FAs /Fa$(X):\build\limited\ArcExe\obj\cmacroactor.asm /Fo$(X):\build\limited\ArcExe\obj\cmacroactor.obj cmacroactor.cpp
	@$(ARK) stamp obj $(X):\build\limited\ArcExe\obj\cmacroactor.obj
	$(RUN) cl /nologo /c /O2 /Gr /I$(X):\tools\ArcExe\pch /FIarcexe_pch.h /Yuarcexe_pch.h /Fp$(X):\build\limited\ArcExe\obj\arcexe_pch.pch /GX /GR /ML /W3 /TP /D WIN32 /D _WINDOWS /D NDEBUG /D _MBCS /D DIRECTINPUT_VERSION=0x0700 /D ARC_RELEASE_LIMITED /D ARC_FAMILY_2001 /FAs /Fa$(X):\build\limited\ArcExe\obj\cmovieframe.asm /Fo$(X):\build\limited\ArcExe\obj\cmovieframe.obj cmovieframe.cpp
	@$(ARK) stamp obj $(X):\build\limited\ArcExe\obj\cmovieframe.obj
	$(RUN) cl /nologo /c /O2 /Gr /I$(X):\tools\ArcExe\pch /FIarcexe_pch.h /Yuarcexe_pch.h /Fp$(X):\build\limited\ArcExe\obj\arcexe_pch.pch /GX /GR /ML /W3 /TP /D WIN32 /D _WINDOWS /D NDEBUG /D _MBCS /D DIRECTINPUT_VERSION=0x0700 /D ARC_RELEASE_LIMITED /D ARC_FAMILY_2001 /FAs /Fa$(X):\build\limited\ArcExe\obj\cmovingdoor1.asm /Fo$(X):\build\limited\ArcExe\obj\cmovingdoor1.obj cmovingdoor1.cpp
	@$(ARK) stamp obj $(X):\build\limited\ArcExe\obj\cmovingdoor1.obj
	$(RUN) cl /nologo /c /O2 /Gr /I$(X):\tools\ArcExe\pch /FIarcexe_pch.h /Yuarcexe_pch.h /Fp$(X):\build\limited\ArcExe\obj\arcexe_pch.pch /GX /GR /ML /W3 /TP /D WIN32 /D _WINDOWS /D NDEBUG /D _MBCS /D DIRECTINPUT_VERSION=0x0700 /D ARC_RELEASE_LIMITED /D ARC_FAMILY_2001 /FAs /Fa$(X):\build\limited\ArcExe\obj\combat_phase.asm /Fo$(X):\build\limited\ArcExe\obj\combat_phase.obj combat_phase.cpp
	@$(ARK) stamp obj $(X):\build\limited\ArcExe\obj\combat_phase.obj
	$(RUN) cl /nologo /c /O2 /Gr /I$(X):\tools\ArcExe\pch /FIarcexe_pch.h /Yuarcexe_pch.h /Fp$(X):\build\limited\ArcExe\obj\arcexe_pch.pch /GX /GR /ML /W3 /TP /D WIN32 /D _WINDOWS /D NDEBUG /D _MBCS /D DIRECTINPUT_VERSION=0x0700 /D ARC_RELEASE_LIMITED /D ARC_FAMILY_2001 /FAs /Fa$(X):\build\limited\ArcExe\obj\cview.asm /Fo$(X):\build\limited\ArcExe\obj\cview.obj cview.cpp
	@$(ARK) stamp obj $(X):\build\limited\ArcExe\obj\cview.obj
	$(RUN) cl /nologo /c /O2 /Gr /I$(X):\tools\ArcExe\pch /FIarcexe_pch.h /Yuarcexe_pch.h /Fp$(X):\build\limited\ArcExe\obj\arcexe_pch.pch /GX /GR /ML /W3 /TP /D WIN32 /D _WINDOWS /D NDEBUG /D _MBCS /D DIRECTINPUT_VERSION=0x0700 /D ARC_RELEASE_LIMITED /D ARC_FAMILY_2001 /FAs /Fa$(X):\build\limited\ArcExe\obj\d3denum.asm /Fo$(X):\build\limited\ArcExe\obj\d3denum.obj d3denum.cpp
	@$(ARK) stamp obj $(X):\build\limited\ArcExe\obj\d3denum.obj
	$(RUN) cl /nologo /c /O2 /Gr /I$(X):\tools\ArcExe\pch /FIarcexe_pch.h /Yuarcexe_pch.h /Fp$(X):\build\limited\ArcExe\obj\arcexe_pch.pch /GX /GR /ML /W3 /TP /D WIN32 /D _WINDOWS /D NDEBUG /D _MBCS /D DIRECTINPUT_VERSION=0x0700 /D ARC_RELEASE_LIMITED /D ARC_FAMILY_2001 /FAs /Fa$(X):\build\limited\ArcExe\obj\d3dutil.asm /Fo$(X):\build\limited\ArcExe\obj\d3dutil.obj d3dutil.cpp
	@$(ARK) stamp obj $(X):\build\limited\ArcExe\obj\d3dutil.obj
	$(RUN) cl /nologo /c /O2 /Gr /I$(X):\tools\ArcExe\pch /FIarcexe_pch.h /Yuarcexe_pch.h /Fp$(X):\build\limited\ArcExe\obj\arcexe_pch.pch /GX /GR /ML /W3 /TP /D WIN32 /D _WINDOWS /D NDEBUG /D _MBCS /D DIRECTINPUT_VERSION=0x0700 /D ARC_RELEASE_LIMITED /D ARC_FAMILY_2001 /FAs /Fa$(X):\build\limited\ArcExe\obj\datafile.asm /Fo$(X):\build\limited\ArcExe\obj\datafile.obj datafile.cpp
	@$(ARK) stamp obj $(X):\build\limited\ArcExe\obj\datafile.obj
	$(RUN) cl /nologo /c /O2 /Gr /I$(X):\tools\ArcExe\pch /FIarcexe_pch.h /Yuarcexe_pch.h /Fp$(X):\build\limited\ArcExe\obj\arcexe_pch.pch /GX /GR /ML /W3 /TP /D WIN32 /D _WINDOWS /D NDEBUG /D _MBCS /D DIRECTINPUT_VERSION=0x0700 /D ARC_RELEASE_LIMITED /D ARC_FAMILY_2001 /FAs /Fa$(X):\build\limited\ArcExe\obj\debug.asm /Fo$(X):\build\limited\ArcExe\obj\debug.obj debug.cpp
	@$(ARK) stamp obj $(X):\build\limited\ArcExe\obj\debug.obj
	$(RUN) cl /nologo /c /O2 /Gr /I$(X):\tools\ArcExe\pch /FIarcexe_pch.h /Yuarcexe_pch.h /Fp$(X):\build\limited\ArcExe\obj\arcexe_pch.pch /GX /GR /ML /W3 /TP /D WIN32 /D _WINDOWS /D NDEBUG /D _MBCS /D DIRECTINPUT_VERSION=0x0700 /D ARC_RELEASE_LIMITED /D ARC_FAMILY_2001 /FAs /Fa$(X):\build\limited\ArcExe\obj\display.asm /Fo$(X):\build\limited\ArcExe\obj\display.obj display.cpp
	@$(ARK) stamp obj $(X):\build\limited\ArcExe\obj\display.obj
	$(RUN) cl /nologo /c /O2 /Gr /I$(X):\tools\ArcExe\pch /FIarcexe_pch.h /Yuarcexe_pch.h /Fp$(X):\build\limited\ArcExe\obj\arcexe_pch.pch /GX /GR /ML /W3 /TP /D WIN32 /D _WINDOWS /D NDEBUG /D _MBCS /D DIRECTINPUT_VERSION=0x0700 /D ARC_RELEASE_LIMITED /D ARC_FAMILY_2001 /FAs /Fa$(X):\build\limited\ArcExe\obj\display_2.asm /Fo$(X):\build\limited\ArcExe\obj\display_2.obj display_2.cpp
	@$(ARK) stamp obj $(X):\build\limited\ArcExe\obj\display_2.obj
	$(RUN) cl /nologo /c /O2 /Gr /I$(X):\tools\ArcExe\pch /FIarcexe_pch.h /Yuarcexe_pch.h /Fp$(X):\build\limited\ArcExe\obj\arcexe_pch.pch /GX /GR /ML /W3 /TP /D WIN32 /D _WINDOWS /D NDEBUG /D _MBCS /D DIRECTINPUT_VERSION=0x0700 /D ARC_RELEASE_LIMITED /D ARC_FAMILY_2001 /FAs /Fa$(X):\build\limited\ArcExe\obj\effect.asm /Fo$(X):\build\limited\ArcExe\obj\effect.obj effect.cpp
	@$(ARK) stamp obj $(X):\build\limited\ArcExe\obj\effect.obj
	$(RUN) cl /nologo /c /O2 /Gr /I$(X):\tools\ArcExe\pch /FIarcexe_pch.h /Yuarcexe_pch.h /Fp$(X):\build\limited\ArcExe\obj\arcexe_pch.pch /GX /GR /ML /W3 /TP /D WIN32 /D _WINDOWS /D NDEBUG /D _MBCS /D DIRECTINPUT_VERSION=0x0700 /D ARC_RELEASE_LIMITED /D ARC_FAMILY_2001 /FAs /Fa$(X):\build\limited\ArcExe\obj\field_frame.asm /Fo$(X):\build\limited\ArcExe\obj\field_frame.obj field_frame.cpp
	@$(ARK) stamp obj $(X):\build\limited\ArcExe\obj\field_frame.obj
	$(RUN) cl /nologo /c /O2 /Gr /I$(X):\tools\ArcExe\pch /FIarcexe_pch.h /Yuarcexe_pch.h /Fp$(X):\build\limited\ArcExe\obj\arcexe_pch.pch /GX /GR /ML /W3 /TP /D WIN32 /D _WINDOWS /D NDEBUG /D _MBCS /D DIRECTINPUT_VERSION=0x0700 /D ARC_RELEASE_LIMITED /D ARC_FAMILY_2001 /FAs /Fa$(X):\build\limited\ArcExe\obj\field_script.asm /Fo$(X):\build\limited\ArcExe\obj\field_script.obj field_script.cpp
	@$(ARK) stamp obj $(X):\build\limited\ArcExe\obj\field_script.obj
	$(RUN) cl /nologo /c /O2 /Gr /I$(X):\tools\ArcExe\pch /FIarcexe_pch.h /Yuarcexe_pch.h /Fp$(X):\build\limited\ArcExe\obj\arcexe_pch.pch /GX /GR /ML /W3 /TP /D WIN32 /D _WINDOWS /D NDEBUG /D _MBCS /D DIRECTINPUT_VERSION=0x0700 /D ARC_RELEASE_LIMITED /D ARC_FAMILY_2001 /FAs /Fa$(X):\build\limited\ArcExe\obj\field_trigger.asm /Fo$(X):\build\limited\ArcExe\obj\field_trigger.obj field_trigger.cpp
	@$(ARK) stamp obj $(X):\build\limited\ArcExe\obj\field_trigger.obj
	$(RUN) cl /nologo /c /O2 /Gr /I$(X):\tools\ArcExe\pch /FIarcexe_pch.h /Yuarcexe_pch.h /Fp$(X):\build\limited\ArcExe\obj\arcexe_pch.pch /GX /GR /ML /W3 /TP /D WIN32 /D _WINDOWS /D NDEBUG /D _MBCS /D DIRECTINPUT_VERSION=0x0700 /D ARC_RELEASE_LIMITED /D ARC_FAMILY_2001 /FAs /Fa$(X):\build\limited\ArcExe\obj\fieldactors.asm /Fo$(X):\build\limited\ArcExe\obj\fieldactors.obj fieldactors.cpp
	@$(ARK) stamp obj $(X):\build\limited\ArcExe\obj\fieldactors.obj
	$(RUN) cl /nologo /c /O2 /Gr /I$(X):\tools\ArcExe\pch /FIarcexe_pch.h /Yuarcexe_pch.h /Fp$(X):\build\limited\ArcExe\obj\arcexe_pch.pch /GX /GR /ML /W3 /TP /D WIN32 /D _WINDOWS /D NDEBUG /D _MBCS /D DIRECTINPUT_VERSION=0x0700 /D ARC_RELEASE_LIMITED /D ARC_FAMILY_2001 /FAs /Fa$(X):\build\limited\ArcExe\obj\fieldplayer_util.asm /Fo$(X):\build\limited\ArcExe\obj\fieldplayer_util.obj fieldplayer_util.cpp
	@$(ARK) stamp obj $(X):\build\limited\ArcExe\obj\fieldplayer_util.obj
	$(RUN) cl /nologo /c /O2 /Gr /I$(X):\tools\ArcExe\pch /FIarcexe_pch.h /Yuarcexe_pch.h /Fp$(X):\build\limited\ArcExe\obj\arcexe_pch.pch /GX /GR /ML /W3 /TP /D WIN32 /D _WINDOWS /D NDEBUG /D _MBCS /D DIRECTINPUT_VERSION=0x0700 /D ARC_RELEASE_LIMITED /D ARC_FAMILY_2001 /FAs /Fa$(X):\build\limited\ArcExe\obj\gamestate.asm /Fo$(X):\build\limited\ArcExe\obj\gamestate.obj gamestate.cpp
	@$(ARK) stamp obj $(X):\build\limited\ArcExe\obj\gamestate.obj
	$(RUN) cl /nologo /c /O2 /Gr /I$(X):\tools\ArcExe\pch /FIarcexe_pch.h /Yuarcexe_pch.h /Fp$(X):\build\limited\ArcExe\obj\arcexe_pch.pch /GX /GR /ML /W3 /TP /D WIN32 /D _WINDOWS /D NDEBUG /D _MBCS /D DIRECTINPUT_VERSION=0x0700 /D ARC_RELEASE_LIMITED /D ARC_FAMILY_2001 /FAs /Fa$(X):\build\limited\ArcExe\obj\ground.asm /Fo$(X):\build\limited\ArcExe\obj\ground.obj ground.cpp
	@$(ARK) stamp obj $(X):\build\limited\ArcExe\obj\ground.obj
	$(RUN) cl /nologo /c /O2 /Gr /I$(X):\tools\ArcExe\pch /FIarcexe_pch.h /Yuarcexe_pch.h /Fp$(X):\build\limited\ArcExe\obj\arcexe_pch.pch /GX /GR /ML /W3 /TP /D WIN32 /D _WINDOWS /D NDEBUG /D _MBCS /D DIRECTINPUT_VERSION=0x0700 /D ARC_RELEASE_LIMITED /D ARC_FAMILY_2001 /FAs /Fa$(X):\build\limited\ArcExe\obj\input.asm /Fo$(X):\build\limited\ArcExe\obj\input.obj input.cpp
	@$(ARK) stamp obj $(X):\build\limited\ArcExe\obj\input.obj
	$(RUN) cl /nologo /c /O2 /Gr /I$(X):\tools\ArcExe\pch /FIarcexe_pch.h /Yuarcexe_pch.h /Fp$(X):\build\limited\ArcExe\obj\arcexe_pch.pch /GX /GR /ML /W3 /TP /D WIN32 /D _WINDOWS /D NDEBUG /D _MBCS /D DIRECTINPUT_VERSION=0x0700 /D ARC_RELEASE_LIMITED /D ARC_FAMILY_2001 /FAs /Fa$(X):\build\limited\ArcExe\obj\item_table.asm /Fo$(X):\build\limited\ArcExe\obj\item_table.obj item_table.cpp
	@$(ARK) stamp obj $(X):\build\limited\ArcExe\obj\item_table.obj
	$(RUN) cl /nologo /c /O2 /Gr /I$(X):\tools\ArcExe\pch /FIarcexe_pch.h /Yuarcexe_pch.h /Fp$(X):\build\limited\ArcExe\obj\arcexe_pch.pch /GX /GR /ML /W3 /TP /D WIN32 /D _WINDOWS /D NDEBUG /D _MBCS /D DIRECTINPUT_VERSION=0x0700 /D ARC_RELEASE_LIMITED /D ARC_FAMILY_2001 /FAs /Fa$(X):\build\limited\ArcExe\obj\macro_frame.asm /Fo$(X):\build\limited\ArcExe\obj\macro_frame.obj macro_frame.cpp
	@$(ARK) stamp obj $(X):\build\limited\ArcExe\obj\macro_frame.obj
	$(RUN) cl /nologo /c /O2 /Gr /I$(X):\tools\ArcExe\pch /FIarcexe_pch.h /Yuarcexe_pch.h /Fp$(X):\build\limited\ArcExe\obj\arcexe_pch.pch /GX /GR /ML /W3 /TP /D WIN32 /D _WINDOWS /D NDEBUG /D _MBCS /D DIRECTINPUT_VERSION=0x0700 /D ARC_RELEASE_LIMITED /D ARC_FAMILY_2001 /FAs /Fa$(X):\build\limited\ArcExe\obj\magic_data.asm /Fo$(X):\build\limited\ArcExe\obj\magic_data.obj magic_data.cpp
	@$(ARK) stamp obj $(X):\build\limited\ArcExe\obj\magic_data.obj
	$(RUN) cl /nologo /c /O2 /Gr /I$(X):\tools\ArcExe\pch /FIarcexe_pch.h /Yuarcexe_pch.h /Fp$(X):\build\limited\ArcExe\obj\arcexe_pch.pch /GX /GR /ML /W3 /TP /D WIN32 /D _WINDOWS /D NDEBUG /D _MBCS /D DIRECTINPUT_VERSION=0x0700 /D ARC_RELEASE_LIMITED /D ARC_FAMILY_2001 /FAs /Fa$(X):\build\limited\ArcExe\obj\maindispatch.asm /Fo$(X):\build\limited\ArcExe\obj\maindispatch.obj maindispatch.cpp
	@$(ARK) stamp obj $(X):\build\limited\ArcExe\obj\maindispatch.obj
	$(RUN) cl /nologo /c /O2 /Gr /I$(X):\tools\ArcExe\pch /FIarcexe_pch.h /Yuarcexe_pch.h /Fp$(X):\build\limited\ArcExe\obj\arcexe_pch.pch /GX /GR /ML /W3 /TP /D WIN32 /D _WINDOWS /D NDEBUG /D _MBCS /D DIRECTINPUT_VERSION=0x0700 /D ARC_RELEASE_LIMITED /D ARC_FAMILY_2001 /FAs /Fa$(X):\build\limited\ArcExe\obj\marker_31.asm /Fo$(X):\build\limited\ArcExe\obj\marker_31.obj marker_31.cpp
	@$(ARK) stamp obj $(X):\build\limited\ArcExe\obj\marker_31.obj
	$(RUN) cl /nologo /c /O2 /Gr /I$(X):\tools\ArcExe\pch /FIarcexe_pch.h /Yuarcexe_pch.h /Fp$(X):\build\limited\ArcExe\obj\arcexe_pch.pch /GX /GR /ML /W3 /TP /D WIN32 /D _WINDOWS /D NDEBUG /D _MBCS /D DIRECTINPUT_VERSION=0x0700 /D ARC_RELEASE_LIMITED /D ARC_FAMILY_2001 /FAs /Fa$(X):\build\limited\ArcExe\obj\marker_38.asm /Fo$(X):\build\limited\ArcExe\obj\marker_38.obj marker_38.cpp
	@$(ARK) stamp obj $(X):\build\limited\ArcExe\obj\marker_38.obj
	$(RUN) cl /nologo /c /O2 /Gr /I$(X):\tools\ArcExe\pch /FIarcexe_pch.h /Yuarcexe_pch.h /Fp$(X):\build\limited\ArcExe\obj\arcexe_pch.pch /GX /GR /ML /W3 /TP /D WIN32 /D _WINDOWS /D NDEBUG /D _MBCS /D DIRECTINPUT_VERSION=0x0700 /D ARC_RELEASE_LIMITED /D ARC_FAMILY_2001 /FAs /Fa$(X):\build\limited\ArcExe\obj\memfile.asm /Fo$(X):\build\limited\ArcExe\obj\memfile.obj memfile.cpp
	@$(ARK) stamp obj $(X):\build\limited\ArcExe\obj\memfile.obj
	$(RUN) cl /nologo /c /O2 /Gr /I$(X):\tools\ArcExe\pch /FIarcexe_pch.h /Yuarcexe_pch.h /Fp$(X):\build\limited\ArcExe\obj\arcexe_pch.pch /GX /GR /ML /W3 /TP /D WIN32 /D _WINDOWS /D NDEBUG /D _MBCS /D DIRECTINPUT_VERSION=0x0700 /D ARC_RELEASE_LIMITED /D ARC_FAMILY_2001 /FAs /Fa$(X):\build\limited\ArcExe\obj\menu_lists.asm /Fo$(X):\build\limited\ArcExe\obj\menu_lists.obj menu_lists.cpp
	@$(ARK) stamp obj $(X):\build\limited\ArcExe\obj\menu_lists.obj
	$(RUN) cl /nologo /c /O2 /Gr /I$(X):\tools\ArcExe\pch /FIarcexe_pch.h /Yuarcexe_pch.h /Fp$(X):\build\limited\ArcExe\obj\arcexe_pch.pch /GX /GR /ML /W3 /TP /D WIN32 /D _WINDOWS /D NDEBUG /D _MBCS /D DIRECTINPUT_VERSION=0x0700 /D ARC_RELEASE_LIMITED /D ARC_FAMILY_2001 /FAs /Fa$(X):\build\limited\ArcExe\obj\monster_data.asm /Fo$(X):\build\limited\ArcExe\obj\monster_data.obj monster_data.cpp
	@$(ARK) stamp obj $(X):\build\limited\ArcExe\obj\monster_data.obj
	$(RUN) cl /nologo /c /O2 /Gr /I$(X):\tools\ArcExe\pch /FIarcexe_pch.h /Yuarcexe_pch.h /Fp$(X):\build\limited\ArcExe\obj\arcexe_pch.pch /GX /GR /ML /W3 /TP /D WIN32 /D _WINDOWS /D NDEBUG /D _MBCS /D DIRECTINPUT_VERSION=0x0700 /D ARC_RELEASE_LIMITED /D ARC_FAMILY_2001 /FAs /Fa$(X):\build\limited\ArcExe\obj\namemap.asm /Fo$(X):\build\limited\ArcExe\obj\namemap.obj namemap.cpp
	@$(ARK) stamp obj $(X):\build\limited\ArcExe\obj\namemap.obj
	$(RUN) cl /nologo /c /O2 /Gr /I$(X):\tools\ArcExe\pch /FIarcexe_pch.h /Yuarcexe_pch.h /Fp$(X):\build\limited\ArcExe\obj\arcexe_pch.pch /GX /GR /ML /W3 /TP /D WIN32 /D _WINDOWS /D NDEBUG /D _MBCS /D DIRECTINPUT_VERSION=0x0700 /D ARC_RELEASE_LIMITED /D ARC_FAMILY_2001 /FAs /Fa$(X):\build\limited\ArcExe\obj\player.asm /Fo$(X):\build\limited\ArcExe\obj\player.obj player.cpp
	@$(ARK) stamp obj $(X):\build\limited\ArcExe\obj\player.obj
	$(RUN) cl /nologo /c /O2 /Gr /I$(X):\tools\ArcExe\pch /FIarcexe_pch.h /Yuarcexe_pch.h /Fp$(X):\build\limited\ArcExe\obj\arcexe_pch.pch /GX /GR /ML /W3 /TP /D WIN32 /D _WINDOWS /D NDEBUG /D _MBCS /D DIRECTINPUT_VERSION=0x0700 /D ARC_RELEASE_LIMITED /D ARC_FAMILY_2001 /FAs /Fa$(X):\build\limited\ArcExe\obj\res_display.asm /Fo$(X):\build\limited\ArcExe\obj\res_display.obj res_display.cpp
	@$(ARK) stamp obj $(X):\build\limited\ArcExe\obj\res_display.obj
	$(RUN) cl /nologo /c /O2 /Gr /I$(X):\tools\ArcExe\pch /FIarcexe_pch.h /Yuarcexe_pch.h /Fp$(X):\build\limited\ArcExe\obj\arcexe_pch.pch /GX /GR /ML /W3 /TP /D WIN32 /D _WINDOWS /D NDEBUG /D _MBCS /D DIRECTINPUT_VERSION=0x0700 /D ARC_RELEASE_LIMITED /D ARC_FAMILY_2001 /FAs /Fa$(X):\build\limited\ArcExe\obj\res_mgr.asm /Fo$(X):\build\limited\ArcExe\obj\res_mgr.obj res_mgr.cpp
	@$(ARK) stamp obj $(X):\build\limited\ArcExe\obj\res_mgr.obj
	$(RUN) cl /nologo /c /O2 /Gr /I$(X):\tools\ArcExe\pch /FIarcexe_pch.h /Yuarcexe_pch.h /Fp$(X):\build\limited\ArcExe\obj\arcexe_pch.pch /GX /GR /ML /W3 /TP /D WIN32 /D _WINDOWS /D NDEBUG /D _MBCS /D DIRECTINPUT_VERSION=0x0700 /D ARC_RELEASE_LIMITED /D ARC_FAMILY_2001 /FAs /Fa$(X):\build\limited\ArcExe\obj\res_texture.asm /Fo$(X):\build\limited\ArcExe\obj\res_texture.obj res_texture.cpp
	@$(ARK) stamp obj $(X):\build\limited\ArcExe\obj\res_texture.obj
	$(RUN) cl /nologo /c /O2 /Gr /I$(X):\tools\ArcExe\pch /FIarcexe_pch.h /Yuarcexe_pch.h /Fp$(X):\build\limited\ArcExe\obj\arcexe_pch.pch /GX /GR /ML /W3 /TP /D WIN32 /D _WINDOWS /D NDEBUG /D _MBCS /D DIRECTINPUT_VERSION=0x0700 /D ARC_RELEASE_LIMITED /D ARC_FAMILY_2001 /FAs /Fa$(X):\build\limited\ArcExe\obj\resfmt_4.asm /Fo$(X):\build\limited\ArcExe\obj\resfmt_4.obj resfmt_4.cpp
	@$(ARK) stamp obj $(X):\build\limited\ArcExe\obj\resfmt_4.obj
	$(RUN) cl /nologo /c /O2 /Gr /I$(X):\tools\ArcExe\pch /FIarcexe_pch.h /Yuarcexe_pch.h /Fp$(X):\build\limited\ArcExe\obj\arcexe_pch.pch /GX /GR /ML /W3 /TP /D WIN32 /D _WINDOWS /D NDEBUG /D _MBCS /D DIRECTINPUT_VERSION=0x0700 /D ARC_RELEASE_LIMITED /D ARC_FAMILY_2001 /FAs /Fa$(X):\build\limited\ArcExe\obj\resfmt_5.asm /Fo$(X):\build\limited\ArcExe\obj\resfmt_5.obj resfmt_5.cpp
	@$(ARK) stamp obj $(X):\build\limited\ArcExe\obj\resfmt_5.obj
	$(RUN) cl /nologo /c /O2 /Gr /I$(X):\tools\ArcExe\pch /FIarcexe_pch.h /Yuarcexe_pch.h /Fp$(X):\build\limited\ArcExe\obj\arcexe_pch.pch /GX /GR /ML /W3 /TP /D WIN32 /D _WINDOWS /D NDEBUG /D _MBCS /D DIRECTINPUT_VERSION=0x0700 /D ARC_RELEASE_LIMITED /D ARC_FAMILY_2001 /FAs /Fa$(X):\build\limited\ArcExe\obj\rsa_res.asm /Fo$(X):\build\limited\ArcExe\obj\rsa_res.obj rsa_res.cpp
	@$(ARK) stamp obj $(X):\build\limited\ArcExe\obj\rsa_res.obj
	$(RUN) cl /nologo /c /O2 /Gr /I$(X):\tools\ArcExe\pch /FIarcexe_pch.h /Yuarcexe_pch.h /Fp$(X):\build\limited\ArcExe\obj\arcexe_pch.pch /GX /GR /ML /W3 /TP /D WIN32 /D _WINDOWS /D NDEBUG /D _MBCS /D DIRECTINPUT_VERSION=0x0700 /D ARC_RELEASE_LIMITED /D ARC_FAMILY_2001 /FAs /Fa$(X):\build\limited\ArcExe\obj\rsm_camera.asm /Fo$(X):\build\limited\ArcExe\obj\rsm_camera.obj rsm_camera.cpp
	@$(ARK) stamp obj $(X):\build\limited\ArcExe\obj\rsm_camera.obj
	$(RUN) cl /nologo /c /O2 /Gr /I$(X):\tools\ArcExe\pch /FIarcexe_pch.h /Yuarcexe_pch.h /Fp$(X):\build\limited\ArcExe\obj\arcexe_pch.pch /GX /GR /ML /W3 /TP /D WIN32 /D _WINDOWS /D NDEBUG /D _MBCS /D DIRECTINPUT_VERSION=0x0700 /D ARC_RELEASE_LIMITED /D ARC_FAMILY_2001 /FAs /Fa$(X):\build\limited\ArcExe\obj\rsm_load.asm /Fo$(X):\build\limited\ArcExe\obj\rsm_load.obj rsm_load.cpp
	@$(ARK) stamp obj $(X):\build\limited\ArcExe\obj\rsm_load.obj
	$(RUN) cl /nologo /c /O2 /Gr /I$(X):\tools\ArcExe\pch /FIarcexe_pch.h /Yuarcexe_pch.h /Fp$(X):\build\limited\ArcExe\obj\arcexe_pch.pch /GX /GR /ML /W3 /TP /D WIN32 /D _WINDOWS /D NDEBUG /D _MBCS /D DIRECTINPUT_VERSION=0x0700 /D ARC_RELEASE_LIMITED /D ARC_FAMILY_2001 /FAs /Fa$(X):\build\limited\ArcExe\obj\rsm_mesh.asm /Fo$(X):\build\limited\ArcExe\obj\rsm_mesh.obj rsm_mesh.cpp
	@$(ARK) stamp obj $(X):\build\limited\ArcExe\obj\rsm_mesh.obj
	$(RUN) cl /nologo /c /O2 /Gr /I$(X):\tools\ArcExe\pch /FIarcexe_pch.h /Yuarcexe_pch.h /Fp$(X):\build\limited\ArcExe\obj\arcexe_pch.pch /GX /GR /ML /W3 /TP /D WIN32 /D _WINDOWS /D NDEBUG /D _MBCS /D DIRECTINPUT_VERSION=0x0700 /D ARC_RELEASE_LIMITED /D ARC_FAMILY_2001 /FAs /Fa$(X):\build\limited\ArcExe\obj\save_res.asm /Fo$(X):\build\limited\ArcExe\obj\save_res.obj save_res.cpp
	@$(ARK) stamp obj $(X):\build\limited\ArcExe\obj\save_res.obj
	$(RUN) cl /nologo /c /O2 /Gr /I$(X):\tools\ArcExe\pch /FIarcexe_pch.h /Yuarcexe_pch.h /Fp$(X):\build\limited\ArcExe\obj\arcexe_pch.pch /GX /GR /ML /W3 /TP /D WIN32 /D _WINDOWS /D NDEBUG /D _MBCS /D DIRECTINPUT_VERSION=0x0700 /D ARC_RELEASE_LIMITED /D ARC_FAMILY_2001 /FAs /Fa$(X):\build\limited\ArcExe\obj\savecode.asm /Fo$(X):\build\limited\ArcExe\obj\savecode.obj savecode.cpp
	@$(ARK) stamp obj $(X):\build\limited\ArcExe\obj\savecode.obj
	$(RUN) cl /nologo /c /O2 /Gr /I$(X):\tools\ArcExe\pch /FIarcexe_pch.h /Yuarcexe_pch.h /Fp$(X):\build\limited\ArcExe\obj\arcexe_pch.pch /GX /GR /ML /W3 /TP /D WIN32 /D _WINDOWS /D NDEBUG /D _MBCS /D DIRECTINPUT_VERSION=0x0700 /D ARC_RELEASE_LIMITED /D ARC_FAMILY_2001 /FAs /Fa$(X):\build\limited\ArcExe\obj\scene_manager.asm /Fo$(X):\build\limited\ArcExe\obj\scene_manager.obj scene_manager.cpp
	@$(ARK) stamp obj $(X):\build\limited\ArcExe\obj\scene_manager.obj
	$(RUN) cl /nologo /c /O2 /Gr /I$(X):\tools\ArcExe\pch /FIarcexe_pch.h /Yuarcexe_pch.h /Fp$(X):\build\limited\ArcExe\obj\arcexe_pch.pch /GX /GR /ML /W3 /TP /D WIN32 /D _WINDOWS /D NDEBUG /D _MBCS /D DIRECTINPUT_VERSION=0x0700 /D ARC_RELEASE_LIMITED /D ARC_FAMILY_2001 /FAs /Fa$(X):\build\limited\ArcExe\obj\scrap_dict.asm /Fo$(X):\build\limited\ArcExe\obj\scrap_dict.obj scrap_dict.cpp
	@$(ARK) stamp obj $(X):\build\limited\ArcExe\obj\scrap_dict.obj
	$(RUN) cl /nologo /c /O2 /Gr /I$(X):\tools\ArcExe\pch /FIarcexe_pch.h /Yuarcexe_pch.h /Fp$(X):\build\limited\ArcExe\obj\arcexe_pch.pch /GX /GR /ML /W3 /TP /D WIN32 /D _WINDOWS /D NDEBUG /D _MBCS /D DIRECTINPUT_VERSION=0x0700 /D ARC_RELEASE_LIMITED /D ARC_FAMILY_2001 /FAs /Fa$(X):\build\limited\ArcExe\obj\session.asm /Fo$(X):\build\limited\ArcExe\obj\session.obj session.cpp
	@$(ARK) stamp obj $(X):\build\limited\ArcExe\obj\session.obj
	$(RUN) cl /nologo /c /O2 /Gr /I$(X):\tools\ArcExe\pch /FIarcexe_pch.h /Yuarcexe_pch.h /Fp$(X):\build\limited\ArcExe\obj\arcexe_pch.pch /GX /GR /ML /W3 /TP /D WIN32 /D _WINDOWS /D NDEBUG /D _MBCS /D DIRECTINPUT_VERSION=0x0700 /D ARC_RELEASE_LIMITED /D ARC_FAMILY_2001 /FAs /Fa$(X):\build\limited\ArcExe\obj\session_formula.asm /Fo$(X):\build\limited\ArcExe\obj\session_formula.obj session_formula.cpp
	@$(ARK) stamp obj $(X):\build\limited\ArcExe\obj\session_formula.obj
	$(RUN) cl /nologo /c /O2 /Gr /I$(X):\tools\ArcExe\pch /FIarcexe_pch.h /Yuarcexe_pch.h /Fp$(X):\build\limited\ArcExe\obj\arcexe_pch.pch /GX /GR /ML /W3 /TP /D WIN32 /D _WINDOWS /D NDEBUG /D _MBCS /D DIRECTINPUT_VERSION=0x0700 /D ARC_RELEASE_LIMITED /D ARC_FAMILY_2001 /FAs /Fa$(X):\build\limited\ArcExe\obj\shop_1.asm /Fo$(X):\build\limited\ArcExe\obj\shop_1.obj shop_1.cpp
	@$(ARK) stamp obj $(X):\build\limited\ArcExe\obj\shop_1.obj
	$(RUN) cl /nologo /c /O2 /Gr /I$(X):\tools\ArcExe\pch /FIarcexe_pch.h /Yuarcexe_pch.h /Fp$(X):\build\limited\ArcExe\obj\arcexe_pch.pch /GX /GR /ML /W3 /TP /D WIN32 /D _WINDOWS /D NDEBUG /D _MBCS /D DIRECTINPUT_VERSION=0x0700 /D ARC_RELEASE_LIMITED /D ARC_FAMILY_2001 /FAs /Fa$(X):\build\limited\ArcExe\obj\shop_2.asm /Fo$(X):\build\limited\ArcExe\obj\shop_2.obj shop_2.cpp
	@$(ARK) stamp obj $(X):\build\limited\ArcExe\obj\shop_2.obj
	$(RUN) cl /nologo /c /O2 /Gr /I$(X):\tools\ArcExe\pch /FIarcexe_pch.h /Yuarcexe_pch.h /Fp$(X):\build\limited\ArcExe\obj\arcexe_pch.pch /GX /GR /ML /W3 /TP /D WIN32 /D _WINDOWS /D NDEBUG /D _MBCS /D DIRECTINPUT_VERSION=0x0700 /D ARC_RELEASE_LIMITED /D ARC_FAMILY_2001 /FAs /Fa$(X):\build\limited\ArcExe\obj\shop_3.asm /Fo$(X):\build\limited\ArcExe\obj\shop_3.obj shop_3.cpp
	@$(ARK) stamp obj $(X):\build\limited\ArcExe\obj\shop_3.obj
	$(RUN) cl /nologo /c /O2 /Gr /I$(X):\tools\ArcExe\pch /FIarcexe_pch.h /Yuarcexe_pch.h /Fp$(X):\build\limited\ArcExe\obj\arcexe_pch.pch /GX /GR /ML /W3 /TP /D WIN32 /D _WINDOWS /D NDEBUG /D _MBCS /D DIRECTINPUT_VERSION=0x0700 /D ARC_RELEASE_LIMITED /D ARC_FAMILY_2001 /FAs /Fa$(X):\build\limited\ArcExe\obj\skill_data.asm /Fo$(X):\build\limited\ArcExe\obj\skill_data.obj skill_data.cpp
	@$(ARK) stamp obj $(X):\build\limited\ArcExe\obj\skill_data.obj
	$(RUN) cl /nologo /c /O2 /Gr /I$(X):\tools\ArcExe\pch /FIarcexe_pch.h /Yuarcexe_pch.h /Fp$(X):\build\limited\ArcExe\obj\arcexe_pch.pch /GX /GR /ML /W3 /TP /D WIN32 /D _WINDOWS /D NDEBUG /D _MBCS /D DIRECTINPUT_VERSION=0x0700 /D ARC_RELEASE_LIMITED /D ARC_FAMILY_2001 /FAs /Fa$(X):\build\limited\ArcExe\obj\skill_fx.asm /Fo$(X):\build\limited\ArcExe\obj\skill_fx.obj skill_fx.cpp
	@$(ARK) stamp obj $(X):\build\limited\ArcExe\obj\skill_fx.obj
	$(RUN) cl /nologo /c /O2 /Gr /I$(X):\tools\ArcExe\pch /FIarcexe_pch.h /Yuarcexe_pch.h /Fp$(X):\build\limited\ArcExe\obj\arcexe_pch.pch /GX /GR /ML /W3 /TP /D WIN32 /D _WINDOWS /D NDEBUG /D _MBCS /D DIRECTINPUT_VERSION=0x0700 /D ARC_RELEASE_LIMITED /D ARC_FAMILY_2001 /FAs /Fa$(X):\build\limited\ArcExe\obj\skill_session.asm /Fo$(X):\build\limited\ArcExe\obj\skill_session.obj skill_session.cpp
	@$(ARK) stamp obj $(X):\build\limited\ArcExe\obj\skill_session.obj
	$(RUN) cl /nologo /c /O2 /Gr /I$(X):\tools\ArcExe\pch /FIarcexe_pch.h /Yuarcexe_pch.h /Fp$(X):\build\limited\ArcExe\obj\arcexe_pch.pch /GX /GR /ML /W3 /TP /D WIN32 /D _WINDOWS /D NDEBUG /D _MBCS /D DIRECTINPUT_VERSION=0x0700 /D ARC_RELEASE_LIMITED /D ARC_FAMILY_2001 /FAs /Fa$(X):\build\limited\ArcExe\obj\small_35.asm /Fo$(X):\build\limited\ArcExe\obj\small_35.obj small_35.cpp
	@$(ARK) stamp obj $(X):\build\limited\ArcExe\obj\small_35.obj
	$(RUN) cl /nologo /c /O2 /Gr /I$(X):\tools\ArcExe\pch /FIarcexe_pch.h /Yuarcexe_pch.h /Fp$(X):\build\limited\ArcExe\obj\arcexe_pch.pch /GX /GR /ML /W3 /TP /D WIN32 /D _WINDOWS /D NDEBUG /D _MBCS /D DIRECTINPUT_VERSION=0x0700 /D ARC_RELEASE_LIMITED /D ARC_FAMILY_2001 /FAs /Fa$(X):\build\limited\ArcExe\obj\small_88.asm /Fo$(X):\build\limited\ArcExe\obj\small_88.obj small_88.cpp
	@$(ARK) stamp obj $(X):\build\limited\ArcExe\obj\small_88.obj
	$(RUN) cl /nologo /c /O2 /Gr /Ycstdafx.h /Fp..\..\build\limited\ArcExe\obj\stdafx.pch /GX /GR /ML /W3 /TP /D WIN32 /D _WINDOWS /D NDEBUG /D _MBCS /D DIRECTINPUT_VERSION=0x0700 /D ARC_RELEASE_LIMITED /D ARC_FAMILY_2001 /FAs /Fa$(X):\build\limited\ArcExe\obj\stdafx.asm /Fo$(X):\build\limited\ArcExe\obj\stdafx.obj stdafx.cpp
	@$(ARK) stamp obj $(X):\build\limited\ArcExe\obj\stdafx.obj
	$(RUN) cl /nologo /c /O2 /Gr /I$(X):\tools\ArcExe\pch /FIarcexe_pch.h /Yuarcexe_pch.h /Fp$(X):\build\limited\ArcExe\obj\arcexe_pch.pch /GX /GR /ML /W3 /TP /D WIN32 /D _WINDOWS /D NDEBUG /D _MBCS /D DIRECTINPUT_VERSION=0x0700 /D ARC_RELEASE_LIMITED /D ARC_FAMILY_2001 /FAs /Fa$(X):\build\limited\ArcExe\obj\textures.asm /Fo$(X):\build\limited\ArcExe\obj\textures.obj textures.cpp
	@$(ARK) stamp obj $(X):\build\limited\ArcExe\obj\textures.obj
	$(RUN) cl /nologo /c /O2 /Gr /I$(X):\tools\ArcExe\pch /FIarcexe_pch.h /Yuarcexe_pch.h /Fp$(X):\build\limited\ArcExe\obj\arcexe_pch.pch /GX /GR /ML /W3 /TP /D WIN32 /D _WINDOWS /D NDEBUG /D _MBCS /D DIRECTINPUT_VERSION=0x0700 /D ARC_RELEASE_LIMITED /D ARC_FAMILY_2001 /FAs /Fa$(X):\build\limited\ArcExe\obj\title.asm /Fo$(X):\build\limited\ArcExe\obj\title.obj title.cpp
	@$(ARK) stamp obj $(X):\build\limited\ArcExe\obj\title.obj
	$(RUN) cl /nologo /c /O2 /Gr /I$(X):\tools\ArcExe\pch /FIarcexe_pch.h /Yuarcexe_pch.h /Fp$(X):\build\limited\ArcExe\obj\arcexe_pch.pch /GX /GR /ML /W3 /TP /D WIN32 /D _WINDOWS /D NDEBUG /D _MBCS /D DIRECTINPUT_VERSION=0x0700 /D ARC_RELEASE_LIMITED /D ARC_FAMILY_2001 /FAs /Fa$(X):\build\limited\ArcExe\obj\ui_framework.asm /Fo$(X):\build\limited\ArcExe\obj\ui_framework.obj ui_framework.cpp
	@$(ARK) stamp obj $(X):\build\limited\ArcExe\obj\ui_framework.obj
	$(RUN) cl /nologo /c /O2 /Gr /I$(X):\tools\ArcExe\pch /FIarcexe_pch.h /Yuarcexe_pch.h /Fp$(X):\build\limited\ArcExe\obj\arcexe_pch.pch /GX /GR /ML /W3 /TP /D WIN32 /D _WINDOWS /D NDEBUG /D _MBCS /D DIRECTINPUT_VERSION=0x0700 /D ARC_RELEASE_LIMITED /D ARC_FAMILY_2001 /FAs /Fa$(X):\build\limited\ArcExe\obj\ui_hud.asm /Fo$(X):\build\limited\ArcExe\obj\ui_hud.obj ui_hud.cpp
	@$(ARK) stamp obj $(X):\build\limited\ArcExe\obj\ui_hud.obj
	$(RUN) cl /nologo /c /O2 /Gr /I$(X):\tools\ArcExe\pch /FIarcexe_pch.h /Yuarcexe_pch.h /Fp$(X):\build\limited\ArcExe\obj\arcexe_pch.pch /GX /GR /ML /W3 /TP /D WIN32 /D _WINDOWS /D NDEBUG /D _MBCS /D DIRECTINPUT_VERSION=0x0700 /D ARC_RELEASE_LIMITED /D ARC_FAMILY_2001 /FAs /Fa$(X):\build\limited\ArcExe\obj\ui_pane.asm /Fo$(X):\build\limited\ArcExe\obj\ui_pane.obj ui_pane.cpp
	@$(ARK) stamp obj $(X):\build\limited\ArcExe\obj\ui_pane.obj
	$(RUN) cl /nologo /c /O2 /Gr /I$(X):\tools\ArcExe\pch /FIarcexe_pch.h /Yuarcexe_pch.h /Fp$(X):\build\limited\ArcExe\obj\arcexe_pch.pch /GX /GR /ML /W3 /TP /D WIN32 /D _WINDOWS /D NDEBUG /D _MBCS /D DIRECTINPUT_VERSION=0x0700 /D ARC_RELEASE_LIMITED /D ARC_FAMILY_2001 /FAs /Fa$(X):\build\limited\ArcExe\obj\ui_pane_small.asm /Fo$(X):\build\limited\ArcExe\obj\ui_pane_small.obj ui_pane_small.cpp
	@$(ARK) stamp obj $(X):\build\limited\ArcExe\obj\ui_pane_small.obj
	$(RUN) cl /nologo /c /O2 /Gr /I$(X):\tools\ArcExe\pch /FIarcexe_pch.h /Yuarcexe_pch.h /Fp$(X):\build\limited\ArcExe\obj\arcexe_pch.pch /GX /GR /ML /W3 /TP /D WIN32 /D _WINDOWS /D NDEBUG /D _MBCS /D DIRECTINPUT_VERSION=0x0700 /D ARC_RELEASE_LIMITED /D ARC_FAMILY_2001 /FAs /Fa$(X):\build\limited\ArcExe\obj\ui_pane_world.asm /Fo$(X):\build\limited\ArcExe\obj\ui_pane_world.obj ui_pane_world.cpp
	@$(ARK) stamp obj $(X):\build\limited\ArcExe\obj\ui_pane_world.obj
	$(RUN) cl /nologo /c /O2 /Gr /I$(X):\tools\ArcExe\pch /FIarcexe_pch.h /Yuarcexe_pch.h /Fp$(X):\build\limited\ArcExe\obj\arcexe_pch.pch /GX /GR /ML /W3 /TP /D WIN32 /D _WINDOWS /D NDEBUG /D _MBCS /D DIRECTINPUT_VERSION=0x0700 /D ARC_RELEASE_LIMITED /D ARC_FAMILY_2001 /FAs /Fa$(X):\build\limited\ArcExe\obj\ui_rsa.asm /Fo$(X):\build\limited\ArcExe\obj\ui_rsa.obj ui_rsa.cpp
	@$(ARK) stamp obj $(X):\build\limited\ArcExe\obj\ui_rsa.obj
	$(RUN) cl /nologo /c /O2 /Gr /I$(X):\tools\ArcExe\pch /FIarcexe_pch.h /Yuarcexe_pch.h /Fp$(X):\build\limited\ArcExe\obj\arcexe_pch.pch /GX /GR /ML /W3 /TP /D WIN32 /D _WINDOWS /D NDEBUG /D _MBCS /D DIRECTINPUT_VERSION=0x0700 /D ARC_RELEASE_LIMITED /D ARC_FAMILY_2001 /FAs /Fa$(X):\build\limited\ArcExe\obj\vfs.asm /Fo$(X):\build\limited\ArcExe\obj\vfs.obj vfs.cpp
	@$(ARK) stamp obj $(X):\build\limited\ArcExe\obj\vfs.obj
	$(RUN) cl /nologo /c /O2 /Gr /I$(X):\tools\ArcExe\pch /FIarcexe_pch.h /Yuarcexe_pch.h /Fp$(X):\build\limited\ArcExe\obj\arcexe_pch.pch /GX /GR /ML /W3 /TP /D WIN32 /D _WINDOWS /D NDEBUG /D _MBCS /D DIRECTINPUT_VERSION=0x0700 /D ARC_RELEASE_LIMITED /D ARC_FAMILY_2001 /FAs /Fa$(X):\build\limited\ArcExe\obj\villager.asm /Fo$(X):\build\limited\ArcExe\obj\villager.obj villager.cpp
	@$(ARK) stamp obj $(X):\build\limited\ArcExe\obj\villager.obj
	$(RUN) cl /nologo /c /O2 /Gr /I$(X):\tools\ArcExe\pch /FIarcexe_pch.h /Yuarcexe_pch.h /Fp$(X):\build\limited\ArcExe\obj\arcexe_pch.pch /GX /GR /ML /W3 /TP /D WIN32 /D _WINDOWS /D NDEBUG /D _MBCS /D DIRECTINPUT_VERSION=0x0700 /D ARC_RELEASE_LIMITED /D ARC_FAMILY_2001 /FAs /Fa$(X):\build\limited\ArcExe\obj\window.asm /Fo$(X):\build\limited\ArcExe\obj\window.obj window.cpp
	@$(ARK) stamp obj $(X):\build\limited\ArcExe\obj\window.obj
	$(RUN) cl /nologo /c /O2 /Gr /I$(X):\tools\ArcExe\pch /FIarcexe_pch.h /Yuarcexe_pch.h /Fp$(X):\build\limited\ArcExe\obj\arcexe_pch.pch /GX /GR /ML /W3 /TP /D WIN32 /D _WINDOWS /D NDEBUG /D _MBCS /D DIRECTINPUT_VERSION=0x0700 /D ARC_RELEASE_LIMITED /D ARC_FAMILY_2001 /FAs /Fa$(X):\build\limited\ArcExe\obj\window_2.asm /Fo$(X):\build\limited\ArcExe\obj\window_2.obj window_2.cpp
	@$(ARK) stamp obj $(X):\build\limited\ArcExe\obj\window_2.obj
	$(RUN) cl /nologo /c /O2 /Gr /I$(X):\tools\ArcExe\pch /FIarcexe_pch.h /Yuarcexe_pch.h /Fp$(X):\build\limited\ArcExe\obj\arcexe_pch.pch /GX /GR /ML /W3 /TP /D WIN32 /D _WINDOWS /D NDEBUG /D _MBCS /D DIRECTINPUT_VERSION=0x0700 /D ARC_RELEASE_LIMITED /D ARC_FAMILY_2001 /FAs /Fa$(X):\build\limited\ArcExe\obj\winmain.asm /Fo$(X):\build\limited\ArcExe\obj\winmain.obj winmain.cpp
	@$(ARK) stamp obj $(X):\build\limited\ArcExe\obj\winmain.obj
	$(RUN) cl /nologo /c /O2 /Gr /I$(X):\tools\ArcExe\pch /FIarcexe_pch.h /Yuarcexe_pch.h /Fp$(X):\build\limited\ArcExe\obj\arcexe_pch.pch /GX /GR /ML /W3 /TP /D WIN32 /D _WINDOWS /D NDEBUG /D _MBCS /D DIRECTINPUT_VERSION=0x0700 /D ARC_RELEASE_LIMITED /D ARC_FAMILY_2001 /FAs /Fa$(X):\build\limited\ArcExe\obj\world_skill.asm /Fo$(X):\build\limited\ArcExe\obj\world_skill.obj world_skill.cpp
	@$(ARK) stamp obj $(X):\build\limited\ArcExe\obj\world_skill.obj
	$(RUN) cl /nologo /c /O2 /Gr /I$(X):\tools\ArcExe\pch /FIarcexe_pch.h /Yuarcexe_pch.h /Fp$(X):\build\limited\ArcExe\obj\arcexe_pch.pch /GX /GR /ML /W3 /TP /D WIN32 /D _WINDOWS /D NDEBUG /D _MBCS /D DIRECTINPUT_VERSION=0x0700 /D ARC_RELEASE_LIMITED /D ARC_FAMILY_2001 /FAs /Fa$(X):\build\limited\ArcExe\obj\worldmap.asm /Fo$(X):\build\limited\ArcExe\obj\worldmap.obj worldmap.cpp
	@$(ARK) stamp obj $(X):\build\limited\ArcExe\obj\worldmap.obj
# resources from your own ArcExe.exe
	$(ARK) rsrc2res $(X):\prerequisites\$(EXEREL_limited)\ArcExe.exe $(X):\build\limited\ArcExe\link\ArcExe.res
# the patched LINK 6.00.8447 (target linkq in common.mak)
	@set PATH=$(X):\build\linkq;$(SYSPATH)
	@set INCLUDE=
	@set LIB=$(T):\VC6SP4\VC98\Lib;$(T):\mssdk\lib;$(T):\DXSDK\lib;$(T):\VC6RTM\VC98\Lib
	cd $(X):\build\limited\ArcExe
	@if exist link\ArcExe.exe del link\ArcExe.exe
	$(RUN) LINK.EXE @<<link\arcexe.rsp
/nologo /subsystem:windows /machine:I386 /incremental:no /fixed:no /nooptidata /map:link\ArcExe.map /out:link\ArcExe.exe 
obj\c2dactor.obj
obj\act_res.obj
obj\c3dactor.obj
obj\rsm_load.obj
obj\c3dcontext.obj
obj\window.obj
obj\d3denum.obj
obj\c3dframe.obj
obj\ground.obj
obj\rsm_mesh.obj
obj\resfmt_4.obj
obj\rsm_camera.obj
obj\res_texture.obj
obj\textures.obj
obj\c3dview.obj
obj\namemap.obj
obj\window_2.obj
obj\res_display.obj
obj\audio_dialog.obj
obj\ccontext.obj
obj\input.obj
obj\d3dutil.obj
obj\datafile.obj
obj\cframe.obj
obj\scene_manager.obj
obj\rsa_res.obj
obj\memfile.obj
obj\fieldplayer_util.obj
obj\display.obj
obj\res_mgr.obj
obj\resfmt_5.obj
obj\audio.obj
obj\marker_31.obj
obj\display_2.obj
obj\ui_rsa.obj
obj\cview.obj
obj\small_35.obj
obj\audio_res.obj
obj\vfs.obj
obj\marker_38.obj
obj\fieldactors.obj
obj\c3dfieldmodel.obj
obj\arcturus_context.obj
obj\effect.obj
obj\arcturus_frame.obj
obj\carcturusview.obj
obj\avi_player.obj
obj\battle_object.obj
obj\world_skill.obj
obj\battle_enemy.obj
obj\battle_base.obj
obj\battle_enemy3d_1.obj
obj\battle_enemy3d_2.obj
obj\skill_session.obj
obj\battle_item.obj
obj\battle_magic.obj
obj\combat_phase.obj
obj\battle_player.obj
obj\battle_summon.obj
obj\battle_result.obj
obj\battle_skill.obj
obj\battle_ui.obj
obj\save_res.obj
obj\scrap_dict.obj
obj\ui_hud.obj
obj\field_trigger.obj
obj\gamestate.obj
obj\maindispatch.obj
obj\item_table.obj
obj\ui_pane_small.obj
obj\ui_pane.obj
obj\ui_pane_world.obj
obj\cmacroactor.obj
obj\macro_frame.obj
obj\magic_data.obj
obj\winmain.obj
obj\stdafx.obj
obj\camera_state.obj
obj\battle_ui_ai.obj
obj\monster_data.obj
obj\cmovieframe.obj
obj\field_frame.obj
obj\player.obj
obj\battle_event.obj
obj\field_script.obj
obj\savecode.obj
obj\session.obj
obj\battle_ai.obj
obj\session_formula.obj
obj\battle_formula.obj
obj\small_88.obj
obj\skill_fx.obj
obj\shop_1.obj
obj\shop_2.obj
obj\shop_3.obj
obj\debug.obj
obj\skill_data.obj
obj\menu_lists.obj
obj\cmovingdoor1.obj
obj\title.obj
obj\ui_framework.obj
obj\villager.obj
obj\worldmap.obj
link\ArcExe.res
kernel32.lib user32.lib advapi32.lib ole32.lib ddraw.lib dxguid.lib dinput.lib dsound.lib winmm.lib  amstrmid.lib
<<KEEP
	$(ARK) stamp pe link\ArcExe.exe 0
	@echo ok> $(X):\build\kit\done-limited.txt

