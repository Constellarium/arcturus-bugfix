// actor3d.cpp - the 3D model actor C3dActor and its instance tree
// C3dInstance (0040DDA0 (trial 0040DB00)-004116D0 (trial 00410730)).
//
// C3dActor places one static .rsm model in the world. The resource
// (C3dModelRes) is shared; each actor builds its own tree of C3dInstance
// nodes from it, poses the tree for the animation frame, bakes the light
// into per-face colours and draws the faces by queueing them on their
// textures. The actor also owns a copy of the model's volume boxes, which
// the field uses for collision. The later game's version of all this is
// src/ArcExe/c3dactor.cpp; the structure is the same.

#include "Common.h"
#include "Actor3d.h"
#include "Model.h"
#include "Mesh.h"
#include "BoundBox.h"
#include "RC.h"
#include "window.h"
#include <math.h>
#include <stdlib.h>

IMPLEMENT_FACTORY_NAMED(C3dActor, "3dActor")        // registrar initializer 0040F730 (trial 0040ED60), atexit 0040FBA0 (trial 0040F1E0)

#define DEG2RAD 0.017453289f         // 00483490; a literal (see BUILD.md)
#define CLIP_NEAR 1.0f                // 00483394; a literal (see BUILD.md)
// 00488208: a named constant, not a literal: the Beta loads it first
// (fld [00488208]; fmul [v.z]), as VC6 does for a file-scope const float only.
const float Z_SCALE = 10.0f;

// 00411320 (trial 00410110)
int __cdecl PointLeftOfEdge(float ax, float az, float bx, float bz, float px, float pz)    // int: mov eax,1 / xor eax,eax
{
    if ((bz - az) * (px - ax) - (pz - az) * (bx - ax) > 0.0f)
        return 1;
    return 0;
}

// 004116D0 (trial 00410730)
float __cdecl Remap(float x0, float x1, float x, float y0, float y1)
{
    float t = (x - x0) / (x1 - x0);
    return t * y1 + (1.0f - t) * y0;
}

// The tables of the lighting and the drawing. 1000 entries each; neither
// is checked against the mesh's face or vertex count.
static CVector   s_faceNormals[1000];       // 0049F050
static CVector   s_vertNormals[1000];       // 0049C170
static CTlVertex s_screen[1000];            // 00495410 (x, y and 1/z are set)

// ---------------------------------------------------------------------
// C3dInstance

// 0040DDA0 (trial 0040DB00)
C3dInstance::C3dInstance()
{
    // Beta order of the stores (0040DE1F..), and the draw records cleared too
    m_parent = 0;
    m_textures = 0;
    m_mesh = 0;
    m_colors = 0;
    m_records = 0;
}

// 0040DE80 (trial 0040DBB0)
C3dInstance::~C3dInstance()
{
    Free();
}

// 0040DF60: from src/ArcExe c3dactor.cpp; Beta bytes identical (evidence: 0040df60
// ?Free@C3dInstance@@QAEXXZ game:jewel-sp5-o2:c3dactor.obj exact). Trial 0040DC90. The children, then the texture pointer array (the textures
// belong to the resource) and the colours.
void C3dInstance::Free()
{
    // Beta (same bytes as the later game's src/ArcExe/c3dactor.cpp, Jewel path):
    // no store into the list entry after the delete, and the draw records freed.
    std::list<C3dInstance*>::iterator it = m_children.begin();
    while (it != m_children.end()) {
        delete *it;
        it++;
    }
    m_children.erase(m_children.begin(), m_children.end());

    if (m_textures) {
        for (int i = 0; i < m_texCount; i++)
            ;
        delete[] m_textures;
        m_textures = 0;
    }
    if (m_colors) {
        delete[] m_colors;
        m_colors = 0;
    }
    if (m_records) {
        delete[] m_records;
        m_records = 0;
    }
}

