// input.cpp - the controller classes, the controller list and the
// DirectInput mouse (0042EEB0 (trial 0042E6F0)-0042F960 (trial 0042F190)).
//
// CController (all five functions), CControllerList (ctor, dtor,
// DeleteAll, Update) and CMouse::Release are exact matches against the
// Jewel /O2 build (src/ArcExe/input.cpp); the code below is the same.

#include "Common.h"
#include <dinput.h>
#include "Input.h"
#include "window.h"
#include "Frame3d.h"
#include "RC.h"

// The DirectInput buffer size: 16 events (0048EC58).
static DIPROPDWORD s_bufferSize =
{
    { sizeof(DIPROPDWORD), sizeof(DIPROPHEADER), 0, DIPH_DEVICE },
    16
};

CControllerList g_pads;                 // 004AD0E8
CMouse          g_mouse;                // 004AD0B8
CController*    g_keyPad;               // 0057128C the keyboard controller in use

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

void CController::Save(CInputRecord* rec)
{
    rec->direction = m_direction;
    for (int i = 0; i < 10; i++)
        rec->button[i] = m_button[i];
}

// Called by every Poll after it has filled m_raw. The direction is a
// number pad turned on its side: 1 up, 2 up-right, 3 right ... 8 up-left,
// 0 none. Up wins over down, left over right.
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
                m_button[i] = KEY_UP;
            else
                m_button[i] = KEY_RELEASED;
        }
        else
        {
            if (m_last[i] == 0)
            {
                // A press while the timer of the last press still runs is
                // a double press; otherwise start the timer.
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
        iter++;
    }
    m_list.erase(m_list.begin(), m_list.end());
}

// Once per frame: each device either polls or replays a record, and in
// record mode stores its result. Nothing in the trial sets m_mode, so
// this always polls.
void CControllerList::Update()
{
    std::vector<CController*>::iterator iter = m_list.begin();
    while (iter != m_list.end())
    {
        if (m_mode == 2)
            (*iter)->Load(&m_buffer[m_frame]);
        else
            (*iter)->Poll();
        if (m_mode == 1)
            (*iter)->Save(&m_buffer[m_frame]);
        iter++;
        m_frame++;
    }
}

CController* CControllerList::AddKeyPad()
{
    CKeyPad* pad = new CKeyPad;
    m_list.push_back(pad);
    return pad;
}

// ---------------------------------------------------------------------
// CMouse

void CMouse::Create()
{
    HRESULT hr;

    hr = DirectInputCreate(g_hInstance, DIRECTINPUT_VERSION, &m_di, NULL);
    if (FAILED(hr))
    {
        // The error is shown, but m_device stays 0 and Poll calls through
        // it. Same as the later game.
        ErrorBox("DirectInput not available");
        return;
    }
    hr = m_di->CreateDevice(GUID_SysMouse, &m_device, NULL);
    if (FAILED(hr))
    {
        ErrorBox("ErrorMsg :: CreateDevice(SysMouse)");
        return;
    }
    hr = m_device->SetDataFormat(&c_dfDIMouse);
    hr = m_device->SetCooperativeLevel(g_hWnd,
                                       DISCL_EXCLUSIVE | DISCL_FOREGROUND);
    if (FAILED(hr))
    {
        ErrorBox("ErrorMsg :: SetCooperativeLevel(SysMouse)");
        return;
    }
    m_event = CreateEvent(NULL, FALSE, FALSE, NULL);
    if (m_event == NULL)
    {
        ErrorBox("CreateEvent");
        return;
    }
    hr = m_device->SetEventNotification(m_event);
    if (FAILED(hr))
    {
        ErrorBox("SetEventNotification(SysMouse)");
        return;
    }
    hr = m_device->SetProperty(DIPROP_BUFFERSIZE, &s_bufferSize.diph);
    if (FAILED(hr))
    {
        ErrorBox("ErrorMsg :: Set buffer size(SysMouse)");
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

// Read buffered events up to and including the first button event, so a
// press and a release are never seen in the same frame.
void CMouse::Poll()
{
    int finished = 0;
    int press[2];
    HRESULT hr;
    int i;
    DWORD num;
    DIDEVICEOBJECTDATA event;

    press[0] = m_down[0];
    press[1] = m_down[1];
    m_dx = 0;
    m_dy = 0;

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
            m_dx = event.dwData;
            m_x += event.dwData;
            break;
        case DIMOFS_Y:
            m_dy = event.dwData;
            m_y += event.dwData;
            break;
        case DIMOFS_BUTTON0:
            finished = 1;
            press[0] = (BYTE)event.dwData >> 7;
            break;
        case DIMOFS_BUTTON1:
            finished = 1;
            press[1] = (BYTE)event.dwData >> 7;
            break;
        }
    }

    // Keep the cursor on the display of the running frame.
    C3dFrame* scene = g_scene;          // loaded once (retail ecx)
    if (m_x < 0)
        m_x = 0;
    if (m_y < 0)
        m_y = 0;
    if (m_x >= scene->m_rc->m_width)
        m_x = scene->m_rc->m_width - 1;
    if (m_y >= scene->m_rc->m_height)
        m_y = scene->m_rc->m_height - 1;

    for (i = 0; i < 2; i++)
    {
        if (press[i] == 0)
            m_edge[i] = (m_down[i] != 0) ? KEY_RELEASED : KEY_UP;
        else
            m_edge[i] = (m_down[i] != 0) ? KEY_HELD : KEY_PRESSED;
    }
    m_down[1] = press[1];
    m_down[0] = press[0];
}

// Centre the cursor and forget the buttons and the movement.
void CMouse::Reset()
{
    C3dFrame* scene = g_scene;          // retail keeps g_scene in esi across the store
    m_x = scene->m_rc->m_width / 2;
    m_y = scene->m_rc->m_height / 2;
    m_down[0] = 0;
    m_down[1] = 0;
    m_edge[0] = 0;
    m_edge[1] = 0;
    m_dx = 0;
    m_dy = 0;
}

// Called from the window procedure when the window is (de)activated:
// acquire or unacquire the mouse. Returns 1 when there is no mouse.
int SetInputActive(int active)
{
    if (g_mouse.m_device == 0)
        return 1;
    if (active)         // retail je to the Unacquire arm
        g_mouse.m_device->Acquire();
    else
        g_mouse.m_device->Unacquire();
    return 0;
}
