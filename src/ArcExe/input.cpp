// input.cpp - the input devices.
//
// The input devices: the controller classes (CController, CKeyPad,
// CJoyPad), the controller list with its input recorder, and the
// DirectInput mouse.
//


#include "Common.h"
#include <stdio.h>
#include <string.h>
#include <windows.h>
#include <mmsystem.h>
#include <dinput.h>
#include "App.h"
#include "RC.h"
#include "Controller.h"
#include "ArcturusFrame.h"
#include "Input.h"

// The DirectInput buffer size: 16 events.
static DIPROPDWORD s_bufferSize =
{
    { sizeof(DIPROPDWORD), sizeof(DIPROPHEADER), 0, DIPH_DEVICE },
    16
};

// Declared in reverse of the original's .bss order (precompiled-header layout).
CControllerList g_pads;          // 006BA5F8
CController*    g_keyPad;               // 006BA5F0 the keyboard pad

// ---------------------------------------------------------------------
// CController

CController::CController()
{
    Clear();
    m_doubleTime = 15;
}

void CController::Clear()
{
    m_direction = 0;
    for (int i = 0; i < 10; i++)
    {
        m_button[i] = 0;
        m_raw[i] = 0;
        m_last[i] = 0;
        m_timer[i] = 0;
    }
}

// Playback: take the direction and the edge states from the record.
void CController::Load(CInputRecord* rec)
{
    m_direction = rec->direction;
    for (int i = 0; i < 10; i++)
        m_button[i] = rec->button[i];
}

// Recording: the same fields the other way.
void CController::Save(CInputRecord* rec)
{
    rec->direction = m_direction;
    for (int i = 0; i < 10; i++)
        rec->button[i] = m_button[i];
}

// Called by every Poll after it has filled m_raw. The direction is a
// number pad layout turned on its side: 1 up, 2 up-right, 3 right ...
// 8 up-left, 0 none. Up wins over down, left over right.
void CController::Update()
{
    if (m_raw[BUTTON_UP])
    {
        if (m_raw[BUTTON_LEFT])
            m_direction = 8;
        else if (m_raw[BUTTON_RIGHT])
            m_direction = 2;
        else
            m_direction = 1;
    }
    else if (m_raw[BUTTON_DOWN])
    {
        if (m_raw[BUTTON_LEFT])
            m_direction = 6;
        else if (m_raw[BUTTON_RIGHT])
            m_direction = 4;
        else
            m_direction = 5;
    }
    else
    {
        if (m_raw[BUTTON_LEFT])
            m_direction = 7;
        else if (m_raw[BUTTON_RIGHT])
            m_direction = 3;
        else
            m_direction = 0;
    }

    int i;
    for (i = 0; i < 10; i++)
    {
        if (m_raw[i] == 0)
        {
            if (m_last[i] == 0)
                m_button[i] = KEY_IDLE;
            else
                m_button[i] = KEY_RELEASED;
        }
        else
        {
            if (m_last[i] == 0)
            {
                // A press while the timer of the last press still runs
                // is a double press; otherwise start the timer.
                if (m_timer[i] != 0)
                    m_button[i] = KEY_DOUBLE;
                else
                {
                    m_button[i] = KEY_PRESSED;
                    m_timer[i] = m_doubleTime;
                }
            }
            else
                m_button[i] = KEY_HELD;
        }
    }

    for (i = 0; i < 10; i++)
    {
        m_last[i] = m_raw[i];
        if (m_timer[i] != 0)
            m_timer[i] = m_timer[i] - 1;
    }
}

// ---------------------------------------------------------------------
// CKeyPad

CKeyPad::CKeyPad()
{
}

CKeyPad::~CKeyPad()
{
}

void CKeyPad::Poll()
{
    for (int i = 0; i < 10; i++)
    {
        if (IsKeyDown(m_keys[i]))
            m_raw[i] = 1;
        else
            m_raw[i] = 0;
    }
    Update();
}

void CKeyPad::Bind(int button, int vk)
{
    m_keys[button] = vk;
}

int CKeyPad::GetBinding(int button)
{
    return m_keys[button];
}

// ---------------------------------------------------------------------
// CJoyPad

CJoyPad::CJoyPad()
{
    m_joyId = 0;
    m_info.dwSize = sizeof(JOYINFOEX);
    m_info.dwFlags = JOY_RETURNALL;
}

CJoyPad::~CJoyPad()
{
}