// trial 0040DD40
void C3dInstance::Light(const CMatrix& parent, const CVector& dir, const CVector& diffuse,
                        const CVector& ambient, int shadeType)
{
    CMatrix local;
    local.Multiply(m_rot, m_translate);
    CMatrix world;
    world.Multiply(local, parent);
    CMatrix M;
    M.Multiply(m_node, world);

    std::list<int> groups[32];
    int i;
    int g;
    int f;

    if (shadeType == 0)
    {
        for (i = 0; i < m_mesh->m_numFaces; i++)
            for (int k = 0; k < 3; k++)
                m_colors[i * 3 + k] = 0xFFFFFFFF;
    }
    else if (shadeType == 1)
    {
        for (i = 0; i < m_mesh->m_numFaces; i++)
        {
            CFace* face = &m_mesh->m_faces[i];
            CVector p0, p1, p2;
            p0.Transform(*(CVector*)&m_mesh->m_vertices[face->vertex[0]], M);
            p1.Transform(*(CVector*)&m_mesh->m_vertices[face->vertex[1]], M);
            p2.Transform(*(CVector*)&m_mesh->m_vertices[face->vertex[2]], M);
            CVector n;
            n.Cross(p2 - p1, p2 - p0);
            n.Normalize();
            float d = n.z * dir.z + n.x * dir.x + n.y * dir.y;
            if (d < 0.0f)
                d = 0.0f;
            float r = d * diffuse.x + ambient.x;
            if (1.0f < r)
                r = 1.0f;
            float gr = d * diffuse.y + ambient.y;
            if (1.0f < gr)
                gr = 1.0f;
            float b = d * diffuse.z + ambient.z;
            if (1.0f < b)
                b = 1.0f;
            for (int k = 0; k < 3; k++)
            {
                int r8, g8, b8;
                if (m_mesh->m_texVertices[face->texVertex[k]].color == 0)
                {
                    r8 = (int)(r * 255.0f);
                    g8 = (int)(gr * 255.0f);
                    b8 = (int)(b * 255.0f);
                }
                else
                {
                    r8 = (int)(r * 128.0f);
                    g8 = (int)(gr * 128.0f);
                    b8 = (int)(b * 128.0f);
                }
                m_colors[i * 3 + k] = (((0xFFFFFF00u | r8) << 8 | g8) << 8) | b8;
            }
        }
    }
    else if (shadeType == 2)
    {
        for (i = 0; i < m_mesh->m_numFaces; i++)
        {
            CFace* face = &m_mesh->m_faces[i];
            CVector p0, p1, p2;
            p0.Transform(*(CVector*)&m_mesh->m_vertices[face->vertex[0]], M);
            p1.Transform(*(CVector*)&m_mesh->m_vertices[face->vertex[1]], M);
            p2.Transform(*(CVector*)&m_mesh->m_vertices[face->vertex[2]], M);
            s_faceNormals[i].Cross(p2 - p1, p2 - p0);
            s_faceNormals[i].Normalize();
            groups[face->smoothGroup].push_back(i);
        }
        for (g = 0; g < 32; g++)
        {
            if (groups[g].size() == 0)
                continue;
            // each vertex gets the sum of the normals of the group's faces that use it
            for (i = 0; i < m_mesh->m_numVertices; i++)
            {
                s_vertNormals[i].Set(0.0f, 0.0f, 0.0f);
                for (f = 0; f < m_mesh->m_numFaces; f++)
                {
                    CFace* face = &m_mesh->m_faces[f];
                    if (face->smoothGroup == g
                        && (face->vertex[0] == i || face->vertex[1] == i || face->vertex[2] == i))
                        s_vertNormals[i] += s_faceNormals[f];
                }
                if (s_vertNormals[i].Length() != 0.0f)
                    s_vertNormals[i].Normalize();
            }
            for (std::list<int>::iterator it = groups[g].begin(); it != groups[g].end(); ++it)
            {
                CFace* face = &m_mesh->m_faces[*it];
                for (int k = 0; k < 3; k++)
                {
                    CVector* n = &s_vertNormals[face->vertex[k]];
                    float d = n->x * dir.x + n->z * dir.z + n->y * dir.y;
                    if (d < 0.0f)
                        d = 0.0f;
                    float r = d * diffuse.x + ambient.x;
                    if (1.0f < r)
                        r = 1.0f;
                    float gr = d * diffuse.y + ambient.y;
                    if (1.0f < gr)
                        gr = 1.0f;
                    float b = d * diffuse.z + ambient.z;
                    if (1.0f < b)
                        b = 1.0f;
                    int r8, g8, b8;
                    if (m_mesh->m_texVertices[face->texVertex[k]].color == 0)
                    {
                        r8 = (int)(r * 255.0f);
                        g8 = (int)(gr * 255.0f);
                        b8 = (int)(b * 255.0f);
                    }
                    else
                    {
                        r8 = (int)(r * 128.0f);
                        g8 = (int)(gr * 128.0f);
                        b8 = (int)(b * 128.0f);
                    }
                    m_colors[*it * 3 + k] = (((0xFFFFFF00u | r8) << 8 | g8) << 8) | b8;
                }
            }
        }
    }

    // the Beta: the colours and the texture coordinates into the face records
    // (0040EC73), for Draw to add the corners to
    CTexVertex* texVertices = m_mesh->m_texVertices;
    for (i = 0; i < m_mesh->m_numFaces; i++)
    {
        CFace* face = &m_mesh->m_faces[i];
        CQueuedFace* rec = &m_records[i];
        rec->m_tri.v[0].color = m_colors[i * 3];
        rec->m_tri.v[0].u = texVertices[face->texVertex[0]].u;
        rec->m_tri.v[0].v = texVertices[face->texVertex[0]].v;
        rec->m_tri.v[1].color = m_colors[i * 3 + 1];
        rec->m_tri.v[1].u = texVertices[face->texVertex[1]].u;
        rec->m_tri.v[1].v = texVertices[face->texVertex[1]].v;
        rec->m_tri.v[2].color = m_colors[i * 3 + 2];
        rec->m_tri.v[2].u = texVertices[face->texVertex[2]].u;
        rec->m_tri.v[2].v = texVertices[face->texVertex[2]].v;
    }

    for (std::list<C3dInstance*>::iterator child = m_children.begin(); child != m_children.end(); ++child)
        (*child)->Light(world, dir, diffuse, ambient, shadeType);
}

