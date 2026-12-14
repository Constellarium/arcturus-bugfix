// Actor3d.h - C3dActor, a placed .rsm model, and its instance tree (1999
// trial; code 0040DB00-004110FF in actor3d.cpp and actor2d.cpp's neighbour).
//
// The later game's version is src/ArcExe/Actor3d.h (C3dActor 0x21C bytes,
// C3dInstance 0x12C); the trial's are smaller: the instance keeps no draw
// records (it queues its faces straight on the render context), no
// identity flag and no alpha, and the actor keeps no per-box matrices.
//
// CActor is the base of both actor kinds (the later game's header
// src/ArcExe/Actor.h, shared).

#ifndef TRIAL_ACTOR3D_H
#define TRIAL_ACTOR3D_H

#include "Common.h"
#include "Math3d.h"
#include "RC.h"
#include "Actor.h"
#include "RsmKeys.h"
#include <list>
#include <string>

class C3dModelNode;
class CBoundBox;
class CMesh;
struct CTexture;
class C3dActor;

// 00410110: true when the point (px, pz) is left of the edge a -> b (the
// cross product of the edge and the point is positive). The ground's pick
// and the model boxes use it. Written in actor3d.cpp.
int __cdecl PointLeftOfEdge(float ax, float az, float bx, float bz, float px, float pz);
// 00410730: the value at x of the line through (x0, y0) and (x1, y1).
float __cdecl Remap(float x0, float x1, float x, float y0, float y1);

// One node of an actor's instance tree, 0xF0 bytes: a copy of a resource
// node (C3dModelNode) with its own pose and its own lit colours. The mesh
// and the textures stay shared with the resource.
class C3dInstance
{
public:
    C3dInstance();                                  // 0040DB00
    ~C3dInstance();                                 // 0040DBB0
    void Free();                                    // 0040DC90
    // 0040DD40: bake the light into m_colors, one colour per face corner,
    // and light the children. shadeType 0 is unlit white, 1 one colour per
    // face, 2 smoothed over the faces of a smoothing group.
    void Light(const CMatrix& parent, const CVector& dir, const CVector& diffuse,
               const CVector& ambient, int shadeType);
    void Build(C3dModelNode* src);                  // 0040E570
    // 0040E7C0: project the mesh and queue every visible face on its texture.
    void Draw(CRC* rc, const CMatrix& parent, int mirrored);
    void SetPose(int frame);                        // 0040EBD0
    // 0040EC10: grow box (y, z, x ranges) by the mesh's vertices.
    void Bbox(float* box, const CMatrix& parent);

    std::string  m_name;            // +0x00
    int          m_texCount;        // +0x10
    CTexture**   m_textures;        // +0x14 copied from the resource node
    CMatrix      m_node;            // +0x18 the node's matrix (the mesh is moved by it)
    CMatrix      m_translate;       // +0x48 translation by m_pos
    CMatrix3     m_rot;             // +0x78 rotation and scale (posed by the keys)
    CVector      m_pos;             // +0x9C
    CVector      m_axis;            // +0xA8 rotation axis
    float        m_angle;           // +0xB4
    CVector      m_scale;           // +0xB8
    CMesh*       m_mesh;            // +0xC4 shared with the resource
    CRotKeyList  m_rotKeys;         // +0xC8
    C3dActor*    m_actor;           // +0xD8 owner
    C3dInstance* m_parent;          // +0xDC
    std::list<C3dInstance*> m_children;  // +0xE0
    DWORD*       m_colors;          // +0xEC lit corner colours, three per face
};

// The 3D model actor, 0x150 bytes, vtable 00483454 (code 0040F080-00410300).
class C3dActor : public CActor
{
    DECLARE_FACTORY_NAMED(C3dActor)     // registrar 0040EE10, Create 0040EFE0, IsKindOf 0040F040
public:
    C3dActor();                         // 0040F200
    virtual ~C3dActor();                // 0040F080 (scalar deleting 0040F060)
    // slot 6 (0040FA10): draw the model with the matrix (the world matrix times the view)
    virtual void Draw(CRC* rc, const CMatrix* view);

    // 0040F2E0: show the model node `root` (build the instance tree, take
    // its position keys, work out the box).
    void SetModel(C3dModelNode* root);
    // 0040F630: the model's extent from the instance tree; centres the
    // model on its pivot and sets the corners and the world extent.
    void ComputeBox();
    // 0040F9C0: pose the model at animation position `frame`.
    void SetAnimFrame(int frame);
    // 0040F540: light the model (direction, diffuse, ambient).
    void Light(CVector* dir, CVector* diffuse, CVector* ambient);
    // 0040FD10: is the point inside the model's boxes? 1 or 0 in eax (int,
    // not bool: the callers test eax, the body returns mov eax, 1).
    int Contains(CVector p);
    // 0040FE90: push *p out of the boxes.
    void PushOut(CVector* p);
    // 00410150: raise *height to the top of the boxes under pos.
    void RaiseHeight(const CVector* pos, float* height);

    CVector  m_position;                // +0x04
    CVector  m_rot;                     // +0x10 degrees; y is the yaw
    CVector  m_scale;                   // +0x1C
    CVector  m_pivot;                   // +0x28 minus the box centre (bottom at 0)
    std::string m_name;                 // +0x34 script label prefix
    char     m_pad44[4];                // +0x44
    float    m_animSpeed;               // +0x48 from the .rsw record
    int      m_animLen;                 // +0x4C the model's animation length
    char     m_pad50[4];                // +0x50
    int      m_shadeType;               // +0x54 the model's shade type
    CMatrix  m_keyMatrix;               // +0x58 the position key at the current frame
    C3dInstance* m_root;                // +0x88
    std::list<CBoundBox*> m_boxes;      // +0x8C copy of the model's volume boxes
    float    m_yLo, m_yHi;              // +0x98 the model's box (centred on the pivot, top at 0)
    float    m_zLo, m_zHi;              // +0xA0 in z (relative to the position)
    float    m_xLo, m_xHi;              // +0xA8 and in x
    float    m_minX, m_maxX, m_minZ, m_maxZ;    // +0xB0 the box's extent on the ground, after placement
    CPosKeyList m_posKeys;              // +0xC0 the root's position keys
    std::string m_strD0;                // +0xD0 never used
    std::string m_strE0;                // +0xE0 never used
    CVector  m_top[4];                  // +0xF0 corners of the box's top (y 0)
    CVector  m_bottom[4];               // +0x120 and of its bottom
};

#endif
