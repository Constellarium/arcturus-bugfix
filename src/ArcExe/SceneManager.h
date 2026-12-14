// SceneManager.h - the scene manager.
//
// A scene is a frame, a view and a context. The registry maps a scene
// type name ("village", "title", ...) to the three classes; the live
// map holds one built frame per scene name. A scene name that was never
// built is built on demand from the default type (m_defaultType).

#ifndef ARC_SCENEMANAGER_H
#define ARC_SCENEMANAGER_H

#include "Common.h"

class CFrame;

// One registry record: the frame, view and context classes of a scene type.
struct CSceneType
{
    CSceneType(const type_info* frame, const type_info* view,
               const type_info* context)
    {
        m_frame = frame;
        m_view = view;
        m_context = context;
    }

    const type_info* m_frame;       // +0x0
    const type_info* m_view;        // +0x4
    const type_info* m_context;     // +0x8
};

class CSceneManager
{
public:
    CSceneManager();            // 0043AB0F
    ~CSceneManager();           // 0043AB9F

    void Register(std::string name, const type_info* frame,
                  const type_info* view, const type_info* context);
    void Build(std::string type, std::string name);
    // The scene loop, starting at `name`, until the game quits.
    void Run(std::string name);
    void Quit();                // 0043AF2A: stop the current frame, clear m_running
    // The type that unbuilt scene names are built from.
    void SetDefaultType(std::string type);
    void ChangeScene(std::string name);     // 0043AF9B: switch to the named scene
    // Returns the scene name by value, as the `callmap` command expects.
    std::string GetSceneName() { return m_sceneName; }
    void Clear();               // 0043B06F: delete every record and frame

    std::map<std::string, CSceneType*> m_types;     // +0x00 the registry
    std::map<std::string, CFrame*>     m_scenes;    // +0x10 built scenes
    std::string m_sceneName;        // +0x20 the scene the loop runs next
    std::string m_defaultType;      // +0x30 see SetDefaultType
    int         m_running;          // +0x40 cleared by Quit
};

extern CSceneManager g_sceneManager;   // 006BA698

#endif // ARC_SCENEMANAGER_H
