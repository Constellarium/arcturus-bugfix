// res_world.cpp - C3dWorldRes, the .rsw world file (00419CF0 (trial 0041C2D0)-0041AF40 (trial 0041D2F0)).

#include "Common.h"
#include "WorldRes.h"
#include "FileStream.h"
#include "window.h"

IMPLEMENT_RESOURCE(C3dWorldRes, "rsw")

void C3dWorldRes::Unload()
{
    std::list<CRswModel*>::iterator m;
    for (m = m_models.begin(); m != m_models.end(); m++)
        delete *m;
    m_models.erase(m_models.begin(), m_models.end());

    std::list<CRswActor*>::iterator a;
    for (a = m_actors.begin(); a != m_actors.end(); a++)
        delete *a;
    m_actors.erase(m_actors.begin(), m_actors.end());

    std::list<CRswEnemy*>::iterator e;
    for (e = m_enemies.begin(); e != m_enemies.end(); e++)
        delete *e;
    m_enemies.erase(m_enemies.begin(), m_enemies.end());

    std::list<CRswEmitter*>::iterator p;
    for (p = m_emitters.begin(); p != m_emitters.end(); p++)
        delete *p;
    m_emitters.erase(m_emitters.begin(), m_emitters.end());

    std::list<CRswSound*>::iterator s;
    for (s = m_sounds.begin(); s != m_sounds.end(); s++)
        delete *s;
    m_sounds.erase(m_sounds.begin(), m_sounds.end());

    // Beta: the 3D models (type 7) go before the 3D enemies (type 6).
    std::list<CRswObject*>::iterator o;
    for (o = m_3dModels.begin(); o != m_3dModels.end(); o++)
        delete *o;
    m_3dModels.erase(m_3dModels.begin(), m_3dModels.end());

    for (o = m_3dEnemies.begin(); o != m_3dEnemies.end(); o++)
        delete *o;
    m_3dEnemies.clear();                // Beta: clear() here (the inlining differs from erase)
}

// adapted from src/ArcExe ground.cpp (evidence: 0041A5C0) C3dWorldRes::Load: the Beta reads the
// CFileStream directly (no CMemFile), and its default case passes no type (Beta bytes).
bool C3dWorldRes::Load(const char* name)
{
    Unload();

    CFileStream file;
    file.Open(name, 0);

    char sig[5] = "GRSW";           // a local copy of the signature
    char magic[5];
    file.Read(magic, 4);
    magic[4] = 0;
    if (strcmp(magic, sig) != 0)
    {
        ErrorBox("Invalid Format");
        return false;
    }
    BYTE major, minor;
    file.Read(&major, 1);
    file.Read(&minor, 1);
    if (major != 1 || minor > 6)
    {
        ErrorBox("C3dWorldRes :: Unsupported Version");
        return false;
    }

    // `label` is also the scratch buffer of the header reads: for a file
    // older than minor 3 the model records below take whatever it held
    // last (the script name).
    char label[40];
    file.Read(label, 0x28);                 // skipped
    file.Read(label, 0x28);
    m_gnd = std::string(label);
    if (minor >= 4)
    {
        file.Read(label, 0x28);
        m_gat = std::string(label);
    }
    file.Read(label, 0x28);
    m_scr = std::string(label);
    if (minor >= 3)
        file.Read(&m_waterLevel, 4);

    if (minor >= 5)
    {
        file.Read(&m_lightLong, 4);
        file.Read(&m_lightLat, 4);
        file.Read(&m_diffuse, 12);
        file.Read(&m_ambient, 12);
    }
    else
    {
        m_lightLat = 45;
        m_lightLong = 45;
        m_diffuse.Set(1.0f, 1.0f, 1.0f);
        m_ambient.Set(0.3f, 0.3f, 0.3f);
    }
    CMatrix light;
    light.SetRotationX(DegToRad((float)m_lightLat));
    light.RotateY(DegToRad((float)m_lightLong));
    m_lightDir.Transform(CVector(0, 1.0f, 0), light);

    if (minor >= 6)
    {
        file.Read(&m_minX, 4);
        file.Read(&m_maxX, 4);
        file.Read(&m_minZ, 4);
        file.Read(&m_maxZ, 4);
    }
    else
    {
        m_minX = -500;
        m_maxX = 500;
        m_minZ = -500;
        m_maxZ = 500;
    }

    int count;
    file.Read(&count, 4);
    for (int n = 0; n < count; n++)
    {
        int type;
        file.Read(&type, 4);
        switch (type)
        {
        case 1:
        {
            int animType;
            float animSpeed;
            int blockType;
            if (minor >= 3)
            {
                file.Read(label, 0x28);
                file.Read(&animType, 4);
                file.Read(&animSpeed, 4);
                file.Read(&blockType, 4);
            }
            else
            {
                animType = 0;
                animSpeed = 1.0f;
                blockType = 0;
            }
            if (animSpeed > 100.0f || animSpeed <= 0)
                animSpeed = 1.0f;
            // The file's record: file name, node, position, rotation, scale.
            CRswModelRecord record;
            file.Read(&record, 0xC4);

            CRswModel* model = new CRswModel;
            strcpy(model->m_name, label);
            strcpy(model->m_file, record.m_file);
            strcpy(model->m_node, record.m_node);
            model->m_animSpeed = animSpeed;
            model->m_animType = animType;
            model->m_blockType = blockType;
            model->m_pos = record.m_pos;
            model->m_rot = record.m_rot;
            model->m_scale = record.m_scale;
            m_models.push_back(model);
            break;
        }
        case 2:
        {
            CRswActor* r = new CRswActor;
            file.Read(r, 0xD0);
            m_actors.push_back(r);
            break;
        }
        case 3:
        {
            CRswEnemy* r = new CRswEnemy;
            file.Read(r, 0xC4);
            m_enemies.push_back(r);
            break;
        }
        case 4:
        {
            CRswEmitter* r = new CRswEmitter;
            file.Read(r, 0x60);
            m_emitters.push_back(r);
            break;
        }
        case 5:
        {
            CRswSound* r = new CRswSound;
            file.Read(r, 0xB4);
            m_sounds.push_back(r);
            break;
        }
        case 6:
        {
            CRswObject* r = new CRswObject;
            file.Read(r, 0xCC);
            m_3dEnemies.push_back(r);
            break;
        }
        case 7:
        {
            CRswObject* r = new CRswObject;
            file.Read(r, 0xCC);
            m_3dModels.push_back(r);
            break;
        }
        default:
            ErrorBox("not implemented type : %d");
        }
    }
    file.Close();
    return true;
}

// 0041A040 (trial 0041C5C0) (Create calls it, so it is not inline)
C3dWorldRes::C3dWorldRes()
{
}
