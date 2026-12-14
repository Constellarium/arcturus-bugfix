// spr_mgr.cpp - CSprMgr (004221E0-00422B40).

#include "Common.h"
#include "SprMgr.h"
#include "FileStream.h"
#include "window.h"

CSprMgr g_sprMgr;                           // 004A6A18

void CSprMgr::Clear()
{
    std::map<std::string, CSprRes*>::iterator s = m_sprites.begin();
    while (s != m_sprites.end())
    {
        if (s->second != 0)
            delete s->second;
        s++;
    }
    m_sprites.erase(m_sprites.begin(), m_sprites.end());

    std::map<std::string, CActRes*>::iterator a = m_acts.begin();
    while (a != m_acts.end())
    {
        if (a->second != 0)
            delete a->second;
        a++;
    }
    m_acts.erase(m_acts.begin(), m_acts.end());
}

CSprRes* CSprMgr::GetSprite(std::string name)
{
    if (m_sprites.find(name) != m_sprites.end())
        return m_sprites[name];

    CSprRes* sprite = new CSprRes;
    SetBasePath(g_spriteDir);
    if (!sprite->Load(name.c_str()))
    {
        delete sprite;
        ErrorBox("Sprite Not found");
        ErrorBox(name.c_str());
        return 0;
    }
    m_sprites[name] = sprite;
    return sprite;
}

CActRes* CSprMgr::GetAct(std::string name)
{
    if (m_acts.find(name) != m_acts.end())
        return m_acts[name];

    CActRes* act = new CActRes;
    SetBasePath(g_spriteDir);
    if (!act->Load(name.c_str()))
    {
        delete act;
        ErrorBox("Actite Not found");
        ErrorBox(name.c_str());
        return 0;
    }
    m_acts[name] = act;
    return act;
}
