// Model.h - C3dModelRes, the .rsm (static model) resource, and
// C3dModelNode, one node of its tree.
#ifndef ARC_MODEL_H
#define ARC_MODEL_H

#include <list>
#include <map>
#include <string>
#include "Res.h"
#include "Mesh.h"
#include "RsmKeys.h"

class CTexture;
class CBoundBox;
class C3dModelRes;

// The element of the array at +0x14 of both model resources.
// No loader fills it; only the release code touches it.
struct C3dModelSlot
{
    ~C3dModelSlot()
    {
#if defined(ARC_FAMILY_2001)
        // The 2001 family does not store NULL to m_names after the delete.
        if (m_names)
            delete[] m_names;
#else
        if (m_names) {
            delete[] m_names;
            m_names = 0;
        }
#endif
    }

    std::string  m_name;    // +0x00
    int          m_count;   // +0x10
    std::string* m_names;   // +0x14 m_count names
};

// One node of an .rsm model, 0xBC bytes.
class C3dModelNode
{
public:
    C3dModelNode();                     // 00420530
    ~C3dModelNode();                    // 004205E7
    void Free();                        // 00420671

    std::string   m_name;               // +0x00
    std::string   m_parentName;         // +0x10 empty for the root
    C3dModelRes*  m_model;              // +0x20 owner
    C3dModelNode* m_parent;             // +0x24
    std::list<C3dModelNode*> m_children;  // +0x28
    CMesh*      m_mesh;                 // +0x34
    int         m_texCount;             // +0x38
    CTexture**  m_textures;             // +0x3C locked textures
    float m_matrix[12];                 // +0x40 4x3 node matrix
    float m_pos[3];                     // +0x70
    float m_axis[3];                    // +0x7C rotation axis
    float m_angle;                      // +0x88 rotation angle
    float m_scale[3];                   // +0x8C
    BYTE  m_alpha;                      // +0x98 copied from the model
    CRotKeyList m_rotKeys;              // +0x9C
    CPosKeyList m_posKeys;              // +0xAC only the root's are read
};

class C3dModelRes : public CRes
{
    DECLARE_RESOURCE(C3dModelRes)
public:
    C3dModelRes();                          // 0042080B
    virtual ~C3dModelRes();                 // 004208CC
    virtual bool Load(const char* name);    // 00420B83
    virtual void Unload() { Free(); }       // 00423AC0 (inline COMDAT)

    void Free();                            // 00420968
    C3dModelNode* FindNode(const char* name);   // 00421A4C

    int           m_slotCount;          // +0x10 never filled by the loader
    C3dModelSlot* m_slots;              // +0x14
    std::list<C3dModelNode*> m_nodes;   // +0x18 every node, in file order
    std::list<std::string>   m_roots;   // +0x24 root node names
    std::map<std::string, CMesh*> m_meshes;  // +0x30 node name -> mesh
    std::string m_name;                 // +0x40 file name
    int   m_shadeType;                  // +0x50
    int   m_animLen;                    // +0x54 animation length
    BYTE  m_alpha;                      // +0x58 0xFF is opaque
    std::list<CBoundBox*> m_boxes;      // +0x5C volume boxes
};

#endif // ARC_MODEL_H
