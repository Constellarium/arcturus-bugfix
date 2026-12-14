// rc.cpp - CRC (004303B0 (trial 0042FBA0)-004310C0 (trial 00430A70)): construction, the screen size, the
// scene calls and CRC::Flush, plus the framework calls that make and flip
// it (0042B770 (trial 0042ADE0), trial 0042AD70, 0042B850 (trial 0042AEC0)). The software 2D layer and the
// immediate drawing are in crc2d.cpp.

#include "Common.h"
#include "RC.h"
#include "Math3d.h"
#include "ResSpr.h"
#include "TexCache.h"
#include <math.h>

// FVF of the vertex without texture coordinates (FVF_TL is in RC.h).
const DWORD FVF_FLAT = 0x44;

int g_pointFilter;              // 004ACBFC

CRC::CRC()
{
    // The queues build themselves (004303B0 (trial 0042FBA0)). The size, the matrices and
    // the device are set by GetRC. The Beta clears the frame counter (+0x2C) here (00430462).
    m_frameCount = 0;
}

CRC::~CRC()
{
    // 004304E0 (trial 0042FD70) frees the vectors and empties the maps; the members do it.
}

// adapted from src/ArcExe display.cpp (evidence: 00430630, the Jewel spelling of
// CRC::SetSize with the Beta's field names; no ResetClip in the Beta). The field of
// view is 15 degrees both across and down.
const float FOV_X = 15.0f;              // 00488500
const float FOV_Y = 15.0f;              // 00488504

void CRC::SetSize(int width, int height)
{
    m_width = width;
    m_height = height;
    m_centerX = width / 2;
    m_centerY = height / 2;
    m_aspect = (float)height / width;
    m_scaleX = m_centerX / tan(DegToRad(FOV_X / 2));
    {
        float halfH = (float)m_centerY;
        m_scaleY = halfH / tan(DegToRad(FOV_Y / 2));
        m_planeX = tan(DegToRad(90 - FOV_X / 2));
        m_planeY = tan(DegToRad(90 - FOV_Y / 2));
        m_scaleX *= m_aspect;
        m_planeX *= m_aspect;
        m_projX = width / 2;
        // 0048850C is 0.0729167 = 35 / 480 (the int argument, loaded once for the aspect)
        m_projY = (int)(halfH - height * 0.0729166641831f);
    }
}

// 00430710: from src/ArcExe display.cpp; Beta bytes identical (evidence: 00430710
// ?Clear@CRC@@QAEXH@Z game:jewel-sp5-o2:display.obj exact). The trial cleared through
// IDirect3DDevice7::Clear; the Beta through the device's viewport.
void CRC::Clear(int full)
{
    if (full)
        g_h.ClearViewport();
    else
        g_h.ClearZBuffer();
}

int CRC::BeginScene()
{
    return SUCCEEDED(m_device->BeginScene());
}

void CRC::EndScene()
{
    Flush();
    m_device->EndScene();
}

// The depth test of the queued sprites. The depth the queues write is
// 10 * rhw, so a nearer polygon has the larger value and the normal test
// is GREATEREQUAL (7); the second pass of a sprite uses EQUAL (3).
static const DWORD ZFUNC_EQUAL = 3;
static const DWORD ZFUNC_GREATEREQUAL = 7;

