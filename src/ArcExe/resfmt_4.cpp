// resfmt_4.cpp - the two 3D model resources and their node trees:
//   - C3dModelRes, the static model (.rsm): nodes with one mesh each,
//     rotation and position keys, and volume boxes;
//   - C3dAnimModelRes, the vertex-animated model (.rsx): nodes that store
//     every vertex once per animation frame, with lighting baked into
//     per-corner colours by C3dAnimNode::Light.

#include "Common.h"
#include "Model.h"
#include "AnimModel.h"
#include "BoundBox.h"
#include "Texture.h"
#include "App.h"
#include "DataFile.h"
#include "MemFile.h"
#include "ResMgr.h"

// ---------------------------------------------------------------------
// C3dModelNode

C3dModelNode::C3dModelNode()
{
    m_parent = 0;
    m_textures = 0;
    m_mesh = 0;
    m_texCount = 0;
}

C3dModelNode::~C3dModelNode()
{
    Free();
}

// Unlocks the node's textures and deletes its mesh. The children are only
// unlinked; the model owns every node through its own list.
void C3dModelNode::Free()
{
    if (m_textures) {
        for (int i = 0; i < m_texCount; i++)
            g_textures.Unlock(m_textures[i]);
        delete[] m_textures;
        m_textures = 0;
    }
    if (m_mesh) {
        delete m_mesh;
        m_mesh = 0;
    }
    m_children.erase(m_children.begin(), m_children.end());
}

// ---------------------------------------------------------------------
// C3dModelRes

IMPLEMENT_RESOURCE(C3dModelRes, "rsm", "model\\")

C3dModelRes::C3dModelRes()
{
    m_slotCount = 0;
    m_slots = 0;
}

C3dModelRes::~C3dModelRes()
{
    Free();
}

void C3dModelRes::Free()
{
    if (m_slots) {
        delete[] m_slots;
        m_slots = 0;
        m_slotCount = 0;
    }
    std::list<C3dModelNode*>::iterator iter = m_nodes.begin();
    while (iter != m_nodes.end()) {
        delete *iter;
#if !defined(ARC_FAMILY_2001)
        // The 2001 family does not store NULL after the delete.
        *iter = 0;
#endif
        iter++;
    }
    m_nodes.erase(m_nodes.begin(), m_nodes.end());
    m_roots.erase(m_roots.begin(), m_roots.end());
    m_meshes.erase(m_meshes.begin(), m_meshes.end());
    std::list<CBoundBox*>::iterator box = m_boxes.begin();
    while (box != m_boxes.end()) {
        delete *box;
#if !defined(ARC_FAMILY_2001)
        // The 2001 family does not store NULL after the delete.
        *box = 0;
#endif
        box++;
    }
    m_boxes.erase(m_boxes.begin(), m_boxes.end());
}

// The volume box records of the file: size, position, rotation, and from
// version 1.3 on a flag (0x28 bytes). Version 1.2 records have no flag
// (0x24 bytes).
struct CBoxRecord
{
    CVector size;
    CVector pos;
    CVector rot;
    int     flag;
};

struct CBoxRecord12
{
    CVector size;
    CVector pos;
    CVector rot;
};

