/* The launcher.ini line reader, shared by two translation units: ini.c
   (inside its extern "C" block) and, in Romance of the Package only,
   winmain.c, where it follows the window procedure (retail 00402010,
   between Launcher_WndProc and ??_GUnselObj). */

/* Slot +8 is read_byte. A free-function pointer does not pass this in ecx. */
class StreamByte {
public:
    virtual void destroy(void);
    virtual int read(void *dst, int count);
    virtual int read_byte(void);
};


/* FUN_00402050. cdecl.
   Skips bytes in 0..0x1f. Copies bytes >= 0x20 into dst, up to cap-1,
   then drains the rest of the line. Returns 1 when a line was stored
   and 0 when the stream ends first. A byte < 0 is end-of-stream. */
int Ini_ReadLine(Stream *stream, char *dst, int cap)
{
    int n;
    int ch;

    n = 0;
    ch = ((StreamByte *)stream)->read_byte();
    for (;;) {
        if (ch >= 0x20) {
            do {
                if (n < cap - 1) {
                    dst[n] = (char)ch;
                    n = n + 1;
                }
                ch = ((StreamByte *)stream)->read_byte();
            } while (ch >= 0x20);
            dst[n] = 0;
            return 1;
        }
        if (ch < 0)
            break;
        ch = ((StreamByte *)stream)->read_byte();
    }
    return 0;
}