// 0040EE30 (trial 0040E570): copy one resource node and build the children the same way.
// The Beta also allocates the face records, notes whether the node's matrix is the
// identity and keeps m_rot x m_translate (m_local).
void C3dInstance::Build(C3dModelNode* src)
{
    m_name = src->m_name;
    m_texCount = src->m_texCount;
    if (m_texCount != 0)
    {
        m_textures = new CTexture*[m_texCount];
        for (int i = 0; i < m_texCount; i++)
            m_textures[i] = src->m_textures[i];
    }
    m_mesh = src->m_mesh;
    m_colors = new DWORD[m_mesh->m_numFaces * 3];
    m_records = new CQueuedFace[m_mesh->m_numFaces];
    m_pos.Set(src->m_pos.x, src->m_pos.y, src->m_pos.z);
    m_axis = src->m_axis;
    m_angle = src->m_angle;
    m_translate.SetTranslation(m_pos.x, m_pos.y, m_pos.z);
    m_node = src->m_matrix;
    if (m_node.IsIdentity())
        m_identity = 1;
    else
        m_identity = 0;
    m_rot.SetRotationAxis(m_axis, m_angle);
    m_scale = src->m_scale;
    m_rot.Scale(m_scale.x, m_scale.y, m_scale.z);
    m_local.Multiply(m_rot, m_translate);
    m_rotKeys = src->m_rotKeys;

    for (std::list<C3dModelNode*>::iterator it = src->m_children.begin(); it != src->m_children.end(); ++it)
    {
        C3dInstance* child = new C3dInstance;
        m_children.push_back(child);
        child->m_parent = this;
        child->m_actor = m_actor;
        child->Build(*it);
    }
}

