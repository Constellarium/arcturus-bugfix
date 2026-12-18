@echo off
rem Arcturus decomp - Windows build starter.
rem
rem   BUILD.bat                  menu: one key per edition, no Enter
rem   BUILD.bat <edition|all>    build that edition: jp-dvd (game + launcher),
rem                              jp-cd, limited, jewel, rotp, china, beta,
rem                              trial1999, e3, or all. Each edition except trial1999
rem                              builds its game and its launcher.
rem                              Single targets: <edition>-game, <edition>-launcher
rem                              (beta-setup for the Korean Beta SetUp.exe).
rem   BUILD.bat <edition|all> <folder>
rem                              also copy needed files from that folder
rem Needed files on mounted discs and ISOs (CD/DVD drives, USB) are found and
rem copied into prerequisites\ by themselves; the discs are only read.
rem
rem 1. Find NMAKE.EXE in prerequisites\ (or on a mounted VS6 CD1) and compile
rem    the build helper.
rem 2. Menu (when no edition was given): what each edition has ready or missing.
rem    If prerequisites\ holds exes of more than one version of the edition,
rem    a second one-key menu picks the version (never so far: one each).
rem 3. Run the root Makefile for the chosen edition. It does the rest: copy
rem    from discs, sort by SHA-1 (and say what is missing for that edition
rem    only), map drives, then tools\make\<release>.mak compiles and links.
rem Nothing is installed and nothing outside this folder is changed.
setlocal EnableExtensions EnableDelayedExpansion
cd /d "%~dp0"
set "ROOT=%CD%"
set "SEL="
set "KEY="
set "VERSION="
set "FROM=%~2"
if defined FROM if "!FROM:~-1!"=="\" set "FROM=!FROM:~0,-1!"
set "RC=0"

echo.
echo Arcturus decomp - Windows build
echo.

rem ---- 1. NMAKE: prerequisites\ first, else a mounted VS6 CD1 ------------------
set "NM="
if not exist "build\kit" mkdir "build\kit"
call :findnm
set "NMPRE=!NM!"
if not defined NM if defined FROM if exist "%FROM%\VC98\BIN\NMAKE.EXE" set "NM=%FROM%\VC98\BIN\NMAKE.EXE"
set "RDRV=%ROOT:~0,2%"
if not defined NM for %%D in (C D E F G H I J K L M N O P Q R S T U V W X Y Z) do if not defined NM if /i not "%%D:"=="%SystemDrive%" if /i not "%%D:"=="!RDRV!" if exist "%%D:\VC98\BIN\NMAKE.EXE" set "NM=%%D:\VC98\BIN\NMAKE.EXE"
if not defined NM goto nonmake
rem keep a copy of an NMAKE.EXE found on a disc, so the next build works without it
if not defined NMPRE (
    mkdir "prerequisites\nmake" 2> "build\kit\mkdir-nmake.err"
    copy /b /y "!NM!" "prerequisites\nmake\NMAKE.EXE" > "build\kit\copy-nmake.txt"
    attrib -r "prerequisites\nmake\NMAKE.EXE" > "build\kit\attrib-nmake.txt" 2>&1
)
set "ARCKIT_NMAKE=!NM!"

rem the build helper (compiled only when missing or older than its sources)
"!NM!" /nologo helper FROM="%FROM%"
if not "%~1"=="" goto arg

rem ---- 2. the menu: one key per edition -----------------------------------------
set "SHOWN="
if exist "build\kit\arckit.exe" (
    "build\kit\arckit.exe" status .
    if not errorlevel 1 set "SHOWN=1"
)
if not defined SHOWN call :staticmenu
echo.
call :ask 123456789A "1 2 3 4 5 6 7 8 9 A" "Build which edition? "
if not defined KEY goto cancelled
set "SEL=!KEY!"
goto mapkey

:arg
set "SEL=%~1"

:mapkey
if /i "%SEL%"=="A" set "SEL=all"
if /i "%SEL%"=="launcher" set "SEL=jp-dvd-launcher"
rem the menu keys also work as the argument
if "%SEL%"=="1" set "SEL=jp-dvd"
if "%SEL%"=="2" set "SEL=jp-cd"
if "%SEL%"=="3" set "SEL=limited"
if "%SEL%"=="4" set "SEL=jewel"
if "%SEL%"=="5" set "SEL=rotp"
if "%SEL%"=="6" set "SEL=china"
if "%SEL%"=="7" set "SEL=beta"
if "%SEL%"=="8" set "SEL=trial1999"
if "%SEL%"=="9" set "SEL=e3"
set "OK="
for %%R in (all jp-dvd jp-dvd-game jp-dvd-launcher jp-cd jp-cd-game jp-cd-launcher limited limited-game limited-launcher jewel jewel-game jewel-launcher rotp rotp-game rotp-launcher china china-game china-launcher beta beta-game beta-setup trial1999 e3 e3-game e3-launcher) do if /i "%SEL%"=="%%R" set "OK=1"
if not defined OK (
    echo Unknown edition "%SEL%".
    echo Use one of: jp-dvd jp-cd limited jewel rotp china beta trial1999 e3 all
    echo ^(or ^<edition^>-game, ^<edition^>-launcher, beta-setup, or the menu keys 1-9 and A^)
    set "RC=1"
    goto end
)
echo.
echo Selected: %SEL%

