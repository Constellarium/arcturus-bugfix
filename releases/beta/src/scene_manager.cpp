// scene_manager.cpp - the trial's scene manager CSceneManager and its static
// instance g_sceneManager (00495148); code 00403C00 (trial 00403BD0)-004044D0 (trial 004043D0).
//
// Copied from src/ArcExe/scene_manager.cpp (2001 TU 23); trial differences:
//   - Run (trial 00403FE0) does not build a missing scene first: it stores the name
//     and goes straight to m_scenes[] (the 2001 game looks the name up and
//     builds it from the default type).
//   - The running frame is the trial's g_scene (00495140, c3dframe.cpp).
//   - CFrame::Stop is an ordinary function in the trial (004036D0 (trial 004036A0)), so Quit
//     and ChangeScene call it.
//   - Clear has the Jewel form (the iterator steps on before the delete).
//
//   00403C00 (trial 00403BD0)    CSceneManager::Register
//   00403D00 (trial 00403CD0)    CSceneManager::Build
//   trial 00403FE0    CSceneManager::Run
//   00404250 (trial 00404150)    CSceneManager::Quit
//   00404270 (trial 00404170)    CSceneManager::SetDefaultType
//   004043C0 (trial 004042C0)    CSceneManager::ChangeScene
//   004044D0 (trial 004043D0)    CSceneManager::Clear

#include "Common.h"
#include "App.h"
#include "Object.h"
#include "View.h"
#include "Context.h"
#include "ArcturusFrame.h"
#include "SceneManager.h"
#include "Frame3d.h"

// Declared in reverse of the original's .bss order (precompiled-header layout).
CSceneManager g_sceneManager;

CSceneManager::CSceneManager()
{
    m_running = 1;
}

CSceneManager::~CSceneManager()
{
    Clear();
}

void CSceneManager::Register(std::string name, const type_info* frame,
                             const type_info* view, const type_info* context)
{
    m_types[name] = new CSceneType(frame, view, context);
}

// Each of the three objects is a clone of the registered class's
// prototype (see "One registration, step by step" in object-factory.md).
// The three local names fix the frame layout (context, frame, view from
// the top down; see "TU 44" in c-progress.md for the bucket rule).
void CSceneManager::Build(std::string type, std::string name)
{
    CView* newView = dynamic_cast<CView*>(
        GetPrototypeMap()->Create(*m_types[type]->m_view));
    CContext* newContext = dynamic_cast<CContext*>(
        GetPrototypeMap()->Create(*m_types[type]->m_context));
    CFrame* newFrame = dynamic_cast<CFrame*>(
        GetPrototypeMap()->Create(*m_types[type]->m_frame));

    // The scene name doubles as the frame's world setup script.
    newFrame->m_script = name;
    newFrame->m_view = newView;
    newFrame->m_context = newContext;
    m_scenes[name] = newFrame;
}

// A scene change only stores a new name and stops the current frame
// (ChangeScene); the loop then picks up the frame stored under that name.
void CSceneManager::Run(std::string name)
{
    m_sceneName = name;
    g_scene = (C3dFrame*)m_scenes[m_sceneName];

    while (m_running && !g_quit && g_scene)
    {
        g_scene->Begin();
        g_scene->Run();
        if (!g_quit)
        {
            g_scene->End();
        }
        g_scene = (C3dFrame*)m_scenes[m_sceneName];
    }
}

void CSceneManager::Quit()
{
    g_scene->Stop();
    m_running = 0;
}

void CSceneManager::SetDefaultType(std::string type)
{
    m_defaultType = type;
}

void CSceneManager::ChangeScene(std::string name)
{
    g_scene->Stop();
    if (m_scenes.find(name) == m_scenes.end())
    {
        g_sceneManager.Build(m_defaultType, name);
    }
    m_sceneName = name;
}

void CSceneManager::Clear()
{
    std::map<std::string, CSceneType*>::iterator type = m_types.begin();
    // As Jewel: the iterator steps on before the delete and the map value
    // is not cleared.
    while (type != m_types.end())
        delete (*type++).second;
    m_types.erase(m_types.begin(), m_types.end());

    std::map<std::string, CFrame*>::iterator scene = m_scenes.begin();
    while (scene != m_scenes.end())
        delete (*scene++).second;
    m_scenes.erase(m_scenes.begin(), m_scenes.end());
}
