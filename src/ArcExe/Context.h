// Context.h - CContext, the base world/scene container.

#ifndef ARC_CONTEXT_H
#define ARC_CONTEXT_H

#include <list>
#include "Object.h"

class CActor;

class CContext : public CObject
{
    DECLARE_FACTORY(CContext)   // registrar constructor 00436200

public:
    CContext();                 // 00435E2D
    virtual ~CContext();        // 00435E8A

    // Slot 3: load the scene's world. Empty in the base class.
    virtual void Load();
    // Slot 4: forwards to DeleteAll.
    virtual void Clear();

    // The non-virtual helpers below have no callers in the shipped game.
    CActor* AddByName(std::string name);                            // 00435F08
    void    Add(CActor* actor);                                     // 00435FA3
    void    UpdateAll();                                            // 00435FBF
    void    DeleteAll();                                            // 004360A5
    void    Broadcast(CActor* sender, int msg, int a, int b, int c); // 00436164

protected:
    std::list<CActor*>    m_objects;   // +0x04
};

#endif // ARC_CONTEXT_H