// Loads an .rsm file. Returns false (after a message box) for a wrong
// magic or an unsupported version.
bool C3dModelRes::Load(const char* name)
{
    CDataFile df;
    CMemFile mbuf;
    df.Open(name, 0);
    mbuf.Load(&df);
    df.Close();

    char target[5] = "GRSM";
    BYTE verMajor;
    char id[5];
    mbuf.Read(id, 4);
    id[4] = 0;
    if (strcmp(id, target)) {
        ShowError("\xc0\xdf\xb8\xf8\xb5\xc8 \xc6\xf7\xb8\xcb\xc0\xc7 \xb8\xf0\xb5\xa8\xc6\xc4\xc0\xcf\xc0\xd3.");
        // "잘못된 포맷의 모델파일임." ("wrong model file format")
        return false;
    }

    BYTE verMinor;
    mbuf.Read(&verMajor, 1);
    mbuf.Read(&verMinor, 1);
    if (verMajor != 1 || verMinor > 4) {
        // "지원되지 않는 버젼입니다. 내용물이 깨져있을 수 있습니다"
        // ("unsupported version; the contents may be broken")
        ShowError("\xc1\xf6\xbf\xf8\xb5\xc7\xc1\xf6 \xbe\xca\xb4\xc2 \xb9\xf6\xc1\xaf\xc0\xd4\xb4\xcf\xb4\xd9. \xb3\xbb\xbf\xeb\xb9\xb0\xc0\xcc \xb1\xfa\xc1\xae\xc0\xd6\xc0\xbb \xbc\xf6 \xc0\xd6\xbd\xc0\xb4\xcf\xb4\xd9");
        return false;
    }

    mbuf.Read(&m_animLen, 4);
    mbuf.Read(&m_shadeType, 4);
    if (verMinor == 4)
        mbuf.Read(&m_alpha, 1);
    else
        m_alpha = 0xFF;

    BYTE reserved[16];
    mbuf.Read(reserved, 16);

    // The texture names. Every texture is loaded now (into list 1 for a
    // translucent model); the nodes look them up again below.
    char buf[40];
    std::string* nameTbl;
    int nt;
    mbuf.Read(&nt, 4);
    nameTbl = new std::string[nt];
    int i;
    for (i = 0; i < nt; i++) {
        mbuf.Read(buf, 40);
        nameTbl[i] = std::string(buf);
        if (m_alpha == 0xFF)
            g_textures.Load(buf, 0);
        else
            g_textures.Load(buf, 1);
    }

    std::string rootStr;
    mbuf.Read(buf, 40);
    rootStr = std::string(buf);

    int numNodes;
    mbuf.Read(&numNodes, 4);
    for (i = 0; i < numNodes; i++) {
        C3dModelNode* pNode = new C3dModelNode;
        pNode->m_model = this;
        pNode->m_alpha = m_alpha;
        mbuf.Read(buf, 40);
        pNode->m_name = std::string(buf);
        mbuf.Read(buf, 40);
        pNode->m_parentName = std::string(buf);

        mbuf.Read(&pNode->m_texCount, 4);
        pNode->m_textures = new CTexture*[pNode->m_texCount];
        for (int j = 0; j < pNode->m_texCount; j++) {
            int idx;
            mbuf.Read(&idx, 4);
            std::string tex(nameTbl[idx]);
            pNode->m_textures[j] = g_textures.GetOrLoad(tex.c_str(), m_alpha != 0xFF);
            g_textures.Lock(pNode->m_textures[j]);
        }

        mbuf.Read(pNode->m_matrix, 0x30);
        mbuf.Read(pNode->m_pos, 0xC);
        mbuf.Read(&pNode->m_angle, 4);
        mbuf.Read(pNode->m_axis, 0xC);
        mbuf.Read(pNode->m_scale, 0xC);

        pNode->m_mesh = new CMesh;
        mbuf.Read(&pNode->m_mesh->m_numVertices, 4);
        pNode->m_mesh->m_vertices = new D3DVECTOR[pNode->m_mesh->m_numVertices];
        mbuf.Read(pNode->m_mesh->m_vertices, pNode->m_mesh->m_numVertices * 0xC);

        mbuf.Read(&pNode->m_mesh->m_numTexVertices, 4);
        pNode->m_mesh->m_texVertices = new CTexVertex[pNode->m_mesh->m_numTexVertices];
        if (verMinor == 1) {
            // Version 1.1 texture vertices have no colour.
            for (int k = 0; k < pNode->m_mesh->m_numTexVertices; k++) {
                float uv[2];
                mbuf.Read(uv, 8);
                pNode->m_mesh->m_texVertices[k].color = 0xFFFFFFFF;
                pNode->m_mesh->m_texVertices[k].u = uv[0];
                pNode->m_mesh->m_texVertices[k].v = uv[1];
            }
        } else {
            mbuf.Read(pNode->m_mesh->m_texVertices, pNode->m_mesh->m_numTexVertices * 0xC);
        }

        mbuf.Read(&pNode->m_mesh->m_numFaces, 4);
        pNode->m_mesh->m_faces = new CFace[pNode->m_mesh->m_numFaces];
        if (verMinor == 1) {
            for (int k = 0; k < pNode->m_mesh->m_numFaces; k++) {
                CFace11 face;
                mbuf.Read(&face, 0x14);
                // Bug: only the seven index words are copied; the
                // two-sided flag keeps whatever the allocator left there.
                pNode->m_mesh->m_faces[k] = face;
                pNode->m_mesh->m_faces[k].smoothGroup = 0;
            }
        } else {
            mbuf.Read(pNode->m_mesh->m_faces, pNode->m_mesh->m_numFaces * 0x18);
        }

        pNode->m_rotKeys.Load(&mbuf);
        m_nodes.push_back(pNode);
        m_meshes[pNode->m_name] = pNode->m_mesh;
    }
    delete[] nameTbl;
    nameTbl = 0;

    // BUG-RES-004: guard against missing root or parent nodes in malformed RSM files.
    C3dModelNode* first = FindNode(rootStr.c_str());
    if (!first) {
        ShowError("\xc0\xdf\xb8\xf8\xb5\xc8 \xc6\xf7\xb8\xcb\xc0\xc7 \xb8\xf0\xb5\xa8\xc6\xc4\xc0\xcf\xc0\xd3.");
        mbuf.Free();
        return false;
    }
    first->m_posKeys.Load(&mbuf);

    std::list<C3dModelNode*>::iterator itr = m_nodes.begin();
    while (itr != m_nodes.end()) {
        if (!(*itr)->m_parentName.empty()) {
            C3dModelNode* parent = FindNode((*itr)->m_parentName.c_str());
            (*itr)->m_parent = parent;
            if (parent)
                parent->m_children.push_back(*itr);
        }
        itr++;
    }
    m_roots.push_back(rootStr.c_str());

    // The volume boxes: from version 1.3 with a flag; flag 0 boxes are
    // widened by 3 on x and z. Version 1.2 boxes have no flag and are not
    // widened.
    int boxCount;
    mbuf.Read(&boxCount, 4);
    if (verMajor == 1 && verMinor > 2) {
        for (i = 0; i < boxCount; i++) {
            CBoundBox* box = new CBoundBox;
            CBoxRecord rec;
            mbuf.Read(&rec, 0x28);
            box->m_flag = rec.flag;
            box->m_pos = rec.pos;
            box->m_rot = rec.rot;
            box->m_size = rec.size;
            if (box->m_flag == 0) {
                box->m_size.x += 3.0f;
                box->m_size.z += 3.0f;
            }
            m_boxes.push_back(box);
        }
    } else if (verMajor == 1 && verMinor == 2) {
        for (i = 0; i < boxCount; i++) {
            CBoundBox* box = new CBoundBox;
            CBoxRecord12 rec;
            mbuf.Read(&rec, 0x24);
            box->m_flag = 0;
            box->m_pos = rec.pos;
            box->m_rot = rec.rot;
            box->m_size = rec.size;
            m_boxes.push_back(box);
        }
    }
    mbuf.Free();
    m_name = name;
    return true;
}

