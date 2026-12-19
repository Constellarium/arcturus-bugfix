// act_res.cpp - sprite and model animation resources.
//
// build flags: /Yc /Fp..\..\build\jp-dvd\ArcExe\obj\act_res.pch
//
// Two sprite and model resources that share one source file:
//   - CRmaRes, the text table (.rma) that maps action numbers of a 3D
//     battle actor onto frame ranges of its .rsx models;
//   - CActRes, the binary sprite animation (.act) that says which frames
//     of the matching .spr sheet to draw where.
//


#include "Common.h"
#include "App.h"
#include "DataFile.h"
#include "MemFile.h"
#include "ResMgr.h"
#include <strstream>
// The precompiled header ends here (built with /Yc, see the build flags
// line): the original writes these headers' inlines
// after the file's own ones.
#pragma hdrstop
#include <vector>
#include "ActRes.h"
#include "RmaRes.h"
// Sprite.h after RmaRes.h: the vector<CSprFrame*> / vector<CSprRgbaFrame*>
// members then come after vector<CRmaAction>'s in the template part. RotP
// shows it: its act_res area keeps a 17-byte begin between
// vector<CRmaAction>::_Destroy and string::append. The DVD and China fold these
// members away, so they cannot show it.
#include "Sprite.h"
// Tokenizer.h after RmaRes.h: the original writes the CRmaAction
// constructor before the CTokenizer inlines.
#include "Tokenizer.h"

// ---------------------------------------------------------------------
// Frames and actions of an .act
// ---------------------------------------------------------------------

CActFrame::CActFrame(int layerCount)
{
    m_event = -1;
    m_layerCount = layerCount;
    m_layers = new CActLayer*[m_layerCount];
}

CActFrame::~CActFrame()
{
    for (int i = 0; i < m_layerCount; i++)
    {
        delete m_layers[i];
#if !defined(ARC_FAMILY_2001)
        // The 2001 family does not store NULL after the delete.
        m_layers[i] = 0;
#endif
    }
    delete[] m_layers;
#if !defined(ARC_FAMILY_2001)
    // The 2001 family does not store NULL after the delete.
    m_layers = 0;
#endif
}

CActAction::CActAction(int frameCount)
{
    m_frameCount = frameCount;
    m_frames = new CActFrame*[m_frameCount];
}

CActAction::~CActAction()
{
    for (int i = 0; i < m_frameCount; i++)
    {
        delete m_frames[i];
#if !defined(ARC_FAMILY_2001)
        // The 2001 family does not store NULL after the delete.
        m_frames[i] = 0;
#endif
    }
    delete[] m_frames;
#if !defined(ARC_FAMILY_2001)
    // The 2001 family does not store NULL after the delete.
    m_frames = 0;
#endif
}

// ---------------------------------------------------------------------
// CRmaRes
// ---------------------------------------------------------------------

// The first tag that Load compares against. Nothing writes it,
// so it stays an empty string and never matches a tag (a dead
// comparison). The size is not known; the next
// variable starts 8 bytes later. Defined first because the compiler lays
// a file's zero-filled data out in reverse order.
static char s_skipTag[8];

// The static CRmaRes that registers the prototype: extension "rma",
// folder "model\".
IMPLEMENT_RESOURCE(CRmaRes, "rma", "model\\")

CRmaRes::CRmaRes()
{
    m_interiorZoom = 1.0f;
    m_interiorOffsetX = 0;
    m_interiorOffsetY = 0;
    m_interiorFrames[0] = 0;
    m_interiorFrames[1] = 0;
    m_shadowZoom = 1.0f;
}

CRmaRes::~CRmaRes()
{
    Unload();
}

// Slot 3: empty the three tables. The zoom and offset values stay.
void CRmaRes::Unload()
{
    m_actions.erase(m_actions.begin(), m_actions.end());
    m_models.erase(m_models.begin(), m_models.end());
    m_actionModel.erase(m_actionModel.begin(), m_actionModel.end());
}

