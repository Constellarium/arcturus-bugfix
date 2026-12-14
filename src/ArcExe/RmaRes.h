// RmaRes.h - CRmaRes, the model action table (.rma) of the 3D battle
// actors.
#ifndef ARC_RMARES_H
#define ARC_RMARES_H
#include <vector>
#include "Res.h"

// One #action line.
struct CRmaAction
{
    CRmaAction() : m_start(-1), m_end(-1) {}

    int              m_start;   // +0x00 first frame; -1 = action not defined
    int              m_end;     // +0x04 last frame
    std::vector<int> m_hits;    // +0x08 the frames on which an attack lands
};

class CRmaRes : public CRes
{
    DECLARE_RESOURCE(CRmaRes)
public:
    CRmaRes();                              // 00403DE7
    virtual ~CRmaRes();                     // 00403EA6
    virtual bool Load(const char* name);    // 004040B1
    virtual void Unload();                  // 00403F24

    std::string& GetModelName(int action);  // 00403F98
    int GetStart(int action);               // 00403FC2
    int GetEnd(int action);                 // 00403FE0
    int IsHitFrame(int action, int frame);  // 00403FFF
    int IsDefined(int action);              // 0040406D

    std::vector<CRmaAction>  m_actions;     // +0x10 indexed by action number
    std::vector<std::string> m_models;      // +0x20 the .rsx names, in file order
    std::vector<int>         m_actionModel; // +0x30 action -> index into m_models
    float m_interiorZoom;                   // +0x40 #interiorzoom
    float m_shadowZoom;                     // +0x44 #shadowzoom
    int   m_interiorOffsetX;                // +0x48 #interioroffsetx
    int   m_interiorOffsetY;                // +0x4C #interioroffsety
    int   m_interiorFrames[2];              // +0x50 #interiorframes a b
};

#endif // ARC_RMARES_H
