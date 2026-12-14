// Model.h - C3dModelRes, the .rsm (static model) resource, C3dModelNode,
// one node of its tree, and the cache of loaded models (1999 trial,
// code 0041BAF0 (trial 0041DF30)-0041D580 (trial 0041F9B0)).
//
// The trial's model is the same file format as the later game's
// (src/ArcExe/Model.h, which this header hides) with a smaller object:
//   - a resource has no base-class fields, so the model starts at +4;
//   - the nodes have no alpha byte and the textures are plain CTexture
//     pointers from the texture manager (no locks);
//   - the volume boxes are 0x28-byte file records (BoundBox.h);
//   - the models are cached by name in a global CModelMgr (the later game
//     goes through the resource manager).
// File versions 1.0 to 1.3 are read (1.0 and 1.1 have no boxes, 1.2 has
// boxes without the flag, 1.3 has the flag).

#ifndef TRIAL_MODEL_H
#define TRIAL_MODEL_H

#include "Common.h"
#include "Res.h"
#include "Mesh.h"
#include "RsmKeys.h"
#include "BoundBox.h"

struct CTexture;                        // build fix: RC.h defines it as a struct
class C3dModelRes;

// The 0x18-byte element of the slot array at +0x08 of the model. No
// loader fills it; only the release code touches it. The destructor
// 0041C4C0 (trial 0041E900) is the same as the later game's (the Aug 2001 form, no store
// after the delete).
struct C3dModelSlot
{
    ~C3dModelSlot()
    {
        if (m_names)
            delete[] m_names;
    }

    std::string  m_name;    // +0x00
    int          m_count;   // +0x10
    std::string* m_names;   // +0x14 m_count names
};

// One node of an .rsm model, 0xB8 bytes.
class C3dModelNode
{
public:
    C3dModelNode();                     // 0041BAF0 (trial 0041DF30)
    ~C3dModelNode();                    // 0041BBB0 (trial 0041DFF0)
    void Free();                        // 0041BCF0 (trial 0041E130)

    std::string   m_name;               // +0x00
    std::string   m_parentName;         // +0x10 empty for the root
    C3dModelRes*  m_model;              // +0x20 owner
    C3dModelNode* m_parent;             // +0x24
    std::list<C3dModelNode*> m_children;// +0x28
    CMesh*        m_mesh;               // +0x34
    int           m_texCount;           // +0x38
    CTexture**    m_textures;           // +0x3C the node's textures, in file order
    CMatrix       m_matrix;             // +0x40 rest transform (0x30 bytes)
    CVector       m_pos;                // +0x70
    CVector       m_axis;               // +0x7C
    float         m_angle;              // +0x88
    CVector       m_scale;              // +0x8C
    CRotKeyList   m_rotKeys;            // +0x98
    CPosKeyList   m_posKeys;            // +0xA8 only the root's are read
};

// vtable 0048358C (4 slots: destructor, Create, Load, IsKindOf),
// 0x58 bytes, registered for "rsm" (registrar 0041BE20 (trial 0041E260)).
class C3dModelRes : public CRes
{
public:
    C3dModelRes();                      // 0041C0A0 (trial 0041E4E0)
    virtual ~C3dModelRes();             // 0041C1C0 (trial 0041E600) (deleting destructor 0041C000 (trial 0041E440))
    virtual bool Load(const char* name);// 0041C550 (trial 0041E990)
    void Free();                        // 0041C360 (trial 0041E7A0)
    C3dModelNode* FindNode(const char* name);   // 0041D320 (trial 0041F750)

    int           m_slotCount;          // +0x04 never filled by the loader
    C3dModelSlot* m_slots;              // +0x08
    std::list<C3dModelNode*> m_nodes;   // +0x0C every node, in file order
    std::list<std::string>   m_roots;   // +0x18 root node names
    std::map<std::string, CMesh*> m_meshes;  // +0x24 node name -> mesh
    std::string m_name;                 // +0x34 file name
    int   m_shadeType;                  // +0x44
    int   m_animLen;                    // +0x48 animation length
    std::list<CBoundBox*> m_boxes;      // +0x4C volume boxes

    DECLARE_RESOURCE(C3dModelRes)       // Create 0041BF80 (trial 0041E3C0), IsKindOf trial 0041E420
};

// The cache of loaded models (object 004A6198, built by trial 0041F7D0 at start
// up and deleted by the atexit handler trial 0041F800). Models stay loaded for
// the whole run.
class CModelMgr
{
public:
    CModelMgr();                        // 0041D3E0 (trial 0041F810)
    ~CModelMgr();                       // 0041D490 (trial 0041F8C0)
    void Clear();                       // 0041D580 (trial 0041F9B0) delete every model
    // 0041D5D0 (trial 0041FA00): the model called `name`, loading the file of that name
    // from the model folder the first time. 0 (after two error boxes, "Model Not
    // found" and the name) when the file cannot be read. Beta: one argument (ret 0x10);
    // the trial's second argument (the same text) is gone.
    C3dModelRes* Get(std::string name);

    std::map<std::string, C3dModelRes*> m_models;   // +0x00
};

extern CModelMgr g_models;              // 004A6198

#endif // TRIAL_MODEL_H