C3dModelNode* C3dModelRes::FindNode(const char* name)
{
    std::list<C3dModelNode*>::iterator it = m_nodes.begin();
    while (it != m_nodes.end()) {
        if ((*it)->m_name == name)
            return *it;
        it++;
    }
    return 0;
}

// ---------------------------------------------------------------------
// C3dAnimFrame

C3dAnimFrame::C3dAnimFrame()
{
    m_verts = 0;
    m_texVerts = 0;
}

void C3dAnimFrame::Alloc(int count)
{
    m_verts = new CVector[count];
}

void C3dAnimFrame::AllocTex(int count)
{
    m_texVerts = new CTexVertex[count];
}

C3dAnimFrame::~C3dAnimFrame()
{
#if defined(ARC_FAMILY_2001)
    // The 2001 family frees the arrays but does not clear the pointers.
    if (m_verts)
        delete[] m_verts;
    if (m_texVerts)
        delete[] m_texVerts;
#else
    if (m_verts) {
        delete[] m_verts;
        m_verts = 0;
    }
    if (m_texVerts) {
        delete[] m_texVerts;
        m_texVerts = 0;
    }
#endif
}

// ---------------------------------------------------------------------
// C3dAnimNode

C3dAnimNode::C3dAnimNode()
{
    m_parent = 0;
    m_model = 0;
    m_vertCount = 0;
    m_faceCount = 0;
    m_frames = 0;
    m_colors = 0;
    m_faces = 0;
    m_textures = 0;
}

