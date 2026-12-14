// Controller.h - CController, the input state of the keyboard, a
// recorded playback, or the game pad.

#ifndef ARC_CONTROLLER_H
#define ARC_CONTROLLER_H

#include <windows.h>
#include <mmsystem.h>
#include <map>

// The ten logical buttons.
enum
{
    BUTTON_UP = 0, BUTTON_LEFT, BUTTON_RIGHT, BUTTON_DOWN,
    BUTTON_ACTION0, BUTTON_ACTION1,
    BUTTON_TURN_CCW,        // 6
    BUTTON_TURN_CW,         // 7
    BUTTON_ZOOM_OUT,        // 8
    BUTTON_ZOOM_IN          // 9
};

// Edge states that GetButton returns.
enum
{
    KEY_IDLE       = 0,
    KEY_PRESSED  = 1,       // went down this frame
    KEY_HELD     = 2,
    KEY_RELEASED = 3,
    KEY_DOUBLE   = 4        // pressed again within the double-press time
};

// One frame of a recording: the direction and the edge states, as
// copied by slots 1 and 3.
struct CInputRecord
{
    int direction;
    int button[10];
};

class CController
{
public:
    CController();                  // 00436E9F
    virtual ~CController() {}       // 00437EC0 (inline, a COMDAT)

    virtual void Load(CInputRecord* rec);   // slot 1, 00436F37: playback
    virtual void Poll() {}                  // slot 2, empty in the base
    virtual void Save(CInputRecord* rec);   // slot 3, 00436F81: recording

    void Clear();                   // 00436ECB
    void Update();                  // 00436FCB: direction and edge states
                                    // from the raw states

#ifdef ARC_FAMILY_2001
    // The 2001 family defines Consume before GetButton, matching the
    // order those functions are emitted in.
    void Consume(int n) { m_button[n] = KEY_HELD; }
    int GetButton(int n) { return m_button[n]; }
    int GetDirection() { return m_direction; }
#else
    int GetButton(int n) { return m_button[n]; }
    // Inline COMDAT, folded with other +0x04 getters.
    int GetDirection() { return m_direction; }
    // Mark a press as used, so it reads as held.
    void Consume(int n) { m_button[n] = KEY_HELD; }
#endif

    int m_direction;                // +0x04 0 none, 1 up ... 8 up-left
    int m_button[10];               // +0x08 edge state of each button
    int m_raw[10];                  // +0x30 down this frame (1) or not
    int m_last[10];                 // +0x58 m_raw of the last frame
    int m_timer[10];                // +0x80 double-press countdown
    int m_doubleTime;               // +0xA8 15 frames
};

// The keyboard: m_keys maps a button (0-9) to a virtual-key code.
class CKeyPad : public CController
{
public:
    CKeyPad();                      // 004371A3
    virtual ~CKeyPad();             // 00437207
    virtual void Poll();            // slot 2, 0043725E

    void Bind(int button, int vk);  // 004372C8
    int  GetBinding(int button);    // 004372EC

    std::map<int, int> m_keys;      // +0xAC
};

// A game pad read with joyGetPosEx. Never created.
class CJoyPad : public CController
{
public:
    CJoyPad();                      // 0043730D
    virtual ~CJoyPad();             // 00437353
    virtual void Poll();            // slot 2, 0043736F

    void SetJoyId(int id);          // 0043747E

    UINT      m_joyId;              // +0xAC
    JOYINFOEX m_info;               // +0xB0
};

// The keypad, created at start-up as a CKeyPad.
extern CController* g_keyPad;       // 006BA5F0

#endif // ARC_CONTROLLER_H
