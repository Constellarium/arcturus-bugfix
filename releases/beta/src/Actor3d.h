// Actor3d.h - C3dActor, a placed .rsm model, and its instance tree (1999
// trial; code 0040DDA0 (trial 0040DB00)-004110FF in actor3d.cpp and actor2d.cpp's neighbour).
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

// 00411320 (trial 00410110): true when the point (px, pz) is left of the edge a -> b (the
// cross product of the edge and the point is positive). The ground's pick
// and the model boxes use it. Written in actor3d.cpp.
int __cdecl PointLeftOfEdge(float ax, float az, float bx, float bz, float px, float pz);
// 004116D0 (trial 00410730): the value at x of the line through (x0, y0) and (x1, y1).
float __cdecl Remap(float x0, float x1, float x, float y0, float y1);

// One node of an actor's instance tree: a copy of a resource node
// (C3dModelNode) with its own pose and its own lit colours. The mesh and the
// textures stay shared with the resource. 0x12C bytes in the Beta, the later
// game's layout (src/ArcExe/Actor3d.h); the trial's was 0xF0 (every member
// from m_node on sits 4 bytes later, from m_pos on 0x34 later: Beta code reads
// m_actor at +0x10C where the trial read +0xD8).
class C3dInstance
{
public:
    C3dInstance();                                  // 0040DDA0 (trial 0040DB00)
    ~C3dInstance();                                 // 0040DE80 (trial 0040DBB0)
    void Free();                                    // 0040DF60 (trial 0040DC90)
    // trial 0040DD40: bake the light into m_colors, one colour per face corner,
    // and light the children. shadeType 0 is unlit white, 1 one colour per
    // face, 2 smoothed over the faces of a smoothing group.
    void Light(const CMatrix& parent, const CVector& dir, const CVector& diffuse,
               const CVector& ambient, int shadeType);
    void Build(C3dModelNode* src);                  // 0040EE30 (trial 0040E570)
    // 0040F0C0 (trial 0040E7C0): project the mesh and queue every visible face on its texture.
    void Draw(CRC* rc, const CMatrix& parent, int mirrored);
    void SetPose(int frame);                        // 0040F500 (trial 0040EBD0)
    // trial 0040EC10: grow box (y, z, x ranges) by the mesh's vertices.
    void Bbox(float* box, const CMatrix& parent);

    std::string  m_name;            // +0x00
    int          m_texCount;        // +0x10
    CTexture**   m_textures;        // +0x14 copied from the resource node
    int          m_identity;        // +0x18 1 when m_node is the identity (Beta, as the later game)
    CMatrix      m_node;            // +0x1C the node's matrix (the mesh is moved by it)
    CMatrix      m_translate;       // +0x4C translation by m_pos
    CMatrix3     m_rot;             // +0x7C rotation and scale (posed by the keys)
    CMatrix      m_local;           // +0xA0 m_rot x m_translate (Beta, as the later game)
    CVector      m_pos;             // +0xD0
    CVector      m_axis;            // +0xDC rotation axis
    float        m_angle;           // +0xE8
    CVector      m_scale;           // +0xEC
    CMesh*       m_mesh;            // +0xF8 shared with the resource
    CRotKeyList  m_rotKeys;         // +0xFC
    C3dActor*    m_actor;           // +0x10C owner
    C3dInstance* m_parent;          // +0x110
    std::list<C3dInstance*> m_children;  // +0x114
    DWORD*       m_colors;          // +0x120 lit corner colours, three per face
    CQueuedFace* m_records;         // +0x124 one queued face per mesh face (Build allocates them,
                                    //  Light fills the colours and texture coordinates, Draw the
                                    //  corners, and links the visible ones onto their textures)
    // (no m_alpha: the Beta instance is 0x128 bytes, C3dActor::SetModel 0040FEC0
    //  allocates 0x128; the later game has an int at +0x128)
};

