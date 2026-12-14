@echo off
rem submake.cmd <release> - run tools\make\<release>.mak with VC6 NMAKE.
rem Called by the root Makefile (NMAKE's $(MAKE) is just "NMAKE", which is
rem not on PATH here). Uses ARCKIT_NMAKE (set by BUILD.bat and build.sh),
rem else an NMAKE.EXE in prerequisites\, else one on a mounted VS6 CD1,
rem else "nmake" from PATH.
rem With ARCKIT_DRYRUN=1 nothing is built: it only says what would be.
setlocal EnableExtensions EnableDelayedExpansion
if defined ARCKIT_DRYRUN echo    dry run: would build %1 ^(tools\make\%1.mak^)
if defined ARCKIT_DRYRUN exit /b 0
cd /d "%~dp0\..\.."
set "NM=%ARCKIT_NMAKE%"
if defined NM if not exist "!NM!" set "NM="
rem not the copies in safe-to-delete\ (what the sorter set aside), unless there is no other
type nul > "build\kit\list-nmake2.txt"
type nul > "build\kit\list-nmake2.err"
if not defined NM for %%F in ("prerequisites\nmake.exe") do if exist "%%~fF" echo %%~fF>> "build\kit\list-nmake2.txt"
if not defined NM for /d %%D in ("prerequisites\*") do if /i not "%%~nxD"=="safe-to-delete" dir /s /b /a-d "%%~fD\nmake.exe" >> "build\kit\list-nmake2.txt" 2>> "build\kit\list-nmake2.err"
if not defined NM for /f "usebackq delims=" %%L in ("build\kit\list-nmake2.txt") do if not defined NM set "NM=%%L"
if not defined NM dir /s /b /a-d "prerequisites\nmake.exe" > "build\kit\list-nmake2-all.txt" 2>> "build\kit\list-nmake2.err"
if not defined NM for /f "usebackq delims=" %%L in ("build\kit\list-nmake2-all.txt") do if not defined NM set "NM=%%L"
set "RDRV=%CD:~0,2%"
if not defined NM for %%D in (C D E F G H I J K L M N O P Q R S T U V W X Y Z) do if not defined NM if /i not "%%D:"=="%SystemDrive%" if /i not "%%D:"=="!RDRV!" if exist "%%D:\VC98\BIN\NMAKE.EXE" set "NM=%%D:\VC98\BIN\NMAKE.EXE"
if not defined NM set "NM=nmake"
"!NM!" /nologo /f tools\make\%1.mak %1
exit /b !ERRORLEVEL!
