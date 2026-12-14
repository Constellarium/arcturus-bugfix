// build flags (china): /Yc /Fp..\..\build\china\ArcExe\obj\rsa_res.pch
// rsa_res.cpp - CMacroRes, the cutscene script resource (.rsa, magic "GRSC").
//
// Its channels hold the timed records of the script.
//


#include "Common.h"
#include <strstream>
#include <vector>
#include "App.h"
#include "DataFile.h"
#include "MemFile.h"
// China builds this file with its own precompiled header ending here
// (see the "build flags (china)" line). Only then is
// basic_ostream::flush written before ctype::is and ios_base::good in
// ipfx's inline batch, with MacroRes.h's inlines still first. VC6 does
// not allow the pragma inside #if; the other releases compile with /Yu
// against the stand-in header, which ignores it.
#pragma hdrstop
#include "MacroRes.h"

// Delete every record, then empty the map. The channel destructor calls
// this. The loop is a while loop with the post-increment at the end.
void CMacroChannel::Clear()
{
    std::multimap<int, CMacroRecord*>::iterator iter = m_records.begin();
    while (iter != m_records.end())
    {
        delete iter->second;
#if !defined(ARC_FAMILY_2001)
        // The 2001 family does not store NULL after the delete.
        iter->second = 0;
#endif
        iter++;
    }
    m_records.erase(m_records.begin(), m_records.end());
}

// Add one record. The key is the frame number alone; the sub-step is
// stored in the record and combined with the frame (frame * 12 + step)
// only when game state 6 schedules the records.
void CMacroChannel::Add(int frame, int step, std::string text)
{
    CMacroRecord* rec = new CMacroRecord;
    rec->m_text = text;
    rec->m_step = step;
    m_records.insert(std::pair<int, CMacroRecord*>(frame, rec));
}

#if defined(ARC_RELEASE_CHINA)
// China keeps a 40-byte copy of the name that CMacroRes::Load writes
// and nothing reads. China compiles this file with its own /Yc
// precompiled header, under which VC6 orders the uninitialised .bss by
// name, so this copy sits after s_resourceCMacroRes. The name s_rsaName
// was chosen so that it sorts after s_resourceCMacroRes (s_macroName,
// s_fileName, s_lastName, s_nameBuf and s_macroPath sort before it).
static char s_rsaName[0x28];
#endif

// The one static CMacroRes that registers the prototype. The extension
// is "rsa" and the folder ".\" (the data folder itself).
IMPLEMENT_RESOURCE(CMacroRes, "rsa", ".\\")

// m_length is not set here; Load reads it.
CMacroRes::CMacroRes()
{
    m_channelCount = 0;
    m_channels = 0;
}

CMacroRes::~CMacroRes()
{
    Unload();
}

// Free the channels (and with them their records). The count is
// left as it was.
void CMacroRes::Unload()
{
    if (m_channels)
    {
        delete[] m_channels;
        m_channels = 0;
    }
}

int CMacroRes::GetChannelCount()
{
    return m_channelCount;
}