// The 3D model actor, vtable 004882A8 (7 slots). 0x21C bytes in the Beta: the
// later game's layout (src/ArcExe/Actor3d.h, placement matrices and a y extent);
// the trial's was 0x150.
class C3dActor : public CActor
{
    DECLARE_FACTORY_NAMED(C3dActor)     // registrar 0040F7E0 (trial 0040EE10), Create 0040F990 (trial 0040EFE0), IsKindOf trial 0040F040
public:
    C3dActor();                         // 0040FBC0 (trial 0040F200)
    virtual ~C3dActor();                // 0040FA30 (trial 0040F080) (scalar deleting 0040FA10 (trial 0040F060))
    // slot 6 (trial 0040FA10): draw the model with the matrix (the world matrix times the view)
    virtual void Draw(CRC* rc, const CMatrix* view);

    // 0040FEC0 (trial 0040F2E0): show the model node `root` (build the instance tree, take
    // its position keys, work out the box).
    void SetModel(C3dModelNode* root);
    void Free();                        // 0040FCB0 (Beta)
    // trial 0040F630: the model's extent from the instance tree; centres the
    // model on its pivot and sets the corners and the world extent.
    void ComputeBox();
    // trial 0040F9C0: pose the model at animation position `frame`.
    void SetAnimFrame(int frame);
    // trial 0040F540: light the model (direction, diffuse, ambient).
    void Light(CVector* dir, CVector* diffuse, CVector* ambient);
    // trial 0040FD10: is the point inside the model's boxes? 1 or 0 in eax (int,
    // not bool: the callers test eax, the body returns mov eax, 1).
    int Contains(CVector p);
    // trial 0040FE90: push *p out of the boxes.
    void PushOut(CVector* p);
    // trial 00410150: raise *height to the top of the boxes under pos.
    void RaiseHeight(const CVector* pos, float* height);

    CVector  m_position;                // +0x04
    CVector  m_rot;                     // +0x10 degrees; y is the yaw
    CVector  m_scale;                   // +0x1C
    CVector  m_pivot;                   // +0x28 minus the box centre (bottom at 0)
    std::string m_name;                 // +0x34 script label prefix
    char     m_pad44[4];                // +0x44
    float    m_animSpeed;               // +0x48 from the .rsw record
    int      m_animLen;                 // +0x4C the model's animation length
    int      m_50;                      // +0x50 (an int; PushOutOfModel skips an actor with it set)
    int      m_shadeType;               // +0x54 the model's shade type
    CMatrix  m_keyMatrix;               // +0x58 the position key at the current frame
    CMatrix  m_matrix;                  // +0x88 placement: rotation, position, scale (Beta, as the later game)
    CMatrix  m_inverse;                 // +0xB8 inverse of the 3x3 part of m_matrix (Beta)
    CMatrix  m_boxMatrix;               // +0xE8 key x placement (Beta; later game's placeholder name)
    CMatrix  m_drawMatrix;              // +0x118 pivot x key x placement (Beta; placeholder name)
    C3dInstance* m_root;                // +0x148 (trial +0x88)
    std::list<CBoundBox*> m_boxes;      // +0x14C copy of the model's volume boxes
    float    m_yLo, m_yHi;              // +0x158 the model's box (centred on the pivot, top at 0)
    float    m_zLo, m_zHi;              // +0x160 in z (relative to the position)
    float    m_xLo, m_xHi;              // +0x168 and in x
    float    m_minX, m_maxX;            // +0x170 the box's extent in the world, after placement
    float    m_minY, m_maxY;            // +0x178 (Beta, as the later game)
    float    m_minZ, m_maxZ;            // +0x180
    int      m_drawnFrame;              // +0x188 CRC frame it was last drawn in (Beta, as the later game)
    CPosKeyList m_posKeys;              // +0x18C the root's position keys
    std::string m_str19C;               // +0x19C never used
    std::string m_str1AC;               // +0x1AC never used
    CVector  m_top[4];                  // +0x1BC corners of the box's top (y 0)
    CVector  m_bottom[4];               // +0x1EC and of its bottom
};

#endif
