// model_res.cpp - C3dModelRes, the .rsm static model, its nodes and the
// model cache (0041BAF0 (trial 0041DF30)-0041D580 (trial 0041F9B0)). The std::map and std::list code that
// the compiler instantiated in between (0041D580 (trial 0041F9B0)-00421B80 (trial 00421580)) is library
// code and not written out here.
//
// The format is the later game's .rsm (src/ArcExe/resfmt_4.cpp), read from
// a CFileStream:
//   "GRSM", major (1), minor (0..3)
//   int animLen, int shadeType, 16 reserved bytes
//   int textureCount, then textureCount * char[40] texture names
//   char[40] root node name
//   int nodeCount, then per node:
//     char[40] name, char[40] parent name,
//     int n, n * int index into the texture names,
//     CMatrix (0x30), CVector pos, float angle, CVector axis, CVector scale,
//     the mesh (vertices, texture vertices, faces),
//     the rotation keys
//   the root's position keys
//   int boxCount, then the boxes (1.2: 0x24 bytes each, 1.3: 0x28 bytes)

#include "Common.h"
#include "Model.h"
#include "FileStream.h"
#include "TextureMgr.h"
#include "TexCache.h"
#include "window.h"

IMPLEMENT_RESOURCE(C3dModelRes, "rsm")      // static registrar 004A61A8, built by 0041BD70 (trial 0041E1B0)

// The loader looks for texture names of this many bytes (an unterminated
// 40-character name would run on; the files never have one).
static const int NAME_BYTES = 40;

//---------------------------------------------------------------------
// C3dModelNode

C3dModelNode::C3dModelNode()
{
    // 0041BAF0 (trial 0041DF30). The matrix, vectors and the model pointer are left alone
    // (the loader sets them).
    m_parent = 0;
    m_texCount = 0;
    m_textures = 0;
    m_mesh = 0;
}

C3dModelNode::~C3dModelNode()
{
    // 0041BBB0 (trial 0041DFF0)
    Free();
}

void C3dModelNode::Free()
{
    // 0041BCF0 (trial 0041E130): the texture list, the mesh and the child links (the
    // textures themselves belong to the texture manager).
    if (m_textures != 0)
    {
        operator delete(m_textures);        // allocated with operator new (n * 4 bytes)
        m_textures = 0;
    }
    if (m_mesh != 0)
    {
        delete m_mesh;      // its destructor frees it (retail: no Free call here)
        m_mesh = 0;
    }
    m_children.clear();
}

//---------------------------------------------------------------------
// C3dModelRes

C3dModelRes::C3dModelRes()
{
    // 0041C0A0 (trial 0041E4E0) (the lists and maps build themselves)
    m_slotCount = 0;
    m_slots = 0;
}

C3dModelRes::~C3dModelRes()
{
    // 0041C1C0 (trial 0041E600)
    Free();
}

void C3dModelRes::Free()
{
    // 0041C360 (trial 0041E7A0)
    if (m_slots != 0)
    {
        delete[] m_slots;
        m_slots = 0;
        m_slotCount = 0;
    }

    std::list<C3dModelNode*>::iterator node;
    for (node = m_nodes.begin(); node != m_nodes.end(); ++node)
    {
        if (*node != 0)
            delete *node;
    }
    m_nodes.erase(m_nodes.begin(), m_nodes.end());

    m_roots.erase(m_roots.begin(), m_roots.end());
    m_meshes.erase(m_meshes.begin(), m_meshes.end());

    std::list<CBoundBox*>::iterator box;
    for (box = m_boxes.begin(); box != m_boxes.end(); box++)
    {
        if (*box != 0)
            delete *box;
    }
    m_boxes.clear();
}

C3dModelNode* C3dModelRes::FindNode(const char* name)
{
    // 0041D320 (trial 0041F750): the node called `name`, or 0
    std::list<C3dModelNode*>::iterator node;
    for (node = m_nodes.begin(); node != m_nodes.end(); ++node)
    {
        if ((*node)->m_name == name)    // Beta: the string compare, inline
            return *node;
    }
    return 0;
}

// adapted from src/ArcExe resfmt_4.cpp (evidence: 0041C550) C3dModelRes::Load: the Beta reads the
// CFileStream directly (no CMemFile), has no alpha byte (version 1.3 at most), and takes the
// textures from the second cache (g_textureList, TexCache.h) by name (Beta bytes).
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