// The accessors check nothing; the battle actors only ask for actions
// that IsDefined accepted.
std::string& CRmaRes::GetModelName(int action)
{
    return m_models[m_actionModel[action]];
}

int CRmaRes::GetStart(int action)
{
    return m_actions[action].m_start;
}

int CRmaRes::GetEnd(int action)
{
    return m_actions[action].m_end;
}

int CRmaRes::IsHitFrame(int action, int frame)
{
    for (int i = 0; i < m_actions[action].m_hits.size(); i++)
    {
        if (frame == m_actions[action].m_hits[i])
            return 1;
    }
    return 0;
}

// An index inside the table can still be a gap: a record that no
// #action line filled keeps start = -1.
int CRmaRes::IsDefined(int action)
{
    if (action >= m_actions.size() || action < 0)
        return 0;
    if (m_actions[action].m_start != -1)
        return 1;
    return 0;
}

// Slot 2: read the text file. The result of Open is not checked and the
// function always succeeds. Each #action line belongs to the model of the
// last #rsxname line before it (-1 before the first one).
bool CRmaRes::Load(const char* name)
{
    int nModel;
    CTokenizer tokens;
    CDataFile file;
    file.Open(name, 0);
    int fileSize = file.Size();
    char* contents = new char[fileSize + 1];
    file.Read(contents, fileSize);
    file.Close();
    contents[fileSize] = 0;

    std::istrstream src(contents);
    nModel = -1;
    while (src)
    {
        tokens.ReadLine(src);
        if (tokens.size())
        {
            if (tokens[0] == s_skipTag)
            {
            }
            else if (tokens[0] == "#rsxname")
            {
                nModel++;
                m_models.resize(nModel + 1);
                m_models[nModel] = tokens[1];
            }
            else if (tokens[0] == "#action")
            {
                int index = atoi(tokens[1].c_str());
                if (index >= m_actions.size())
                {
                    m_actions.resize(index + 1);
                    m_actionModel.resize(index + 1);
                }
                // A second definition is reported and then overwrites
                // the first one.
                if (m_actions[index].m_start != -1)
                    ShowError("\xc1\xdf\xba\xb9\xb5\xc7\xb4\xc2 \xbe\xd7\xbc\xc7\xc0\xcc \xc0\xd6\xc0\xbd");    // "중복되는 액션이 있음" ("there is a duplicate action")
                m_actions[index].m_start = atoi(tokens[2].c_str());
                m_actions[index].m_end = atoi(tokens[3].c_str());
                if (tokens.size() >= 5)
                {
                    m_actions[index].m_hits.resize(tokens.size() - 4);
                    for (int i = 0; i < tokens.size() - 4; i++)
                        m_actions[index].m_hits[i] = atoi(tokens[i + 4].c_str());
                }
                m_actionModel[index] = nModel;
            }
            else if (tokens[0] == "#interiorzoom")
                m_interiorZoom = (float)atof(tokens[1].c_str());
            else if (tokens[0] == "#interioroffsetx")
                m_interiorOffsetX = atoi(tokens[1].c_str());
            else if (tokens[0] == "#interioroffsety")
                m_interiorOffsetY = atoi(tokens[1].c_str());
            else if (tokens[0] == "#interiorframes")
            {
                m_interiorFrames[0] = atoi(tokens[1].c_str());
                m_interiorFrames[1] = atoi(tokens[2].c_str());
            }
            else if (tokens[0] == "#shadowzoom")
                m_shadowZoom = (float)atof(tokens[1].c_str());
            else
                ShowError("Syntax Error in Rma");
        }
    }
    delete contents;
    contents = 0;
    return true;
}

// ---------------------------------------------------------------------
// CActRes
// ---------------------------------------------------------------------

// The static CActRes that registers the prototype: extension "act",
// folder "sprite\".
IMPLEMENT_RESOURCE(CActRes, "act", "sprite\\")

