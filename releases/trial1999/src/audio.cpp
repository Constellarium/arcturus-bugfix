// audio.cpp - DirectSound start-up and the buffer wrapper CSoundBuffer
// (00433870-00433A8F). The trial uses DirectSound directly; the Korean
// Beta replaces this file with FMOD calls.
//
// ReleaseDirectSound has the same bytes as the function of the same name
// in src/ArcExe/audio.cpp (an exact match against the Jewel build).

#include "Common.h"
#include "audio.h"
#include "window.h"

LPDIRECTSOUND g_directSound;            // 0056F8B4

bool InitDirectSound()
{
    // DirectSoundCreate is imported by ordinal 1 in dsound.dll.
    if (DirectSoundCreate(NULL, &g_directSound, NULL) == DS_OK)
    {
        if (g_directSound->SetCooperativeLevel(g_hWnd, DSSCL_NORMAL) == DS_OK)
            return true;
    }
    ErrorBox("ERROR::SoundInit");
    ReleaseDirectSound();
    return false;
}

void ReleaseDirectSound()
{
    if (g_directSound)
    {
        g_directSound->Release();
        g_directSound = NULL;
    }
}

bool CSoundBuffer::Create(DWORD bytes, const void* data, const WAVEFORMATEX* format)
{
    DSBUFFERDESC desc;
    memset(&desc, 0, sizeof(desc));
    desc.dwSize = sizeof(DSBUFFERDESC);                 // 0x24
    desc.dwFlags = DSBCAPS_STATIC | DSBCAPS_CTRL3D;     // 0x12
    desc.dwBufferBytes = bytes;
    desc.lpwfxFormat = (LPWAVEFORMATEX)format;

    LPVOID part1, part2;
    DWORD size1, size2;
    HRESULT hr = g_directSound->CreateSoundBuffer(&desc, &m_buffer, NULL);
    if (hr == DS_OK)
    {
        hr = m_buffer->Lock(0, bytes, &part1, &size1, &part2, &size2, 0);
        if (hr == DS_OK)
        {
            memcpy(part1, data, size1);
            if (size2 != 0)
                memcpy(part2, (const BYTE*)data + size1, size2);
            hr = m_buffer->Unlock(part1, size1, part2, size2);
            if (hr == DS_OK)
                return true;
        }
    }
    char message[0x100];
    wsprintf(message, "Direct Sound Buffer Creation Failed (%08lx)\n", hr);
    MessageBox(g_hWnd, message, "ERROR", 0);
    return false;
}

void CSoundBuffer::Release()
{
    if (m_buffer)
    {
        m_buffer->Release();
        m_buffer = NULL;
    }
}

void CSoundBuffer::Play()
{
    m_buffer->SetCurrentPosition(0);
    m_buffer->Play(0, 0, 0);
}

void CSoundBuffer::Stop()
{
    m_buffer->Stop();
    m_buffer->SetCurrentPosition(0);
}