rem ---- version: only when prerequisites\ holds more than one for this edition ------
if defined ARCKIT_VERSION set "VERSION=%ARCKIT_VERSION%"
if defined VERSION goto build
if not exist "build\kit\arckit.exe" goto build
if /i "%SEL%"=="all" goto build
"build\kit\arckit.exe" versions . %SEL%
set "NV=%ERRORLEVEL%"
if !NV! LSS 2 goto build
if !NV! GTR 9 set "NV=9"
:askversion
call :ask 123456789 "1 2 3 4 5 6 7 8 9" "Version? "
if not defined KEY goto cancelled
set "VERSION=!KEY!"
if !VERSION! GTR !NV! goto askversion

:build
echo.

rem ---- 3. run the Makefile ---------------------------------------------------
rem the sorter may have filed a prerequisites\ NMAKE.EXE into prerequisites\toolchain\: find it again
if not exist "!NM!" (
    set "NM="
    call :findnm
    set "ARCKIT_NMAKE=!NM!"
)
echo Using NMAKE: !NM!
echo.
"!NM!" /nologo %SEL% FROM="%FROM%" VERSION=%VERSION%
set "RC=%ERRORLEVEL%"
if not exist "build\kit\arckit.exe" goto missing
goto end

:missing
echo Some files that %SEL% needs are not in prerequisites\ yet.
echo.
if /i "%SEL%"=="all" (
    type "tools\kit\needs\all.txt"
) else if /i "%SEL%"=="jp-dvd-game" (
    type "tools\kit\needs\jp-dvd.txt"
) else if exist "tools\kit\needs\%SEL%.txt" (
    type "tools\kit\needs\%SEL%.txt"
) else (
    echo ^(nothing to list for %SEL%^)
)
echo.
echo Copy them into prerequisites\ and run BUILD.bat again.
set "RC=2"
goto end

:nonmake
echo No NMAKE.EXE found in prerequisites\ or on a mounted disc. NMAKE.EXE is
echo in VC98\BIN on Visual Studio 6.0 CD1: mount the CD/ISO, or copy that
echo VC98 folder into prerequisites\.
set "RC=1"
goto end

:cancelled
echo Nothing chosen.
set "RC=1"
goto end

:end
echo.
if not defined ARCKIT_NOPAUSE pause
endlocal & exit /b %RC%

rem ---- one key without Enter (choice), else type it and press Enter ----------------
:ask
rem %1 = the allowed keys, %2 = the same keys separated by spaces, %3 = the question
rem sets KEY (empty if nothing was chosen)
set "KEY="
if not exist "%SystemRoot%\System32\choice.exe" goto askslow
choice /c %~1 /n /m %3
set "CH=!ERRORLEVEL!"
set "N=0"
for %%k in (%~2) do (
    set /a N+=1
    if "!N!"=="!CH!" set "KEY=%%k"
)
if defined KEY goto :eof
:askslow
set /p "KEY=%~3(%~1, then Enter) "
goto :eof

:staticmenu
rem shown when the status line could not be worked out (no usable build helper yet)
echo   1  Japan DVD
echo   2  Japan CD
echo   3  Korean Limited Edition (Jan 2001)
echo   4  Jewel Case (Aug 2001)
echo   5  Romance of the Package
echo   6  China
echo   7  Korean Beta (Feb 2000)
echo   8  Korean Trial (Dec 1999)
echo   9  E3 2001 English demo (game only)
echo   A  All editions that are ready
goto :eof

:findnm
rem NMAKE.EXE in prerequisites\, not in safe-to-delete\ (what the sorter set aside);
rem a copy in safe-to-delete\ is only used when there is no other
type nul > "build\kit\list-nmake.txt"
type nul > "build\kit\list-nmake.err"
for %%F in ("prerequisites\nmake.exe") do if exist "%%~fF" echo %%~fF>> "build\kit\list-nmake.txt"
for /d %%D in ("prerequisites\*") do if /i not "%%~nxD"=="safe-to-delete" dir /s /b /a-d "%%~fD\nmake.exe" >> "build\kit\list-nmake.txt" 2>> "build\kit\list-nmake.err"
for /f "usebackq delims=" %%L in ("build\kit\list-nmake.txt") do if not defined NM set "NM=%%L"
if not defined NM dir /s /b /a-d "prerequisites\nmake.exe" > "build\kit\list-nmake-all.txt" 2>> "build\kit\list-nmake.err"
if not defined NM for /f "usebackq delims=" %%L in ("build\kit\list-nmake-all.txt") do if not defined NM set "NM=%%L"
goto :eof
