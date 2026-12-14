// wave.cpp - CWave, the .wav resource (Korean Beta, 0042A330-0042A80F).
//
// The trial's CWave made a DirectSound static buffer as soon as it was
// loaded. The Beta keeps the file in memory and hands it to FMOD the first
// time it is played (FSOUND_Sample_LoadWavMemory), as a 2D sample or, from
// Play3d, a positioned one. Every call does nothing while sound is off
// (g_soundOn).

#include "Common.h"
#include "FileStream.h"
#include "ResPal.h"
#include "audio.h"

IMPLEMENT_RESOURCE(CWave, "wav")        // init 0042A330, registrar 0042A3E0

// 0042A580 (Create calls it, so it is not inline)
CWave::CWave()
{
    m_size = 0;
    m_data = NULL;
    m_sample = NULL;
    m_channel = -1;
    m_pos[0] = 0;
    m_pos[1] = 0;
    m_pos[2] = 0;
    m_vel[0] = 0;
    m_vel[1] = 0;
    m_vel[2] = 0;
}

// 0042A600
bool CWave::Load(const char* name)
{
    if (g_soundOn)
    {
        CFileStream stream;
        stream.Open(name, 0);
        m_size = stream.GetSize();
        m_data = operator new(m_size);
        stream.Read(m_data, m_size);
        stream.Close();
    }
    return true;
}

// 0042A6A0
void CWave::Play(int loop)
{
    if (g_soundOn)
    {
        if (m_sample == NULL)
            m_sample = FSOUND_Sample_LoadWavMemory(FSOUND_FREE, m_data, FSOUND_2D, m_size);
        if (loop)
            FSOUND_Sample_SetLoopMode(m_sample, FSOUND_LOOP_NORMAL);
        else
            FSOUND_Sample_SetLoopMode(m_sample, FSOUND_LOOP_OFF);
        FSOUND_Sample_SetMinMaxDistance(m_sample, 1000.0f, 1000.0f);
        m_channel = FSOUND_PlaySound(FSOUND_FREE, m_sample);
    }
}

// 0042A710: a hardware 3D sample when the driver reported 3D caps.
void CWave::Play3d(float minDistance, int loop)
{
    if (g_soundOn)
    {
        if (m_sample == NULL)
        {
            if (g_soundCaps)
                m_sample = FSOUND_Sample_LoadWavMemory(FSOUND_FREE, m_data, FSOUND_HW3D, m_size);
            else
                m_sample = FSOUND_Sample_LoadWavMemory(FSOUND_FREE, m_data, FSOUND_2D, m_size);
        }
        if (loop)
            FSOUND_Sample_SetLoopMode(m_sample, FSOUND_LOOP_NORMAL);
        else
            FSOUND_Sample_SetLoopMode(m_sample, FSOUND_LOOP_OFF);
        FSOUND_Sample_SetMinMaxDistance(m_sample, minDistance, 1000.0f);
        m_channel = FSOUND_3D_PlaySound(FSOUND_FREE, m_sample, m_pos, m_vel);
    }
}

// 0042A7A0
void CWave::Stop()
{
    if (g_soundOn && m_channel != -1)
        FSOUND_StopSound(m_channel);
}

// 0042A7C0
void CWave::SetPosition(float x, float y, float z)
{
    if (g_soundOn)
    {
        m_pos[0] = x;
        m_pos[1] = y;
        m_pos[2] = z;
        if (m_channel != -1)
            FSOUND_3D_SetAttributes(m_channel, m_pos, m_vel);
    }
}

// Not at its own address in retail: the linker kept the identical
// CMp3::Unload (0042AB40) for both.
void CWave::Unload()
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
