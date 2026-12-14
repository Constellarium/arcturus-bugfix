// cframe.cpp - CFrame (00403450 (trial 00403420)-00403860 (trial 00403830)) and CView (0040B830-0040BBB0 (trial 0040B9A0)).
//
// The CView functions are exact matches with the later game's cview.obj, so
// CView itself comes from src/ArcExe (View.h, cview.cpp); only CFrame is
// written here. CFrame has the same slots (dtor, Create, IsKindOf, Begin,
// Run, End) as the later game's, plus an owned resource manager.

#include "Common.h"
#include "Frame.h"
#include "View.h"
#include "Context.h"
#include "SceneManager.h"

IMPLEMENT_FACTORY(CFrame)       // static registrar at 004950F0

CFrame::CFrame()                        // 004035C0: the Beta does not clear m_running here
{
    m_view = 0;
    m_context = 0;
    // m_res and m_script are built by their own constructors.
}

CFrame::~CFrame()
{
    // The view and the context are deleted in this order; the string and
    // the resource manager go with the object.
    if (m_view)
        delete m_view;
    if (m_context)
        delete m_context;
}

// 004036D0 (trial 004036A0)
void CFrame::Stop()
{
    m_running = 0;
}

// Slot 3: run the world script (it creates the resources, then the view
// and the context are filled by whoever derived), reset both, start.
void CFrame::Begin()
{
    m_res.RunScript(m_script);
    m_context->Load();
    m_view->Reset();
    m_running = 1;
}

// Slot 4: the base frame has no loop of its own and quits the program.
void CFrame::Run()
{
    g_sceneManager.Quit();
}

// Slot 5: free the resources, then clear the view and the context.
void CFrame::End()
{
    m_res.Clear();
    m_view->Clear();
    m_context->Clear();
}
