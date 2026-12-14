// act_res.cpp - CActRes, the .act sprite animation file (00414FB0 (trial 00413960)-00414140).
//
// CActFrame's and CActAction's constructors and destructors are byte
// identical with the later game's (act_res.cpp), so those four are
// shared; the file reader and the owner are the trial's own.

#include "Common.h"
#include "ActRes.h"
#include "FileStream.h"
#include "window.h"

IMPLEMENT_RESOURCE(CActRes, "act")  // the static registrar object

// 00414FB0 (Beta): out of line, Load calls it.
CActFrame::CActFrame(int layerCount)
{
    m_layerCount = layerCount;
    m_layers = new CActLayer*[layerCount];
}

CActFrame::~CActFrame()
{
    // 00414FD0 (trial 00413980)
    for (int i = 0; i < m_layerCount; i++)
        delete m_layers[i];             // Beta: no null test
    delete[] m_layers;
}

// 00415010 (Beta): out of line, Load calls it.
CActAction::CActAction(int frameCount)
{
    m_frameCount = frameCount;
    m_frames = new CActFrame*[frameCount];
}

CActAction::~CActAction()
{
    // 00415030 (trial 004139E0) (exact match with the later game's CActAction destructor)
    for (int i = 0; i < m_frameCount; i++)
    {
        if (m_frames[i] != 0)
            delete m_frames[i];
    }
    delete[] m_frames;
}

// 00415440 (trial 00413E00) (Create calls it, so it is not inline)
CActRes::CActRes()
{
    m_actions = 0;
}

void CActRes::AllocActions(int actionCount)
{
    Unload();
    m_actionCount = actionCount;
    m_actions = new CActAction*[actionCount];
}

void CActRes::Unload()
{
    if (m_actions != 0)
    {
        for (int i = 0; i < m_actionCount; i++)
        {
            delete m_actions[i];        // (delete tests for 0 itself)
        }
        delete[] m_actions;
        m_actions = 0;
    }
}

bool CActRes::Load(const char* name)
{
    CFileStream file;
    if (!file.Open(name, 0))
    {
        std::string path = name;
        ErrorBox((std::string("Cannot find File : ") + path).c_str());
        return false;
    }

    WORD header[8];
    int frameCount;                     // Beta: function scope (B2: only block locals share slots)
    int rect1[4];                       // Beta: the frame record at function scope (own slots)
    int rect2[4];
    int layerCount;
    file.Read(header, 0x10);
    if (header[0] != 0x4341)
    {
        ErrorBox("Illegal file format");
        ErrorBox(name);
        file.Close();
        return false;
    }
    if (header[1] > 0x101)
        ErrorBox("Unsupported Version. Content may be corrupted");

    AllocActions(header[2]);
    for (int a = 0; a < m_actionCount; a++)
    {
        file.Read(&frameCount, 4);
        CActAction* action = new CActAction(frameCount);
        for (int f = 0; f < frameCount; f++)
        {
            file.Read(rect1, 0x10);
            file.Read(rect2, 0x10);
            file.Read(&layerCount, 4);
            CActFrame* frame = new CActFrame(layerCount);
            memcpy(frame->m_rect1, rect1, 0x10);
            memcpy(frame->m_rect2, rect2, 0x10);
            for (int l = 0; l < layerCount; l++)
            {
                CActLayer* layer = new CActLayer;
                file.Read(layer, 0x10);
                frame->m_layers[l] = layer;
            }
            action->m_frames[f] = frame;
        }
        m_actions[a] = action;
    }
    file.Close();
    return true;
}