// 0040F0C0 (trial 0040E7C0): every vertex of the mesh is projected (x, y and 1/z), then a
// face is queued unless all three corners are off the same side of the screen. A face is
// kept when it faces the camera (reversed in a mirror) or is two-sided. The Beta writes the
// corners into the face's record and links it onto its texture (CTexture::m_faces), which
// CRC::Flush draws with CTextureList::FlushFaces.
void C3dInstance::Draw(CRC* rc, const CMatrix& parent, int mirrored)
{
    CMatrix world;
    world.Multiply(m_local, parent);
    CMatrix M;
    if (m_identity == 0)
        M.Multiply(m_node, world);

    CVector* vertices = m_mesh->m_vertices;
    CFace* faces = m_mesh->m_faces;
    int numVertices = m_mesh->m_numVertices;
    int numFaces = m_mesh->m_numFaces;
    CVector pt;
    float oow;
    int i;

    if (m_identity)
    {
        for (i = 0; i < numVertices; i++)
        {
            pt.Transform(vertices[i], world);
            if (pt.z < CLIP_NEAR)
                pt.z = CLIP_NEAR;
            oow = CLIP_NEAR / pt.z;
            s_screen[i].x = pt.x * rc->m_scaleX * oow + rc->m_projX;
            s_screen[i].y = pt.y * oow * rc->m_scaleY + rc->m_projY;
            s_screen[i].z = oow;
        }
    }
    else
    {
        for (i = 0; i < numVertices; i++)
        {
            pt.Transform(vertices[i], M);
            if (pt.z < CLIP_NEAR)
                pt.z = CLIP_NEAR;
            oow = CLIP_NEAR / pt.z;
            s_screen[i].x = pt.x * rc->m_scaleX * oow + rc->m_projX;
            s_screen[i].y = pt.y * oow * rc->m_scaleY + rc->m_projY;
            s_screen[i].z = oow;
        }
    }

    for (i = 0; i < numFaces; i++)
    {
        CFace* f = &faces[i];
        CQueuedFace* rec = &m_records[i];
        CTlVertex* s0 = &s_screen[f->vertex[0]];
        CTlVertex* s1 = &s_screen[f->vertex[1]];
        CTlVertex* s2 = &s_screen[f->vertex[2]];
        if (s0->y < 0.0f && s1->y < 0.0f && s2->y < 0.0f)
            continue;
        if (s0->y > rc->m_height && s1->y > rc->m_height && s2->y > rc->m_height)
            continue;
        if (s0->x < 0.0f && s1->x < 0.0f && s2->x < 0.0f)
            continue;
        if (s0->x > rc->m_width && s1->x > rc->m_width && s2->x > rc->m_width)
            continue;
        bool ccw = (s2->y - s0->y) * (s1->x - s0->x) < (s1->y - s0->y) * (s2->x - s0->x);
        if ((ccw && !mirrored) || (!ccw && mirrored) || f->twoSided)
        {
            if (m_textures)
            {
                rec->m_tri.v[0].x = s0->x;
                rec->m_tri.v[0].y = s0->y;
                rec->m_tri.v[0].z = Z_SCALE * s0->z;
                rec->m_tri.v[0].rhw = s0->z;
                rec->m_tri.v[1].x = s1->x;
                rec->m_tri.v[1].y = s1->y;
                rec->m_tri.v[1].z = Z_SCALE * s1->z;
                rec->m_tri.v[1].rhw = s1->z;
                rec->m_tri.v[2].x = s2->x;
                rec->m_tri.v[2].y = s2->y;
                rec->m_tri.v[2].z = Z_SCALE * s2->z;
                rec->m_tri.v[2].rhw = s2->z;
                CTexture** texture = &m_textures[f->texture % m_texCount];
                if ((*texture)->m_faces)
                    rec->m_next = (*texture)->m_faces;
                else
                    rec->m_next = 0;
                (*texture)->m_faces = rec;
            }
        }
    }

    for (std::list<C3dInstance*>::iterator child = m_children.begin(); child != m_children.end(); ++child)
        (*child)->Draw(rc, world, mirrored);
}

// 0040F500 (trial 0040EBD0): adapted from src/ArcExe c3dactor.cpp (evidence: 0040F500), the
// later body verbatim: the pose also refreshes m_local.
void C3dInstance::SetPose(int frame)
{
    m_rotKeys.Evaluate(frame, &m_rot);
    m_local.Multiply(m_rot, m_translate);
    std::list<C3dInstance*>::iterator it = m_children.begin();
    while (it != m_children.end()) {
        (*it)->SetPose(frame);
        it++;
    }
}

// trial 0040EC10: box is (min y, max y, min z, max z, min x, max x).
void C3dInstance::Bbox(float* box, const CMatrix& parent)
{
    CMatrix local;
    local.Multiply(m_rot, m_translate);
    CMatrix world;
    world.Multiply(local, parent);
    CMatrix M;
    M.Multiply(m_node, world);

    for (int i = 0; i < m_mesh->m_numVertices; i++)
    {
        CVector pt;
        pt.Transform(*(CVector*)&m_mesh->m_vertices[i], M);
        if (pt.x < box[4])
            box[4] = pt.x;
        if (box[5] < pt.x)
            box[5] = pt.x;
        if (pt.y < box[0])
            box[0] = pt.y;
        if (box[1] < pt.y)
            box[1] = pt.y;
        if (pt.z < box[2])
            box[2] = pt.z;
        if (box[3] < pt.z)
            box[3] = pt.z;
    }
    for (std::list<C3dInstance*>::iterator child = m_children.begin(); child != m_children.end(); ++child)
        (*child)->Bbox(box, world);
}

