#include "stream.h"

#include <string.h>
#pragma warning(disable: 4234)

/* Slot +8 is read_byte. A free-function pointer does not pass this in ecx. */
class StreamByte {
public:
    virtual void destroy(void);
    virtual int read(void *dst, int count);
    virtual int read_byte(void);
};

extern "C" {
/*
 * launcher.ini front end.
 *
 * Opening the path falls back to the pack list when the file is not on
 * disk. launcher.ini is embedded through that pack list. Flag byte 0 is
 * the plain buffered stream; flag byte 1 is the LZ77 stream.
 *
 * The window procedure keeps both button layouts in that one file. A
 * "check" clause (dxver7, html, or install) drops the rest of the line
 * when the test matches. A leading '!' inverts the test, which is how
 * the installed and not-installed layouts are selected.
 */

/* Skips bytes in 0..0x1f. Copies bytes >= 0x20 into dst, up to cap-1,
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

/* There is no check that a token fits in 0x40 bytes: the copy writes
   len bytes and a NUL at that offset. A missing '(' is not tested; the
   original advances the strchr result and would use a null pointer.
   Each comma test calls strchr again. */
int Ini_SplitArgs(const char *line, const char *key, char *out)
{
    const char *found;
    const char *start;
    const char *close_paren;
    const char *token_end;
    int count;
    int index;
    int len;

    found = strstr(line, key);
    index = 0;
    if (found != 0) {
        close_paren = strchr(found, ')');
        start = strchr(found, '(');
        start = start + 1;
        count = 0;
        while (start < close_paren) {
            if (strchr(start, ',') != 0 && strchr(start, ',') < close_paren)
                token_end = strchr(start, ',');
            else
                token_end = close_paren;
            len = (int)(token_end - start);
            memcpy(out + index, start, (size_t)len);
            out[index + len] = 0;
            start = start + len + 1;
            while (*start == ' ')
                start = start + 1;
            count = count + 1;
            index = index + 0x40;
        }
        return count;
    }
    return 0;
}
}
