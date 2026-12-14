// Actor3d.h - C3dActor, a placed .rsm model, and its instance tree.
//

#ifndef ARC_ACTOR3D_H
#define ARC_ACTOR3D_H

#include <list>
#include <string>
#include "Actor.h"
#include "Math3d.h"
#include "RsmKeys.h"
#include "ScreenVertex.h"

class CRC;
class CMesh;
class CTexture;
class CBoundBox;
class C3dModelNode;
class C3dActor;
struct CFaceColors;

// The draw record of one face (100 bytes): its three screen vertices and
// the next record queued on the same texture (CTexture +0xDC).
struct CTriRecord
{
    CScreenVertex v[3];         // +0x00
    CTriRecord*   next;         // +0x60
};

// One node of an actor's instance tree (0x12C bytes).
class C3dInstance
{
public:
    C3dInstance();                                  // 00407890
    ~C3dInstance();                                 // 00407956
    void Free();                                    // 004079C2
    C3dInstance* Find(std::string name);            // 00407B37
    void Light(const CMatrix& parent, const CVector& dir, const CVector& color,
               const CVector& ambient, int shadeType);  // 00407C5E
    void Build(C3dModelNode* src);                  // 00408A95
    void Draw(CRC* rc, const CMatrix& parent, int mirrored);  // 00408DCC
    void SetPose(int frame);                        // 00409439
    void Bbox(float* box, const CMatrix& parent);   // 004094D6

    void SetActor(C3dActor* actor) { m_actor = actor; }
    // 0xFF is opaque.
    int GetAlpha() { return m_alpha; }

    std::string  m_name;            // +0x00
    int          m_texCount;        // +0x10
    CTexture**   m_textures;        // +0x14 copied from the resource node
    int          m_identity;        // +0x18 1 when +0x1C is the identity
    CMatrix      m_node;            // +0x1C node matrix (mesh only)
    CMatrix      m_translate;       // +0x4C translation by +0xD0
    CMatrix3     m_rot;             // +0x7C rotation and scale (posed)
    CMatrix      m_local;           // +0xA0 m_rot x m_translate
    CVector      m_pos;             // +0xD0
    float        m_axis[3];         // +0xDC rotation axis
    float        m_angle;           // +0xE8 rotation angle
    float        m_scale[3];        // +0xEC
    CMesh*       m_mesh;            // +0xF8 shared with the resource
    CRotKeyList  m_rotKeys;         // +0xFC
    C3dActor*    m_actor;           // +0x10C owner
    C3dInstance* m_parent;          // +0x110
    std::list<C3dInstance*> m_children;  // +0x114
    CFaceColors* m_colors;          // +0x120 lit corner colours, one per face
    CTriRecord*  m_records;         // +0x124 draw records, one per face
    int          m_alpha;           // +0x128
};

// 1 when (px, pz) lies left of the edge a-b.
int __stdcall PointLeftOfEdge(float ax, float az, float bx, float bz,
                              float px, float pz);
// The value at x of the line through (x0, y0) and (x1, y1).
float __stdcall Remap(float x0, float x1, float x, float y0, float y1);

class C3dActor : public CActor
{
    DECLARE_FACTORY_NAMED(C3dActor)     // registrar 0040968B, slots 1 and 2
public:
    C3dActor();                         // 00409726
    virtual ~C3dActor() { Free(); }     // 0040BA80, slot 0 via 0040BA50
    // Slot 6: draw the model with the view matrix.
    virtual void Draw(CRC* rc, CMatrix* view);

    void Free();                                        // 0040986F
    void CopyBoxes(std::list<CBoundBox*>& boxes);       // 00409982
    void SetPlacement(float rx, float ry, float rz, float x, float y, float z,
                      float sx, float sy, float sz);    // 00409A63
    void SetModel(C3dModelNode* root);                  // 00409B5F
    void Light(const CVector& dir, const CVector& color,
               const CVector& ambient);                 // 00409C1B
    void ComputeBox();                                  // 00409FD1
    // Pose the model at animation frame `frame` (0.. +0x4C - 1;
    // anything else shows "anim range error" and uses 0).
    void SetAnimFrame(int frame);
    void SetNodeFrame(int frame, C3dInstance* node);    // 0040A690

    // Collision with the volume boxes.
    int  Contains(CVector p);                            // 0040ABDF
    void PushOut(CVector* p);                            // 0040AD0D
    void RaiseHeight(const CVector* pos, float* height); // 0040B005

    CVector      m_pos;             // +0x04 placement position
    CVector      m_rot;             // +0x10 rotation about x, y, z, degrees
    CVector      m_scale;           // +0x1C scale along x, y, z
    CVector      m_pivot;           // +0x28 minus the box centre (bottom at 0)
    std::string  m_name;            // +0x34 the model's name in the map
    BYTE         m_pad044[0x48 - 0x44];
    float        m_animSpeed;       // +0x48 animation frames per tick, x80 (CArcturus3dActor)
    int          m_animLen;         // +0x4C animation length in frames
    int          m_blockType;       // +0x50 nonzero: no collision (RSW m_blockType, setblock)
    int          m_shadeType;       // +0x54
    CMatrix      m_keyMatrix;       // +0x58 current position key
    CMatrix      m_matrix;          // +0x88 placement: rotation, position, scale
    CMatrix      m_inverse;         // +0xB8 inverse of the 3x3 part of +0x88
    CMatrix      m_boxMatrix;       // +0xE8 key x placement (placeholder)
    CMatrix      m_drawMatrix;      // +0x118 pivot x key x placement (placeholder)
    C3dInstance* m_root;            // +0x148 root of the instance tree
    std::list<CBoundBox*> m_boxes;  // +0x14C volume boxes
    float        m_bounds[6];       // +0x158 model box: min/max y, z, x
    float        m_boxMinX, m_boxMaxX;  // +0x170 world-space box
    float        m_boxMinY, m_boxMaxY;  // +0x178
    float        m_boxMinZ, m_boxMaxZ;  // +0x180
    int          m_drawnFrame;      // +0x188 CRC frame it was last drawn in
    CPosKeyList  m_posKeys;         // +0x18C
    std::string  m_19C;             // +0x19C (placeholder)
    std::string  m_1AC;             // +0x1AC (placeholder)
    CVector      m_top[4];          // +0x1BC top corners of the box
    CVector      m_bottom[4];       // +0x1EC bottom corners
};

#endif // ARC_ACTOR3D_H
