// audio.cpp - the sound hardware.
//
// Everything that talks to the sound hardware: a small wrapper around one
// Windows mixer volume control, DirectSound start-up, the voice set that
// plays one sound effect up to five times at once, and CAdpcm, which
// streams an IMA ADPCM music file into a looping DirectSound buffer.
// CAdpcm has no RTTI; the name comes from the strings.
//


#include "Common.h"
#include <mmsystem.h>
#include "App.h"
#include "DataFile.h"
#include "Wave.h"
#include "Music.h"
#include "Mixer.h"

// ---------------------------------------------------------------------
// The mixer wrapper (class in Mixer.h).

CMixer::CMixer(DWORD componentType)
{
    MIXERLINE mxl;
    MIXERLINECONTROLS mxlc;

    mixerOpen(&m_hMixer, 0, 0, 0, 0);
    mxl.cbStruct = sizeof(mxl);
    mxl.dwComponentType = componentType;
    mixerGetLineInfo((HMIXEROBJ)m_hMixer, &mxl,
                     MIXER_OBJECTF_HMIXER | MIXER_GETLINEINFOF_COMPONENTTYPE);
    mxlc.cbStruct = sizeof(mxlc);
    mxlc.dwLineID = mxl.dwLineID;
    mxlc.dwControlType = MIXERCONTROL_CONTROLTYPE_VOLUME;
    mxlc.cControls = 1;
    mxlc.cbmxctrl = sizeof(MIXERCONTROL);
    mxlc.pamxctrl = &m_control;
    mixerGetLineControls((HMIXEROBJ)m_hMixer, &mxlc,
                         MIXER_OBJECTF_HMIXER | MIXER_GETLINECONTROLSF_ONEBYTYPE);
    m_max = m_control.Bounds.dwMaximum;
    m_min = m_control.Bounds.dwMinimum;
    m_type = componentType;
}

CMixer::~CMixer()
{
    mixerClose(m_hMixer);
}

// The raw control value. The argument is not used.
DWORD CMixer::GetValue(int unused)
{
    DWORD value;
    MIXERCONTROLDETAILS details;

    details.cbStruct = sizeof(details);
    details.dwControlID = m_control.dwControlID;
    details.cChannels = 1;
    details.cMultipleItems = 0;
    details.cbDetails = sizeof(DWORD);
    details.paDetails = &value;
    mixerGetControlDetails((HMIXEROBJ)m_hMixer, &details, MIXER_OBJECTF_HMIXER);
    return value;
}

// Set value / scale of the control's range.
void CMixer::SetValue(DWORD value, DWORD scale)
{
    DWORD level;
    DWORD details_value;
    MIXERCONTROLDETAILS details;

    level = value * (m_max - m_min) / scale + m_min;
    details_value = level;
    details.cbStruct = sizeof(details);
    details.dwControlID = m_control.dwControlID;
    details.cChannels = 1;
    details.cMultipleItems = 0;
    details.cbDetails = sizeof(DWORD);
    details.paDetails = &details_value;
    mixerSetControlDetails((HMIXEROBJ)m_hMixer, &details, MIXER_OBJECTF_HMIXER);
}

// ---------------------------------------------------------------------
// DirectSound start-up.

// Precompiled-header .bss is in reverse declaration order; the
// original runs g_nibble, g_i, g_directSound, g_musicGeneration,
// g_adpcmEvent, g_hi, so these are declared backwards from here on.
#if !defined(ARC_RELEASE_LIMITED)
// Limited Edition plays CD audio, so it has none of the CAdpcm state.
static int    g_hi;                     // 00E023EC: 1 = next nibble is the high one
static HANDLE g_adpcmEvent;             // 00E023E8: the event "ADPCM"
static int    g_musicGeneration;        // 00E023E4: a new value ends the refill thread
#endif
LPDIRECTSOUND g_directSound;            // 00E023E0

void ReleaseDirectSound();

