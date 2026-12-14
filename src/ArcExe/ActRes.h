// ActRes.h - CActRes, a loaded .act sprite animation, and its action,
// frame and layer types.
#ifndef ARC_ACTRES_H
#define ARC_ACTRES_H

#include <vector>
#include "Res.h"

// One piece of a frame (0x20 bytes), laid out like the file record.
struct CActLayer
{
    int   x;                // +0x00 top-left corner, unscaled (the loader
    int   y;                // +0x04 converts the file's centre point)
    int   index;            // +0x08 sprite frame in the .spr
    DWORD flags;            // +0x0C bit 0: mirror left and right
    BYTE  r;                // +0x10 tint colour; all four 0xFF = no tint
    BYTE  g;                // +0x11
    BYTE  b;                // +0x12
    BYTE  a;                // +0x13
    float scale;            // +0x14
    int   rotation;         // +0x18 whole degrees
    int   type;             // +0x1C 0 palette frame, 1 RGBA frame
};

// One frame of an action.
struct CActFrame
{
    CActFrame(int layerCount);  // 00403BB0
    ~CActFrame();               // 00403BF3

    RECT        m_rect1;        // +0x00 two rectangles, loaded but never read
    RECT        m_rect2;        // +0x10
    CActLayer** m_layers;       // +0x20
    int         m_layerCount;   // +0x24
    int         m_event;        // +0x28 event (sound) id, -1 for none
};

// One action: an array of frames.
struct CActAction
{
    CActAction(int frameCount); // 00403C69
    ~CActAction();              // 00403CA1

    CActFrame** m_frames;       // +0x00
    int         m_frameCount;   // +0x04
};

class CActRes : public CRes
{
    DECLARE_RESOURCE(CActRes)
public:
    CActRes();                              // 004047B5
    virtual ~CActRes();                     // 0040481C
    virtual bool Load(const char* name);    // 00404A54
    virtual void Unload();                  // 004048BD
    // Free the old actions and make room for n new ones.
    void AllocActions(int n);
    // Turn a layer's centre point into its top-left corner.
    void CenterToCorner(CActLayer* layer, int width, int height);
    // The sound file of event i, or 0 past the end.
    const char* GetEventName(int i);
    // The number of actions (sprite sequences) in the set.
    int GetActionCount() { return m_actionCount; }
    // The number of frames of one action. An action number past the end
    // is clamped to the last action first.
    int GetFrameCount(int action)
    {
        if (action >= m_actionCount)
            action = m_actionCount - 1;
        else if (action < 0)
            action = 0;
        return m_actions[action]->m_frameCount;
    }
    // Neither number is checked here; the callers keep them in range,
    // or not.
    CActFrame* GetFrame(int action, int frame)
    {
        return m_actions[action]->m_frames[frame];
    }

    CActAction** m_actions;     // +0x10
    int          m_actionCount; // +0x14
    std::vector<std::string> m_events;  // +0x18 event (sound) file names
};

#endif // ARC_ACTRES_H
