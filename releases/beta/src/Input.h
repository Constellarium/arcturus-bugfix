// Input.h - the trial's input devices: CController and CKeyPad, the
// controller list and the DirectInput mouse (0042EEB0 (trial 0042E6F0)-0042F960 (trial 0042F190)).
//
// Same design as the later game's TU 20 (src/ArcExe/input.cpp); the trial
// has no CJoyPad and no input recorder, and its mouse clamps to the size
// of the current frame's display. Placeholder names are marked.

#ifndef TRIAL_INPUT_H
#define TRIAL_INPUT_H

#include <windows.h>
#include <mmsystem.h>
#include <map>
#include <vector>
#include <dinput.h>

// The ten logical buttons (placeholder names, same order as the DVD).
enum
{
    BUTTON_UP = 0, BUTTON_LEFT, BUTTON_RIGHT, BUTTON_DOWN,
    BUTTON_ACTION0, BUTTON_ACTION1,
    BUTTON_TURN_CCW, BUTTON_TURN_CW,
    BUTTON_ZOOM_OUT, BUTTON_ZOOM_IN
};

// Edge states GetButton returns (placeholder names).
enum
{
    KEY_UP = 0, KEY_PRESSED = 1, KEY_HELD = 2, KEY_RELEASED = 3,
    KEY_DOUBLE = 4              // pressed again within m_doubleTime frames
};

struct CInputRecord             // 44 bytes; copied by Load/Save (slots 1, 3)
{
    int direction;
    int button[10];
};

class CController
{
public:
    CController();                          // 0042EEB0 (trial 0042E6F0)
    virtual ~CController() {}               // trial 0042E710 (scalar deleting)
    virtual void Load(CInputRecord* rec);   // slot 1, 0042EF20 (trial 0042E750)
    virtual void Poll() {}                  // slot 2, trial 00402CC0 (empty)
    virtual void Save(CInputRecord* rec);   // slot 3, 0042EF50 (trial 0042E780)

    void Clear();                           // 0042EF00 (trial 0042E730)
    void Update();                          // 0042EF80 (trial 0042E7B0)

    int GetButton(int n) { return m_button[n]; }       // 00461050 (trial 00459890)
    void Consume(int n) { m_button[n] = KEY_HELD; }   // 00461040 (trial 00459880) so that a later test of the same press fails
    int GetDirection() { return m_direction; }

    int m_direction;                // +0x04 0 none, 1 up, 2 up-right ... 8 up-left
    int m_button[10];               // +0x08 edge state of each button
    int m_raw[10];                  // +0x30 down this frame
    int m_last[10];                 // +0x58 m_raw of the last frame
    int m_timer[10];                // +0x80 double-press countdown
    int m_doubleTime;               // +0xA8 15 frames
};

// The keyboard: m_keys maps a button (0-9) to a virtual-key code.
class CKeyPad : public CController
{
public:
    CKeyPad();                      // 0042F080 (trial 0042E8B0)
    virtual ~CKeyPad();             // 0042F160 (trial 0042E990) (scalar deleting), body 0042F180 (trial 0042E9B0)
    virtual void Poll();            // slot 2, trial 0042EA50
    void Bind(int button, int vk);  // 0042F2A0 (trial 0042EAD0)

    std::map<int, int> m_keys;      // +0xAC, 0x10 bytes
};

// The DirectInput mouse at 004AD0B8, 0x2C bytes. Unlike the later game's
// it has no wheel.
class CMouse
{
public:
    CMouse() { m_device = 0; }                  // inline
    void Create();                              // 0042F670 (trial 0042EEA0)
    void Release();                             // 0042F790 (trial 0042EFC0)
    void Poll();                                // 0042F7D0 (trial 0042F000)
    void Reset();                               // 0042F920 (trial 0042F150)
    int  GetX() { return m_x; }                 // trial 004507C0 (as in the later game)
    int  GetY() { return m_y; }                 // trial 004507D0
    int  GetLeftEdge() { return m_edge[0]; }    // 00461080 (trial 004598A0)
    int  GetRightEdge() { return m_edge[1]; }   // 00461090 (trial 004598B0)

    IDirectInputA*       m_di;                  // +0x00
    IDirectInputDeviceA* m_device;              // +0x04 the system mouse
    HANDLE               m_event;               // +0x08 never waited on
    int  m_dx;                                  // +0x0C last X movement read
    int  m_dy;                                  // +0x10 last Y movement read
    int  m_x;                                   // +0x14 cursor position
    int  m_y;                                   // +0x18
    int  m_down[2];                             // +0x1C left, right: 1 = down
    int  m_edge[2];                             // +0x24 left, right edge state
};

// The list of controllers, 0x6C bytes, at 004AD0E8.
class CControllerList
{
public:
    CControllerList();                          // 0042F2E0 (trial 0042EB10)
    ~CControllerList();                         // 0042F300 (trial 0042EB30)
    void DeleteAll();                           // 0042F360 (trial 0042EB90)
    void Update();                              // 0042F3C0 (trial 0042EBF0), once per frame
    CController* AddKeyPad();                   // 0042F430 (trial 0042EC60) (placeholder name)

    int           m_mode;                       // +0x00 0 live, 1 record, 2 play
    int           m_frame;                      // +0x04
    CInputRecord* m_buffer;                     // +0x08
    char          m_name[0x50];                 // +0x0C
    std::vector<CController*> m_list;           // +0x5C
};

extern CControllerList g_pads;                  // 004AD0E8
extern CMouse g_mouse;                          // 004AD0B8
extern CController* g_keyPad;                   // 0057128C the keyboard controller in use

// 0042F960 (trial 0042F190): acquire (1) or unacquire (0) the mouse; 1 if there is none.
int SetInputActive(int active);

// As in the later game (src/ArcExe/Input.h): the high byte. CKeyPad::Poll
// 0042EA9A has xor edx,edx / mov dl,ah (VC98 HIBYTE), then the 0/1 of the if.
inline int IsKeyDown(int vk)
{
    return HIBYTE(GetAsyncKeyState(vk));
}

#endif
