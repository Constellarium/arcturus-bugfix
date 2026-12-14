// rc.cpp - CRC (0042FBA0-00430A70): construction, the screen size, the
// scene calls and CRC::Flush, plus the framework calls that make and flip
// it (0042ADE0, 0042AD70, 0042AEC0). The software 2D layer and the
// immediate drawing are in crc2d.cpp.

#include "Common.h"
#include "RC.h"
#include "ResSpr.h"
#include <math.h>

// FVF of the vertex without texture coordinates (FVF_TL is in RC.h).
const DWORD FVF_FLAT = 0x44;

CD3DFramework g_framework;      // 004A6B40
int g_pointFilter;              // 004ACBFC

CRC::CRC()
{
    // The queues build themselves (0042FBA0). The size, the matrices and
    // the device are set by CreateRC.
}

CRC::~CRC()
{
    // 0042FD70 frees the vectors and empties the maps; the members do it.
}

void CRC::SetSize(int width, int height)
{
    m_width = width;
    m_height = height;
    m_centerX = width / 2;
    m_centerY = height / 2;
    m_aspect = (float)height / (float)width;
    // tan(15 * pi / 360): the constants 15.0 and 0.0087266 give a half angle
    // of 7.5 degrees, a field of view of 15 degrees both across and down;
    // the horizontal scale is then multiplied by the aspect.
    m_scaleX = (float)m_centerX / (float)tan(15.0f * 0.008726644f);
    m_projX = m_centerX;
    m_scaleY = (float)m_centerY / (float)tan(15.0f * 0.008726644f);
    m_scaleX = m_aspect * m_scaleX;
    // 0x48369C is 0.0729167 = 35 / 480
    m_projY = (int)((float)m_centerY - (float)height * 0.0729166641831f);
}

void CRC::Clear(int withColor)
{
    if (withColor)      // retail je to the z-only arm, colour arm first
        m_device->Clear(0, 0, D3DCLEAR_TARGET | D3DCLEAR_ZBUFFER, 0, 0, 0);
    else
        m_device->Clear(0, 0, D3DCLEAR_ZBUFFER, 0, 0, 0);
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
    IDirect3DDevice7* dev = m_device;

    // 1. opaque textured triangles, one DrawPrimitive each.
    dev->SetRenderState(D3DRENDERSTATE_ALPHABLENDENABLE, 0);
    DWORD filter = (g_pointFilter != 0) ? D3DTFN_POINT : D3DTFN_LINEAR;
    dev->SetTextureStageState(0, D3DTSS_MINFILTER, filter);
    dev->SetTextureStageState(0, D3DTSS_MAGFILTER, filter);

    TriMap::iterator t;
    for (t = m_opaqueTris.begin(); t != m_opaqueTris.end(); t++)
    {
        dev->SetTexture(0, t->first->m_surface);
        std::vector<CTlTriangle>& list = t->second;
        for (size_t i = 0; i < list.size(); i++)
            dev->DrawPrimitive(D3DPT_TRIANGLELIST, FVF_TL, &list[i], 3, 0);
        list.clear();
    }
    m_opaqueTris.erase(m_opaqueTris.begin(), m_opaqueTris.end());

    // 2. opaque textured strips.
    QuadMap::iterator q;
    for (q = m_quads.begin(); q != m_quads.end(); q++)
    {
        dev->SetTexture(0, q->first->m_surface);
        std::vector<CTlQuad>& list = q->second;
        for (size_t i = 0; i < list.size(); i++)
            dev->DrawPrimitive(D3DPT_TRIANGLESTRIP, FVF_TL, &list[i], 4, 0);
        list.clear();
    }
    m_quads.erase(m_quads.begin(), m_quads.end());

    // 3. additive flat triangles (source one, destination one).
    dev->SetRenderState(D3DRENDERSTATE_SRCBLEND, D3DBLEND_ONE);
    dev->SetRenderState(D3DRENDERSTATE_DESTBLEND, D3DBLEND_ONE);
    dev->SetRenderState(D3DRENDERSTATE_ALPHATESTENABLE, 0);
    dev->SetRenderState(D3DRENDERSTATE_ALPHABLENDENABLE, 1);
    dev->SetTexture(0, 0);
    for (size_t i = 0; i < m_additiveTris.size(); i++)
    {
        dev->DrawPrimitive(D3DPT_TRIANGLELIST, FVF_FLAT, m_additiveTris[i], 3, 0);
        delete m_additiveTris[i];
    }
    m_additiveTris.clear();

    // 4. alpha blended textured triangles, with the alpha test on.
    dev->SetRenderState(D3DRENDERSTATE_SRCBLEND, D3DBLEND_SRCALPHA);
    dev->SetRenderState(D3DRENDERSTATE_DESTBLEND, D3DBLEND_INVSRCALPHA);
    dev->SetRenderState(D3DRENDERSTATE_ALPHABLENDENABLE, 1);
    dev->SetRenderState(D3DRENDERSTATE_ALPHATESTENABLE, 1);
    for (t = m_blendTris.begin(); t != m_blendTris.end(); t++)
    {
        dev->SetTexture(0, t->first->m_surface);
        std::vector<CTlTriangle>& list = t->second;
        for (size_t i = 0; i < list.size(); i++)
            dev->DrawPrimitive(D3DPT_TRIANGLELIST, FVF_TL, &list[i], 3, 0);
        list.clear();
    }
    m_blendTris.erase(m_blendTris.begin(), m_blendTris.end());

    // 5. queued sprites (Z tested).
    CSprRgbaFrame* bound = 0;
    for (i = 0; i < m_sprites.size(); i++)   // build fix: VC6 keeps the earlier for-variable in scope
    {
        CQueuedSprite& s = m_sprites[i];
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
        dev->DrawPrimitive(D3DPT_TRIANGLESTRIP, FVF_TL, v, 4, 0);
        if (s.m_secondPass != 0)
        {
            dev->SetRenderState(D3DRENDERSTATE_ZFUNC, ZFUNC_EQUAL);
            dev->SetTexture(0, 0);
            dev->DrawPrimitive(D3DPT_TRIANGLESTRIP, FVF_TL, v, 4, 0);
            dev->SetRenderState(D3DRENDERSTATE_ZFUNC, ZFUNC_GREATEREQUAL);
        }
    }
    m_sprites.clear();

    // 6. alpha blended triangles without the alpha test, then the
    // queued sprites without the Z test.
    dev->SetRenderState(D3DRENDERSTATE_ALPHATESTENABLE, 0);
    for (t = m_blendTrisNoTest.begin(); t != m_blendTrisNoTest.end(); t++)
    {
        dev->SetTexture(0, t->first->m_surface);
        std::vector<CTlTriangle>& list = t->second;
        for (size_t i = 0; i < list.size(); i++)
            dev->DrawPrimitive(D3DPT_TRIANGLELIST, FVF_TL, &list[i], 3, 0);
        list.clear();
    }
    m_blendTrisNoTest.erase(m_blendTrisNoTest.begin(), m_blendTrisNoTest.end());

    for (i = 0; i < m_quadSprites.size(); i++)   // build fix: VC6 keeps the earlier for-variable in scope
    {
        CQueuedQuad& s = m_quadSprites[i];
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
        dev->DrawPrimitive(D3DPT_TRIANGLESTRIP, FVF_TL, v, 4, 0);
    }
    m_quadSprites.clear();

    // 7. queued rectangles, last, with the Z writes off.
    dev->SetRenderState(D3DRENDERSTATE_ZWRITEENABLE, 0);
    for (i = 0; i < m_rotQuads.size(); i++)   // build fix: VC6 keeps the earlier for-variable in scope
    {
        CQueuedRotQuad& r = m_rotQuads[i];
        dev->SetTexture(0, r.texture->m_surface);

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
        dev->DrawPrimitive(D3DPT_TRIANGLESTRIP, FVF_TL, v, 4, 0);
    }
    dev->SetRenderState(D3DRENDERSTATE_ZWRITEENABLE, 1);
    m_rotQuads.clear();
}

