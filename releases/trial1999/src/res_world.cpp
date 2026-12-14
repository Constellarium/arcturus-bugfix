// res_world.cpp - C3dWorldRes, the .rsw world file (0041C2D0-0041D2F0).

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
}

bool C3dWorldRes::Load(const char* name)
{
    Unload();

    CFileStream file;
    file.Open(name, 0);

    char magic[8];
    file.Read(magic, 4);
    magic[4] = 0;
    if (strcmp(magic, "GRSW") != 0)
    {
        ErrorBox("Invalid Format");
        return false;
    }

    BYTE major, minor;
    file.Read(&major, 1);
    file.Read(&minor, 1);
    if (major != 1 || minor >= 7)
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
    m_gnd = label;
    if (minor > 3)
    {
        file.Read(label, 0x28);
        m_gat = label;
    }
    file.Read(label, 0x28);
    m_scr = label;
    if (minor > 2)
        file.Read(&m_waterLevel, 4);

    if (minor < 5)
    {
        m_lightLat = 45;
        m_lightLong = 45;
        m_diffuse.Set(1.0f, 1.0f, 1.0f);
        m_ambient.Set(0.3f, 0.3f, 0.3f);
    }
    else
    {
        file.Read(&m_lightLong, 4);
        file.Read(&m_lightLat, 4);
        file.Read(&m_diffuse, 12);
        file.Read(&m_ambient, 12);
    }
    CMatrix light;
    light.SetRotationX((float)m_lightLat * 0.017453289f);     // 004127F0
    light.RotateY((float)m_lightLong * 0.017453289f);
    CVector up(0.0f, 1.0f, 0.0f);
    m_lightDir.Transform(up, light);

    if (minor < 6)
    {
        m_minX = -500;
        m_maxX = 500;
        m_minZ = -500;
        m_maxZ = 500;
    }
    else
    {
        file.Read(&m_minX, 4);
        file.Read(&m_maxX, 4);
        file.Read(&m_minZ, 4);
        file.Read(&m_maxZ, 4);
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
            int animType = 0;
            float animSpeed = 1.0f;
            int blockType = 0;
            if (minor >= 3)
            {
                file.Read(label, 0x28);
                file.Read(&animType, 4);
                file.Read(&animSpeed, 4);
                file.Read(&blockType, 4);
                if (animSpeed > 100.0f || animSpeed <= 0.0f)
                    animSpeed = 1.0f;
            }
            // The file's record: file name, node, position, rotation, scale.
            BYTE record[0xC4];
            file.Read(record, 0xC4);

            CRswModel* model = new CRswModel;
            memcpy(model->m_name, label, 0x28);
            memcpy(model->m_file, record, 80);
            memcpy(model->m_node, record + 0x50, 80);
            model->m_animSpeed = animSpeed;
            model->m_animType = animType;
            model->m_blockType = blockType;
            memcpy(&model->m_pos, record + 0xA0, 12);
            memcpy(&model->m_rot, record + 0xAC, 12);
            memcpy(&model->m_scale, record + 0xB8, 12);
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
            file.Read(r, 0xB0);
            m_sounds.push_back(r);
            break;
        }
        default:
            ErrorBox("not implemented type : %d");
        }
    }
    file.Close();
    return true;
}

// 0041C5C0 (Create calls it, so it is not inline)
C3dWorldRes::C3dWorldRes()
{
}