C3dAnimNode::~C3dAnimNode()
{
    Free();
}

// Bakes the light of one animation frame into m_colors, one colour per
// face corner, then lights the children the same way.
//   shade type 0: no light, every corner white;
//   shade type 1: flat, one normal per face;
//   shade type 2: smooth, vertex normals averaged per smoothing group.
// dir is the light direction (already in model space), color the light
// colour and ambient the ambient light. alpha goes into the top byte.
void C3dAnimNode::Light(const CMatrix& world, int frame, const CVector& dir,
                        const CVector& color, const CVector& ambient,
                        int shadeType, int alpha)
{
    static CVector s_faceNormals[1000];
    static CVector s_vertNormals[1000];
    int g;
    int i;
    int faceNo;
    std::list<int> groups[32];
    std::list<int>::iterator it;

    // BUG-RES-003: fall back to flat shading if the node exceeds the 1000-entry smooth-lighting tables.
    if (shadeType == 2 && (m_faceCount > 1000 || m_vertCount > 1000))
        shadeType = 1;

    switch (shadeType) {
    case 0:
        for (i = 0; i < m_faceCount; i++)
            for (int k = 0; k < 3; k++)
                m_colors[i].c[k] = (alpha << 24) + 0xFFFFFF;
        break;

    case 1:
        for (i = 0; i < m_faceCount; i++) {
            CFace* face = &m_faces[i];
            CVector* va = &m_frames[frame].m_verts[face->vertex[0]];
            CVector* vb = &m_frames[frame].m_verts[face->vertex[1]];
            CVector* last = &m_frames[frame].m_verts[face->vertex[2]];
            CVector p0;
            CVector p1;
            CVector p2;
            p0.Transform(*va, world);
            p1.Transform(*vb, world);
            p2.Transform(*last, world);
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
                int frm = frame;
                if (m_sharedTexVerts)
                    frm = 0;
                CTexVertex* tv = &m_frames[frm].m_texVerts[face->texVertex[vi]];
                if (tv->color) {
                    R8 = (int)(r * 128.0f);
                    G = (int)(green2 * 128.0f);
                    blue8 = (int)(b * 128.0f);
                } else {
                    R8 = (int)(r * 255.0f);
                    G = (int)(green2 * 255.0f);
                    blue8 = (int)(b * 255.0f);
                }
                m_colors[i].c[vi] = (alpha << 24) | (R8 << 16) | (G << 8) | blue8;
            }
        }
        break;

    case 2:
        for (i = 0; i < m_faceCount; i++) {
            CFace* face = &m_faces[i];
            CVector* va = &m_frames[frame].m_verts[face->vertex[0]];
            CVector* vb = &m_frames[frame].m_verts[face->vertex[1]];
            CVector* last = &m_frames[frame].m_verts[face->vertex[2]];
            CVector p0;
            CVector p1;
            CVector p2;
            p0.Transform(*va, world);
            p1.Transform(*vb, world);
            p2.Transform(*last, world);
            s_faceNormals[i].Cross(p2 - p1, p2 - p0);
            s_faceNormals[i].Normalize();
            groups[face->smoothGroup].push_back(i);
        }
        for (g = 0; g < 32; g++) {
            if (groups[g].size() == 0)
                continue;
            for (i = 0; i < m_vertCount; i++) {
                s_vertNormals[i].Set(0, 0, 0);
                for (faceNo = 0; faceNo < m_faceCount; faceNo++) {
                    CFace* face = &m_faces[faceNo];
                    if (face->smoothGroup != g)
                        continue;
                    if (face->vertex[0] == i || face->vertex[1] == i || face->vertex[2] == i)
                        s_vertNormals[i] += s_faceNormals[faceNo];
                }
                if (s_vertNormals[i].Length() != 0)
                    s_vertNormals[i].Normalize();
            }
            for (it = groups[g].begin(); it != groups[g].end(); it++) {
                CFace* face = &m_faces[*it];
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
                    int frm = frame;
                    if (m_sharedTexVerts)
                        frm = 0;
                    CTexVertex* tvert = &m_frames[frm].m_texVerts[face->texVertex[k]];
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
                    m_colors[*it].c[k] = (alpha << 24) | (R8 << 16) | (G << 8) | blue8;
                }
            }
        }
        break;

    default:
        for (i = 0; i < m_faceCount; i++)
            for (int k = 0; k < 3; k++)
                m_colors[i].c[k] = (alpha << 24) + 0xFFFFFF;
        ShowError("Invalid Shade Type");
    }

    std::list<C3dAnimNode*>::iterator cur = m_children.begin();
    while (cur != m_children.end()) {
        (*cur)->Light(world, frame, dir, color, ambient, shadeType, alpha);
        cur++;
    }
}