// ---------------------------------------------------------------------
// C3dActor

// 0040FBC0: from src/ArcExe c3dactor.cpp; Beta bytes identical (evidence: 0040fbc0
// ??0C3dActor@@QAE@XZ game:jewel-sp5-o2:c3dactor.obj exact). Trial 0040F200.
C3dActor::C3dActor()
{
    // Beta: as the later game's (src/ArcExe/c3dactor.cpp)
    m_rot.x = 0;
    m_rot.y = 0;
    m_rot.z = 0;
    m_root = 0;
    m_drawnFrame = 0;
}

// 0040FA30: from src/ArcExe c3dactor.cpp; Beta bytes identical (evidence: 0040fa30
// ??1C3dActor@@UAE@XZ game:jewel-sp5-o2:c3dactor.obj exact). Trial 0040F080.
C3dActor::~C3dActor()
{
    Free();
}

// 0040FCB0: from src/ArcExe c3dactor.cpp; Beta bytes identical (evidence: 0040fcb0
// ?Free@C3dActor@@QAEXXZ game:jewel-sp5-o2:c3dactor.obj exact). The instance tree and the volume boxes.
void C3dActor::Free()
{
    if (m_root) {
        delete m_root;
        m_root = 0;
    }
    std::list<CBoundBox*>::iterator it = m_boxes.begin();
    while (it != m_boxes.end()) {
        delete *it;
        it++;
    }
    m_boxes.erase(m_boxes.begin(), m_boxes.end());
}

// 0040FEC0 (trial 0040F2E0)
void C3dActor::SetModel(C3dModelNode* root)
{
    m_root = new C3dInstance;
    m_root->m_actor = this;
    m_root->Build(root);
    m_posKeys = root->m_posKeys;
    ComputeBox();
}

// trial 0040F540: the light points the other way for a mirrored model.
void C3dActor::Light(CVector* dir, CVector* diffuse, CVector* ambient)
{
    bool mirrored = false;                          // mirrored: an odd number of negative scales
    if (m_scale.x < 0.0f)                           // (retail: xor bl,bl then mov bl,1)
        mirrored = true;
    if (m_scale.y < 0.0f)
        mirrored = !mirrored;
    if (m_scale.z < 0.0f)
        mirrored = !mirrored;
    CMatrix m;
    m.SetRotationY(m_rot.y * DEG2RAD);     // the placement, in place (retail)
    m.Translate(m_position);
    m.Scale(m_scale.x, m_scale.y, m_scale.z);
    CVector d;
    d = *dir;                                       // operator= (retail calls it)
    if (mirrored)
    {
        d.x = d.x * -1.0f;
        d.y = d.y * -1.0f;
        d.z = d.z * -1.0f;
    }
    m_root->Light(m, d, *diffuse, *ambient, m_shadeType);
}