// The count is not set here; AllocActions sets it.
CActRes::CActRes()
{
    m_actions = 0;
}

CActRes::~CActRes()
{
    Unload();
}

void CActRes::AllocActions(int n)
{
    Unload();
    m_actionCount = n;
    m_actions = new CActAction*[m_actionCount];
    // BUG-RES-022: zero-initialize so Unload() is safe if Load() exits early.
    memset(m_actions, 0, sizeof(CActAction*) * m_actionCount);
}

// Slot 3: delete every action (and with it its frames and layers), then
// empty the event names.
void CActRes::Unload()
{
    if (m_actions)
    {
        for (int i = 0; i < m_actionCount; i++)
        {
            delete m_actions[i];
#if !defined(ARC_FAMILY_2001)
            // The 2001 family does not store NULL after the delete.
            m_actions[i] = 0;
#endif
        }
        delete[] m_actions;
        m_actions = 0;
    }
    m_events.erase(m_events.begin(), m_events.end());
}

// The file stores the centre of each piece; the draws want the top-left
// corner, in unscaled units: x = (x - ceil(w / 2) * scale) / scale.
// Bug: the NULL test is on the layer, which comes straight from
// new and so is never NULL; the sprite sheet that supplied w and h was
// used before the call without a check.
void CActRes::CenterToCorner(CActLayer* layer, int width, int height)
{
    if (layer == 0)
    {
        Unload();
        ShowError("Error While Load Act");
    }
    else
    {
        layer->x = (int)((layer->x - (width / 2 + width % 2) * layer->scale) / layer->scale);
        layer->y = (int)((layer->y - (height / 2 + height % 2) * layer->scale) / layer->scale);
    }
}

const char* CActRes::GetEventName(int i)
{
    if (i >= m_events.size())
        return 0;
    return m_events[i].c_str();
}

// The 16-byte file header.
struct CActHeader
{
    WORD magic;         // +0x00 0x4341, the bytes "AC"
    WORD version;       // +0x02 0x101, 0x200 or 0x201 in the data
    WORD actionCount;   // +0x04
    BYTE reserved[10];  // +0x06
};

