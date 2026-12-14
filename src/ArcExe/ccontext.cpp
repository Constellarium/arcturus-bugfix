// ccontext.cpp - CContext, the base of every scene's contents.
//
// The engine only uses its constructor, destructor and the two virtual
// slots. The helpers that add, update and message the list are never
// called in the shipped game. The derived contexts keep their own lists
// and loops instead.
//

#include "Common.h"
#include "Context.h"
#include "Actor.h"

// CContext has no script name.
IMPLEMENT_FACTORY(CContext)

CContext::CContext()
{
}

CContext::~CContext()
{
    DeleteAll();
}

void CContext::Load()
{
}

void CContext::Clear()
{
    DeleteAll();
}

CActor* CContext::AddByName(std::string name)
{
    CActor* actor = GetNameMap()->CreateActor(name);
    actor->Reset();
    Add(actor);
    return actor;
}

void CContext::Add(CActor* actor)
{
    m_objects.push_back(actor);
}

// erase returns the next position, so the iterator only advances by
// hand when the actor stays.
void CContext::UpdateAll()
{
    std::list<CActor*>::iterator iter = m_objects.begin();
    while (iter != m_objects.end() && m_objects.size() > 0)
    {
        int alive = (*iter)->Update();
        if (alive == 0)
        {
            delete *iter;
            *iter = NULL;
            iter = m_objects.erase(iter);
        }
        else
        {
            iter++;
        }
    }
}

void CContext::DeleteAll()
{
    std::list<CActor*>::iterator iter = m_objects.begin();
    while (iter != m_objects.end())
    {
        delete *iter;
#if !defined(ARC_FAMILY_2001)
        // The 2001 family does not store NULL after the delete.
        *iter = NULL;
#endif
        iter++;
    }
    m_objects.erase(m_objects.begin(), m_objects.end());
}

void CContext::Broadcast(CActor* sender, int msg, int a, int b, int c)
{
    std::list<CActor*>::iterator iter = m_objects.begin();
    while (iter != m_objects.end())
    {
        (*iter)->Message(sender, msg, a, b, c);
        iter++;
    }
}