void CRC::Flush()
{
    // the opaque passes
    m_device->SetRenderState(D3DRENDERSTATE_ALPHABLENDENABLE, 0);
    if (g_pointFilter != 0)
    {
        m_device->SetTextureStageState(0, D3DTSS_MINFILTER, D3DTFN_POINT);
        m_device->SetTextureStageState(0, D3DTSS_MAGFILTER, D3DTFG_POINT);
    }
    else
    {
        m_device->SetTextureStageState(0, D3DTSS_MINFILTER, D3DTFN_LINEAR);
        m_device->SetTextureStageState(0, D3DTSS_MAGFILTER, D3DTFG_LINEAR);
    }
    g_textureList.FlushFaces(this, 0);

    FaceMap::iterator t;
    for (t = m_faces.begin(); t != m_faces.end(); t++)
    {
        m_device->SetTexture(0, t->first->m_texture);
        std::vector<CQueuedFace>& list = t->second;
        std::vector<CQueuedFace>::iterator f;
        for (f = list.begin(); f != list.end(); f++)
            m_device->DrawPrimitive(D3DPT_TRIANGLELIST, FVF_TL, f, 3, 0);
        list.erase(list.begin(), list.end());
    }
    m_faces.erase(m_faces.begin(), m_faces.end());

    // additive flat triangles (source one, destination one)
    m_device->SetRenderState(D3DRENDERSTATE_SRCBLEND, D3DBLEND_ONE);
    m_device->SetRenderState(D3DRENDERSTATE_DESTBLEND, D3DBLEND_ONE);
    m_device->SetRenderState(D3DRENDERSTATE_ALPHATESTENABLE, 0);
    m_device->SetRenderState(D3DRENDERSTATE_ALPHABLENDENABLE, 1);
    m_device->SetTexture(0, 0);
    std::vector<CFlatTriangle*>::iterator a;
    for (a = m_additiveTris.begin(); a != m_additiveTris.end(); a++)
    {
        m_device->DrawPrimitive(D3DPT_TRIANGLELIST, FVF_FLAT, *a, 3, 0);
        delete *a;
    }
    m_additiveTris.erase(m_additiveTris.begin(), m_additiveTris.end());

    // alpha blended, with the alpha test: the transparent queued faces
    m_device->SetRenderState(D3DRENDERSTATE_SRCBLEND, D3DBLEND_SRCALPHA);
    m_device->SetRenderState(D3DRENDERSTATE_DESTBLEND, D3DBLEND_INVSRCALPHA);
    m_device->SetRenderState(D3DRENDERSTATE_ALPHABLENDENABLE, 1);
    m_device->SetRenderState(D3DRENDERSTATE_ALPHATESTENABLE, 1);
    g_textureList.FlushFaces(this, 1);

    // the queued sprites (Z tested)
    CSprRgbaFrame* bound = 0;
    std::vector<CQueuedSprite>::iterator sp;
    for (sp = m_sprites.begin(); sp != m_sprites.end(); sp++)
    {
        CQueuedSprite& s = *sp;
        if (s.frame != bound)
        {
            s.frame->m_decal.Bind();
            bound = s.frame;
        }
        CTlVertex v[4];
        // the strip, written out vertex by vertex (retail; the texture
        // fractions are worked out at each use)
        v[0].x = s.left;
        v[0].y = s.top;
        v[0].z = 10.0f * s.rhwTop;
        v[0].rhw = s.rhwTop;
        v[0].color = s.color;
        v[0].u = 0.0f;
        v[0].v = 0.0f;
        v[1].x = s.right;
        v[1].y = s.top;
        v[1].z = 10.0f * s.rhwTop;
        v[1].rhw = s.rhwTop;
        v[1].color = s.color;
        v[1].u = (float)s.frame->m_width / s.frame->m_decal.m_width;
        v[1].v = 0.0f;
        v[2].x = s.left;
        v[2].y = s.bottom;
        v[2].z = 10.0f * s.rhwBottom;
        v[2].rhw = s.rhwBottom;
        v[2].color = s.color;
        v[2].u = 0.0f;
        v[2].v = (float)s.frame->m_height / s.frame->m_decal.m_height;
        v[3].x = s.right;
        v[3].y = s.bottom;
        v[3].z = 10.0f * s.rhwBottom;
        v[3].rhw = s.rhwBottom;
        v[3].color = s.color;
        v[3].u = (float)s.frame->m_width / s.frame->m_decal.m_width;
        v[3].v = (float)s.frame->m_height / s.frame->m_decal.m_height;
        m_device->DrawPrimitive(D3DPT_TRIANGLESTRIP, FVF_TL, v, 4, 0);
        if (s.m_secondPass != 0)
        {
            m_device->SetRenderState(D3DRENDERSTATE_ZFUNC, ZFUNC_EQUAL);
            m_device->SetTexture(0, 0);
            m_device->DrawPrimitive(D3DPT_TRIANGLESTRIP, FVF_TL, v, 4, 0);
            m_device->SetRenderState(D3DRENDERSTATE_ZFUNC, ZFUNC_GREATEREQUAL);
        }
    }
    m_sprites.erase(m_sprites.begin(), m_sprites.end());

    // blended textured triangles without the alpha test, then the queued sprites
    // without the Z test
    m_device->SetRenderState(D3DRENDERSTATE_ALPHATESTENABLE, 0);
    TriMap::iterator bt;
    for (bt = m_blendTris.begin(); bt != m_blendTris.end(); bt++)
    {
        m_device->SetTexture(0, bt->first->m_texture);
        std::vector<CTlTriangle>& list = bt->second;
        std::vector<CTlTriangle>::iterator tri;
        for (tri = list.begin(); tri != list.end(); tri++)
            m_device->DrawPrimitive(D3DPT_TRIANGLELIST, FVF_TL, tri, 3, 0);
        list.erase(list.begin(), list.end());
    }
    m_blendTris.erase(m_blendTris.begin(), m_blendTris.end());

    std::vector<CQueuedQuad>::iterator qs;
    for (qs = m_quadSprites.begin(); qs != m_quadSprites.end(); qs++)
    {
        CQueuedQuad& s = *qs;
        if (s.frame != bound)
        {
            s.frame->m_decal.Bind();
            bound = s.frame;
        }
        CTlVertex v[4];
        // the strip, written out vertex by vertex (retail; the texture
        // fractions are worked out at each use)
        v[0].x = s.left;
        v[0].y = s.top;
        v[0].z = 10.0f * s.rhwTop;
        v[0].rhw = s.rhwTop;
        v[0].color = s.color;
        v[0].u = 0.0f;
        v[0].v = 0.0f;
        v[1].x = s.right;
        v[1].y = s.top;
        v[1].z = 10.0f * s.rhwTop;
        v[1].rhw = s.rhwTop;
        v[1].color = s.color;
        v[1].u = (float)s.frame->m_width / s.frame->m_decal.m_width;
        v[1].v = 0.0f;
        v[2].x = s.left;
        v[2].y = s.bottom;
        v[2].z = 10.0f * s.rhwBottom;
        v[2].rhw = s.rhwBottom;
        v[2].color = s.color;
        v[2].u = 0.0f;
        v[2].v = (float)s.frame->m_height / s.frame->m_decal.m_height;
        v[3].x = s.right;
        v[3].y = s.bottom;
        v[3].z = 10.0f * s.rhwBottom;
        v[3].rhw = s.rhwBottom;
        v[3].color = s.color;
        v[3].u = (float)s.frame->m_width / s.frame->m_decal.m_width;
        v[3].v = (float)s.frame->m_height / s.frame->m_decal.m_height;
        m_device->DrawPrimitive(D3DPT_TRIANGLESTRIP, FVF_TL, v, 4, 0);
    }
    m_quadSprites.erase(m_quadSprites.begin(), m_quadSprites.end());

    // the queued rectangles, last, with the Z writes off.
    m_device->SetRenderState(D3DRENDERSTATE_ZWRITEENABLE, 0);
    std::vector<CQueuedRotQuad>::iterator rq;
    for (rq = m_rotQuads.begin(); rq != m_rotQuads.end(); rq++)
    {
        CQueuedRotQuad& r = *rq;
        m_device->SetTexture(0, r.texture->m_texture);

        CTlVertex v[4];
        if (r.angle != 0)
        {
            // Turn the rectangle about its centre.
            float radians = (float)r.angle * 0.017453289f;
            float c = (float)cos(radians);
            float s = (float)sin(radians);
            float w = r.right - r.left;
            float h = r.bottom - r.top;
            float cx = w * 0.5f + r.left;
            float cy = h * 0.5f + r.top;
            float hw = w * 0.5f;
            float hh = h * 0.5f;
            // The corners (-hw,-hh), (hw,-hh), (-hw,hh), (hw,hh): top left,
            // top right, bottom left, bottom right.
            static const int cornerX[4] = { -1, 1, -1, 1 };
            static const int cornerY[4] = { -1, -1, 1, 1 };
            for (int i = 0; i < 4; i++)
            {
                float dx = cornerX[i] * hw;
                float dy = cornerY[i] * hh;
                v[i].x = cx + dx * c - dy * s;
                v[i].y = cy + dx * s + dy * c;
            }
        }
        else
        {
            v[0].x = r.left;  v[0].y = r.top;
            v[1].x = r.right; v[1].y = r.top;
            v[2].x = r.left;  v[2].y = r.bottom;
            v[3].x = r.right; v[3].y = r.bottom;
        }
        for (int i = 0; i < 4; i++)
        {
            v[i].z = 10.0f * r.rhw;
            v[i].rhw = r.rhw;
            v[i].color = r.color;
        }
        v[0].u = 0; v[0].v = 0;
        v[1].u = 1.0f; v[1].v = 0;
        v[2].u = 0; v[2].v = 1.0f;
        v[3].u = 1.0f; v[3].v = 1.0f;
        m_device->DrawPrimitive(D3DPT_TRIANGLESTRIP, FVF_TL, v, 4, 0);
    }
    m_device->SetRenderState(D3DRENDERSTATE_ZWRITEENABLE, 1);
    m_rotQuads.erase(m_rotQuads.begin(), m_rotQuads.end());
}