// trial 0040F630: find the extent of the whole tree, then move the model so
// that its top is at y 0 and it is centred in x and z; m_pivot keeps the
// move. The corners of the box are set from the centred extent, and the
// extent on the ground (m_minX...) is taken from the corners placed in
// the world.
void C3dActor::ComputeBox()
{
    m_xLo = 100000.0f;
    m_zLo = 100000.0f;
    m_yLo = 100000.0f;
    m_xHi = -100000.0f;
    m_yHi = -100000.0f;
    m_zHi = -100000.0f;
    CMatrix identity;
    identity.SetIdentity();
    m_root->Bbox(&m_yLo, identity);

    m_pivot.Set((m_xHi + m_xLo) * -0.5f, -m_yHi, (m_zHi + m_zLo) * -0.5f);

    float centreX = (m_xHi + m_xLo) * 0.5f;
    float xLo = m_xLo - centreX;
    float xHi = m_xHi - centreX;
    m_xLo = xLo;
    float yLo = m_yLo - m_yHi;
    float yHi = m_yHi - m_yHi;
    m_yLo = yLo;
    m_yHi = yHi;
    float centreZ = (m_zHi + m_zLo) * 0.5f;
    float zLo = m_zLo - centreZ;
    float zHi = m_zHi - centreZ;
    m_zLo = zLo;
    m_xHi = xHi;
    m_zHi = zHi;

    m_top[0].Set(xLo, yHi, zLo);
    m_top[1].Set(xHi, yHi, zLo);
    m_top[2].Set(xLo, yHi, zHi);
    m_top[3].Set(xHi, yHi, zHi);
    m_bottom[0].Set(xLo, yLo, zLo);
    m_bottom[1].Set(xHi, yLo, zLo);
    m_bottom[2].Set(xLo, yLo, zHi);
    m_bottom[3].Set(xHi, yLo, zHi);

    m_minX = 100000.0f;
    m_minZ = 100000.0f;
    m_maxX = -100000.0f;
    m_maxZ = -100000.0f;
    CMatrix place;
    place.SetRotationY(m_rot.y * DEG2RAD);     // the placement, in place (retail)
    place.Translate(m_position);
    place.Scale(m_scale.x, m_scale.y, m_scale.z);
    for (int i = 0; i < 4; i++)
    {
        CVector a, b;
        a.Transform(m_top[i], place);
        b.Transform(m_bottom[i], place);
        float lowX = (a.x <= b.x) ? a.x : b.x;
        if (lowX < m_minX)
            m_minX = lowX;
        float lowZ = (a.z <= b.z) ? a.z : b.z;
        if (lowZ < m_minZ)
            m_minZ = lowZ;
        float highX = (b.x <= a.x) ? a.x : b.x;
        if (m_maxX < highX)
            m_maxX = highX;
        float highZ = (b.z <= a.z) ? a.z : b.z;
        if (m_maxZ < highZ)
            m_maxZ = highZ;
    }
}

// trial 0040F9C0
void C3dActor::SetAnimFrame(int frame)
{
    if (frame < 0 || m_animLen <= frame)
    {
        ErrorBox("anim range error");
        ErrorBoxCaption(frame);
        frame = 0;
    }
    m_posKeys.Evaluate(frame, &m_keyMatrix);
    m_root->SetPose(frame);
}

// trial 0040FA10: project the box's corners first and draw nothing when the
// whole box is off one side of the screen.
void C3dActor::Draw(CRC* rc, const CMatrix* view)
{
    CMatrix pivot;
    pivot.SetTranslation(m_pivot.x, m_pivot.y, m_pivot.z);
    CMatrix keyed;
    keyed.Multiply(pivot, m_keyMatrix);
    CMatrix model;
    model.Multiply(keyed, *view);
    CMatrix boxView;
    boxView.Multiply(m_keyMatrix, *view);

    float topScreen[4][3];
    float bottomScreen[4][3];
    for (int i = 0; i < 4; i++)
    {
        CVector a, b;
        a.Transform(m_top[i], boxView);
        b.Transform(m_bottom[i], boxView);
        if (a.z < CLIP_NEAR)
            a.z = CLIP_NEAR;
        if (b.z < CLIP_NEAR)
            b.z = CLIP_NEAR;
        float oowA = 1.0f / a.z;
        topScreen[i][0] = a.x * rc->m_scaleX * oowA + (float)rc->m_projX;
        topScreen[i][1] = a.y * oowA * rc->m_scaleY + (float)rc->m_projY;
        topScreen[i][2] = oowA;
        float oowB = 1.0f / b.z;
        bottomScreen[i][0] = b.x * rc->m_scaleX * oowB + (float)rc->m_projX;
        bottomScreen[i][1] = b.y * oowB * rc->m_scaleY + (float)rc->m_projY;
        bottomScreen[i][2] = oowB;
    }

    // Drawn unless the box is off one side: the tests look at the top
    // corners' x and y (right of the left edge, below the top edge, left of
    // the right edge) and at the bottom corners' y (above the bottom edge).
    bool anyRightOfLeft = false, anyBelowTop = false, anyLeftOfRight = false, anyAboveBottom = false;
    int j;
    for (j = 0; j < 4; j++)
        if (0.0f < topScreen[j][0])
            anyRightOfLeft = true;
    for (j = 0; j < 4; j++)
        if (0.0f < topScreen[j][1])
            anyBelowTop = true;
    for (j = 0; j < 4; j++)
        if (topScreen[j][0] < (float)rc->m_width)
            anyLeftOfRight = true;
    for (j = 0; j < 4; j++)
        if (bottomScreen[j][1] < (float)rc->m_height)
            anyAboveBottom = true;
    if (anyBelowTop && anyRightOfLeft && anyLeftOfRight && anyAboveBottom)
    {
        bool mirrored = false;
        if (m_scale.x < 0.0f)
            mirrored = true;
        if (m_scale.y < 0.0f)
            mirrored = !mirrored;
        if (m_scale.z < 0.0f)
            mirrored = !mirrored;
        m_root->Draw(rc, model, mirrored);        // the bool itself (retail: and eax, 0xff)
    }
}