// Create the DirectSound object for the main window. Returns 0
// after a message box when that fails.
int InitDirectSound()
{
    HRESULT hr;
    char msgText[256];

    hr = DirectSoundCreate(NULL, &g_directSound, NULL);
    if (hr == DS_OK)
    {
        hr = g_directSound->SetCooperativeLevel(g_hWnd, DSSCL_NORMAL);
        if (hr == DS_OK)
            return 1;
    }
    wsprintfA(msgText, "Direct Sound Init Failed (%08lx)\n", hr);
    MessageBoxA(g_hWnd, msgText, "ERROR", MB_OK);
    ReleaseDirectSound();
    return 0;
}

void ReleaseDirectSound()
{
    if (g_directSound)
    {
        g_directSound->Release();
        g_directSound = NULL;
    }
}

// ---------------------------------------------------------------------
// The voice set (see Wave.h).

CVoiceSet::CVoiceSet()
{
    for (int i = 0; i <= 4; i++)
        m_buffers[i] = NULL;
}

// A voice set that shares the data of an existing buffer.
// No callers.
CVoiceSet::CVoiceSet(IDirectSoundBuffer* source)
{
    for (int i = 0; i <= 4; i++)
        m_buffers[i] = NULL;
    g_directSound->DuplicateSoundBuffer(source, &m_buffers[0]);
}

CVoiceSet::~CVoiceSet()
{
    Release();
}

// Create slot 0 as a static buffer and copy the samples in.
int CVoiceSet::Create(int size, void* data, void* format)
{
    void* lockAddr1;
    void* lockArea2;
    DWORD lockSize2;
    DWORD lockSize1;
    DSBUFFERDESC dsbdesc;
    HRESULT hr;
    char msgText[256];

    lockAddr1 = NULL;
    lockArea2 = NULL;
    memset(&dsbdesc, 0, sizeof(dsbdesc));
    dsbdesc.dwSize = sizeof(dsbdesc);
    // STATIC | CTRLVOLUME | CTRLPAN | CTRLFREQUENCY | GETCURRENTPOSITION2
#if defined(ARC_RELEASE_JEWEL) || defined(ARC_RELEASE_E3)
    // Jewel and E3 2001 leave out the GETCURRENTPOSITION2 flag that the
    // DVD sets. Limited Edition has the DVD value.
    dsbdesc.dwFlags = 0x40082;
#else
    dsbdesc.dwFlags = 0x40182;
#endif
    dsbdesc.dwBufferBytes = size;
    dsbdesc.lpwfxFormat = (LPWAVEFORMATEX)format;
    hr = g_directSound->CreateSoundBuffer(&dsbdesc, &m_buffers[0], NULL);
    if (hr == DS_OK)
    {
        hr = m_buffers[0]->Lock(0, size, &lockAddr1, &lockSize1, &lockArea2, &lockSize2, 0);
        if (hr == DS_OK)
        {
            if (lockSize1 > 0)
                memcpy(lockAddr1, data, lockSize1);
            if (lockSize2 > 0)
                memcpy(lockArea2, (char*)data + lockSize1, lockSize2);
            hr = m_buffers[0]->Unlock(lockAddr1, lockSize1, lockArea2, lockSize2);
            if (hr == DS_OK)
                return 1;
        }
    }
    wsprintfA(msgText, "Direct Sound Buffer Creation Failed (%08lx)\n", hr);
    ShowError(msgText);
    return 0;
}

// Release the copies first, slot 0 last.
void CVoiceSet::Release()
{
    for (int i = 4; i >= 0; i--)
    {
        if (m_buffers[i])
        {
            m_buffers[i]->Release();
            m_buffers[i] = NULL;
        }
    }
}

// Play on the first slot that is not playing, duplicating slot 0
// into empty slots on the way. Volume is always set to full.
void CVoiceSet::Play(int flags)
{
    DWORD status;
    int i;

    // BUG-AUD-002: a failed sound buffer is played through a NULL pointer.
    if (!m_buffers[0])
        return;
    for (i = 0; i <= 4; i++)
    {
        if (!m_buffers[i])
        {
            if (FAILED(g_directSound->DuplicateSoundBuffer(m_buffers[0], &m_buffers[i])) || !m_buffers[i])
                break;
        }
        m_buffers[i]->GetStatus(&status);
        if ((status & DSBSTATUS_PLAYING) == 0)
        {
            m_buffers[i]->SetCurrentPosition(0);
            m_buffers[i]->SetVolume(0);
            m_buffers[i]->Play(0, 0, flags | DSBPLAY_TERMINATEBY_TIME);
            break;
        }
    }
}

