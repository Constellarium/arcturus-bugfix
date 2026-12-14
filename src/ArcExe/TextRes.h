// TextRes.h - CTextRes, a text file held as a list of lines, with a
// built-in phrase translation.
//
// The map scripts (.scr), shop.txt and library.txt are CTextRes objects.
// Load splits the file into lines. If the two companion files name.kr
// and name.jp both exist, every quoted string in the file is looked up
// in the .kr lines and replaced by the .jp line with the same index.

#ifndef ARC_TEXTRES_H
#define ARC_TEXTRES_H

#include <vector>
#include "Res.h"

class CTextRes : public CRes
{
    DECLARE_RESOURCE(CTextRes)
public:
    CTextRes();                             // 0046330E
    virtual ~CTextRes();                    // 00463389
    virtual bool Load(const char* name);    // 004634C8
    virtual void Unload();                  // 00463402

#if !defined(ARC_FAMILY_2001)
    // Copy the translation of text to out, or the text itself when there
    // is none.
    void Translate(const char* text, char* out);
#endif
    // Index of the first line that contains label, or -1.
    int FindLabel(std::string label);
    std::string GetLine(int i);

    std::vector<std::string> m_lines;       // +0x10 the lines of the file
#if !defined(ARC_FAMILY_2001)
    std::vector<std::string> m_phrases[2];  // +0x20 .kr lines, +0x30 .jp lines
#endif
};

// The two text files loaded at game start.
extern CTextRes g_shopText;                 // 00E2D418 shop.txt
extern CTextRes g_libraryText;              // 00E2D3D8 library.txt

#endif // ARC_TEXTRES_H