// ---------------------------------------------------------------------
// The framework calls (0042AD70 .. 0042AEC0). The rest of the framework
// object is the DirectX 7 sample's code (kind sdk).

CRC* CD3DFramework::CreateRC()
{
    CRC* rc = new CRC;
    rc->SetSize(m_dwRenderWidth, m_dwRenderHeight);
    rc->m_device = m_pd3dDevice;

    IDirectDrawClipper* clipper;
    if (FAILED(m_pDD->CreateClipper(0, &clipper, 0)))
    {
        delete rc;
        return 0;
    }
    clipper->SetHWnd(0, m_hWnd);
    m_pddsPrimary->SetClipper(clipper);
    if (clipper)                        // 0042AEA1: tested first (the SDK's SAFE_RELEASE shape)
        clipper->Release();
    return rc;
}

void CD3DFramework::DestroyRC(CRC* rc)
{
    if (rc != 0)
        delete rc;
}

HRESULT CD3DFramework::Present()
{
    if (m_pddsPrimary == 0)
        return D3DFWERR_NOTINITIALIZED;     // (retail mov eax, 0x8200000E)

    HRESULT hr;
    if (m_bIsFullscreen)                // (retail: je to the Blt, then je to the plain Flip)
    {
        if (m_bIsStereo)
            hr = m_pddsPrimary->Flip(0, DDFLIP_WAIT | DDFLIP_STEREO);
        else
            hr = m_pddsPrimary->Flip(0, DDFLIP_WAIT);
    }
    else
        hr = m_pddsPrimary->Blt(&m_rcScreenRect, m_pddsBackBuffer, 0, DDBLT_WAIT, 0);

    if (hr == DDERR_SURFACELOST)
        m_pDD->RestoreAllSurfaces();
    return hr;
}
