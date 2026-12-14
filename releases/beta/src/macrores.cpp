// macrores.cpp - CMacroRes (".rsa") and CMacroChannel (00425690 (trial 004250F0)-00425E0F).
//
// File format, as the loader reads it ("GRSC", 1999):
//   char[4]  "GRSC"
//   byte     major (must be 1)
//   byte     minor (must be 0 or 1)
//   int      channel count
//   int      length (frames)
//   per channel:
//     char[0x50] name
//     int        write-back flag
//     int        move type
//     char[0x50] actor id
//     int        record count
//     per record: int frame, int step, int length, char[length] text

#include "Common.h"
#include "MacroRes.h"
#include "FileStream.h"
#include "window.h"

IMPLEMENT_RESOURCE(CMacroRes, "rsa")        // static registrar at 004A6AA8, registrar ctor 00425890 (trial 004252F0)

// 00425A30: only the channel count and the channel array are cleared;
// m_length is left for Load (Beta bytes: vtable, +8, +0xC).
CMacroRes::CMacroRes()
{
    m_channelCount = 0;
    m_channels = 0;
}

void CMacroChannel::Clear()
{
    std::multimap<int, CMacroRecord*>::iterator iter = m_records.begin();
    while (iter != m_records.end())
    {
        delete iter->second;
        iter++;
    }
    m_records.erase(m_records.begin(), m_records.end());
}

void CMacroChannel::Add(int frame, int step, std::string text)
{
    CMacroRecord* rec = new CMacroRecord;
    rec->m_text = text;
    rec->m_step = step;
    m_records.insert(std::make_pair(frame, rec));
}

void CMacroRes::Unload()
{
    if (m_channels != 0)
    {
        delete[] m_channels;
        m_channels = 0;
    }
}

// adapted from src/ArcExe rsa_res.cpp (evidence: 00425C30) CMacroRes::Load (the RotP / 2001 path):
// the Beta reads the CFileStream directly (no CMemFile) and keeps no m_name (Beta bytes).
bool CMacroRes::Load(const char* name)
{
    Unload();

    CFileStream f;

    // Neither the open nor the reads are checked.
    f.Open(name, 0);

    char szGRSC[5] = "GRSC";
    char sig[5];
    BYTE verMajor;
    BYTE verMinor;
    int loop;               // the channel index

    f.Read(sig, 4);
    sig[4] = 0;
    if (strcmp(sig, szGRSC) != 0)
    {
        ErrorBox("CMacroRes :: Invalid Format");
        return false;
    }

    f.Read(&verMajor, 1);
    f.Read(&verMinor, 1);
    if (verMajor != 1 || verMinor > 1)
    {
        ErrorBox("CMacroRes :: Unsupported Version");
        return false;
    }

    f.Read(&m_channelCount, 4);
    m_channels = new CMacroChannel[m_channelCount];
    f.Read(&m_length, 4);

    for (loop = 0; loop < m_channelCount; loop++)
    {
        char buf[1024];
        int count;
        int j;
        CMacroChannel* ch = &m_channels[loop];

        // The name and id fields are read whole into buf; only the bytes before the
        // first NUL are used.
        f.Read(buf, 0x50);
        ch->m_name = std::string(buf);
        f.Read(&ch->m_writeBack, 4);
        f.Read(&ch->m_moveType, 4);
        f.Read(buf, 0x50);
        ch->m_id = std::string(buf);

        f.Read(&count, 4);
        for (j = 0; j < count; j++)
        {
            int frame;
            int len;
            int step;
            f.Read(&frame, 4);
            f.Read(&step, 4);
            f.Read(&len, 4);
            // len is not checked against buf; the text is used up to its first NUL,
            // which the loader does not add itself.
            f.Read(buf, len);
            ch->Add(frame, step, std::string(buf));
        }
    }
    f.Close();
    return true;
}