// An axis below a quarter or above three quarters of its range counts
// as a direction. The result of joyGetPosEx is not checked.
void CJoyPad::Poll()
{
    joyGetPosEx(m_joyId, &m_info);

    if (m_info.dwYpos < 0x4000)
        m_raw[BUTTON_UP] = 1;
    else
        m_raw[BUTTON_UP] = 0;
    if (m_info.dwXpos < 0x4000)
        m_raw[BUTTON_LEFT] = 1;
    else
        m_raw[BUTTON_LEFT] = 0;
    if (m_info.dwYpos > 0xC000)
        m_raw[BUTTON_DOWN] = 1;
    else
        m_raw[BUTTON_DOWN] = 0;
    if (m_info.dwXpos > 0xC000)
        m_raw[BUTTON_RIGHT] = 1;
    else
        m_raw[BUTTON_RIGHT] = 0;

    for (int i = 0; i < 6; i++)
    {
        // BUG-INPUT-001: the game-pad button mask uses i + 1 instead of 1 << i.
        if (m_info.dwButtons & (1 << i))
            m_raw[BUTTON_ACTION0 + i] = 1;
        else
            m_raw[BUTTON_ACTION0 + i] = 0;
    }
    Update();
}

void CJoyPad::SetJoyId(int id)
{
    m_joyId = id;
}

// ---------------------------------------------------------------------
// CControllerList

CControllerList::CControllerList()
{
    m_buffer = 0;
}

CControllerList::~CControllerList()
{
    DeleteAll();
}

void CControllerList::DeleteAll()
{
    std::vector<CController*>::iterator iter = m_list.begin();
    while (iter != m_list.end())
    {
        delete *iter;
#if !defined(ARC_FAMILY_2001)
        // The 2001 family does not store NULL after the delete.
        *iter = 0;
#endif
        iter++;
    }
    m_list.erase(m_list.begin(), m_list.end());
}

// Once per frame: each device either polls or replays a record, and in
// record mode stores its result.
void CControllerList::Update()
{
    std::vector<CController*>::iterator iter = m_list.begin();
    while (iter != m_list.end())
    {
        // Bug: m_frame is never compared with the size of the
        // buffer (10,000 records when recording, the file's count when
        // playing back). Kept as shipped.
        if (m_mode == 2)
            (*iter)->Load(&m_buffer[m_frame]);
        else
            (*iter)->Poll();
        if (m_mode == 1)
            (*iter)->Save(&m_buffer[m_frame]);
        iter++;
        // Bug: the frame advances once per device, not once
        // per call. Kept as shipped.
        m_frame++;
    }
}

CController* CControllerList::AddKeyPad()
{
    CKeyPad* pad = new CKeyPad;
    m_list.push_back(pad);
    return pad;
}

CController* CControllerList::AddJoyPad()
{
    CJoyPad* pad = new CJoyPad;
    m_list.push_back(pad);
    return pad;
}

// Bug (all three file functions): the name is copied without
// a length check, an earlier buffer is not freed, and fopen is not
// checked. Kept as shipped.
void CControllerList::StartRecord(const char* name)
{
    strcpy(m_name, name);
    m_buffer = new CInputRecord[10000];
    m_mode = 1;
    m_frame = 0;
}

void CControllerList::LoadRecording(const char* name)
{
    if (m_mode == 2)
    {
        delete m_buffer;
        m_buffer = 0;
    }
    FILE* file = fopen(name, "rb");
    fread(&m_frame, 1, sizeof(m_frame), file);
    m_buffer = new CInputRecord[m_frame];
    fread(m_buffer, m_frame, sizeof(CInputRecord), file);
    fclose(file);
    m_mode = 2;
    m_frame = 0;
}

void CControllerList::StopRecord()
{
    if (m_mode == 0)
        return;
    if (m_mode == 1)
    {
        FILE* file = fopen(m_name, "wb");
        fwrite(&m_frame, 1, sizeof(m_frame), file);
        fwrite(m_buffer, m_frame, sizeof(CInputRecord), file);
        fclose(file);
    }
    if (m_buffer != 0)
    {
        delete m_buffer;
        m_buffer = 0;
    }
    m_frame = 0;
    m_mode = 0;
}

// ---------------------------------------------------------------------
// CMouse

CMouse g_mouse;                         // 006BA5C0

