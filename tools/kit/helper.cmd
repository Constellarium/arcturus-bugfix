@echo off
rem helper.cmd - compile the build helper tools\kit\*.c with a VC6 compiler
rem found in prerequisites\ (never an installed one), or else straight from a
rem mounted Visual Studio 6.0 CD1 (or the folder given as %1): VC98\BIN and
rem VC98\LIB on it are only read. Called by the root Makefile (and so by
rem BUILD.bat and build.sh). Plain cmd, no PowerShell.
setlocal EnableExtensions EnableDelayedExpansion
cd /d "%~dp0\..\.."
set "ROOT=%CD%"
if not exist "build\kit" mkdir "build\kit"
set "BLOG=build\kit\bootstrap-log.txt"
echo Arcturus decomp - helper compile> "%BLOG%"
set "FOUND="
set "LIBDIR="
set "ANYLINK="
set "ANYPDB="
rem libraries: the sorted SP5 folder first, else any folder with LIBC.LIB, OLDNAMES.LIB and KERNEL32.LIB
if exist "prerequisites\toolchain\VS6SP5\VC98\Lib\LIBC.LIB" if exist "prerequisites\toolchain\VS6SP5\VC98\Lib\OLDNAMES.LIB" if exist "prerequisites\toolchain\VS6SP5\VC98\Lib\KERNEL32.LIB" set "LIBDIR=%ROOT%\prerequisites\toolchain\VS6SP5\VC98\Lib"
dir /s /b /a-d "prerequisites\libc.lib" > "build\kit\list-lib.txt" 2>> "%BLOG%"
for /f "usebackq delims=" %%L in ("build\kit\list-lib.txt") do if not defined LIBDIR if exist "%%~dpLoldnames.lib" if exist "%%~dpLkernel32.lib" set "LIBDIR=%%~dpL."
dir /s /b /a-d "prerequisites\link.exe" > "build\kit\list-link.txt" 2>> "%BLOG%"
for /f "usebackq delims=" %%L in ("build\kit\list-link.txt") do if not defined ANYLINK set "ANYLINK=%%~dpL."
dir /s /b /a-d "prerequisites\mspdb60.dll" > "build\kit\list-pdb.txt" 2>> "%BLOG%"
for /f "usebackq delims=" %%L in ("build\kit\list-pdb.txt") do if not defined ANYPDB set "ANYPDB=%%~dpL."
if defined LIBDIR call :try "%ROOT%\prerequisites\toolchain\VS6SP5\VC98\Bin" "%ROOT%\prerequisites\toolchain\linknat"
if defined LIBDIR dir /s /b /a-d "prerequisites\cl.exe" > "build\kit\list-cl.txt" 2>> "%BLOG%"
if defined LIBDIR for /f "usebackq delims=" %%L in ("build\kit\list-cl.txt") do if not defined FOUND call :try "%%~dpL." ""
rem nothing usable in prerequisites\ yet: a mounted VS6 CD1 (or the given folder)
if not defined FOUND if not "%~1"=="" call :media "%~1"
set "RDRV=%ROOT:~0,2%"
if not defined FOUND for %%D in (C D E F G H I J K L M N O P Q R S T U V W X Y Z) do if not defined FOUND if /i not "%%D:"=="%SystemDrive%" if /i not "%%D:"=="!RDRV!" if exist "%%D:\VC98\BIN\CL.EXE" call :media "%%D:"
if not defined FOUND if not defined LIBDIR goto nolib
if not defined FOUND goto nocl
if not defined VIAMEDIA echo    build helper compiled - details in %BLOG%
exit /b 0

:media
rem %1 = root of a VS6 CD1 (VC98\BIN, VC98\LIB, COMMON\MSDEV98\BIN)
if not exist "%~1\VC98\BIN\CL.EXE" goto :eof
if not exist "%~1\VC98\LIB\LIBC.LIB" goto :eof
set "LIBDIR=%~1\VC98\LIB"
if exist "%~1\COMMON\MSDEV98\BIN\MSPDB60.DLL" set "ANYPDB=%~1\COMMON\MSDEV98\BIN"
echo media: %~1>> "%BLOG%"
call :try "%~1\VC98\BIN" ""
if defined FOUND set "VIAMEDIA=1"
if defined FOUND echo    build helper compiled with the compiler on %~1, read only
goto :eof

:nolib
echo    FAILED: no VC6 library folder (LIBC.LIB, OLDNAMES.LIB and KERNEL32.LIB together) in prerequisites\.
echo    Copy the VC98 folder of Visual Studio 6.0 CD1 into prerequisites\, or mount the CD/ISO.
exit /b 1

:nocl
echo    FAILED: no usable VC6 compiler in prerequisites\. A folder with CL.EXE, C1XX.DLL and C2.DLL
echo    together is needed (VC98\BIN of Visual C++ 6.0), plus LINK.EXE and MSPDB60.DLL.
echo    See %BLOG%.
exit /b 1

:try
rem %1 = folder with CL.EXE, %2 = folder with LINK.EXE (may be empty)
for %%M in ("%~1") do set "D=%%~fM"
if not exist "!D!\cl.exe" goto :eof
if not exist "!D!\c1xx.dll" goto :eof
if not exist "!D!\c2.dll" goto :eof
set "LK=%~2"
if "!LK!"=="" set "LK=!D!"
if not exist "!LK!\link.exe" set "LK=!ANYLINK!"
if "!LK!"=="" goto :eof
set "PDB=!D!"
if not exist "!PDB!\mspdb60.dll" set "PDB=!LK!"
if not exist "!PDB!\mspdb60.dll" set "PDB=!ANYPDB!"
echo trying CL.EXE in !D!, LINK.EXE in !LK!, MSPDB60.DLL in !PDB!, libraries in !LIBDIR!>> "%BLOG%"
set "PATH=!D!;!LK!;!PDB!;%SystemRoot%\system32"
set "LIB=!LIBDIR!"
set "INCLUDE="
cl /nologo /TP /O1 /W3 /Fobuild\kit\ /Febuild\kit\arckit.exe tools\kit\arckit.c tools\kit\sort.c tools\kit\pe.c tools\kit\sha1.c tools\kit\util.c /link kernel32.lib >> "%BLOG%" 2>&1
if errorlevel 1 goto :eof
if exist "build\kit\arckit.exe" set "FOUND=1"
goto :eof
