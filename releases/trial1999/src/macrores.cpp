// macrores.cpp - CMacroRes (".rsa") and CMacroChannel (004250F0-00425E0F).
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

IMPLEMENT_RESOURCE(CMacroRes, "rsa")        // static registrar at 004A6AA8, registrar ctor 004252F0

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

bool CMacroRes::Load(const char* name)
{
    CFileStream file;
    char magic[8];
    BYTE major;
    BYTE minor;
    char text[256];
    const char* message;

    Unload();
    file.Open(name, 0);
    file.Read(magic, 4);
    magic[4] = 0;
    if (strcmp(magic, "GRSC") == 0)
    {
        file.Read(&major, 1);
        file.Read(&minor, 1);
        if (major == 1 && minor < 2)
        {
            file.Read(&m_channelCount, 4);
            m_channels = new CMacroChannel[m_channelCount];
            file.Read(&m_length, 4);
            for (int i = 0; i < m_channelCount; i++)
            {
                CMacroChannel* ch = &m_channels[i];
                int count;
                int j;

                file.Read(text, 0x50);
                ch->m_name = text;
                file.Read(&ch->m_writeBack, 4);
                file.Read(&ch->m_moveType, 4);
                file.Read(text, 0x50);
                ch->m_id = text;
                file.Read(&count, 4);
                for (j = 0; j < count; j++)
                {
                    int frame;
                    int step;
                    int length;

                    file.Read(&frame, 4);
                    file.Read(&step, 4);
                    file.Read(&length, 4);
                    // No bound check: a record longer than 255 bytes
                    // overflows `text`. The text is taken up to its NUL,
                    // which the file stores inside `length`.
                    file.Read(text, length);
                    ch->Add(frame, step, std::string(text));
                }
            }
            file.Close();
            return true;
        }
        message = "CMacroRes :: Unsupported Version";
    }
    else
    {
        message = "CMacroRes :: Invalid Format";
    }
    ErrorBox(message);
    return false;
}