void CMouse::Create()
{
    HRESULT hr;

    hr = DirectInputCreate(g_hInstance, DIRECTINPUT_VERSION, &m_di, NULL);
    if (FAILED(hr))
    {
        // Bug: the error is shown, but m_device stays 0 and
        // Poll calls through it. Kept as shipped.
        ShowError("DirectInput not available");
        return;
    }
    hr = m_di->CreateDevice(GUID_SysMouse, &m_device, NULL);
    if (FAILED(hr))
    {
        ShowError("ErrorMsg :: CreateDevice(SysMouse)");
        return;
    }
    hr = m_device->SetDataFormat(&c_dfDIMouse);
    hr = m_device->SetCooperativeLevel(g_hWnd,
                                       DISCL_EXCLUSIVE | DISCL_FOREGROUND);
    if (FAILED(hr))
    {
        ShowError("ErrorMsg :: SetCooperativeLevel(SysMouse)");
        return;
    }
    m_event = CreateEvent(NULL, FALSE, FALSE, NULL);
    if (m_event == NULL)
    {
        ShowError("CreateEvent");
        return;
    }
    hr = m_device->SetEventNotification(m_event);
    if (FAILED(hr))
    {
        ShowError("SetEventNotification(SysMouse)");
        return;
    }
    hr = m_device->SetProperty(DIPROP_BUFFERSIZE, &s_bufferSize.diph);
    if (FAILED(hr))
    {
        ShowError("ErrorMsg :: Set buffer size(SysMouse)");
        return;
    }
    hr = m_device->Acquire();

    m_x = 320;
    m_y = 240;
    m_down[0] = 0;
    m_down[1] = 0;
    m_edge[0] = 0;
    m_edge[1] = 0;
}

// Called at exit. The event handle is not closed.
void CMouse::Release()
{
    if (m_di)
    {
        if (m_device)
        {
            m_device->Unacquire();
            m_device->Release();
            m_device = 0;
        }
        m_di->Release();
        m_di = 0;
    }
}

void CMouse::Poll()
{
    // BUG-INPUT-006: skip polling if mouse initialization failed and left m_device null.
    if (!m_device)
        return;

    int finished = 0;
    int press[2];
    HRESULT hr;
    CArcturusFrame* frame;
    int i;
    DWORD num;
    DIDEVICEOBJECTDATA event;

    press[0] = m_down[0];
    press[1] = m_down[1];
    m_dx = 0;
    m_dy = 0;
    m_wheel = 0;

    // Read one event at a time; stop at the first button event, so a
    // press and a release are never seen in the same frame.
    while (!finished)
    {
        num = 1;
        hr = m_device->GetDeviceData(sizeof(DIDEVICEOBJECTDATA), &event,
                                     &num, 0);
        if (hr == DIERR_INPUTLOST)
            break;
        if (FAILED(hr) || num == 0)
            break;
        switch (event.dwOfs)
        {
        case DIMOFS_X:
            m_x += event.dwData;
            m_dx = event.dwData;
            break;
        case DIMOFS_Y:
            m_y += event.dwData;
            m_dy = event.dwData;
            break;
        case DIMOFS_Z:
            m_wheel = event.dwData;
            break;
        case DIMOFS_BUTTON0:
            finished = 1;
            if (event.dwData & 0x80)
                press[0] = 1;
            else
                press[0] = 0;
            break;
        case DIMOFS_BUTTON1:
            finished = 1;
            if (event.dwData & 0x80)
                press[1] = 1;
            else
                press[1] = 0;
            break;
        }
    }

    // Keep the cursor on the back buffer of the running frame.
    frame = g_gameFrame;
    if (m_x < 0)
        m_x = 0;
    if (m_y < 0)
        m_y = 0;
    if (m_x >= frame->GetRC()->m_width)
        m_x = frame->GetRC()->m_width - 1;
    if (m_y >= frame->GetRC()->m_height)
        m_y = frame->GetRC()->m_height - 1;

    for (i = 0; i < 2; i++)
    {
        if (press[i] == 0)
        {
            if (m_down[i] == 0)
                m_edge[i] = KEY_IDLE;
            else
                m_edge[i] = KEY_RELEASED;
        }
        else
        {
            if (m_down[i] == 0)
                m_edge[i] = KEY_PRESSED;
            else
                m_edge[i] = KEY_HELD;
        }
    }
    m_down[0] = press[0];
    m_down[1] = press[1];
}

// Centre the cursor and forget all buttons and movement (on every game
// state change).
void CMouse::Reset()
{
    CArcturusFrame* frame = g_gameFrame;
    m_x = frame->GetRC()->m_width / 2;
    m_y = frame->GetRC()->m_height / 2;
    m_down[0] = 0;
    m_down[1] = 0;
    m_edge[0] = 0;
    m_edge[1] = 0;
    m_dx = 0;
    m_dy = 0;
    m_wheel = 0;
}

// The window procedure calls this when the window is activated or
// deactivated, and on WM_KEYDOWN. Returns 1 when there is no device.
int __fastcall AcquireMouse(int acquire)
{
    if (g_mouse.m_device == 0)
        return 1;
    if (acquire)
        g_mouse.m_device->Acquire();
    else
        g_mouse.m_device->Unacquire();
    return 0;
}