// trial 0040FD10: is p (world space) inside one of the volume boxes?
int C3dActor::Contains(CVector p)
{
    CMatrix place;
    place.SetRotationY(m_rot.y * DEG2RAD);     // the placement, in place (retail)
    place.Translate(m_position);
    place.Scale(m_scale.x, m_scale.y, m_scale.z);
    CMatrix inverse;
    inverse.SetInverse3x3(place);
    CVector local;
    local.Transform(p, inverse);

    for (std::list<CBoundBox*>::iterator it = m_boxes.begin(); it != m_boxes.end(); ++it)
    {
        CBoundBox* box = *it;
        CMatrix boxMatrix;
        boxMatrix.SetRotationX(box->m_rot.x * DEG2RAD);  // the box matrix, in place (retail)
        boxMatrix.RotateY(box->m_rot.y * DEG2RAD);
        boxMatrix.RotateZ(box->m_rot.z * DEG2RAD);
        boxMatrix.Translate(box->m_pos);
        CMatrix boxInverse;
        boxInverse.SetInverse3x3(boxMatrix);
        CVector v;
        v.Transform(local, boxInverse);
        if (-box->m_size.x <= v.x && v.x <= box->m_size.x
            && -box->m_size.y <= v.y && v.y <= box->m_size.y
            && -box->m_size.z <= v.z && v.z <= box->m_size.z)
            return 1;
    }
    return 0;
}

// trial 0040FE90: move *p half a unit past the nearest side of the first box
// that contains it (out through the top of a box that is flagged, keeping
// x and z).
void C3dActor::PushOut(CVector* p)
{
    CMatrix place;
    place.SetRotationY(m_rot.y * DEG2RAD);     // the placement, in place (retail)
    place.Translate(m_position);
    place.Scale(m_scale.x, m_scale.y, m_scale.z);
    CMatrix inverse;
    inverse.SetInverse3x3(place);

    for (std::list<CBoundBox*>::iterator it = m_boxes.begin(); it != m_boxes.end(); ++it)
    {
        CBoundBox* box = *it;
        CVector old = *p;
        CVector local;
        local.Transform(*p, inverse);
        CMatrix boxMatrix;
        boxMatrix.SetRotationX(box->m_rot.x * DEG2RAD);  // the box matrix, in place (retail)
        boxMatrix.RotateY(box->m_rot.y * DEG2RAD);
        boxMatrix.RotateZ(box->m_rot.z * DEG2RAD);
        boxMatrix.Translate(box->m_pos);
        CMatrix boxInverse;
        boxInverse.SetInverse3x3(boxMatrix);
        CVector rel;
        rel.Transform(local, boxInverse);
        if (!(-box->m_size.x <= rel.x && rel.x <= box->m_size.x
              && -box->m_size.y <= rel.y && rel.y <= box->m_size.y
              && -box->m_size.z <= rel.z && rel.z <= box->m_size.z))
            continue;

        if (box->m_flag == 0)
        {
            int dz = abs((int)box->m_size.z) - abs((int)rel.z);
            int dx = abs((int)box->m_size.x) - abs((int)rel.x);
            if (dx < dz)
            {
                if (rel.x < 0.0f)
                    rel.x = -box->m_size.x - 0.5f;
                else
                    rel.x = box->m_size.x + 0.5f;
            }
            else if (rel.z < 0.0f)
                rel.z = -box->m_size.z - 0.5f;
            else
                rel.z = box->m_size.z + 0.5f;
        }
        else
            rel.y = -box->m_size.y - 0.5f;
        local.Transform(rel, boxMatrix);
        p->Transform(local, place);
        if (box->m_flag != 0)
        {
            p->x = old.x;
            p->z = old.z;
        }
        return;
    }
}

