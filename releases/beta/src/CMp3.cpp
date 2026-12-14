// CMp3.cpp - CMp3, the .mp3 resource (Korean Beta, 0042A810-0042AC1F).
// Same shape as CWave (wave.cpp) without the 3D part; music goes through it
// (the "mp3\%d.mp3" tracks).

#include "Common.h"
#include "FileStream.h"
#include "CMp3.h"
#include "audio.h"

IMPLEMENT_RESOURCE(CMp3, "mp3")         // init 0042A810, registrar 0042A890

// 0042AA30 (Create calls it, so it is not inline)
CMp3::CMp3()
{
    m_size = 0;
    m_data = NULL;
    m_sample = NULL;
    m_channel = -1;
}

// 0042AAA0
bool CMp3::Load(const char* name)
{
    if (g_soundOn)
    {
        CFileStream stream;
        Unload();
        stream.Open(name, 0);
        m_size = stream.GetSize();
        m_data = operator new(m_size);
        stream.Read(m_data, m_size);
        stream.Close();
    }
    return true;
}

// 0042AB40
void CMp3::Unload()
{
    if (g_soundOn)
    {
        if (m_sample != NULL)
        {
            FSOUND_Sample_Free(m_sample);
            m_sample = NULL;
        }
        if (m_data != NULL)
        {
            delete m_data;
            m_data = NULL;
        }
    }
}

// 0042AB80
void CMp3::Play(int loop)
{
    if (g_soundOn)
    {
        if (m_sample == NULL)
            m_sample = FSOUND_Sample_LoadMpegMemory(FSOUND_FREE, m_data, FSOUND_2D, m_size);
        if (loop)
            FSOUND_Sample_SetLoopMode(m_sample, FSOUND_LOOP_NORMAL);
        else
            FSOUND_Sample_SetLoopMode(m_sample, FSOUND_LOOP_OFF);
        FSOUND_Sample_SetMinMaxDistance(m_sample, 1000.0f, 1000.0f);
        m_channel = FSOUND_PlaySound(FSOUND_FREE, m_sample);
    }
}

// 0042ABF0
void CMp3::Stop()
{
    if (g_soundOn && m_channel != -1)
    {
        FSOUND_StopSound(m_channel);
        m_channel = -1;
    }
}
