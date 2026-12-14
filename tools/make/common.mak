# tools\make\common.mak - included by every tools\make\<release>.mak.
# X, T and SYSPATH come from build\kit\drives.mak (written by "arckit prepare").

ARK = $(X):\build\kit\arckit.exe
# every cl, LINK and LIB line below starts with $(RUN): arckit starts it directly in a
# clean environment (see "arckit run" in tools\kit\arckit.c)
RUN = $(ARK) run
# The compiler's temporary files go to %TEMP%; the length of this path changes
# what the Beta and 1999 trial compilers produce (same length as the reference
# build's C:\users\box\AppData\Local\Temp).
KITTEMP = $(X):\build\tmp\AppData\Local\Temp

# The patched LINK.EXE: LINK 6.00.8447 from prerequisites\toolchain\linknat with
# the 1998 msvcrt qsort (from SP5 LIBC.LIB) added as a .qsort section, because
# Windows always loads its own msvcrt.dll. Used by jp-dvd, jp-cd, rotp, jewel,
# limited, beta and trial1999.
linkq:
	@if not exist $(X):\build\linkq mkdir $(X):\build\linkq
	$(ARK) qsortlink $(T):\linknat\LINK.EXE $(T):\VS6SP5\VC98\Lib\LIBC.LIB $(X):\build\linkq\LINK.EXE
	@$(ARK) check 283bcbe9463121ef7ec6aa4e77ba379f85495ab6 $(X):\build\linkq\LINK.EXE
	@if exist $(T):\linknat\MSPDB60.DLL copy /b /y $(T):\linknat\MSPDB60.DLL $(X):\build\linkq\MSPDB60.DLL
	@if exist $(T):\linknat\MSDIS110.DLL copy /b /y $(T):\linknat\MSDIS110.DLL $(X):\build\linkq\MSDIS110.DLL
	@if exist $(T):\linknat\CVTRES.EXE copy /b /y $(T):\linknat\CVTRES.EXE $(X):\build\linkq\CVTRES.EXE