// trial 00410150: the top of each box is cut into twelve triangles (the corner
// numbers are the table at 004833B8); a triangle over the point whose
// height is more than 1 above it lowers *height (y grows downwards).
void C3dActor::RaiseHeight(const CVector* pos, float* height)
{
    static const int tris[12][3] = {
        { 0, 1, 2 }, { 2, 3, 0 }, { 5, 4, 7 }, { 7, 6, 5 },
        { 1, 5, 6 }, { 6, 2, 1 }, { 4, 0, 3 }, { 3, 7, 4 },
        { 4, 5, 1 }, { 1, 0, 4 }, { 3, 2, 6 }, { 6, 7, 3 },
    };
    static const int signs[8][3] = {
        { -1, -1, -1 }, { 1, -1, -1 }, { 1, 1, -1 }, { -1, 1, -1 },
        { -1, -1, 1 }, { 1, -1, 1 }, { 1, 1, 1 }, { -1, 1, 1 },
    };
    float x = pos->x;
    float z = pos->z;
    CMatrix place;
    place.SetRotationY(m_rot.y * DEG2RAD);     // the placement, in place (retail)
    place.Translate(m_position);
    place.Scale(m_scale.x, m_scale.y, m_scale.z);
    bool flip = false;
    if (m_scale.x < 0.0f)
        flip = true;
    if (m_scale.y < 0.0f)
        flip = !flip;
    if (m_scale.z < 0.0f)
        flip = !flip;

    for (std::list<CBoundBox*>::iterator it = m_boxes.begin(); it != m_boxes.end(); ++it)
    {
        CBoundBox* box = *it;
        CMatrix boxMatrix;
        boxMatrix.SetRotationX(box->m_rot.x * DEG2RAD);  // the box matrix, in place (retail)
        boxMatrix.RotateY(box->m_rot.y * DEG2RAD);
        boxMatrix.RotateZ(box->m_rot.z * DEG2RAD);
        boxMatrix.Translate(box->m_pos);
        CMatrix full;
        full.Multiply(boxMatrix, place);
        CMatrix inverse;
        inverse.SetInverse3x3(full);
        CVector unused;
        unused.Transform(*pos, inverse);     // (never used)

        CVector corner[8];
        for (int c = 0; c < 8; c++)
        {
            CVector e;
            e.Set(signs[c][0] * box->m_size.x, signs[c][1] * box->m_size.y, signs[c][2] * box->m_size.z);
            corner[c].Transform(e, full);
        }

        for (int j = 0; j < 12; j++)
        {
            int i0 = tris[j][0];
            int i1 = flip ? tris[j][2] : tris[j][1];
            int i2 = flip ? tris[j][1] : tris[j][2];
            CVector* p0 = &corner[i0];
            CVector* p1 = &corner[i1];
            CVector* p2 = &corner[i2];
            if (!PointLeftOfEdge(p0->x, p0->z, p1->x, p1->z, x, z)
                || !PointLeftOfEdge(p1->x, p1->z, p2->x, p2->z, x, z)
                || !PointLeftOfEdge(p2->x, p2->z, p0->x, p0->z, x, z))
                continue;

            // order the corners by z
            CVector* lo;
            CVector* mid;
            CVector* hi;
            if (p1->z <= p0->z)
            {
                if (p2->z <= p1->z)
                {
                    lo = p2; mid = p1; hi = p0;
                }
                else if (p0->z < p2->z)
                {
                    lo = p1; mid = p0; hi = p2;
                }
                else
                {
                    lo = p1; mid = p2; hi = p0;
                }
            }
            else if (p2->z <= p0->z)
            {
                lo = p2; mid = p0; hi = p1;
            }
            else
            {
                lo = p0; mid = p1; hi = p2;
            }

            float xa, ya;
            if (mid->z <= z)
            {
                xa = Remap(mid->z, hi->z, z, mid->x, hi->x);
                ya = Remap(mid->z, hi->z, z, mid->y, hi->y);
            }
            else
            {
                xa = Remap(lo->z, mid->z, z, lo->x, mid->x);
                ya = Remap(lo->z, mid->z, z, lo->y, mid->y);
            }
            float xb = Remap(lo->z, hi->z, z, lo->x, hi->x);
            float yb = Remap(lo->z, hi->z, z, lo->y, hi->y);
            float hy = Remap(xa, xb, x, ya, yb);
            if (pos->y - 1.0f < hy && hy < *height)
                *height = hy;
        }
    }
}
