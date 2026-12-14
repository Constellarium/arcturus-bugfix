// model_res.cpp - C3dModelRes, the .rsm static model, its nodes and the
// model cache (0041DF30-0041F9B0). The std::map and std::list code that
// the compiler instantiated in between (0041F9B0-00421580) is library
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
#include "window.h"

IMPLEMENT_RESOURCE(C3dModelRes, "rsm")      // static registrar 004A61A8, built by 0041E1B0

// The loader looks for texture names of this many bytes (an unterminated
// 40-character name would run on; the files never have one).
static const int NAME_BYTES = 40;

//---------------------------------------------------------------------
// C3dModelNode

C3dModelNode::C3dModelNode()
{
    // 0041DF30. The matrix, vectors and the model pointer are left alone
    // (the loader sets them).
    m_parent = 0;
    m_texCount = 0;
    m_textures = 0;
    m_mesh = 0;
}

C3dModelNode::~C3dModelNode()
{
    // 0041DFF0
    Free();
}

void C3dModelNode::Free()
{
    // 0041E130: the texture list, the mesh and the child links (the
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
    // 0041E4E0 (the lists and maps build themselves)
    m_slotCount = 0;
    m_slots = 0;
}

C3dModelRes::~C3dModelRes()
{
    // 0041E600
    Free();
}

void C3dModelRes::Free()
{
    // 0041E7A0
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
    m_nodes.clear();

    m_roots.clear();
    m_meshes.clear();

    std::list<CBoundBox*>::iterator box;
    for (box = m_boxes.begin(); box != m_boxes.end(); ++box)
    {
        if (*box != 0)
            delete *box;
    }
    m_boxes.clear();
}

C3dModelNode* C3dModelRes::FindNode(const char* name)
{
    // 0041F750: the node called `name`, or 0
    std::list<C3dModelNode*>::iterator node;
    for (node = m_nodes.begin(); node != m_nodes.end(); ++node)
    {
        if (strcmp((*node)->m_name.c_str(), name) == 0)
            return *node;
    }
    return 0;
}

