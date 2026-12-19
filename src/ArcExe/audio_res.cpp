// audio_res.cpp - CWave, the .wav sound effect resource, and the
// game's "play a sound effect" call.
//
// A sound effect is played by file name: PlayWave("door.wav") asks the
// resource manager for the file. On first use the manager creates a
// CWave (it is registered for the extension "wav" below) and calls its
// Load, which reads the RIFF file, finds the "fmt " and "data" chunks and
// hands them to a voice set (five DirectSound buffers, see Wave.h).

#include "Common.h"
#include "ArcturusActor.h"
#include "DataFile.h"
#include "ResMgr.h"
#include "Wave.h"

void __fastcall PlayWave(const char* name)
{
    if (!g_useSound)
        return;

    // BUG-AUD-003: playing a sound whose file is missing reads through a NULL pointer.
    CWave* wave = dynamic_cast<CWave*>(GetResMgr()->Get(name));
    if (wave)
        wave->Play();
}

IMPLEMENT_RESOURCE(CWave, "wav", "wav\\")

CWave::CWave()
{
    m_playing = 0;
    m_18 = 0;
    m_voices = 0;
}

CWave::~CWave()
{
    Unload();
}

void CWave::Unload()
{
    if (m_voices)
    {
        if (m_playing)
            Stop();
        m_voices->Release();
        delete m_voices;
        m_voices = 0;
        m_18 = 0;
    }
}

bool CWave::Load(const char* name)
{
    // Stand-in, not reconstruction: only the string is from the DVD.
    // The original has an unreferenced "%s\n" between the registrar's
    // "wav" and LoadFile's first literal, so it came from CWave::CWave,
    // ~CWave, Unload or Load. Load is the only one of them with a string
    // in scope (`name`; CWave and CRes have no string member). A
    // debug-print call that expands to a discarded expression, or code
    // after a return, emits no instructions but keeps the literal, so the
    // code cannot tell its form or its place in the function. The bare
    // literal below reproduces only the string; it emits no code.
    "%s\n";
    Unload();
    return LoadFile(name);
}

// Read the whole file into memory and walk its RIFF chunks.
//
// A .wav file is a RIFF file: "RIFF", the size of the rest, "WAVE", then
// chunks of (four-character id, size, data), each padded to an even
// length. Only the "fmt " chunk (the WAVEFORMATEX) and the "data" chunk
// (the samples) are needed; the first of each is taken.
bool CWave::LoadFile(const char* name)
{
    CDataFile file;
    DWORD dataSize = 0;
    BYTE* format = 0;
    BYTE* data = 0;

    if (!file.Open(name, 0))
    {
        ShowError((std::string("Wave :: Cannot find File : ")
                   + std::string(name)).c_str());
        return false;
    }

    Unload();

    char* buf = new char[file.Size()];
    file.Read(buf, file.Size());
    file.Close();

    BYTE* cursor = (BYTE*)buf;
    DWORD dwRiff = *(DWORD*)cursor;
    cursor += 4;
    DWORD length = *(DWORD*)cursor;
    cursor += 4;
    DWORD dwId = *(DWORD*)cursor;
    cursor += 4;

    // BUG-AUD-001: the error exits leave buf allocated.
    if (dwRiff != mmioFOURCC('R', 'I', 'F', 'F'))
    {
        ShowError("Not Even RIFF");
        delete[] buf;
        return false;
    }
    if (dwId != mmioFOURCC('W', 'A', 'V', 'E'))
    {
        ShowError("Not a WAV");
        delete[] buf;
        return false;
    }

    // The RIFF size counts the "WAVE" id that was already read.
    BYTE* limit = cursor + length - 4;
    while (cursor < limit)
    {
        dwId = *(DWORD*)cursor;
        cursor += 4;
        length = *(DWORD*)cursor;
        cursor += 4;

        switch (dwId)
        {
        case mmioFOURCC('f', 'm', 't', ' '):
            if (!format)
            {
                // Shorter than a WAVEFORMAT (14 bytes).
                if (length < 0xE)
                {
                    ShowError("Not a WAV");
                    delete[] buf;
                    return false;
                }
                format = cursor;
                if (data && dataSize)
                    goto found;
            }
            break;

        case mmioFOURCC('d', 'a', 't', 'a'):
            if (!data || !dataSize)
            {
                data = cursor;
                dataSize = length;
                if (format)
                    goto found;
            }
        }

        cursor += (length + 1) & ~1;
    }

    // BUG-AUD-001: a file without a "fmt " or "data" chunk creates the voice set
    // from null pointers.
found:
    if (!format || !data || !dataSize)
    {
        delete[] buf;
        return false;
    }
    m_voices = new CVoiceSet;
    // BUG-AUD-002: the result of Create is ignored, so a refused format still counts as loaded.
    if (!m_voices->Create(dataSize, data, format))
    {
        delete m_voices;
        m_voices = 0;
        delete[] buf;
        return false;
    }
    m_18 = 0;
    // BUG-AUD-001: buf is an array, so it needs delete[].
    delete[] buf;
    buf = 0;
    return true;
}
