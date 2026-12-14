// texcache.cpp - the Korean Beta's list texture cache (0042D320-0042D95F), written from
// the Beta bytes (its Load / Get / DeleteTexture / Clear follow CTextureMgr's, with a list).

#include "Common.h"
#include <string.h>
#include "TexCache.h"
#include "TextureMgr.h"
#include "FileStream.h"
#include "window.h"

CTextureList g_textureList;         // 004B3E10

// 0042D3E0
CTexture* CTextureList::Find(std::string name)
{
    std::list<CTexEntry>::iterator it;
    for (it = m_list.begin(); it != m_list.end(); ++it)
    {
        if (it->m_name == name)
            return it->m_texture;
    }
    return 0;
}

// 0042D4B0
HRESULT CTextureList::Load(const char* name)
{
    if (Find(std::string(name)) != 0)
        return 1;

    CTexture* texture = new CTexture;
    SetBasePath(g_textureDir);
    if (texture->LoadBmp(name) == 0)
    {
        CTexEntry entry;
        m_list.push_back(entry);
        m_list.back().m_name = name;
        m_list.back().m_texture = texture;
        return 0;
    }
    ErrorBox("texture load failed");
    if (texture != 0)
    {
        texture->Release();
        delete texture;
    }
    return E_FAIL;
}

// 0042D6C0
CTexture* CTextureList::Get(const char* name)
{
    CTexture* texture = Find(std::string(name));
    if (texture != 0)
        return texture;
    if (Load(name) == 0)
        return Find(std::string(name));
    return 0;
}

// 0042D840
void CTextureList::DeleteTexture(CTexture* texture)
{
    if (texture != 0)
    {
        texture->Release();
        delete texture;
    }
}

// 0042D860
void CTextureList::Clear()
{
    std::list<CTexEntry>::iterator it;
    for (it = m_list.begin(); it != m_list.end(); ++it)
        DeleteTexture(it->m_texture);
    m_list.erase(m_list.begin(), m_list.end());
}

// 0042D8D0
void CTextureList::FlushFaces(CRC* rc, int transparent)
{
    IDirect3DDevice3* device = rc->m_device;
    std::list<CTexEntry>::iterator it;
    for (it = m_list.begin(); it != m_list.end(); ++it)
    {
        CTexture* texture = it->m_texture;
        if ((texture->m_transparent != 0 && transparent != 0) ||
            (texture->m_transparent == 0 && transparent == 0))
        {
            CQueuedFace* face = texture->m_faces;
            if (face != 0)
            {
                device->SetTexture(0, texture->m_texture);
                do
                {
                    device->DrawPrimitive(D3DPT_TRIANGLELIST, FVF_TL, face, 3, 0);
                    face = face->m_next;
                } while (face != 0);
            }
            texture->m_faces = 0;
        }
    }
}