bool C3dModelRes::Load(const char* name)
{
    // 0041E990
    CFileStream file;
    file.Open(name, 0);

    char magic[5];
    file.Read(magic, 4);
    magic[4] = 0;
    if (strcmp(magic, "GRSM") != 0)
    {
        // "\xc0\xdf\xb8\xf8\xb5\xc8 \xc6\xf7\xb8\xcb\xc0\xc7 \xb8\xf0\xb5\xa8\xc6\xc4\xc0\xcf\xc0\xd3." = "bad model file format."
        ErrorBox("\xc0\xdf\xb8\xf8\xb5\xc8 \xc6\xf7\xb8\xcb\xc0\xc7 \xb8\xf0\xb5\xa8\xc6\xc4\xc0\xcf\xc0\xd3.");
        return false;
    }

    char major;
    char minor;
    file.Read(&major, 1);
    file.Read(&minor, 1);
    if (major != 1 || minor > 3)
    {
        // "\xc1\xf6\xbf\xf8\xb5\xc7\xc1\xf6 \xbe\xca\xb4\xc2 \xb9\xf6\xc1\xaf\xc0\xd4\xb4\xcf\xb4\xd9. \xb3\xbb\xbf\xeb\xb9\xb0\xc0\xcc \xb1\xfa\xc1\xae\xc0\xd6\xc0\xbb \xbc\xf6 \xc0\xd6\xbd\xc0\xb4\xcf\xb4\xd9"
        //   = "unsupported version. The contents may be damaged"
        ErrorBox("\xc1\xf6\xbf\xf8\xb5\xc7\xc1\xf6 \xbe\xca\xb4\xc2 \xb9\xf6\xc1\xaf\xc0\xd4\xb4\xcf\xb4\xd9. \xb3\xbb\xbf\xeb\xb9\xb0\xc0\xcc \xb1\xfa\xc1\xae\xc0\xd6\xc0\xbb \xbc\xf6 \xc0\xd6\xbd\xc0\xb4\xcf\xb4\xd9");
        return false;
    }

    file.Read(&m_animLen, 4);
    file.Read(&m_shadeType, 4);
    char reserved[16];
    file.Read(reserved, 16);

    // The texture names. Each texture is loaded now (flag 2); the nodes
    // pick theirs from the table by index and get them from the manager.
    int nameCount;
    file.Read(&nameCount, 4);
    std::string* names = new std::string[nameCount];
    char buf[NAME_BYTES];
    int i;
    for (i = 0; i < nameCount; i++)
    {
        file.Read(buf, NAME_BYTES);
        names[i] = std::string(buf);
        g_textures.Load(buf, 2);
    }

    std::string root;
    file.Read(buf, NAME_BYTES);
    root = std::string(buf);

    int nodeCount;
    file.Read(&nodeCount, 4);
    for (i = 0; i < nodeCount; i++)
    {
        C3dModelNode* node = new C3dModelNode;
        node->m_model = this;

        file.Read(buf, NAME_BYTES);
        node->m_name = std::string(buf);
        file.Read(buf, NAME_BYTES);
        node->m_parentName = std::string(buf);

        file.Read(&node->m_texCount, 4);
        node->m_textures = (CTexture**)operator new(node->m_texCount * sizeof(CTexture*));
        for (int t = 0; t < node->m_texCount; t++)
        {
            int index;
            file.Read(&index, 4);
            node->m_textures[t] = g_textures.Get(names[index].c_str());
        }

        file.Read(&node->m_matrix, 0x30);
        file.Read(&node->m_pos, 0xC);
        file.Read(&node->m_angle, 4);
        file.Read(&node->m_axis, 0xC);
        file.Read(&node->m_scale, 0xC);

        // The mesh.
        CMesh* mesh = new CMesh;
        node->m_mesh = mesh;

        file.Read(&mesh->m_numVertices, 4);
        mesh->m_vertices = new D3DVECTOR[mesh->m_numVertices];
        file.Read(mesh->m_vertices, mesh->m_numVertices * 0xC);

        file.Read(&mesh->m_numTexVertices, 4);
        mesh->m_texVertices = (CTexVertex*)operator new(mesh->m_numTexVertices * sizeof(CTexVertex));
        if (minor == 1)
        {
            // 1.1 stores only u and v (8 bytes); the colour is white.
            for (int v = 0; v < mesh->m_numTexVertices; v++)
            {
                float uv[2];
                file.Read(uv, 8);
                mesh->m_texVertices[v].color = 0xFFFFFFFF;
                mesh->m_texVertices[v].u = uv[0];
                mesh->m_texVertices[v].v = uv[1];
            }
        }
        else
        {
            file.Read(mesh->m_texVertices, mesh->m_numTexVertices * sizeof(CTexVertex));
        }

        file.Read(&mesh->m_numFaces, 4);
        mesh->m_faces = (CFace*)operator new(mesh->m_numFaces * sizeof(CFace));
        if (minor == 1)
        {
            // 1.1 faces are 20 bytes with no smoothing group. Only the
            // seven index words are copied; pad and twoSided are left
            // uninitialised (see CFace::operator=).
            for (int f = 0; f < mesh->m_numFaces; f++)
            {
                CFace11 record;
                file.Read(&record, 0x14);
                mesh->m_faces[f] = record;
                mesh->m_faces[f].smoothGroup = 0;
            }
        }
        else
        {
            file.Read(mesh->m_faces, mesh->m_numFaces * sizeof(CFace));
        }

        node->m_rotKeys.Load(&file);

        m_nodes.push_back(node);
        m_meshes[node->m_name] = node->m_mesh;
    }
    delete[] names;

    // The root's position keys follow the nodes.
    C3dModelNode* rootNode = FindNode(root.c_str());
    rootNode->m_posKeys.Load(&file);

    // Parent and child links by name.
    std::list<C3dModelNode*>::iterator it;
    for (it = m_nodes.begin(); it != m_nodes.end(); ++it)
    {
        C3dModelNode* node = *it;
        if (node->m_parentName.length() != 0)
        {
            C3dModelNode* parent = FindNode(node->m_parentName.c_str());
            node->m_parent = parent;
            parent->m_children.push_back(node);
        }
    }

    m_roots.push_back(std::string(root.c_str()));

    // The volume boxes. 1.0 and 1.1 have the count but no records.
    int boxCount;
    file.Read(&boxCount, 4);
    if (major == 1)
    {
        if (minor < 3)
        {
            if (minor == 2)
            {
                for (i = 0; i < boxCount; i++)
                {
                    // 1.2: size, position, rotation and no flag
                    CBoundBox* box = new CBoundBox;
                    float record[9];
                    file.Read(record, 0x24);
                    box->m_flag = 0;
                    box->m_pos = *(CVector*)&record[3];
                    box->m_rot = *(CVector*)&record[6];
                    box->m_size = *(CVector*)&record[0];
                    m_boxes.push_back(box);
                }
            }
        }
        else
        {
            for (i = 0; i < boxCount; i++)
            {
                // 1.3: the 0x28-byte box as it is. A box with flag 0 gets
                // 3 units wider in x and z (_DAT_0048339C = 3.0f).
                CBoundBox* box = new CBoundBox;
                file.Read(box, 0x28);
                if (box->m_flag == 0)
                {
                    box->m_size.x += 3.0f;
                    box->m_size.z += 3.0f;
                }
                m_boxes.push_back(box);
            }
        }
    }

    file.Close();
    m_name = name;
    return true;
}

//---------------------------------------------------------------------
// CModelMgr

CModelMgr g_models;     // 004A6198 (0041F7D0 builds it, 0041F800 is its atexit handler)

CModelMgr::CModelMgr()
{
    // 0041F810
}

CModelMgr::~CModelMgr()
{
    // 0041F8C0
    Clear();
    m_models.clear();
}

void CModelMgr::Clear()
{
    // 0041F9B0: delete every model, then empty the map (retail calls
    // erase(begin, end) at the end)
    std::map<std::string, C3dModelRes*>::iterator it;
    for (it = m_models.begin(); it != m_models.end(); ++it)
    {
        if (it->second != 0)
            delete it->second;
    }
    m_models.erase(m_models.begin(), m_models.end());
}

C3dModelRes* CModelMgr::Get(std::string name, const char* file)
{
    // 0041FA00
    std::map<std::string, C3dModelRes*>::iterator found = m_models.find(name);
    if (found != m_models.end())
        return found->second;

    C3dModelRes* model = new C3dModelRes;
    SetBasePath(g_modelDir);
    if (!model->Load(file))
    {
        delete model;
        ErrorBox("Model Not found");
        ErrorBox(name.c_str());
        return 0;
    }
    m_models[name] = model;
    return model;
}

// 0041BCE0 (folded with the other empty constructors). Defined after
// C3dModelRes::Load: retail keeps an unwind state around new CBoundBox there
// (0041F49F), so the body was not known at that point.
CBoundBox::CBoundBox()
{
}