void CVoiceSet::PlayLooped()
{
    Play(DSBPLAY_LOOPING);
}

void CVoiceSet::StopAll()
{
    for (int i = 0; i <= 4; i++)
    {
        if (m_buffers[i])
        {
            m_buffers[i]->Stop();
            m_buffers[i]->SetCurrentPosition(0);
        }
    }
}

// ---------------------------------------------------------------------
// CAdpcm, the music stream (see Music.h). The global object
// g_adpcm is defined in audio_dialog.cpp.

int    g_useSound = 1;                  // 00665590 "UseSound"

#if !defined(ARC_RELEASE_LIMITED)
// Limited Edition plays its music from CD audio (audio_dialog.cpp), so
// it has no CAdpcm.
// The standard IMA ADPCM tables.
static int s_indexTable[16] =           // 00665594
{
    -1, -1, -1, -1, 2, 4, 6, 8,
    -1, -1, -1, -1, 2, 4, 6, 8
};

static int s_stepTable[89] =            // 006655D4
{
        7,     8,     9,    10,    11,    12,    13,    14,    16,    17,
       19,    21,    23,    25,    28,    31,    34,    37,    41,    45,
       50,    55,    60,    66,    73,    80,    88,    97,   107,   118,
      130,   143,   157,   173,   190,   209,   230,   253,   279,   307,
      337,   371,   408,   449,   494,   544,   598,   658,   724,   796,
      876,   963,  1060,  1166,  1282,  1411,  1552,  1707,  1878,  2066,
     2272,  2499,  2749,  3024,  3327,  3660,  4026,  4428,  4871,  5358,
     5894,  6484,  7132,  7845,  8630,  9493, 10442, 11487, 12635, 13899,
    15289, 16818, 18500, 20350, 22385, 24623, 27086, 29794, 32767
};

// g_hi, g_adpcmEvent and g_musicGeneration are defined above g_directSound.
static int    g_i;              // 00E023DC: decoder loop counter
static int    g_nibble;                 // 00E023D8: the last nibble

// The .adp file header.
struct AdpHeader
{
    int bits;
    int rate;
    int channels;
    int samples;
};

CAdpcm::CAdpcm()
{
    m_buffer = NULL;
}

CAdpcm::~CAdpcm()
{
#if !defined(ARC_FAMILY_2001)
    // In the 2001 family the destructor is empty apart from resetting the
    // vtable and destroying m_file, so it does not call Close.
    Close();
#endif
}

void CAdpcm::Close()
{
    if (m_buffer)
        Stop();
}

int CAdpcm::IsPlaying()
{
    DWORD status;

    if (m_buffer)
    {
        m_buffer->GetStatus(&status);
        if (status & DSBSTATUS_PLAYING)
            return 1;
    }
    return 0;
}

// The refill thread. Tops the buffer up every two seconds for
// as long as the generation it was started with is current. It is
// declared cdecl and returns with a plain ret, while CreateThread calls it
// as stdcall; the thread exits right after, so the unbalanced stack does
// no harm.
void __cdecl RefillThread(void* generation)
{
    int gen = (int)generation;

    while (gen == g_musicGeneration)
    {
        Sleep(2000);
        g_adpcm.Refill();
    }
}

// Start the stream with five seconds decoded ahead and start a
// refill thread for it.
void CAdpcm::Play(int loop)
{
    HANDLE thread;
    DWORD threadId;

    if (m_buffer)
    {
        if (IsPlaying())
            return;
        m_wrapBase = 0;
        m_lastPlay = 0;
        m_loop = loop;
        m_end = m_length;
        Decode(m_bytesPerSec * 5);
        m_buffer->SetCurrentPosition(0);
        m_buffer->Play(0, 0, DSBPLAY_LOOPING);
        g_musicGeneration++;
        thread = CreateThread(NULL, 0, (LPTHREAD_START_ROUTINE)RefillThread,
                              (void*)g_musicGeneration, 0, &threadId);
        SetThreadPriority(thread, THREAD_PRIORITY_LOWEST);
    }
}