bool C3dModelRes::Load(const char* name)
{
    // 0041C550 (trial 0041E990)
    CFileStream file;
    file.Open(name, 0);

    char target[5] = "GRSM";
    BYTE verMajor;
    char id[5];
    file.Read(id, 4);
    id[4] = 0;
    if (strcmp(id, target))
    {
        // "bad model file format."
        ErrorBox("\xc0\xdf\xb8\xf8\xb5\xc8 \xc6\xf7\xb8\xcb\xc0\xc7 \xb8\xf0\xb5\xa8\xc6\xc4\xc0\xcf\xc0\xd3.");
        return false;
    }

    BYTE verMinor;
    file.Read(&verMajor, 1);
    file.Read(&verMinor, 1);
    if (verMajor != 1 || verMinor > 3)
    {
        // "unsupported version. The contents may be damaged"
        ErrorBox("\xc1\xf6\xbf\xf8\xb5\xc7\xc1\xf6 \xbe\xca\xb4\xc2 \xb9\xf6\xc1\xaf\xc0\xd4\xb4\xcf\xb4\xd9. \xb3\xbb\xbf\xeb\xb9\xb0\xc0\xcc \xb1\xfa\xc1\xae\xc0\xd6\xc0\xbb \xbc\xf6 \xc0\xd6\xbd\xc0\xb4\xcf\xb4\xd9");
        return false;
    }

    file.Read(&m_animLen, 4);
    file.Read(&m_shadeType, 4);

    BYTE reserved[16];
    file.Read(reserved, 16);

    // The texture names. Every texture is loaded now; the nodes look them up again below.
    char buf[40];
    std::string* nameTbl;
    int nt;
    file.Read(&nt, 4);
    nameTbl = new std::string[nt];
    int i;
    for (i = 0; i < nt; i++)
    {
        file.Read(buf, 40);
        nameTbl[i] = std::string(buf);
        g_textureList.Load(buf);
    }

    std::string rootStr;
    file.Read(buf, 40);
    rootStr = std::string(buf);

    int numNodes;
    file.Read(&numNodes, 4);
    for (i = 0; i < numNodes; i++)
    {
        C3dModelNode* pNode = new C3dModelNode;
        pNode->m_model = this;
        file.Read(buf, 40);
        pNode->m_name = std::string(buf);
        file.Read(buf, 40);
        pNode->m_parentName = std::string(buf);

        file.Read(&pNode->m_texCount, 4);
        pNode->m_textures = new CTexture*[pNode->m_texCount];
        for (int j = 0; j < pNode->m_texCount; j++)
        {
            int idx;
            file.Read(&idx, 4);
            pNode->m_textures[j] = g_textureList.Get(nameTbl[idx].c_str());
        }

        file.Read(&pNode->m_matrix, 0x30);
        file.Read(&pNode->m_pos, 0xC);
        file.Read(&pNode->m_angle, 4);
        file.Read(&pNode->m_axis, 0xC);
        file.Read(&pNode->m_scale, 0xC);

        pNode->m_mesh = new CMesh;
        file.Read(&pNode->m_mesh->m_numVertices, 4);
        pNode->m_mesh->m_vertices = new CVector[pNode->m_mesh->m_numVertices];
        file.Read(pNode->m_mesh->m_vertices, pNode->m_mesh->m_numVertices * 0xC);

        file.Read(&pNode->m_mesh->m_numTexVertices, 4);
        pNode->m_mesh->m_texVertices = new CTexVertex[pNode->m_mesh->m_numTexVertices];
        if (verMinor == 1)
        {
            // Version 1.1 texture vertices have no colour.
            for (int k = 0; k < pNode->m_mesh->m_numTexVertices; k++)
            {
                float uv[2];
                file.Read(uv, 8);
                pNode->m_mesh->m_texVertices[k].color = 0xFFFFFFFF;
                pNode->m_mesh->m_texVertices[k].u = uv[0];
                pNode->m_mesh->m_texVertices[k].v = uv[1];
            }
        }
        else
        {
            file.Read(pNode->m_mesh->m_texVertices, pNode->m_mesh->m_numTexVertices * 0xC);
        }

        file.Read(&pNode->m_mesh->m_numFaces, 4);
        pNode->m_mesh->m_faces = new CFace[pNode->m_mesh->m_numFaces];
        if (verMinor == 1)
        {
            for (int k = 0; k < pNode->m_mesh->m_numFaces; k++)
            {
                // only the seven index words are copied (see CFace::operator=)
                CFace11 face;
                file.Read(&face, 0x14);
                pNode->m_mesh->m_faces[k] = face;
                pNode->m_mesh->m_faces[k].smoothGroup = 0;
            }
        }
        else
        {
            file.Read(pNode->m_mesh->m_faces, pNode->m_mesh->m_numFaces * 0x18);
        }

        pNode->m_rotKeys.Load(&file);
        m_nodes.push_back(pNode);
        m_meshes[pNode->m_name] = pNode->m_mesh;
    }
    delete[] nameTbl;

    // A missing root (or parent below) is used without a check.
    C3dModelNode* first = FindNode(rootStr.c_str());
    first->m_posKeys.Load(&file);

    std::list<C3dModelNode*>::iterator itr = m_nodes.begin();
    while (itr != m_nodes.end())
    {
        if (!(*itr)->m_parentName.empty())
        {
            C3dModelNode* parent = FindNode((*itr)->m_parentName.c_str());
            (*itr)->m_parent = parent;
            parent->m_children.push_back(*itr);
        }
        itr++;
    }
    m_roots.push_back(rootStr.c_str());

    // The volume boxes: from version 1.3 with a flag; flag 0 boxes are widened by 3 on x
    // and z. Version 1.2 boxes have no flag and are not widened.
    int boxCount;
    file.Read(&boxCount, 4);
    if (verMajor == 1 && verMinor > 2)
    {
        for (i = 0; i < boxCount; i++)
        {
            CBoundBox* box = new CBoundBox;
            CBoxRecord rec;
            file.Read(&rec, 0x28);
            box->m_flag = rec.flag;
            box->m_pos = rec.pos;
            box->m_rot = rec.rot;
            box->m_size = rec.size;
            if (box->m_flag == 0)
            {
                box->m_size.x += 3.0f;
                box->m_size.z += 3.0f;
            }
            m_boxes.push_back(box);
        }
    }
    else if (verMajor == 1 && verMinor == 2)
    {
        for (i = 0; i < boxCount; i++)
        {
            CBoundBox* box = new CBoundBox;
            CBoxRecord12 rec;
            file.Read(&rec, 0x24);
            box->m_flag = 0;
            box->m_pos = rec.pos;
            box->m_rot = rec.rot;
            box->m_size = rec.size;
            m_boxes.push_back(box);
        }
    }
    file.Close();
    m_name = name;
    return true;
}

