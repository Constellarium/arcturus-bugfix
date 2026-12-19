// c3dactor.cpp - C3dActor places one static .rsm model in the world. The
// resource (C3dModelRes) is shared; each actor builds its own tree of
// C3dInstance nodes from it, poses the tree for the animation frame,
// bakes the light into per-face colours and draws the faces by queueing
// one draw record per face on its texture. The actor also owns the
// model's volume boxes, which the field uses for collision.

#include "Common.h"
#include "Actor3d.h"
#include "Model.h"
#include "Mesh.h"
#include "Texture.h"
#include "AnimModel.h"
#include "BoundBox.h"
#include "RC.h"
#include "App.h"

C3dInstance::C3dInstance()
{
    m_parent = 0;
    m_textures = 0;
    m_mesh = 0;
    m_colors = 0;
    m_records = 0;
    m_alpha = 0xFF;
}

C3dInstance::~C3dInstance()
{
    Free();
}

// The children first. The texture loop does nothing: the textures
// belong to the resource node, only the pointer array is the instance's own.
void C3dInstance::Free()
{
    std::list<C3dInstance*>::iterator it = m_children.begin();
    while (it != m_children.end()) {
        delete *it;
#if !defined(ARC_FAMILY_2001)
        // The 2001 family does not clear the list entry.
        *it = 0;
#endif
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

C3dInstance* C3dInstance::Find(std::string name)
{
    if (m_name == name)
        return this;
    std::list<C3dInstance*>::iterator it = m_children.begin();
    while (it != m_children.end()) {
        C3dInstance* found = (*it)->Find(name);
        if (found)
            return found;
        it++;
    }
    return 0;
}

// Bakes the light into m_colors, one colour per face corner, copies the
// colours and texture coordinates into the draw records and lights the
// children. The RSM version of C3dAnimNode::Light (resfmt_4.cpp); the
// mesh is moved by the node matrix unless that is the identity.
void C3dInstance::Light(const CMatrix& parent, const CVector& dir,
                        const CVector& color, const CVector& ambient,
                        int shadeType)
{
    CMatrix world;
    world.Multiply(m_local, parent);
    CMatrix M;
    if (!m_identity)
        M.Multiply(m_node, world);

    static CVector s_faceNormals[3000];
    static CVector s_vertNormals[3000];
    int g;
    int i;
    int faceNo;
    std::list<int> groups[32];
    std::list<int>::iterator it;

    // BUG-RES-006: fall back to flat shading if the mesh exceeds the 3000-entry smooth-lighting tables.
    if (shadeType == 2 && (m_mesh->m_numFaces > 3000 || m_mesh->m_numVertices > 3000))
        shadeType = 1;

    switch (shadeType) {
    case 0:
        for (i = 0; i < m_mesh->m_numFaces; i++)
            for (int k = 0; k < 3; k++)
                m_colors[i].c[k] = (m_alpha << 24) + 0xFFFFFF;
        break;

    case 1:
        for (i = 0; i < m_mesh->m_numFaces; i++) {
            CFace* face = &m_mesh->m_faces[i];
            CVector* va = (CVector*)&m_mesh->m_vertices[face->vertex[0]];
            CVector* vb = (CVector*)&m_mesh->m_vertices[face->vertex[1]];
            CVector* last = (CVector*)&m_mesh->m_vertices[face->vertex[2]];
            CVector p0;
            CVector p1;
            CVector p2;
            if (!m_identity) {
                p0.Transform(*va, M);
                p1.Transform(*vb, M);
                p2.Transform(*last, M);
            } else {
                p0.Transform(*va, world);
                p1.Transform(*vb, world);
                p2.Transform(*last, world);
            }
            CVector nv;
            nv.Cross(p2 - p1, p2 - p0);
            nv.Normalize();
            float dotp = nv.x * dir.x + nv.y * dir.y + nv.z * dir.z;
            if (dotp < 0)
                dotp = 0;
            float r = dotp * color.x + ambient.x;
            if (r > 1)
                r = 1;
            float green2 = dotp * color.y + ambient.y;
            if (green2 > 1)
                green2 = 1;
            float b = dotp * color.z + ambient.z;
            if (b > 1)
                b = 1;
            int R8;
            int G;
            int blue8;
            for (int vi = 0; vi < 3; vi++) {
                CTexVertex* tv = &m_mesh->m_texVertices[face->texVertex[vi]];
                if (tv->color) {
                    R8 = (int)(r * 128.0f);
                    G = (int)(green2 * 128.0f);
                    blue8 = (int)(b * 128.0f);
                } else {
                    R8 = (int)(r * 255.0f);
                    G = (int)(green2 * 255.0f);
                    blue8 = (int)(b * 255.0f);
                }
                m_colors[i].c[vi] = (m_alpha << 24) | (R8 << 16) | (G << 8) | blue8;
            }
        }
        break;

    case 2:
        for (i = 0; i < m_mesh->m_numFaces; i++) {
            CFace* face = &m_mesh->m_faces[i];
            CVector* va = (CVector*)&m_mesh->m_vertices[face->vertex[0]];
            CVector* vb = (CVector*)&m_mesh->m_vertices[face->vertex[1]];
            CVector* last = (CVector*)&m_mesh->m_vertices[face->vertex[2]];
            CVector p0;
            CVector p1;
            CVector p2;
            if (!m_identity) {
                p0.Transform(*va, M);
                p1.Transform(*vb, M);
                p2.Transform(*last, M);
            } else {
                p0.Transform(*va, world);
                p1.Transform(*vb, world);
                p2.Transform(*last, world);
            }
            s_faceNormals[i].Cross(p2 - p1, p2 - p0);
            s_faceNormals[i].Normalize();
            groups[face->smoothGroup].push_back(i);
        }
        for (g = 0; g < 32; g++) {
            if (groups[g].size() == 0)
                continue;
            for (i = 0; i < m_mesh->m_numVertices; i++) {
                s_vertNormals[i].Set(0, 0, 0);
                for (faceNo = 0; faceNo < m_mesh->m_numFaces; faceNo++) {
                    CFace* face = &m_mesh->m_faces[faceNo];
                    if (face->smoothGroup != g)
                        continue;
                    if (face->vertex[0] == i || face->vertex[1] == i || face->vertex[2] == i)
                        s_vertNormals[i] += s_faceNormals[faceNo];
                }
                if (s_vertNormals[i].Length() != 0)
                    s_vertNormals[i].Normalize();
            }
            for (it = groups[g].begin(); it != groups[g].end(); it++) {
                CFace* face = &m_mesh->m_faces[*it];
                for (int k = 0; k < 3; k++) {
                    CVector* nv = &s_vertNormals[face->vertex[k]];
                    float dotp = nv->x * dir.x + nv->y * dir.y + nv->z * dir.z;
                    if (dotp < 0)
                        dotp = 0;
                    float r = dotp * color.x + ambient.x;
                    if (r > 1)
                        r = 1;
                    float green2 = dotp * color.y + ambient.y;
                    if (green2 > 1)
                        green2 = 1;
                    float b = dotp * color.z + ambient.z;
                    if (b > 1)
                        b = 1;
                    CTexVertex* tvert = &m_mesh->m_texVertices[face->texVertex[k]];
                    int R8;
                    int G;
                    int blue8;
                    if (tvert->color) {
                        R8 = (int)(r * 128.0f);
                        G = (int)(green2 * 128.0f);
                        blue8 = (int)(b * 128.0f);
                    } else {
                        R8 = (int)(r * 255.0f);
                        G = (int)(green2 * 255.0f);
                        blue8 = (int)(b * 255.0f);
                    }
                    m_colors[*it].c[k] = (m_alpha << 24) | (R8 << 16) | (G << 8) | blue8;
                }
            }
        }
        break;
    }

    CTexVertex* tvert = m_mesh->m_texVertices;
    for (i = 0; i < m_mesh->m_numFaces; i++) {
        CFace* face = &m_mesh->m_faces[i];
        CTriRecord* rec = &m_records[i];
        rec->v[0].color = m_colors[i].c[0];
        rec->v[0].tu = tvert[face->texVertex[0]].u;
        rec->v[0].tv = tvert[face->texVertex[0]].v;
        rec->v[1].color = m_colors[i].c[1];
        rec->v[1].tu = tvert[face->texVertex[1]].u;
        rec->v[1].tv = tvert[face->texVertex[1]].v;
        rec->v[2].color = m_colors[i].c[2];
        rec->v[2].tu = tvert[face->texVertex[2]].u;
        rec->v[2].tv = tvert[face->texVertex[2]].v;
    }

    std::list<C3dInstance*>::iterator cur = m_children.begin();
    while (cur != m_children.end()) {
        (*cur)->Light(world, dir, color, ambient, shadeType);
        cur++;
    }
}

// Copies one resource node and builds the children the same way. The
// textures and the mesh stay shared with the resource.
void C3dInstance::Build(C3dModelNode* src)
{
    m_alpha = src->m_alpha;
    m_name = src->m_name;
    m_texCount = src->m_texCount;
    if (m_texCount) {
        m_textures = new CTexture*[m_texCount];
        for (int i = 0; i < m_texCount; i++)
            m_textures[i] = src->m_textures[i];
    }
    m_mesh = src->m_mesh;
    m_colors = new CFaceColors[m_mesh->m_numFaces];
    m_records = new CTriRecord[m_mesh->m_numFaces];
    m_pos.Set(src->m_pos[0], src->m_pos[1], src->m_pos[2]);
    m_axis[0] = src->m_axis[0];
    m_axis[1] = src->m_axis[1];
    m_axis[2] = src->m_axis[2];
    m_angle = src->m_angle;
    m_translate.SetTranslation(m_pos);
    m_node = *(CMatrix*)src->m_matrix;
    if (m_node.IsIdentity())
        m_identity = 1;
    else
        m_identity = 0;
    m_rot.SetRotationAxis(*(CVector*)m_axis, m_angle);
    m_scale[0] = src->m_scale[0];
    m_scale[1] = src->m_scale[1];
    m_scale[2] = src->m_scale[2];
    m_rot.Scale(m_scale);
    m_local.Multiply(m_rot, m_translate);
    m_rotKeys = src->m_rotKeys;

    std::list<C3dModelNode*>::iterator it = src->m_children.begin();
    while (it != src->m_children.end()) {
        C3dInstance* child = new C3dInstance;
        m_children.push_back(child);
        child->m_parent = this;
        child->SetActor(m_actor);
        child->Build(*it);
        it++;
    }
}

// Every vertex of the mesh, projected (x, y and 1/z).
static CScreenVertex s_screen[3000];

// Projects the mesh and queues every visible face on its texture. A face
// is skipped when all three corners are off the same side of the screen,
// and kept when it faces the camera (reversed in a mirror) or is
// two-sided.
void C3dInstance::Draw(CRC* rc, const CMatrix& parent, int mirrored)
{
    CMatrix mat;
    mat.Multiply(m_local, parent);
    CMatrix M;
    if (!m_identity)
        M.Multiply(m_node, mat);

    CVector* verts = (CVector*)m_mesh->m_vertices;
    CFace* faces = m_mesh->m_faces;
    CTexVertex* tvert = m_mesh->m_texVertices;
    int nverts = m_mesh->m_numVertices;
    int nfaces = m_mesh->m_numFaces;
    int nt = m_mesh->m_numTexVertices;
    CVector pt;
    int i;
    float oow;

    // BUG-MODEL-002: skip this node's mesh if its vertex count exceeds the 3000-entry screen-vertex buffer.
    if (nverts <= 3000) {
    if (m_identity) {
        for (i = 0; i < nverts; i++) {
            pt.Transform(verts[i], mat);
            if (pt.z < CLIP_NEAR)
                pt.z = CLIP_NEAR;
            oow = 1.0f / pt.z;
            s_screen[i].sx = pt.x * oow * rc->m_projScaleX + rc->m_centerX;
            s_screen[i].sy = pt.y * oow * rc->m_proj08 + rc->m_centerY;
            s_screen[i].sz = oow;
        }
    } else {
        for (i = 0; i < nverts; i++) {
            pt.Transform(verts[i], M);
            if (pt.z < CLIP_NEAR)
                pt.z = CLIP_NEAR;
            oow = 1.0f / pt.z;
            s_screen[i].sx = pt.x * oow * rc->m_projScaleX + rc->m_centerX;
            s_screen[i].sy = pt.y * oow * rc->m_proj08 + rc->m_centerY;
            s_screen[i].sz = oow;
        }
    }

    for (i = 0; i < nfaces; i++) {
        CFace* f = &faces[i];
        CTriRecord* rec0 = &m_records[i];
        int i0 = f->vertex[0];
        int i1 = f->vertex[1];
        int i2 = f->vertex[2];
        CScreenVertex* s0 = &s_screen[i0];
        CScreenVertex* s1 = &s_screen[i1];
        CScreenVertex* s2 = &s_screen[i2];
        if (s0->sy < 0 && s1->sy < 0 && s2->sy < 0)
            continue;
#if defined(ARC_FAMILY_2001)
        // In the 2001 family the screen edge is the right operand
        // ((float)m_height kept in a stack temp, then `fld sy; fcomp tmp;
        // test ah, 0x41` for each vertex).
        if (s0->sy > rc->m_height && s1->sy > rc->m_height && s2->sy > rc->m_height)
            continue;
        if (s0->sx < 0 && s1->sx < 0 && s2->sx < 0)
            continue;
        if (s0->sx > rc->m_width && s1->sx > rc->m_width && s2->sx > rc->m_width)
            continue;
#else
        if (rc->m_height < s0->sy && rc->m_height < s1->sy && rc->m_height < s2->sy)
            continue;
        if (s0->sx < 0 && s1->sx < 0 && s2->sx < 0)
            continue;
        if (rc->m_width < s0->sx && rc->m_width < s1->sx && rc->m_width < s2->sx)
            continue;
#endif
        bool ccw = (s1->sx - s0->sx) * (s2->sy - s0->sy)
                   < (s2->sx - s0->sx) * (s1->sy - s0->sy);
        if ((ccw && !mirrored) || (!ccw && mirrored) || f->twoSided) {
            if (m_textures) {
                rec0->v[0].sx = s0->sx;
                rec0->v[0].sy = s0->sy;
                rec0->v[0].rhw = s0->sz;
                rec0->v[1].sx = s1->sx;
                rec0->v[1].sy = s1->sy;
                rec0->v[1].rhw = s1->sz;
                rec0->v[2].sx = s2->sx;
                rec0->v[2].sy = s2->sy;
                rec0->v[2].rhw = s2->sz;
                CTexture** ptex = &m_textures[f->texture % m_texCount];
                if ((*ptex)->m_queue)
                    rec0->next = (*ptex)->m_queue;
                else
                    rec0->next = 0;
                (*ptex)->m_queue = rec0;
            }
        }
    }

    }

    std::list<C3dInstance*>::iterator it = m_children.begin();
    while (it != m_children.end()) {
        (*it)->Draw(rc, mat, mirrored);
        it++;
    }
}

void C3dInstance::SetPose(int frame)
{
    // BUG-RES-008: rotation keys overwrite m_rot without re-applying the node's scale.
    if (!m_rotKeys.empty() && frame < m_rotKeys.back().frame) {
        m_rotKeys.Evaluate(frame, &m_rot);
        m_rot.Scale(m_scale);
    }
    m_local.Multiply(m_rot, m_translate);
    std::list<C3dInstance*>::iterator it = m_children.begin();
    while (it != m_children.end()) {
        (*it)->SetPose(frame);
        it++;
    }
}

// Grows box (min/max y, z, x) over every vertex of the tree.
void C3dInstance::Bbox(float* box, const CMatrix& parent)
{
    CMatrix world;
    world.Multiply(m_local, parent);
    CMatrix M;
    if (!m_identity)
        M.Multiply(m_node, world);
    for (int i = 0; i < m_mesh->m_numVertices; i++) {
        CVector v;
        if (!m_identity)
            v.Transform(*(CVector*)&m_mesh->m_vertices[i], M);
        else
            v.Transform(*(CVector*)&m_mesh->m_vertices[i], world);
        if (v.x < box[4])
            box[4] = v.x;
        if (v.x > box[5])
            box[5] = v.x;
        if (v.y < box[0])
            box[0] = v.y;
        if (v.y > box[1])
            box[1] = v.y;
        if (v.z < box[2])
            box[2] = v.z;
        if (v.z > box[3])
            box[3] = v.z;
    }
    std::list<C3dInstance*>::iterator node = m_children.begin();
    while (node != m_children.end()) {
        (*node)->Bbox(box, world);
        node++;
    }
}

IMPLEMENT_FACTORY_NAMED(C3dActor, "3dActor")

C3dActor::C3dActor()
{
    m_rot.x = 0;
    m_rot.y = 0;
    m_rot.z = 0;
    m_root = 0;
    m_drawnFrame = 0;
}

void C3dActor::Free()
{
    if (m_root) {
        delete m_root;
        m_root = 0;
    }
    std::list<CBoundBox*>::iterator it = m_boxes.begin();
    while (it != m_boxes.end()) {
        delete *it;
#if !defined(ARC_FAMILY_2001)
        // The 2001 family does not store NULL after the delete.
        *it = 0;
#endif
        it++;
    }
    m_boxes.erase(m_boxes.begin(), m_boxes.end());
}

void C3dActor::CopyBoxes(std::list<CBoundBox*>& boxes)
{
    std::list<CBoundBox*>::iterator it = boxes.begin();
    while (it != boxes.end()) {
        CBoundBox* box = new CBoundBox;
        memcpy(box, *it, sizeof(CBoundBox));
        m_boxes.push_back(box);
        it++;
    }
}

void C3dActor::SetPlacement(float rx, float ry, float rz, float x, float y,
                            float z, float sx, float sy, float sz)
{
    m_rot.Set(rx, ry, rz);
    m_pos.Set(x, y, z);
    m_scale.Set(sx, sy, sz);
    m_matrix.SetRotationY(DegToRad(m_rot.y));
    m_matrix.RotateX(DegToRad(m_rot.x));
    m_matrix.RotateZ(DegToRad(m_rot.z));
    m_matrix.Translate(m_pos);
    m_matrix.Scale(m_scale.x, m_scale.y, m_scale.z);
    m_inverse.SetInverse3x3(m_matrix);
}

void C3dActor::SetModel(C3dModelNode* root)
{
    m_root = new C3dInstance;
    m_root->SetActor(this);
    m_root->Build(root);
    m_posKeys = root->m_posKeys;
    ComputeBox();
}

// Lights the tree and places the volume boxes. An odd number of negative
// scales mirrors the model, so the light direction is turned round.
void C3dActor::Light(const CVector& dir, const CVector& color,
                     const CVector& ambient)
{
    bool flip = false;
    if (m_scale.x < 0)
        flip = !flip;
    if (m_scale.y < 0)
        flip = !flip;
    if (m_scale.z < 0)
        flip = !flip;
    CVector d;
    d = dir;
    if (flip) {
        d.x *= -1;
        d.y *= -1;
        d.z *= -1;
    }
    m_root->Light(m_matrix, d, color, ambient, m_shadeType);

    std::list<CBoundBox*>::iterator node = m_boxes.begin();
    while (node != m_boxes.end()) {
        CBoundBox* b = *node;
        b->m_matrix.SetRotationX(DegToRad(b->m_rot.x));
        b->m_matrix.RotateY(DegToRad(b->m_rot.y));
        b->m_matrix.RotateZ(DegToRad(b->m_rot.z));
        b->m_matrix.Translate(b->m_pos);
        b->m_inverse.SetInverse3x3(b->m_matrix);
        CMatrix mat;
        mat.Multiply(b->m_matrix, m_matrix);
        b->m_corner[0].Transform(CVector(-b->m_size.x, -b->m_size.y, -b->m_size.z), mat);
        b->m_corner[1].Transform(CVector(b->m_size.x, -b->m_size.y, -b->m_size.z), mat);
        b->m_corner[2].Transform(CVector(b->m_size.x, b->m_size.y, -b->m_size.z), mat);
        b->m_corner[3].Transform(CVector(-b->m_size.x, b->m_size.y, -b->m_size.z), mat);
        b->m_corner[4].Transform(CVector(-b->m_size.x, -b->m_size.y, b->m_size.z), mat);
        b->m_corner[5].Transform(CVector(b->m_size.x, -b->m_size.y, b->m_size.z), mat);
        b->m_corner[6].Transform(CVector(b->m_size.x, b->m_size.y, b->m_size.z), mat);
        b->m_corner[7].Transform(CVector(-b->m_size.x, b->m_size.y, b->m_size.z), mat);
        node++;
    }
}

// The model box, re-centred on x and z with the bottom at y = 0, its
// corners, and the world box of the placed model.
void C3dActor::ComputeBox()
{
    m_bounds[4] = 100000;
    m_bounds[5] = -100000;
    m_bounds[0] = 100000;
    m_bounds[1] = -100000;
    m_bounds[2] = 100000;
    m_bounds[3] = -100000;
    CMatrix I;
    I.SetIdentity();
    m_root->Bbox(m_bounds, I);
    m_pivot.Set(-(m_bounds[4] + m_bounds[5]) / 2, -m_bounds[1],
                -(m_bounds[2] + m_bounds[3]) / 2);
    float lx = m_bounds[4] - (m_bounds[4] + m_bounds[5]) / 2;
    float x1 = m_bounds[5] - (m_bounds[4] + m_bounds[5]) / 2;
    float y0 = m_bounds[0] - (0, m_bounds[1]);
    float y1 = m_bounds[1] - (0, m_bounds[1]);
    float lz = m_bounds[2] - (m_bounds[2] + m_bounds[3]) / 2;
    float z1 = m_bounds[3] - (m_bounds[2] + m_bounds[3]) / 2;
    m_bounds[4] = lx;
    m_bounds[5] = x1;
    m_bounds[0] = y0;
    m_bounds[1] = y1;
    m_bounds[2] = lz;
    m_bounds[3] = z1;
    m_top[0].Set(lx, y1, lz);
    m_top[1].Set(x1, y1, lz);
    m_top[2].Set(lx, y1, z1);
    m_top[3].Set(x1, y1, z1);
    m_bottom[0].Set(lx, y0, lz);
    m_bottom[1].Set(x1, y0, lz);
    m_bottom[2].Set(lx, y0, z1);
    m_bottom[3].Set(x1, y0, z1);

    m_boxMinX = 100000;
    m_boxMaxX = -100000;
    m_boxMinY = 100000;
    m_boxMaxY = -100000;
    m_boxMinZ = 100000;
    m_boxMaxZ = -100000;
    for (int j = 0; j < 4; j++) {
        CVector a;
        CVector b;
        a.Transform(m_top[j], m_matrix);
        b.Transform(m_bottom[j], m_matrix);
        if (m_boxMinX > min(a.x, b.x))
            m_boxMinX = min(a.x, b.x);
        if (m_boxMinY > min(a.y, b.y))
            m_boxMinY = min(a.y, b.y);
        if (m_boxMinZ > min(a.z, b.z))
            m_boxMinZ = min(a.z, b.z);
        if (m_boxMaxX < max(a.x, b.x))
            m_boxMaxX = max(a.x, b.x);
        if (m_boxMaxY < max(a.y, b.y))
            m_boxMaxY = max(a.y, b.y);
        if (m_boxMaxZ < max(a.z, b.z))
            m_boxMaxZ = max(a.z, b.z);
    }
}

void C3dActor::SetAnimFrame(int frame)
{
    if (frame < 0 || frame >= m_animLen) {
        ShowError("anim range error");
        char text[256];
        sprintf(text, "name == %s, framepos == %d, m_animLen = %d",
                m_name.c_str(), frame, m_animLen);
        ShowError(text);
        frame = 0;
    }
    m_posKeys.Evaluate(frame, &m_keyMatrix);
    CMatrix T;
    T.SetTranslation(m_pivot);
    CMatrix M;
    M.Multiply(T, m_keyMatrix);
    m_drawMatrix.Multiply(M, m_matrix);
    m_boxMatrix.Multiply(m_keyMatrix, m_matrix);
    m_root->SetPose(frame);
}

void C3dActor::SetNodeFrame(int frame, C3dInstance* node)
{
    if (frame < 0 || frame >= m_animLen) {
        ShowError("anim range error2");
        char text[256];
        sprintf(text, "name == %s, framepos == %d, m_animLen = %d",
                m_name.c_str(), frame, m_animLen);
        ShowError(text);
        frame = 0;
    }
    node->SetPose(frame);
}

// Projects the box corners first and draws nothing when the whole box is
// off one side of the screen.
void C3dActor::Draw(CRC* rc, CMatrix* view)
{
    CMatrix M;
    M.Multiply(m_boxMatrix, *view);
    CScreenVertex topV[4];
    CScreenVertex bottoms[4];
    float inv;
    for (int idx = 0; idx < 4; idx++) {
        CVector a;
        CVector b;
        a.Transform(m_top[idx], M);
        b.Transform(m_bottom[idx], M);
        if (a.z < CLIP_NEAR)
            a.z = CLIP_NEAR;
        if (b.z < CLIP_NEAR)
            b.z = CLIP_NEAR;
        inv = 1.0f / a.z;
        topV[idx].sx = a.x * inv * rc->m_projScaleX + rc->m_centerX;
        topV[idx].sy = a.y * inv * rc->m_proj08 + rc->m_centerY;
        float rb = 1.0f / b.z;
        bottoms[idx].sx = b.x * rb * rc->m_projScaleX + rc->m_centerX;
        bottoms[idx].sy = b.y * rb * rc->m_proj08 + rc->m_centerY;
    }
    if (topV[0].sx <= 0 && topV[1].sx <= 0 && topV[2].sx <= 0 && topV[3].sx <= 0
        && bottoms[0].sx <= 0 && bottoms[1].sx <= 0 && bottoms[2].sx <= 0 && bottoms[3].sx <= 0)
        return;
    if (topV[0].sy <= 0 && topV[1].sy <= 0 && topV[2].sy <= 0 && topV[3].sy <= 0
        && bottoms[0].sy <= 0 && bottoms[1].sy <= 0 && bottoms[2].sy <= 0 && bottoms[3].sy <= 0)
        return;
    if (topV[0].sx >= rc->m_width && topV[1].sx >= rc->m_width
        && topV[2].sx >= rc->m_width && topV[3].sx >= rc->m_width
        && bottoms[0].sx >= rc->m_width && bottoms[1].sx >= rc->m_width
        && bottoms[2].sx >= rc->m_width && bottoms[3].sx >= rc->m_width)
        return;
    if (bottoms[0].sy >= rc->m_height && bottoms[1].sy >= rc->m_height
        && bottoms[2].sy >= rc->m_height && bottoms[3].sy >= rc->m_height
        && topV[0].sy >= rc->m_height && topV[1].sy >= rc->m_height
        && topV[2].sy >= rc->m_height && topV[3].sy >= rc->m_height)
        return;

    bool mirror = false;
    if (m_scale.x < 0)
        mirror = !mirror;
    if (m_scale.y < 0)
        mirror = !mirror;
    if (m_scale.z < 0)
        mirror = !mirror;
    CMatrix W;
    W.Multiply(m_drawMatrix, *view);
    m_root->Draw(rc, W, mirror);
}

// 1 when p (actor space) is inside one of the volume boxes.
int C3dActor::Contains(CVector p)
{
    CVector local;
    local.Transform(p, m_inverse);
    std::list<CBoundBox*>::iterator node = m_boxes.begin();
    while (node != m_boxes.end()) {
        CBoundBox* b = *node;
        CVector v;
        v.Transform(local, b->m_inverse);
        if (v.x < -b->m_size.x)
            goto next;
        if (v.x > b->m_size.x)
            goto next;
        if (-b->m_size.y > v.y)
            goto next;
        if (v.y > b->m_size.y)
            goto next;
        if (-b->m_size.z > v.z)
            goto next;
        if (v.z > b->m_size.z)
            goto next;
        return 1;
    next:
        node++;
    }
    return 0;
}

// Moves *p 0.5 past the nearest side of the first box that contains it.
void C3dActor::PushOut(CVector* p)
{
    CVector local;
    local.Transform(*p, m_inverse);
    std::list<CBoundBox*>::iterator node = m_boxes.begin();
    // BUG-BATTLE-045: use floating-point distances so face selection near box corners does not truncate to int.
    float dx, dz;
    while (node != m_boxes.end()) {
        CBoundBox* b = *node;
        CVector old = *p;
        CVector rel;
        rel.Transform(local, b->m_inverse);
        if (-b->m_size.x > rel.x)
            goto next;
        if (rel.x > b->m_size.x)
            goto next;
        if (-b->m_size.y > rel.y)
            goto next;
        if (rel.y > b->m_size.y)
            goto next;
        if (-b->m_size.z > rel.z)
            goto next;
        if (rel.z > b->m_size.z)
            goto next;
        if (b->m_flag) {
            rel.y = -b->m_size.y - 0.5f;
        } else {
            dx = (float)fabs(b->m_size.x) - (float)fabs(rel.x);
            dz = (float)fabs(b->m_size.z) - (float)fabs(rel.z);
            if (dx < dz) {
                if (rel.x < 0)
                    rel.x = -b->m_size.x - 0.5f;
                else
                    rel.x = b->m_size.x + 0.5f;
            } else {
                if (rel.z < 0)
                    rel.z = -b->m_size.z - 0.5f;
                else
                    rel.z = b->m_size.z + 0.5f;
            }
        }
        local.Transform(rel, b->m_matrix);
        p->Transform(local, m_matrix);
        if (b->m_flag) {
            p->x = old.x;
            p->z = old.z;
        }
        return;
    next:
        node++;
    }
}

int __stdcall PointLeftOfEdge(float ax, float az, float bx, float bz,
                              float px, float pz)
{
    float d1 = bx - ax;
    float d2 = bz - az;
    float d3 = px - ax;
    float d4 = pz - az;
    if (d2 * d3 - d1 * d4 > 0)
        return 1;
    else
        return 0;
}

// The top of each box is cut into triangles; a triangle over the point
// that is no more than 1 above it lowers *height (y grows downwards).
void C3dActor::RaiseHeight(const CVector* pos, float* height)
{
    static const int s_tris[12][3] = {
        { 0, 1, 2 }, { 2, 3, 0 }, { 5, 4, 7 }, { 7, 6, 5 },
        { 1, 5, 6 }, { 6, 2, 1 }, { 4, 0, 3 }, { 3, 7, 4 },
        { 4, 5, 1 }, { 1, 0, 4 }, { 3, 2, 6 }, { 6, 7, 3 },
    };
    float x = pos->x;
    float z = pos->z;
    CVector corners[8];
    bool flip = false;
    if (m_scale.x < 0)
        flip = !flip;
    if (m_scale.y < 0)
        flip = !flip;
    if (m_scale.z < 0)
        flip = !flip;

    std::list<CBoundBox*>::iterator iter = m_boxes.begin();
    int j;
    while (iter != m_boxes.end()) {
        CBoundBox* b = *iter;
        for (j = 0; j < 12; j++) {
            int i0;
            int i1;
            int i2;
            if (flip) {
                i0 = s_tris[j][0];
                i1 = s_tris[j][2];
                i2 = s_tris[j][1];
            } else {
                i0 = s_tris[j][0];
                i1 = s_tris[j][1];
                i2 = s_tris[j][2];
            }
            CVector* p0 = &b->m_corner[i0];
            CVector* p1 = &b->m_corner[i1];
            CVector* p2 = &b->m_corner[i2];
            if (PointLeftOfEdge(p0->x, p0->z, p1->x, p1->z, x, z)
                && PointLeftOfEdge(p1->x, p1->z, p2->x, p2->z, x, z)
                && PointLeftOfEdge(p2->x, p2->z, p0->x, p0->z, x, z)) {
                CVector* min;
                CVector* mid;
                CVector* max;
                // Both branches give p1 as the middle corner. Harmless: every
                // edge lies in the triangle's plane, so the height is right.
                if (p0->z < p1->z) {
                    if (p0->z < p2->z) {
                        min = p0;
                        if (p1->z < p2->z) {
                            mid = p1;
                            max = p2;
                        } else {
                            mid = p1;
                            max = p2;
                        }
                    } else {
                        min = p2;
                        mid = p0;
                        max = p1;
                    }
                } else {
                    if (p1->z < p2->z) {
                        min = p1;
                        if (p0->z < p2->z) {
                            mid = p0;
                            max = p2;
                        } else {
                            mid = p2;
                            max = p0;
                        }
                    } else {
                        min = p2;
                        mid = p1;
                        max = p0;
                    }
                }
                float hy;
                if (z < mid->z) {
                    float xa = Remap(min->z, mid->z, z, min->x, mid->x);
                    float ya = Remap(min->z, mid->z, z, min->y, mid->y);
                    float xb = Remap(min->z, max->z, z, min->x, max->x);
                    float yb = Remap(min->z, max->z, z, min->y, max->y);
                    hy = Remap(xa, xb, x, ya, yb);
                } else {
                    float xa = Remap(mid->z, max->z, z, mid->x, max->x);
                    float ya = Remap(mid->z, max->z, z, mid->y, max->y);
                    float xb = Remap(min->z, max->z, z, min->x, max->x);
                    float yb = Remap(min->z, max->z, z, min->y, max->y);
                    hy = Remap(xa, xb, x, ya, yb);
                }
                if (hy <= pos->y - 1)
                    continue;
                if (hy < *height)
                    *height = hy;
            }
        }
        iter++;
    }
}

float __stdcall Remap(float x0, float x1, float x, float y0, float y1)
{
    float t = (x - x0) / (x1 - x0);
    return (1 - t) * y0 + y1 * t;
}
