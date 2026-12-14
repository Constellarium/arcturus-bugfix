// c3dframe.cpp - C3dFrame (trial 00412190-004123FF): the 3D frame's set-up and
// main loop. Same shape as the later game's C3dFrame (src/ArcExe/c3dframe.cpp).

#include "Common.h"
#include "Frame3d.h"
#include "Input.h"
#include "window.h"
#include "SceneManager.h"

IMPLEMENT_FACTORY(C3dFrame)         // static registrar at 004A1F70

C3dFrame* g_scene;                  // 00495140

C3dFrame::C3dFrame()
{
}

C3dFrame::~C3dFrame()
{
}

// Slot 3: the CFrame set-up, then take a render context from the framework.
void C3dFrame::Begin()
{
    CFrame::Begin();
    m_rc = g_h.GetRC();
}

// Slot 4: the main loop. It runs until Stop clears the running flag (a scene
// change) or the window is closed (WM_CLOSE sets g_quit). Escape asks the
// scene manager to quit at any time.
void C3dFrame::Run()
{
    while (m_running && !g_quit)
    {
        PumpMessage();
        if (IsKeyDown(VK_ESCAPE))
            g_sceneManager.Quit();
        g_pads.Update();

        Get3dContext()->UpdateActors();     // 00412730 (trial 00411FE0)
        m_view->Update();                   // slot 6

        // Draw: clear, draw between BeginScene and EndScene, then show.
        m_rc->Clear(0);
        if (m_rc->BeginScene())
        {
            Get3dView()->Draw(m_rc);        // slot 8
            m_rc->EndScene();
        }
        m_rc->Present();                    // 004314C0 (trial 00430E70) -> trial 0042AD70
    }
}

// Slot 5: give the render context back, then the CFrame clean-up.
void C3dFrame::End()
{
    g_h.DeleteRC(m_rc);
    CFrame::End();
}