// No callers.
void CAdpcm::SetVolume(int volume)
{
    if (m_buffer)
        m_buffer->SetVolume(volume);
}

// Open music/<name> and create a buffer for it. The second
// argument is not used. Returns 0 also when the same file is asked for
// again, but see below.
int CAdpcm::Load(const char* name, int unused)
{
    // The name of the file loaded last was meant to be remembered here, but
    // the buffer is an ordinary local that starts empty on every call, so
    // the test below never matches. Harmless: PlayMusic already
    // skips the same track.
    char last[256] = "";
    AdpHeader header;

    SetCurrentDir("data\\music\\");
    if (strcmp(last, name) == 0)
        return 0;
    strcpy(last, name);
    Stop();
    if (!m_file.Open(name, 0))
    {
        ShowError((std::string("Wave :: Cannot find File : ") + std::string(name)).c_str());
        return 1;
    }
    m_file.Read(&header, sizeof(header));
    ResetDecoder();
    m_bytesPerSec = header.rate * header.bits / 8 * header.channels;
    m_bufferSize = m_bytesPerSec * 5;
    m_created = CreateBuffer(header.bits, header.channels, header.rate,
                             m_bufferSize, 0);
    m_length = header.samples * 2;
    m_write = 0;
    m_loopStart = 0;
    m_channels = header.channels;
    return 0;
}

// Stop the stream and drop the buffer. The buffer is released
// until its reference count reaches 0 (CreateBuffer took an extra one).
void CAdpcm::Stop()
{
#if !defined(ARC_FAMILY_2001)
    DWORD n;
    DWORD refs;
#endif

    WaitForSingleObject(g_adpcmEvent, INFINITE);
    if (m_buffer)
    {
        m_buffer->Stop();
#if defined(ARC_FAMILY_2001)
        // The 2001 family releases the buffer once, with no loop over the
        // remaining reference count.
        m_buffer->Release();
#else
        refs = m_buffer->Release();
        for (n = 0; n < refs; n++)
            m_buffer->Release();
#endif
        m_buffer = NULL;
        g_musicGeneration++;
        m_file.Close();
    }
    SetEvent(g_adpcmEvent);
}

// Keep about three seconds decoded ahead of the play cursor.
// Called by the refill thread and on every idle pass of the message pump.
void CAdpcm::Refill()
{
    DWORD playCursor;
    DWORD wcur;
    int current;
    int margin;
    int untilEnd;
    int len;
    int gap;

    if (!g_adpcmEvent)
        g_adpcmEvent = CreateEventA(NULL, FALSE, TRUE, "ADPCM");
    WaitForSingleObject(g_adpcmEvent, INFINITE);
    if (IsPlaying())
    {
        m_buffer->GetCurrentPosition(&playCursor, &wcur);
        current = playCursor;
        if (m_wrapBase + current < m_lastPlay)
            m_wrapBase += m_bufferSize;
        // Only reachable without the loop flag. Stop waits for the event
        // this function still holds, so it would never return (latent).
        if (m_wrapBase >= m_end)
            Stop();
        m_lastPlay = m_wrapBase + current;
        margin = (m_write - m_lastPlay) / m_bytesPerSec;
        if (margin < 3)
        {
            if (m_write >= m_end && m_loop)
            {
                ResetDecoder();
                m_file.Seek(0x10, 0);
                m_loopStart = m_write;
                m_end = m_loopStart + m_length;
            }
            if (m_write >= m_end)
            {
                // Latent (non-looping only): this exit skips SetEvent.
                gap = (3 - margin) * m_bytesPerSec;
                WriteSilence(gap);
                m_write += gap;
                return;
            }
            untilEnd = m_end - m_write;
            len = (3 - margin >= 2 ? 2 : 1) * m_bytesPerSec;
            Decode(untilEnd > len ? len : untilEnd);
        }
    }
    SetEvent(g_adpcmEvent);
}