void C3dAnimNode::Free()
{
    if (m_frames) {
        delete[] m_frames;
        m_frames = 0;
    }
    if (m_faces) {
        delete[] m_faces;
        m_faces = 0;
    }
    if (m_colors) {
        delete[] m_colors;
        m_colors = 0;
    }
    if (m_textures) {
        for (int i = 0; i < m_texCount; i++)
            g_textures.Unlock(m_textures[i]);
        delete[] m_textures;
        m_textures = 0;
    }
}

// ---------------------------------------------------------------------
// C3dAnimModelRes

IMPLEMENT_RESOURCE(C3dAnimModelRes, "rsx", "model\\")

C3dAnimModelRes::C3dAnimModelRes()
{
    m_slotCount = 0;
    m_slots = 0;
    m_frameCount = 0;
    m_frameTicks = 0;
    m_scale = 1.0f;
    m_shadeType = 2;
    m_offset.Set(0, 0, 0);
    m_lit = 0;
    m_alpha = 0xFF;
}

C3dAnimModelRes::~C3dAnimModelRes()
{
    Free();
}

// Unlike C3dModelRes::Free, the root name list is not emptied, so a
// reloaded model keeps the old names in front of the new one.
void C3dAnimModelRes::Free()
{
    if (m_slots) {
        delete[] m_slots;
        m_slots = 0;
        m_slotCount = 0;
    }
    std::list<C3dAnimNode*>::iterator it = m_nodes.begin();
    while (it != m_nodes.end()) {
        delete *it;
#if !defined(ARC_FAMILY_2001)
        // The 2001 family does not store NULL after the delete.
        *it = 0;
#endif
        it++;
    }
    m_nodes.erase(m_nodes.begin(), m_nodes.end());
}

C3dAnimNode* C3dAnimModelRes::FindNode(const char* name)
{
    std::list<C3dAnimNode*>::iterator it = m_nodes.begin();
    while (it != m_nodes.end()) {
        if ((*it)->m_name == name)
            return *it;
        it++;
    }
    return 0;
}