//---------------------------------------------------------------------
// CModelMgr

CModelMgr g_models;     // 004A6198 (trial 0041F7D0 builds it, trial 0041F800 is its atexit handler)

CModelMgr::CModelMgr()
{
    // 0041D3E0 (trial 0041F810)
}

CModelMgr::~CModelMgr()
{
    // 0041D490 (trial 0041F8C0); Beta: the map's own destructor does the rest
    Clear();
}

void CModelMgr::Clear()
{
    // 0041D580 (trial 0041F9B0): delete every model, then empty the map (retail calls
    // erase(begin, end) at the end)
    std::map<std::string, C3dModelRes*>::iterator it;
    for (it = m_models.begin(); it != m_models.end(); ++it)
    {
        if (it->second != 0)
            delete it->second;
    }
    m_models.erase(m_models.begin(), m_models.end());
}

C3dModelRes* CModelMgr::Get(std::string name)
{
    // 0041D5D0 (trial 0041FA00); Beta: one argument, the file is the name
    std::map<std::string, C3dModelRes*>::iterator found = m_models.find(name);
    if (found != m_models.end())
        return found->second;

    C3dModelRes* model = new C3dModelRes;
    SetBasePath(g_modelDir);
    int loaded = model->Load(name.c_str());    // Beta: kept as an int
    if (loaded)
    {
        m_models[name] = model;
        return model;
    }
    delete model;
    ErrorBox("Model Not found");
    ErrorBox(name.c_str());
    return 0;
}

// 004196D0 (trial 0041BCE0) (folded with the other empty constructors). Defined after
// C3dModelRes::Load: retail keeps an unwind state around new CBoundBox there
// (0041F49F), so the body was not known at that point.
CBoundBox::CBoundBox()
{
}

CBoundBox::~CBoundBox()             // Beta: out of line, empty
{
}