// Write silence at the write cursor. Latent (non-looping only):
// the buffer is locked and never unlocked.
void CAdpcm::WriteSilence(int bytes)
{
    void* data1;
    void* data2;
    DWORD size1;
    DWORD size2;
    DWORD pos;

    pos = m_write % m_bufferSize;
    m_buffer->Lock(pos, bytes, &data1, &size1, &data2, &size2, 0);
    if (size1)
        memset(data1, 0, size1);
    if (size2)
        memset(data2, 0, size2);
    m_write += bytes;
}

// Decode the next bytes of the file into the ring buffer.
void CAdpcm::Decode(int bytes)
{
    void* data1;
    void* data2;
    DWORD size1;
    DWORD size2;
    DWORD pos;

    pos = m_write % m_bufferSize;
    m_buffer->Lock(pos, bytes, &data1, &size1, &data2, &size2, 0);
    if (size1)
        DecodeIma((short*)data1, size1, m_state, m_channels, &m_file);
    if (size2)
        DecodeIma((short*)data2, size2, m_state, m_channels, &m_file);
    m_write += bytes;
    m_buffer->Unlock(data1, size1, data2, size2);
}

// A streaming 16-bit PCM buffer. The extra AddRef is what Stop
// releases in its loop.
int CAdpcm::CreateBuffer(int bits, int channels, int rate, int size, int unused)
{
    PCMWAVEFORMAT format;
    DSBUFFERDESC desc;

    memset(&format, 0, sizeof(format));
    format.wBitsPerSample = bits;
    format.wf.wFormatTag = WAVE_FORMAT_PCM;
    format.wf.nChannels = channels;
    format.wf.nSamplesPerSec = rate;
    format.wf.nBlockAlign = format.wf.nChannels * format.wBitsPerSample / 8;
    format.wf.nAvgBytesPerSec = format.wf.nSamplesPerSec * format.wf.nBlockAlign;
    memset(&desc, 0, sizeof(desc));
    desc.dwSize = sizeof(desc);
    desc.dwFlags = DSBCAPS_GETCURRENTPOSITION2 | DSBCAPS_CTRLVOLUME;
    desc.dwBufferBytes = size;
    desc.lpwfxFormat = (LPWAVEFORMATEX)&format;
    if (g_directSound)
    {
        if (g_directSound->CreateSoundBuffer(&desc, &m_buffer, NULL) == DS_OK)
            m_buffer->AddRef();
    }
    return 1;
}

void CAdpcm::ResetDecoder()
{
    m_state[1].pred = 0;
    m_state[0].pred = 0;
    m_state[1].index = 0;
    m_state[0].index = 0;
}

// Decode bytes / 2 samples, low nibble first. With two channels
// the samples alternate between the two decoder states. Returns the last
// nibble. The byte that holds the pending high nibble is a local, so when
// a call ends between the two nibbles of a byte, the next call reads the
// high nibble from an uninitialised local (latent; the lengths are always
// even in practice).
int CAdpcm::DecodeIma(short* out, int bytes, AdpcmChannel* states,
                      int channelMask, CDataFile* file)
{
    AdpcmChannel* st;
    BYTE data;

    for (g_i = 0; g_i < bytes; g_i += 2, g_hi = !g_hi, out++)
    {
        st = &states[(g_i & channelMask) != 0];
        if (!g_hi)
        {
            file->Read(&data, 1);
            g_nibble = data & 0xf;
        }
        else
            g_nibble = (data >> 4) & 0xf;
        if (g_nibble & 8)
        {
            st->pred -= (s_stepTable[st->index] * ((g_nibble & 7) * 2 + 1)) >> 3;
            if (st->pred < -32768)
            {
                st->pred = -32768;
                *out = (short)0x8000;
            }
            else
                *out = (short)st->pred;
        }
        else
        {
            st->pred += (s_stepTable[st->index] * ((g_nibble & 7) * 2 + 1)) >> 3;
            if (st->pred > 32767)
            {
                st->pred = 32767;
                *out = 32767;
            }
            else
                *out = (short)st->pred;
        }
        st->index += s_indexTable[g_nibble];
        if ((unsigned)st->index > 88)
            st->index = st->index < 0 ? 0 : 88;
    }
    return g_nibble;
}

#endif // !ARC_RELEASE_LIMITED