// Loads an .rsx file. Returns false (after a message box) only when a
// node's marker word is wrong.
bool C3dAnimModelRes::Load(const char* name)
{
    CDataFile df;
    CMemFile mbuf;
    df.Open(name, 0);
    mbuf.Load(&df);
    df.Close();

    // BUG-RES-030: validate the RSX magic ("GRSX") and version before reading counts.
    char target[5] = "GRSX";
    BYTE verMajor;
    char id[5];
    mbuf.Read(id, 4);
    id[4] = 0;
    if (strcmp(id, target)) {
        ShowError("\xc0\xdf\xb8\xf8\xb5\xc8 \xc6\xf7\xb8\xcb\xc0\xc7 \xb8\xf0\xb5\xa8\xc6\xc4\xc0\xcf\xc0\xd3.");
        mbuf.Free();
        return false;
    }
    BYTE verMinor;
    mbuf.Read(&verMajor, 1);
    mbuf.Read(&verMinor, 1);
    if (verMajor != 1 || verMinor > 3) {
        ShowError("\xc1\xf6\xbf\xf8\xb5\xc7\xc1\xf6 \xbe\xca\xb4\xc2 \xb9\xf6\xc1\xaf\xc0\xd4\xb4\xcf\xb4\xd9. \xb3\xbb\xbf\xeb\xb9\xb0\xc0\xcc \xb1\xfa\xc1\xae\xc0\xd6\xc0\xbb \xbc\xf6 \xc0\xd6\xbd\xc0\xb4\xcf\xb4\xd9");
        mbuf.Free();
        return false;
    }
    if (verMajor == 1 && verMinor >= 2) {
        mbuf.Read(&m_scale, 4);
        mbuf.Read(&m_offset, 0xC);
    }
    if (verMajor == 1 && verMinor == 3)
        mbuf.Read(&m_alpha, 4);
    mbuf.Read(&m_shadeType, 4);
    mbuf.Read(&m_frameCount, 4);
    mbuf.Read(&m_frameTicks, 4);
    BYTE reserve[16];
    mbuf.Read(reserve, 16);

    char buf[40];
    std::string* nameTbl;
    int nt;
    mbuf.Read(&nt, 4);
    nameTbl = new std::string[nt];
    int ctr;
    for (ctr = 0; ctr < nt; ctr++) {
        mbuf.Read(buf, 40);
        nameTbl[ctr] = std::string(buf);
        g_textures.Load(buf, 0);
    }

    std::string rootName;
    mbuf.Read(buf, 40);
    rootName = std::string(buf);

    int numNodes;
    mbuf.Read(&numNodes, 4);
    for (ctr = 0; ctr < numNodes; ctr++) {
        C3dAnimNode* pNew = new C3dAnimNode;
        pNew->m_model = this;
        pNew->m_frames = new C3dAnimFrame[m_frameCount];
        int marker;
        mbuf.Read(&marker, 4);
        if (marker != 0x12345678) {
            // BUG-RES-029: free the unlinked node and texture name array on corrupt RSX marker.
            delete pNew;
            delete[] nameTbl;
            mbuf.Free();
            ShowError("data corrupt");
            return false;
        }
        mbuf.Read(buf, 40);
        pNew->m_name = std::string(buf);
        mbuf.Read(buf, 40);
        pNew->m_parentName = std::string(buf);

        mbuf.Read(&pNew->m_texCount, 4);
        pNew->m_textures = new CTexture*[pNew->m_texCount];
        int m;
        for (m = 0; m < pNew->m_texCount; m++) {
            int index;
            mbuf.Read(&index, 4);
            std::string texName(nameTbl[index]);
            CTexture* ref = g_textures.GetOrLoad(texName.c_str(), 0);
            pNew->m_textures[m] = ref;
            g_textures.Lock(ref);
        }

        mbuf.Read(&pNew->m_vertCount, 4);
        for (m = 0; m < m_frameCount; m++) {
            pNew->m_frames[m].Alloc(pNew->m_vertCount);
            mbuf.Read(pNew->m_frames[m].m_verts, pNew->m_vertCount * 0xC);
        }

        mbuf.Read(&pNew->m_texVertCount, 4);
        mbuf.Read(&pNew->m_sharedTexVerts, 4);
        if (pNew->m_sharedTexVerts) {
            pNew->m_frames[0].AllocTex(pNew->m_texVertCount);
            mbuf.Read(pNew->m_frames[0].m_texVerts, pNew->m_texVertCount * 0xC);
        } else {
            for (m = 0; m < m_frameCount; m++) {
                pNew->m_frames[m].AllocTex(pNew->m_texVertCount);
                mbuf.Read(pNew->m_frames[m].m_texVerts, pNew->m_texVertCount * 0xC);
            }
        }

        mbuf.Read(&pNew->m_faceCount, 4);
        pNew->m_colors = new CFaceColors[pNew->m_faceCount];
        pNew->m_faces = new CFace[pNew->m_faceCount];
        mbuf.Read(pNew->m_faces, pNew->m_faceCount * 0x18);
        m_nodes.push_back(pNew);

        int closing;
        mbuf.Read(&closing, 4);
        if (closing != 0x12345678) {
            // BUG-RES-029: free the texture name array on corrupt RSX closing marker.
            delete[] nameTbl;
            mbuf.Free();
            ShowError("data corrupt");
            return false;
        }
    }
    mbuf.Free();
    delete[] nameTbl;
#if !defined(ARC_FAMILY_2001)
    // The 2001 family does not store NULL after the delete.
    nameTbl = 0;
#endif

    // BUG-RES-004: guard against a missing parent node in malformed RSX files.
    std::list<C3dAnimNode*>::iterator itr = m_nodes.begin();
    while (itr != m_nodes.end()) {
        if (!(*itr)->m_parentName.empty()) {
            C3dAnimNode* parent = FindNode((*itr)->m_parentName.c_str());
            (*itr)->m_parent = parent;
            if (parent)
                parent->m_children.push_back(*itr);
        }
        itr++;
    }
    m_roots.push_back(rootName.c_str());
    return true;
}
