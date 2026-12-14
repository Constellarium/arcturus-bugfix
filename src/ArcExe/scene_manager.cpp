// scene_manager.cpp - the scene manager CSceneManager and its static
// instance g_sceneManager.

#include "Common.h"
#include "App.h"
#include "Object.h"
#include "View.h"
#include "Context.h"
#include "ArcturusFrame.h"
#include "SceneManager.h"

// Declared in reverse of the original's .bss order (precompiled-header layout).
CSceneManager g_sceneManager;

// The frame of the running scene. The loop below is its only writer.
// The header gives it the type CArcturusFrame*, which is what the village
// code reads it as; every scene's frame is stored here, so the original
// type was probably CFrame*.
CArcturusFrame* g_gameFrame;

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
// prototype. The three local names fix the stack layout: context, frame,
// view from the top down.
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
    if (m_scenes.find(name) == m_scenes.end())
    {
        g_sceneManager.Build(m_defaultType, name);
    }
    m_sceneName = name;
    g_gameFrame = (CArcturusFrame*)m_scenes[m_sceneName];

    while (m_running && !g_quit && g_gameFrame)
    {
        g_gameFrame->Begin();
        g_gameFrame->Run();
        if (!g_quit)
        {
            g_gameFrame->End();
        }
        g_gameFrame = (CArcturusFrame*)m_scenes[m_sceneName];
    }
}

void CSceneManager::Quit()
{
    g_gameFrame->Stop();
    m_running = 0;
}

void CSceneManager::SetDefaultType(std::string type)
{
    m_defaultType = type;
}

void CSceneManager::ChangeScene(std::string name)
{
    g_gameFrame->Stop();
    if (m_scenes.find(name) == m_scenes.end())
    {
        g_sceneManager.Build(m_defaultType, name);
    }
    m_sceneName = name;
}

void CSceneManager::Clear()
{
    std::map<std::string, CSceneType*>::iterator type = m_types.begin();
#if defined(ARC_FAMILY_2001)
    // The 2001 family steps the iterator on before the delete and does
    // not clear the map value.
    while (type != m_types.end())
        delete (*type++).second;
#else
    while (type != m_types.end())
    {
        delete (*type).second;
        (*type).second = 0;
        type++;
    }
#endif
    m_types.erase(m_types.begin(), m_types.end());

    std::map<std::string, CFrame*>::iterator scene = m_scenes.begin();
#if defined(ARC_FAMILY_2001)
    while (scene != m_scenes.end())
        delete (*scene++).second;
#else
    while (scene != m_scenes.end())
    {
        delete (*scene).second;
        (*scene).second = 0;
        scene++;
    }
#endif
    m_scenes.erase(m_scenes.begin(), m_scenes.end());
}
