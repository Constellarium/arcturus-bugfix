// cframe.cpp - CFrame, the base class of a top-level scene.

#include "Common.h"
#include "Frame.h"
#include "View.h"
#include "Context.h"
#include "ResMgr.h"
#include "SceneManager.h"

// CFrame has no script name, so the registrar only enters it in the prototype map.
IMPLEMENT_FACTORY(CFrame)

CFrame::CFrame()
{
    m_view = 0;
    m_context = 0;
}

// The frame owns its view and context and deletes them with itself.
CFrame::~CFrame()
{
    delete m_view;
    delete m_context;
#if !defined(ARC_FAMILY_2001)
    // The 2001 family leaves the two pointers uncleared.
    m_view = 0;
    m_context = 0;
#endif
}

void CFrame::Stop()
{
    m_running = 0;
}

// Slot 3: run the frame's world script, then let the context load the
// world and reset the camera.
void CFrame::Begin()
{
    GetResMgr()->RunWorldScript(m_script);
    m_context->Load();
    m_view->Reset();
    m_running = 1;
}

// Slot 4: the base frame has no loop of its own; it asks the scene
// manager to stop at once. C3dFrame overrides this with the real main loop.
void CFrame::Run()
{
    g_sceneManager.Quit();
}

void CFrame::End()
{
    m_view->Clear();
    m_context->Clear();
}