// Slot 2: read the whole file into memory and build the actions. The
// matching .spr (same name, other extension) is fetched from the resource
// manager to size each piece.
bool CActRes::Load(const char* name)
{
    CDataFile f;
    CMemFile mem;
    RECT rcFirst;
    int frameCount;
    RECT rcLast;
    int nLayers;
    int iAction;
    CActHeader header;

    if (!f.Open(name, 0))
    {
        ShowError((std::string("Cannot find File : ") + std::string(name)).c_str());
        return false;
    }
    mem.Load(&f);
    f.Close();

    mem.Read(&header, 16);
    if (header.magic != 0x4341)
    {
        ShowError("Illegal file format");
        ShowError(name);
        mem.Free();
        return false;
    }

    std::string sprName(name);
    sprName.resize(sprName.size() - 4);
    sprName += ".spr";

    // Only a warning: the load goes on.
    if (header.version > 0x2000)
        ShowError("Unsupported Version. Content may be corrupted");

    AllocActions(header.actionCount);
    for (iAction = 0; iAction < m_actionCount; iAction++)
    {
        int iFrame;
        mem.Read(&frameCount, 4);
        CActAction* action = new CActAction(frameCount);
        for (iFrame = 0; iFrame < frameCount; iFrame++)
        {
            int iLayer;
            mem.Read(&rcFirst, 16);
            mem.Read(&rcLast, 16);
            mem.Read(&nLayers, 4);
            CActFrame* frame = new CActFrame(nLayers);
            frame->m_rect1 = rcFirst;
            frame->m_rect2 = rcLast;
            for (iLayer = 0; iLayer < nLayers; iLayer++)
            {
                CActLayer* layer = new CActLayer;
                if (header.version < 0x200)
                {
                    // Old files: 16 bytes per piece, the rest is set to
                    // the defaults. These pieces skip the index check
                    // and the centre-to-corner conversion.
                    mem.Read(layer, 16);
                    layer->a = 0xFF;
                    layer->r = 0xFF;
                    layer->g = 0xFF;
                    layer->b = 0xFF;
                    layer->scale = 1.0f;
                    layer->rotation = 0;
                    layer->type = 0;
                }
                else
                {
                    mem.Read(layer, 32);
                    // BUG-RES-022: guard against a missing .spr before indexing its frames.
                    CSprRes* spr = (CSprRes*)GetResMgr()->Get(sprName.c_str());
                    if (!spr)
                    {
                        frame->m_layers[iLayer] = layer;
                        for (int k = iLayer + 1; k < nLayers; k++)
                            frame->m_layers[k] = 0;
                        action->m_frames[iFrame] = frame;
                        for (int f = iFrame + 1; f < frameCount; f++)
                            action->m_frames[f] = 0;
                        m_actions[iAction] = action;
                        mem.Free();
                        Unload();
                        ShowError("Error While Load Act");
                        return false;
                    }
                    if (layer->type == 0)
                    {
                        // BUG-RES-001: check the sprite index against the loaded .spr frame count, not 1000.
                        if (layer->index < 0 || layer->index >= (int)spr->m_frames.size())
                        {
                            ShowError("\xbd\xba\xc7\xc1\xb6\xf3\xc0\xcc\xc6\xae \xc6\xc4\xc0\xcf\xc0\xcc \xc0\xcc\xbb\xf3\xc7\xd4. \xb9\xae\xc0\xc7 \xbf\xe4\xb8\xc1");    // "스프라이트 파일이 이상함. 문의 요망" ("the sprite file is odd, please report it")
                            ShowError(name);
                            layer->index = 0;
                        }
                        if (!spr->m_frames.empty())
                        {
                            CSprFrame* sprFrame = spr->m_frames[layer->index];
                            CenterToCorner(layer, sprFrame->m_width, sprFrame->m_height);
                        }
                    }
                    else
                    {
                        // BUG-RES-001: check the RGBA sprite index against the loaded .spr RGBA frame count, not 1000.
                        if (layer->index < 0 || layer->index >= (int)spr->m_rgbaFrames.size())
                        {
                            ShowError("\xbd\xba\xc7\xc1\xb6\xf3\xc0\xcc\xc6\xae \xc6\xc4\xc0\xcf\xc0\xcc \xc0\xcc\xbb\xf3\xc7\xd4. \xb9\xae\xc0\xc7 \xbf\xe4\xb8\xc1");    // "스프라이트 파일이 이상함. 문의 요망" ("the sprite file is odd, please report it")
                            ShowError(name);
                            layer->index = 0;
                        }
                        if (!spr->m_rgbaFrames.empty())
                        {
                            CSprRgbaFrame* rgbaFrame = spr->m_rgbaFrames[layer->index];
                            CenterToCorner(layer, rgbaFrame->m_width, rgbaFrame->m_height);
                        }
                    }
                }
                frame->m_layers[iLayer] = layer;
            }
            // Version 0x200 stores an event id, but the loader drops it.
            if (header.version >= 0x200)
            {
                mem.Read(&frame->m_event, 4);
                if (header.version == 0x200)
                    frame->m_event = -1;
            }
            action->m_frames[iFrame] = frame;
        }
        m_actions[iAction] = action;
    }

    if (header.version >= 0x201)
    {
        char wavName[40];
        int nEvents;
        int iEvent;
        mem.Read(&nEvents, 4);
        if (nEvents > 0)
        {
            m_events.resize(nEvents);
            for (iEvent = 0; iEvent < nEvents; iEvent++)
            {
                mem.Read(wavName, 40);
                m_events[iEvent] = wavName;
            }
        }
    }
    mem.Free();
    return true;
}
