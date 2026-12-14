# prerequisites

Drop your own game executables and the Visual C++ 6.0 / SDK files here, in any
layout (whole folders copied from the discs are fine). `BUILD.bat` and
`build.sh` identify every file by its SHA-1 against `tools/kit/exes.txt` and
`tools/kit/toolchain.txt` and file it:

| Folder | What goes there |
|---|---|
| `exe/<release>/<version>/` | known Arcturus executables, build targets or not |
| `toolchain/<origin>/` | compiler, linker, NMAKE and SDK files the builds need, grouped by where they come from |
| `safe-to-delete/` | files no build needs (unknown files, duplicates, other versions of toolchain files) and the folders left over after sorting, with their path under `prerequisites/` kept; never Arcturus executables |

Left where they were dropped, with the reason on screen and in `BUILD-LOG.txt`:
conflicts, files that could not be read or moved, and unknown files named like an
Arcturus executable (`Unknown <name> with checksum <SHA-1> in prerequisites folder,
not a build target`), and a second copy of a known Arcturus executable that is
already filed. A folder holding one of these is not moved to `safe-to-delete/`.
Files already here are sorted before anything is copied from a mounted disc, so
a disc is only read for what is still missing.

This repository contains no game or Microsoft files: the README.md files only
keep the folders and list what belongs in them. Each folder's README.md lists its
files with size and SHA-1.
