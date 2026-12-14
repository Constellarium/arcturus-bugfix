// Frame.h - CFrame, the base of every screen (title, field, battle...).
// 0x50 bytes; vtable 004831E0; code 00403450 (trial 00403420)-00403860 (trial 00403830).
//
// The later game's CFrame (src/ArcExe/Frame.h) holds the view, the context
// and a script string. The trial's also owns the resource manager.

#ifndef TRIAL_FRAME_H
#define TRIAL_FRAME_H

#include "Object.h"
#include "ResMgr.h"

class CActor;
class CView;
class CContext;

class CFrame : public CObject
{
    DECLARE_FACTORY(CFrame)     // registrar 00403450 (trial 00403420), Create 004034F0 (trial 004034C0), IsKindOf trial 00403520

public:
    CFrame();                   // 004035C0 (trial 00403590)
    virtual ~CFrame();          // 00403630 (trial 00403600) (scalar deleting 00403580 (trial 00403550))

    // 004036D0 (trial 004036A0): an ordinary function in the trial (Quit and ChangeScene call it).
    void Stop();

    // 004347C0 (trial 00434070): the resource called `name`, from this frame's manager.
    // The compiler emitted this one-liner as a copy at 004347C0 (trial 00434070).
    CRes* GetRes(std::string name) { return m_res.Get(name); }

    // 004353A0 (trial 00434BB0) / trial 0043C4F0 / trial 0043C800 / 0043F9A0 (trial 0043C410): the same lookups on this
    // frame's manager (the compiler emitted these one-liners as copies
    // inside the game's code).
    CRes* GetByType(std::string type) { return m_res.GetByType(type); }
    std::string GetVar(std::string key) { return m_res.GetVar(key); }
    bool HasVar(std::string key) { return m_res.HasVar(key); }
    int  GetVarInt(std::string key) { return atol(m_res.GetVar(key).c_str()); }

    virtual void Begin();       // slot 3, 004036E0 (trial 004036B0)
    virtual void Run();         // slot 4, trial 00403800: asks the scene manager to quit
    virtual void End();         // slot 5, 00403840 (trial 00403810)
    // slot 6, trial 00403540: a message from an actor (empty here).
    virtual void Message(CActor* sender, int code, int a, int b, int c) {}

    CView*    m_view;           // +0x04 owned
    CContext* m_context;        // +0x08 owned
    CResMgr   m_res;            // +0x0C
    int       m_running;        // +0x3C
    std::string m_script;       // +0x40 the setup script, set by the scene manager
};

#endif
