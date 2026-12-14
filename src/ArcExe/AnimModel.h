// AnimModel.h - C3dAnimModelRes, the .rsx (vertex-animated model)
// resource, and C3dAnimNode / C3dAnimFrame, its node tree.
#ifndef ARC_ANIMMODEL_H
#define ARC_ANIMMODEL_H

#include <list>
#include <string>
#include "Math3d.h"
#include "Mesh.h"
#include "Res.h"
#include "Model.h"

class CTexture;
class C3dAnimModelRes;

// One animation frame of a node (8 bytes): that frame's vertices and,
// unless the node shares one set, its texture vertices.
struct C3dAnimFrame
{
    C3dAnimFrame();                     // 00421AC9
    ~C3dAnimFrame();                    // 00421B9F
    void Alloc(int count);              // 00421AEA
    void AllocTex(int count);           // 00421B75

    CVector*    m_verts;                // +0x00 m_vertCount vertices
    CTexVertex* m_texVerts;             // +0x04 m_texVertCount texture vertices
};

// The three lit corner colours of one face. The original
// allocates them as 12-byte records (imul 0xC), so they are a struct here
// rather than a DWORD[3] row.
struct CFaceColors {
    DWORD c[3];
};

class C3dAnimNode
{
public:
    C3dAnimNode();                      // 00421BF9
    ~C3dAnimNode();                     // 00421CB4
    // Bake the light into the vertex colours of this node and its
    // children for one animation frame.
    void Light(const CMatrix& world, int frame, const CVector& dir,
               const CVector& color, const CVector& ambient,
               int shadeType, int alpha);                      // 00421D1A
    void Free();                        // 0042293A

    std::string      m_name;            // +0x00
    std::string      m_parentName;      // +0x10 empty for the root
    C3dAnimModelRes* m_model;           // +0x20 owner
    C3dAnimNode*     m_parent;          // +0x24
    std::list<C3dAnimNode*> m_children; // +0x28
    int   m_vertCount;                  // +0x34 vertices per frame
    int   m_texVertCount;               // +0x38 texture vertices per set
    int   m_faceCount;                  // +0x3C
    int   m_texCount;                   // +0x40
    CFaceColors* m_colors;              // +0x44 lit colour of each face corner
    C3dAnimFrame* m_frames;             // +0x48 one record per animation frame
    CFace*     m_faces;                 // +0x4C
    CTexture** m_textures;              // +0x50 locked textures
    int   m_sharedTexVerts;             // +0x54 nonzero: one texture-vertex set, in frame 0
};

class C3dAnimModelRes : public CRes
{
    DECLARE_RESOURCE(C3dAnimModelRes)
public:
    C3dAnimModelRes();                      // 00422AF1
    virtual ~C3dAnimModelRes();             // 00422BE4
    virtual bool Load(const char* name);    // 00422DE4
    virtual void Unload() { Free(); }       // 00423EE0 (inline COMDAT)

    void Free();                            // 00422C62
    C3dAnimNode* FindNode(const char* name);  // 00422D67
    C3dAnimNode* GetRoot() { return *m_nodes.begin(); }

    int           m_slotCount;          // +0x10 never filled by the loader
    C3dModelSlot* m_slots;              // +0x14
    std::list<C3dAnimNode*> m_nodes;    // +0x18 the root comes first in every shipped file
    std::list<std::string>  m_roots;    // +0x24 root node names
    std::string   m_name;               // +0x30 never set by the loader
    int   m_shadeType;                  // +0x40 (2)
    int   m_frameCount;                 // +0x44 frames of the animation
    int   m_frameTicks;                 // +0x48 160 in every shipped file; no reader found
    float m_scale;                      // +0x4C (1.0)
    int   m_lit;                        // +0x50 set once Light has run
    CVector m_offset;                   // +0x54
    int   m_alpha;                      // +0x60 0xFF is opaque
};

#endif // ARC_ANIMMODEL_H