// Read the cutscene file `name`, then apply the optional .kr/.jp
// substitution table. The local names were chosen so that the stack
// layout matches the original.
bool CMacroRes::Load(const char* name)
{
    Unload();

#if !defined(ARC_RELEASE_ROTP)
    int length;             // size of a sidecar file
#endif
    CDataFile f;
    CMemFile memf;

    // Bug: neither the open nor the load is checked; a missing
    // file only shows the CMemFile read error boxes below.
    f.Open(name, 0);
    memf.Load(&f);
    f.Close();
#if defined(ARC_RELEASE_CHINA)
    // China copies the name into s_rsaName, as C3dWorldRes::Load does
    // with the script name.
    memcpy(s_rsaName, name, 0x28);
#endif

    char szGRSC[5] = "GRSC";
    char sig[5];
    BYTE verMajor;
    BYTE verMinor;
#if !defined(ARC_RELEASE_ROTP)
    char* extension;
#endif
    int loop;               // the channel index
#if !defined(ARC_RELEASE_ROTP)
    char krPath[256];
    char jpName[256];
    int hasTable;
    char* textBuf;
#endif

    memf.Read(sig, 4);
    sig[4] = 0;
    if (strcmp(sig, szGRSC) != 0)
    {
        ShowError("CMacroRes :: Invalid Format");
        return false;
    }

    m_name = name;

    memf.Read(&verMajor, 1);
    memf.Read(&verMinor, 1);
    if (verMajor != 1 || verMinor > 1)
    {
        ShowError("CMacroRes :: Unsupported Version");
        return false;
    }

    memf.Read(&m_channelCount, 4);
    m_channels = new CMacroChannel[m_channelCount];
    memf.Read(&m_length, 4);

    for (loop = 0; loop < m_channelCount; loop++)
    {
        char buf[1024];
        int count;
        int j;
        CMacroChannel* ch = &m_channels[loop];

        // Bug: the name and id fields are read whole
        // into buf; only the bytes before the first NUL are used.
        memf.Read(buf, 0x50);
        ch->m_name = std::string(buf);
        memf.Read(&ch->m_writeBack, 4);
        memf.Read(&ch->m_moveType, 4);
        memf.Read(buf, 0x50);
        ch->m_id = std::string(buf);

        memf.Read(&count, 4);
        for (j = 0; j < count; j++)
        {
            int frame;
            int len;
            int step;
            memf.Read(&frame, 4);
            memf.Read(&step, 4);
            memf.Read(&len, 4);
            // Bug: len is not checked against the 1024-byte buf.
            // Bug: the text is used up to its first NUL, which
            // the loader does not add itself.
            memf.Read(buf, len);
            ch->Add(frame, step, std::string(buf));
        }
    }
    memf.Free();

#if defined(ARC_RELEASE_ROTP) || defined(ARC_FAMILY_2001)
    // The 2001 family returns after memf.Free.
    // RotP returns true after memf.Free, without the .kr / .jp sidecar remap.
    return true;
#else
    // The sidecar names: cut after the first '.' and append "kr" and
    // "jp", so a.rsa gives a.kr and a.jp. A dot in a folder name is
    // found first (compare CTextRes::Load).
    strcpy(krPath, name);
    strcpy(jpName, name);
    extension = strchr(name, '.');
    if (extension)
    {
        krPath[extension - name + 1] = 0;
        jpName[extension - name + 1] = 0;
        strcat(krPath, "kr");
#if defined(ARC_RELEASE_CHINA)
        // China uses "ch".
        strcat(jpName, "ch");
#else
        strcat(jpName, "jp");
#endif
    }

    // Without a .kr file the load is complete.
    hasTable = f.Open(krPath, 0);
    if (hasTable == 0)
        return true;

    std::vector<std::string> krArr;         // the .kr lines
    std::vector<std::string> transLines;    // the .jp lines

    length = f.Size();
    textBuf = new char[length + 1];
    f.Read(textBuf, length);
    f.Close();
    textBuf[length] = 0;

    std::istrstream istr(textBuf);
    while (istr)
    {
        char* p;
        char line[1000];
        istr.getline(line, 1000);

        // Cut the line at a carriage return (the same loop as in CTextRes:
        // a '\r' in the first column is kept).
        p = line;
        while (*p++)
        {
            if (*p == '\r')
                *p = 0;
        }
        // Lines of 0 or 1 characters are skipped.
        if (strlen(line) > 1)
            krArr.push_back(std::string(line));
    }
    delete[] textBuf;

    // Bug: the .jp open is not checked. If it fails, Size gives
    // -1 and the reads work on a 0-byte buffer and a stale handle.
    f.Open(jpName, 0);
    length = f.Size();
    textBuf = new char[length + 1];
    f.Read(textBuf, length);
    f.Close();
    textBuf[length] = 0;

    std::istrstream input2(textBuf);
    while (input2)
    {
        char* p;
        char line[1000];
        input2.getline(line, 1000);

        p = line;
        while (*p++)
        {
            if (*p == '\r')
                *p = 0;
        }
        if (strlen(line) > 1)
            transLines.push_back(std::string(line));
    }
    delete[] textBuf;

    // For every record, replace the first occurrence of the first .kr
    // line found in it by the .jp line with the same index.
    // Bug: transLines[k] is not checked against the size of the
    // .jp list.
    for (loop = 0; loop < m_channelCount; loop++)
    {
        CMacroChannel* pChannel = &m_channels[loop];
        std::multimap<int, CMacroRecord*>::iterator miter = pChannel->m_records.begin();
        while (miter != pChannel->m_records.end())
        {
            CMacroRecord* pRec = miter->second;
            std::string& text = pRec->m_text;
            int k;
            int found = 0;      // set, never used
            int pos;
            for (k = 0; k < krArr.size(); k++)
            {
                pos = text.find(krArr[k], 0);
                if (pos != std::string::npos)
                {
                    text.replace(pos, krArr[k].length(), transLines[k]);
                    break;
                }
            }
            ++miter;
        }
    }
    return true;
#endif
}
