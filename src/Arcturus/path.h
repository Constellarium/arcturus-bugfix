#ifndef ARCTURUS_PATH_H
#define ARCTURUS_PATH_H

#pragma warning(disable: 4234)

#ifdef __cplusplus
extern "C" {
#endif

/* Install path and disc probe. */

/* 1 when HKCR\htmlfile\shell\open\command opens. */
int Html_HandlerExists(void);

/* Reads HKLM\Software\ProjectArcturus\Arcturus "Path". */
int InstallPath_Read(char *dst, unsigned long dst_size);

/* 1 when <install>\arcturus.exe opens for reading. */
int Check_Install(void);

/* The argument is never read. Returns the drive letter of an ARC_DVD
   CD-ROM, or -1. */
int Disc_Find(int disc_number);

#ifdef __cplusplus
}
#endif

#endif
