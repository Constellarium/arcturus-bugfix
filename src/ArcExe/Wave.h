// Wave.h - CWave, the .wav sound effect resource, and the voice set that
// plays it.

#ifndef ARC_WAVE_H
#define ARC_WAVE_H

#include "Common.h"
#include "Res.h"
#include <dsound.h>

// A voice set holds up to five DirectSound buffers for one sound, so the
// same effect can play five times at once. Slot 0 holds the sound data;
// the others are duplicated from it on demand.
class CVoiceSet                         // 0x14 bytes
{
public:
    CVoiceSet();                        // 0046419B: zero the five slots
    // Share the data of an existing buffer. No callers.
    CVoiceSet(IDirectSoundBuffer* source);
    ~CVoiceSet();                       // 00464225: Release()

    // Create slot 0 and copy the sample data into it.
    // Returns 0 (after an error message) when DirectSound refuses.
    int  Create(int size, void* data, void* format);
    void Release();                     // 004643D9: release all five
    void Play(int flags);               // 00464431: play on a free slot
    void PlayLooped();                  // 0046450E: Play(DSBPLAY_LOOPING)
    void StopAll();                     // 00464523: stop and rewind all

    IDirectSoundBuffer* m_buffers[5];
};

// Registered for the extension "wav" in the folder "wav\".
class CWave : public CRes
{
    DECLARE_RESOURCE(CWave)

public:
    CWave();                            // 004669E8
    virtual ~CWave();                   // 00466A25

    virtual bool Load(const char* name);    // 00466AE7
    virtual void Unload();                  // 00466A76

    // Read and check the RIFF file, then build the voice set.
    bool LoadFile(const char* name);

    // Play the sound once.
    void Play()
    {
        if (m_voices)
            m_voices->Play(0);
    }
    // Start and position the sound (CSoundSource, message 1). Both are
    // empty in this build, so nothing plays.
    void Start(float volume, int flags) {}
    void SetPosition(float x, float y, float z) {}
    // Stop every copy that is playing.
    void Stop()
    {
        if (m_voices)
        {
            m_voices->StopAll();
            m_playing = 0;
        }
    }

    CVoiceSet* m_voices;    // +0x10
    int        m_playing;   // +0x14 cleared by Stop; nothing sets it
    int        m_18;        // +0x18 set to 0 only; meaning unknown
};

// "UseSound" from the setup. With 0 no sound effect plays.
extern int g_useSound;

// The DirectSound object for the main window.
int  InitDirectSound();                 // 004640DB: 0 on failure
void ReleaseDirectSound();              // 00464172

// Play a sound effect by file name ("door.wav"). The game's one entry
// point for sound effects. Not named PlaySound, which is a Win32 macro.
void __fastcall PlayWave(const char* name);

#endif // ARC_WAVE_H
