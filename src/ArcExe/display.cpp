// Display.cpp - CRC, the renderer.
//
// The frame set-up, the
// Deferred draw passes, the 2D drawing on the locked back buffer and the
// Two pixel-format renderers CRC565 / CRC555.

#include "Common.h"
#include <stdio.h>
#include <string.h>
#include <math.h>
#include "D3DUtil.h"
#include "App.h"
#include "Device.h"
#include "Setup.h"
#include "Math3d.h"
#include "DataFile.h"
#include "GameData.h"
#include "Texture.h"
#include "Sprite.h"
// The field of view of the projection, in degrees. Declared before RC.h: the
// DVD's const section holds 15, 15 before the plane triple, and
// VC6 lays the non-COMDAT consts out in declaration order.
const float FOV_X = 15.0f;              // 0063B5AC
const float FOV_Y = 15.0f;              // 0063B5B0
#include "RC.h"
#include "ActRes.h"
#include "BitmapRes.h"

// The bitmap fonts (LoadDoubleByteFont / LoadSingleByteFont).
// Zero-initialised (= {0}), so they sit in the second .bss group in
// Declaration order, then a 0x68A0 unreferenced gap, then the lock/fog
// Cluster, as in the original.
int  g_charWidths[128] = {0};           // 006BA748
#if defined(ARC_RELEASE_ROTP) || defined(ARC_FAMILY_2001)
// RotP font buffers: g_glyphs1 0x8700 bytes, g_glyphsHanja 0x182A60,
// G_glyphsArcfont 0xB9E38, g_glyphsJamo 0x75B4. They are contiguous.
// G_backBufferLocked follows the jamo buffer immediately; there is no
// Gap and no pad.
BYTE g_glyphs1[0x8700] = {0};
BYTE g_glyphsHanja[0x182A60] = {0};
BYTE g_glyphsArcfont[0xB9E38] = {0};
BYTE g_glyphsJamo[0x75B4] = {0};
#else
#if defined(ARC_RELEASE_CHINA)
// China: a 0x76FA88-byte buffer, read by LoadDoubleByteFont
// And ending at g_glyphs1.
BYTE g_glyphs2[0x76FA88] = {0};
#else
BYTE g_glyphs2[0x7389A8] = {0};         // 006BA948
#endif
BYTE g_glyphs1[0x8700] = {0};           // 00DF32F0
#if defined(ARC_RELEASE_CHINA)
// China: the gap is 0x75B4 bytes, from
// G_glyphs1 + 0x8700 up to g_backBufferLocked, and
// No code refers to it. 0x75B4 is exactly RotP's g_glyphsJamo, which
// RotP also keeps right before g_backBufferLocked.
static char s_dispGap[0x75B4] = {0};
#else
static char s_dispGap[0x68A0] = {0};    // unreferenced; ref gap before fog
#endif
#endif

// G_zBufferSort / g_fogRender are defined in d3denum.cpp so they sit in
// .data after the CDispBmp RTTI and before DDRAW.DLL.
// Externs are in Setup.h.
float g_texelOffset = 0.5f;             // 0066526C
// G_n / g_o (noSprFiltering / singleDecal) live in window.cpp .bss
// externs in Setup.h / Sprite.h.

int   g_backBufferLocked = 0;           // 00E02290
int   g_pitch = 0;                      // 00E02294
#if defined(ARC_RELEASE_E3)
// E3: internal linkage (inferred). E3 keeps a separate copy of
// Each byte-identical glyph pair (DrawGlyph{Hangul,Jamo,Hanja,1} and the
// *Inv slots, CRC565 and CRC555: 8 extra functions, 0x11C0 bytes of
// .text) where this build's link folded them (ICF). LINK 6.00 does not fold
// COMDATs whose relocations name a file-static symbol. All four pairs
// Use g_pixels and g_pitch, and no other file uses either. One static is
// Enough; the bytes do not tell which of the two it was.
// RC.h still declares the extern g_pixels: a static of the same name
// Would clash with it, and an #if in RC.h itself reorders the RTTI
// COMDATs of other files in Limited Edition and Jewel (the first lookup of
// ARC_RELEASE_E3 that early changes VC6's emission order). So the static
// Has its own name and the uses below are mapped to it.
static WORD* s_pixels = 0;
#define g_pixels s_pixels
#else
WORD* g_pixels = 0;                     // 00E02298
#endif
// China has no such gap either: g_fogMode follows g_pixels directly.
#if !defined(ARC_RELEASE_ROTP) && !defined(ARC_RELEASE_CHINA) && !defined(ARC_FAMILY_2001)
static int s_dispPad9c = 0;             // 00E0229C unreferenced 4-byte gap
#endif

// The fog settings; the save stores the six dwords
// As one block. Zero-initialised (= 0), they keep declaration
// Order so that blob stays contiguous. First-group name order splits
// G_fogMode from the other five and sits it beside g_fogStart / g_pitch
// / g_pixels (and, before the window move, g_singleDecal). LoadGame's
// Memcpy(&g_fogMode, ..., 0x18) then stomps those — with SingleDecal
// Off, the stomp writes a non-zero fog dword into g_singleDecal and the
// Next sprite draw Uploads into the never-Created g_sharedDecal (white
// UI, then AV on a null m_tmpSurface).
int   g_fogMode = 0;                    // 00E022A0, 3 from the constructor
DWORD g_fogColor = 0;                   // 00E022A4
int   g_fogA8 = 0;                      // 00E022A8, 1 from the constructor
float g_fogDensity = 0;                 // 00E022AC
float g_fogStart = 0;                   // 00E022B0
float g_fogEnd = 0;                     // 00E022B4
int   g_facesDrawn = 0;                 // 00E022B8, reset by Present
int   g_fogEnabled = 0;                 // 00E022BC


void CRC::SetFog(int on)
{
    g_fogEnabled = on;
    if (g_fogRender)
        m_device->SetRenderState(D3DRENDERSTATE_FOGENABLE, g_fogEnabled);
    if (!g_fogEnabled)
        m_38 = 0;
    m_fogDirty = 1;
}

CRC::CRC()
{
    m_frame = 0;
    g_fogMode = 3;
    g_fogColor = 0xFFFFFFFF;
    g_fogStart = 0;
    g_fogEnd = 1.0f;
    g_fogDensity = 0.33f;
    g_fogA8 = 1;
    m_fogDirty = 1;
    g_fogEnabled = 0;
    m_fogDirty = 0;
    m_38 = 0;
}

CRC::~CRC()
{
    FreeBuckets();
    std::list<WORD*>::iterator it = m_thumbRows.begin();
    while (it != m_thumbRows.end())
    {
        delete *it;
#if !defined(ARC_FAMILY_2001)
        // The 2001 family does not store NULL after the delete.
        *it = 0;
#endif
        it++;
    }
    m_thumbRows.erase(m_thumbRows.begin(), m_thumbRows.end());
}

void CRC::SetSize(int width, int height)
{
    m_width = width;
    m_height = height;
    m_halfWidth = width / 2;
    m_halfHeight = height / 2;
    m_aspect = (float)height / width;
    m_projScaleX = m_halfWidth / tan(DegToRad(FOV_X / 2));
#if defined(ARC_FAMILY_2001)
    // A parenthesised or named float
    // can leave a copy that later code reuses (the half-height from
    // the m_proj08 line is stored, then subtracted). The original SetSize keeps that spill.
    {
        float halfH = (float)m_halfHeight;
        m_proj08 = halfH / tan(DegToRad(FOV_Y / 2));
        m_projX = tan(DegToRad(90 - FOV_X / 2));
        m_projY = tan(DegToRad(90 - FOV_Y / 2));
        m_projScaleX *= m_aspect;
        m_projX *= m_aspect;
        m_centerX = width / 2;
        m_centerY = (int)(halfH - m_height / 480.0f * 35.0f);
    }
#else
    m_proj08 = m_halfHeight / tan(DegToRad(FOV_Y / 2));
    m_projX = tan(DegToRad(90 - FOV_X / 2));
    m_projY = tan(DegToRad(90 - FOV_Y / 2));
    m_projScaleX *= m_aspect;
    m_projX *= m_aspect;
    m_centerX = width / 2;
    m_centerY = (int)(height / 2 - m_height / 480.0f * 35.0f);
#endif
    ResetClip();
}

void CRC::Clear(int full)
{
    if (full)
        g_h.ClearViewport();
    else
        g_h.ClearZBuffer();
}

void CRC::Dim(float amount)
{
    g_h.ClearZBuffer();
    if (BeginScene())
    {
        RECT rc;
        rc.top = 0;
        rc.bottom = m_height - 1;
        rc.left = 0;
        rc.right = m_width - 1;
        DWORD col = (int)(255.0f * amount) << 24;
        FillRect(&rc, col, col);
        EndScene();
    }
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

void CRC::DrawCutoutFaces()
{
    if (g_m) {
        m_device->SetTextureStageState(0, D3DTSS_MINFILTER, D3DTFN_POINT);
        m_device->SetTextureStageState(0, D3DTSS_MAGFILTER, D3DTFG_POINT);
    } else {
        m_device->SetTextureStageState(0, D3DTSS_MINFILTER, D3DTFN_LINEAR);
        m_device->SetTextureStageState(0, D3DTSS_MAGFILTER, D3DTFG_LINEAR);
    }
    m_device->SetRenderState(D3DRENDERSTATE_SRCBLEND, D3DBLEND_SRCALPHA);
    m_device->SetRenderState(D3DRENDERSTATE_DESTBLEND, D3DBLEND_INVSRCALPHA);
    m_device->SetRenderState(D3DRENDERSTATE_ALPHATESTENABLE, TRUE);
    m_device->SetRenderState(D3DRENDERSTATE_ZWRITEENABLE, TRUE);
    CTexture* last = 0;
    HRESULT hr;
    std::map<CTexture*, std::vector<CCutoutTri> >::iterator it = m_cutoutTris.begin();
    while (it != m_cutoutTris.end()) {
        CTexture* tex = it->first;
        if (last != tex) {
            hr = m_device->SetTexture(0, tex->m_texture);
            last = tex;
        }
        std::vector<CCutoutTri>& tris = it->second;
        CCutoutTri* cur = tris.begin();
        while (cur != tris.end()) {
            for (int i = 0; i < 3; i++) {
                cur->v[i].specular = 0x80FFFFFF;
                cur->v[i].sz = DepthFromRhw(cur->v[i].rhw);
            }
            hr = m_device->DrawPrimitive(D3DPT_TRIANGLELIST, D3DFVF_TLVERTEX, cur, 3, 0);
            g_facesDrawn++;
            cur++;
        }
        tris.erase(tris.begin(), tris.end());
        it++;
    }
    m_cutoutTris.erase(m_cutoutTris.begin(), m_cutoutTris.end());
}


void CRC::DrawBlended()
{
    if (g_m) {
        m_device->SetTextureStageState(0, D3DTSS_MINFILTER, D3DTFN_POINT);
        m_device->SetTextureStageState(0, D3DTSS_MAGFILTER, D3DTFG_POINT);
    } else {
        m_device->SetTextureStageState(0, D3DTSS_MINFILTER, D3DTFN_LINEAR);
        m_device->SetTextureStageState(0, D3DTSS_MAGFILTER, D3DTFG_LINEAR);
    }
    m_device->SetRenderState(D3DRENDERSTATE_ALPHAREF, 1);
    m_device->SetRenderState(D3DRENDERSTATE_SRCBLEND, D3DBLEND_SRCALPHA);
    m_device->SetRenderState(D3DRENDERSTATE_DESTBLEND, D3DBLEND_INVSRCALPHA);
    m_device->SetRenderState(D3DRENDERSTATE_ZWRITEENABLE, TRUE);
    m_device->SetRenderState(D3DRENDERSTATE_ALPHATESTENABLE, FALSE);
    CTexture* last = 0;
    HRESULT hr;
    std::map<CTexture*, std::vector<CBlendTri> >::iterator it = m_blendTris.begin();
    while (it != m_blendTris.end()) {
        CTexture* tex = it->first;
        if (last != tex) {
            hr = m_device->SetTexture(0, tex->m_texture);
            last = tex;
        }
        std::vector<CBlendTri>& tris = it->second;
        CBlendTri* cur = tris.begin();
        while (cur != tris.end()) {
            for (int i = 0; i < 3; i++) {
                cur->v[i].specular = 0x80FFFFFF;
                cur->v[i].sz = DepthFromRhw(cur->v[i].rhw);
            }
            hr = m_device->DrawPrimitive(D3DPT_TRIANGLELIST, D3DFVF_TLVERTEX, cur, 3, 0);
            g_facesDrawn++;
            cur++;
        }
        tris.erase(tris.begin(), tris.end());
        it++;
    }
    m_blendTris.erase(m_blendTris.begin(), m_blendTris.end());
    m_device->SetRenderState(D3DRENDERSTATE_ALPHAREF, 0xF0);
}

void CRC::DrawTranslucentFaces()
{
    if (g_m) {
        m_device->SetTextureStageState(0, D3DTSS_MINFILTER, D3DTFN_POINT);
        m_device->SetTextureStageState(0, D3DTSS_MAGFILTER, D3DTFG_POINT);
    } else {
        m_device->SetTextureStageState(0, D3DTSS_MINFILTER, D3DTFN_LINEAR);
        m_device->SetTextureStageState(0, D3DTSS_MAGFILTER, D3DTFG_LINEAR);
    }
    m_device->SetRenderState(D3DRENDERSTATE_ALPHAREF, 1);
    m_device->SetRenderState(D3DRENDERSTATE_SRCBLEND, D3DBLEND_SRCALPHA);
    m_device->SetRenderState(D3DRENDERSTATE_DESTBLEND, D3DBLEND_INVSRCALPHA);
    m_device->SetRenderState(D3DRENDERSTATE_ZWRITEENABLE, TRUE);
    m_device->SetRenderState(D3DRENDERSTATE_ALPHATESTENABLE, TRUE);
    CTexture* last = 0;
    HRESULT hr;
    std::map<CTexture*, std::vector<CAlphaTri> >::iterator it = m_alphaTris.begin();
    while (it != m_alphaTris.end()) {
        CTexture* tex = it->first;
        if (last != tex) {
            hr = m_device->SetTexture(0, tex->m_texture);
            last = tex;
        }
        std::vector<CAlphaTri>& tris = it->second;
        CAlphaTri* cur = tris.begin();
        while (cur != tris.end()) {
            for (int i = 0; i < 3; i++) {
                cur->v[i].specular = 0x80FFFFFF;
                cur->v[i].sz = DepthFromRhw(cur->v[i].rhw);
            }
            hr = m_device->DrawPrimitive(D3DPT_TRIANGLELIST, D3DFVF_TLVERTEX, cur, 3, 0);
            g_facesDrawn++;
            cur++;
        }
        tris.erase(tris.begin(), tris.end());
        it++;
    }
    m_alphaTris.erase(m_alphaTris.begin(), m_alphaTris.end());
    m_device->SetRenderState(D3DRENDERSTATE_ALPHAREF, 0xF0);
    m_device->SetRenderState(D3DRENDERSTATE_ZFUNC, D3DCMP_LESSEQUAL);
}

void CRC::DrawWhiteModels()
{
    if (g_m) {
        m_device->SetTextureStageState(0, D3DTSS_MINFILTER, D3DTFN_POINT);
        m_device->SetTextureStageState(0, D3DTSS_MAGFILTER, D3DTFG_POINT);
    } else {
        m_device->SetTextureStageState(0, D3DTSS_MINFILTER, D3DTFN_LINEAR);
        m_device->SetTextureStageState(0, D3DTSS_MAGFILTER, D3DTFG_LINEAR);
    }
    m_device->SetRenderState(D3DRENDERSTATE_ALPHAREF, 1);
    m_device->SetRenderState(D3DRENDERSTATE_SRCBLEND, D3DBLEND_SRCALPHA);
    m_device->SetRenderState(D3DRENDERSTATE_DESTBLEND, D3DBLEND_INVSRCALPHA);
    m_device->SetRenderState(D3DRENDERSTATE_ZWRITEENABLE, TRUE);
    m_device->SetRenderState(D3DRENDERSTATE_ALPHATESTENABLE, TRUE);
    m_device->SetRenderState(D3DRENDERSTATE_ZFUNC, D3DCMP_LESS);
    IDirect3DTexture2* last = 0;
    HRESULT hr;
    std::map<IDirect3DTexture2*, std::vector<CWhiteTri> >::iterator it = m_whiteTris.begin();
    while (it != m_whiteTris.end()) {
        IDirect3DTexture2* tex = it->first;
        if (last != tex) {
            hr = m_device->SetTexture(0, tex);
            last = tex;
        }
        std::vector<CWhiteTri>& tris = it->second;
        CWhiteTri* cur = tris.begin();
        while (cur != tris.end()) {
            for (int i = 0; i < 3; i++) {
                cur->v[i].specular = 0x80FFFFFF;
                cur->v[i].sz = DepthFromRhw(cur->v[i].rhw);
            }
            hr = m_device->DrawPrimitive(D3DPT_TRIANGLELIST, D3DFVF_TLVERTEX, cur, 3, 0);
            g_facesDrawn++;
            cur++;
        }
        tris.erase(tris.begin(), tris.end());
        it++;
    }
    m_whiteTris.erase(m_whiteTris.begin(), m_whiteTris.end());
    m_device->SetRenderState(D3DRENDERSTATE_ALPHAREF, 0xF0);
    m_device->SetRenderState(D3DRENDERSTATE_ZFUNC, D3DCMP_LESSEQUAL);
}

// One entry of the depth-sorted effect pass: the texture and the queued
// Triangle. Its constructor takes both by value (the out-of-line copy is
// Folded with CScreenPoint's).
struct CSortedTri
{
    CTexture* tex;
    CMeshTri* tri;
    CSortedTri(CTexture* t, CMeshTri* r) { tex = t; tri = r; }
};

// The particle pass sorts its own entry type: the original has a seventh
// multimap<float,...> here (its constructor and tree insert are
// separate copies from the effect pass's).
struct CSortedParticle
{
    CTexture* tex;
    CParticleTri* tri;
    CSortedParticle(CTexture* t, CParticleTri* r) { tex = t; tri = r; }
};

void CRC::DrawSortedEffects()
{
    if (g_m) {
        m_device->SetTextureStageState(0, D3DTSS_MINFILTER, D3DTFN_POINT);
        m_device->SetTextureStageState(0, D3DTSS_MAGFILTER, D3DTFG_POINT);
    } else {
        m_device->SetTextureStageState(0, D3DTSS_MINFILTER, D3DTFN_LINEAR);
        m_device->SetTextureStageState(0, D3DTSS_MAGFILTER, D3DTFG_LINEAR);
    }
    m_device->SetRenderState(D3DRENDERSTATE_ALPHAREF, 1);
    m_device->SetRenderState(D3DRENDERSTATE_SRCBLEND, D3DBLEND_SRCALPHA);
    m_device->SetRenderState(D3DRENDERSTATE_DESTBLEND, D3DBLEND_INVSRCALPHA);
    m_device->SetRenderState(D3DRENDERSTATE_ZWRITEENABLE, TRUE);
    m_device->SetRenderState(D3DRENDERSTATE_ALPHATESTENABLE, TRUE);
    m_device->SetRenderState(D3DRENDERSTATE_ZFUNC, D3DCMP_ALWAYS);
    m_device->SetRenderState(D3DRENDERSTATE_ZENABLE, g_zBufferEnabled);
    std::multimap<float, CSortedTri > ord;
    std::map<CTexture*, std::vector<CEffectTri> >::iterator it = m_effectTris.begin();
    while (it != m_effectTris.end()) {
        std::vector<CEffectTri>& tris = it->second;
        CEffectTri* cur = tris.begin();
        while (cur != tris.end()) {
            ord.insert(std::pair<float, CSortedTri >(cur->v[0].rhw, CSortedTri(it->first, cur)));
            cur++;
        }
        it++;
    }
    CTexture* last = 0;
    HRESULT hr;
    std::multimap<float, CSortedTri >::iterator sit = ord.begin();
    while (sit != ord.end()) {
        CTexture* tex = (*sit).second.tex;
        if (last != tex) {
            hr = m_device->SetTexture(0, tex->m_texture);
            last = tex;
        }
        CMeshTri* t = (*sit).second.tri;
        for (int idx = 0; idx < 3; idx++) {
            t->v[idx].specular = 0x80FFFFFF;
            t->v[idx].sz = DepthFromRhw(t->v[idx].rhw);
        }
        hr = m_device->DrawPrimitive(D3DPT_TRIANGLELIST, D3DFVF_TLVERTEX, t, 3, 0);
        g_facesDrawn++;
        sit++;
    }
    m_effectTris.erase(m_effectTris.begin(), m_effectTris.end());
    m_device->SetRenderState(D3DRENDERSTATE_ALPHAREF, 0xF0);
    m_device->SetRenderState(D3DRENDERSTATE_ZFUNC, D3DCMP_LESSEQUAL);
}

void CRC::DrawSortedParticles()
{
    if (g_m) {
        m_device->SetTextureStageState(0, D3DTSS_MINFILTER, D3DTFN_POINT);
        m_device->SetTextureStageState(0, D3DTSS_MAGFILTER, D3DTFG_POINT);
    } else {
        m_device->SetTextureStageState(0, D3DTSS_MINFILTER, D3DTFN_LINEAR);
        m_device->SetTextureStageState(0, D3DTSS_MAGFILTER, D3DTFG_LINEAR);
    }
    m_device->SetRenderState(D3DRENDERSTATE_ALPHAREF, 1);
    m_device->SetRenderState(D3DRENDERSTATE_SRCBLEND, D3DBLEND_SRCALPHA);
    m_device->SetRenderState(D3DRENDERSTATE_DESTBLEND, D3DBLEND_INVSRCALPHA);
    m_device->SetRenderState(D3DRENDERSTATE_ZWRITEENABLE, TRUE);
    m_device->SetRenderState(D3DRENDERSTATE_ALPHATESTENABLE, TRUE);
    m_device->SetRenderState(D3DRENDERSTATE_ZFUNC, D3DCMP_LESSEQUAL);
    std::multimap<float, CSortedParticle > ord;
    std::map<CTexture*, std::vector<CParticleTri> >::iterator it = m_particleTris.begin();
    while (it != m_particleTris.end()) {
        std::vector<CParticleTri>& tris = it->second;
        CParticleTri* cur = tris.begin();
        while (cur != tris.end()) {
            ord.insert(std::pair<float, CSortedParticle >(cur->v[0].rhw, CSortedParticle(it->first, cur)));
            cur++;
        }
        it++;
    }
    CTexture* last = 0;
    HRESULT hr;
    std::multimap<float, CSortedParticle >::iterator sit = ord.begin();
    while (sit != ord.end()) {
        CTexture* tex = (*sit).second.tex;
        if (last != tex) {
            hr = m_device->SetTexture(0, tex->m_texture);
            last = tex;
        }
        CParticleTri* t = (*sit).second.tri;
        for (int idx = 0; idx < 3; idx++) {
            t->v[idx].specular = 0x80FFFFFF;
            t->v[idx].sz = DepthFromRhw(t->v[idx].rhw);
        }
        hr = m_device->DrawPrimitive(D3DPT_TRIANGLELIST, D3DFVF_TLVERTEX, t, 3, 0);
        g_facesDrawn++;
        sit++;
    }
    m_particleTris.erase(m_particleTris.begin(), m_particleTris.end());
    m_device->SetRenderState(D3DRENDERSTATE_ALPHAREF, 0xF0);
}

void CRC::DrawHighlights()
{
    CTexture* last;
    HRESULT hr;
    if (g_m) {
        m_device->SetTextureStageState(0, D3DTSS_MINFILTER, D3DTFN_POINT);
        m_device->SetTextureStageState(0, D3DTSS_MAGFILTER, D3DTFG_POINT);
    } else {
        m_device->SetTextureStageState(0, D3DTSS_MINFILTER, D3DTFN_LINEAR);
        m_device->SetTextureStageState(0, D3DTSS_MAGFILTER, D3DTFG_LINEAR);
    }
    m_device->SetRenderState(D3DRENDERSTATE_ALPHAREF, 1);
    m_device->SetRenderState(D3DRENDERSTATE_SRCBLEND, D3DBLEND_ONE);
    m_device->SetRenderState(D3DRENDERSTATE_DESTBLEND, D3DBLEND_ONE);
    m_device->SetRenderState(D3DRENDERSTATE_ALPHATESTENABLE, FALSE);
    m_device->SetRenderState(D3DRENDERSTATE_ZWRITEENABLE, TRUE);
    m_device->SetRenderState(D3DRENDERSTATE_ZFUNC, D3DCMP_EQUAL);
    hr = m_device->SetTexture(0, NULL);
    CFlatTri** fp = m_flatTris.begin();
    while (fp != m_flatTris.end()) {
        CFlatTri* f = *fp;
        f->v[0].sz = DepthFromRhw(f->v[0].rhw);
        f->v[1].sz = DepthFromRhw(f->v[1].rhw);
        f->v[2].sz = DepthFromRhw(f->v[2].rhw);
        hr = m_device->DrawPrimitive(D3DPT_TRIANGLELIST, D3DFVF_XYZRHW | D3DFVF_DIFFUSE | D3DFVF_SPECULAR, f, 3, 0);
        g_facesDrawn++;
        delete f;
        f = NULL;
        fp++;
    }
    m_flatTris.erase(m_flatTris.begin(), m_flatTris.end());
    last = 0;
    std::map<CTexture*, std::vector<CBlendTri> >::iterator it = m_highlightTris.begin();
    while (it != m_highlightTris.end()) {
        CTexture* tex = it->first;
        if (last != tex) {
            hr = m_device->SetTexture(0, tex->m_texture);
            last = tex;
        }
        std::vector<CBlendTri>& tris = it->second;
        CBlendTri* cur = tris.begin();
        while (cur != tris.end()) {
            for (int i = 0; i < 3; i++) {
                cur->v[i].specular = 0x80FFFFFF;
                cur->v[i].sz = DepthFromRhw(cur->v[i].rhw);
            }
            hr = m_device->DrawPrimitive(D3DPT_TRIANGLELIST, D3DFVF_TLVERTEX, cur, 3, 0);
            g_facesDrawn++;
            cur++;
        }
        tris.erase(tris.begin(), tris.end());
        it++;
    }
    m_highlightTris.erase(m_highlightTris.begin(), m_highlightTris.end());
    m_device->SetRenderState(D3DRENDERSTATE_ALPHAREF, 0xF0);
    m_device->SetRenderState(D3DRENDERSTATE_SRCBLEND, D3DBLEND_SRCALPHA);
    m_device->SetRenderState(D3DRENDERSTATE_DESTBLEND, D3DBLEND_INVSRCALPHA);
    m_device->SetRenderState(D3DRENDERSTATE_ZFUNC, D3DCMP_LESSEQUAL);
}

// The depth-written sprite pass (2D actors standing in the 3D
// Field). Each piece is a two-triangle strip whose top edge takes the
// Head depth and bottom edge the feet depth. With z-buffer sorting on,
// The pieces are drawn back to front through a multimap keyed on rhw.
// A tinted piece uses its alpha as ALPHAREF; the sorted path then lays
// The flat colour over it with ZFUNC EQUAL, the unsorted path draws it
// Once with COLOROP SELECTARG2 (diffuse only).
void CRC::DrawDepthSprites()
{
    HRESULT hr;
    if (g_n) {
        m_device->SetTextureStageState(0, D3DTSS_MINFILTER, D3DTFN_POINT);
        m_device->SetTextureStageState(0, D3DTSS_MAGFILTER, D3DTFG_POINT);
    } else {
        m_device->SetTextureStageState(0, D3DTSS_MINFILTER, D3DTFN_LINEAR);
        m_device->SetTextureStageState(0, D3DTSS_MAGFILTER, D3DTFG_LINEAR);
    }
    m_device->SetRenderState(D3DRENDERSTATE_SRCBLEND, D3DBLEND_SRCALPHA);
    m_device->SetRenderState(D3DRENDERSTATE_DESTBLEND, D3DBLEND_INVSRCALPHA);
    m_device->SetRenderState(D3DRENDERSTATE_ALPHATESTENABLE, TRUE);
    m_device->SetRenderState(D3DRENDERSTATE_ZWRITEENABLE, TRUE);
    if (g_zBufferSort) {
        CSprFrame* last = 0;
        std::multimap<float, CDepthSprite*> sorted;
        CDepthSprite* cur = m_depthSprites.begin();
        while (cur != m_depthSprites.end()) {
            CDepthSprite& d = *cur;
            sorted.insert(std::pair<float, CDepthSprite*>(d.rhw, &d));
            cur++;
        }
        std::multimap<float, CDepthSprite*>::iterator node = sorted.begin();
        while (node != sorted.end()) {
            CDepthSprite* s = (*node).second;
            if (g_o) {
                g_sharedDecal.Upload(s->frame->m_width, s->frame->m_height, s->frame->m_pixels, -1);
                g_sharedDecal.Bind();
            } else if (last != s->frame) {
                s->frame->m_decal.Bind();
                last = s->frame;
            }
            CScreenVertex vtx[4];
            if (s->rotation) {
                float c = cos(DegToRad(s->rotation));
                float sn = sin(DegToRad(s->rotation));
                float w = s->right - s->left;
                float h = s->bottom - s->top;
                float x = w / 2 + s->left;
                float y = h / 2 + s->top;
                float x1 = -w / 2;
                float y1 = -h / 2;
                float x2 = w / 2;
                float y2 = h / 2;
                vtx[0].sx = x1 * c - y1 * sn + x;
                vtx[0].sy = x1 * sn + y1 * c + y;
                vtx[1].sx = x2 * c - y1 * sn + x;
                vtx[1].sy = x2 * sn + y1 * c + y;
                vtx[2].sx = x1 * c - y2 * sn + x;
                vtx[2].sy = x1 * sn + y2 * c + y;
                vtx[3].sx = x2 * c - y2 * sn + x;
                vtx[3].sy = x2 * sn + y2 * c + y;
            } else {
                vtx[0].sx = s->left;
                vtx[0].sy = s->top;
                vtx[1].sx = s->right;
                vtx[1].sy = s->top;
                vtx[2].sx = s->left;
                vtx[2].sy = s->bottom;
                vtx[3].sx = s->right;
                vtx[3].sy = s->bottom;
            }
            for (int i = 0; i < 4; i++)
                vtx[i].specular = 0x80FFFFFF;
            vtx[0].sz = DepthFromRhw(s->rhwHead);
            vtx[0].rhw = s->rhwHead;
            vtx[0].color = s->colour;
            vtx[1].sz = DepthFromRhw(s->rhwHead);
            vtx[1].rhw = s->rhwHead;
            vtx[1].color = s->colour;
            vtx[2].sz = DepthFromRhw(s->rhw);
            vtx[2].rhw = s->rhw;
            vtx[2].color = s->colour;
            vtx[3].sz = DepthFromRhw(s->rhw);
            vtx[3].rhw = s->rhw;
            vtx[3].color = s->colour;
            if (g_o) {
                vtx[0].tu = 0;
                vtx[0].tv = 0;
                vtx[1].tu = (float)s->frame->GetWidth() / g_sharedDecal.m_width;
                vtx[1].tv = 0;
                vtx[2].tu = 0;
                vtx[2].tv = (float)s->frame->GetHeight() / g_sharedDecal.m_height;
                vtx[3].tu = (float)s->frame->GetWidth() / g_sharedDecal.m_width;
                vtx[3].tv = (float)s->frame->GetHeight() / g_sharedDecal.m_height;
            } else {
                vtx[0].tu = 0;
                vtx[0].tv = 0;
                vtx[1].tu = (float)s->frame->GetWidth() / s->frame->m_decal.m_width;
                vtx[1].tv = 0;
                vtx[2].tu = 0;
                vtx[2].tv = (float)s->frame->GetHeight() / s->frame->m_decal.m_height;
                vtx[3].tu = (float)s->frame->GetWidth() / s->frame->m_decal.m_width;
                vtx[3].tv = (float)s->frame->GetHeight() / s->frame->m_decal.m_height;
            }
            if (s->tinted) {
                BYTE alpha = (BYTE)(s->colour >> 24);
                m_device->SetRenderState(D3DRENDERSTATE_ALPHAREF, alpha);
                hr = m_device->DrawPrimitive(D3DPT_TRIANGLESTRIP, D3DFVF_TLVERTEX, vtx, 4, 0);
                g_facesDrawn++;
                m_device->SetRenderState(D3DRENDERSTATE_ZFUNC, D3DCMP_EQUAL);
                hr = m_device->SetTexture(0, NULL);
                last = 0;
                hr = m_device->DrawPrimitive(D3DPT_TRIANGLESTRIP, D3DFVF_TLVERTEX, vtx, 4, 0);
                g_facesDrawn++;
                m_device->SetRenderState(D3DRENDERSTATE_ALPHAREF, 0xF0);
                m_device->SetRenderState(D3DRENDERSTATE_ZFUNC, D3DCMP_LESSEQUAL);
            } else {
                hr = m_device->DrawPrimitive(D3DPT_TRIANGLESTRIP, D3DFVF_TLVERTEX, vtx, 4, 0);
                g_facesDrawn++;
            }
            node++;
        }
    } else {
        CSprFrame* last = 0;
        CDepthSprite* cur = m_depthSprites.begin();
        while (cur != m_depthSprites.end()) {
            CDepthSprite* s = cur;
            if (g_o) {
                g_sharedDecal.Upload(s->frame->m_width, s->frame->m_height, s->frame->m_pixels, -1);
                g_sharedDecal.Bind();
            } else if (last != s->frame) {
                s->frame->m_decal.Bind();
                last = s->frame;
            }
            CScreenVertex vtx[4];
            if (s->rotation) {
                float c = cos(DegToRad(s->rotation));
                float sn = sin(DegToRad(s->rotation));
                float w = s->right - s->left;
                float h = s->bottom - s->top;
                float x = w / 2 + s->left;
                float y = h / 2 + s->top;
                float x1 = -w / 2;
                float y1 = -h / 2;
                float x2 = w / 2;
                float y2 = h / 2;
                vtx[0].sx = x1 * c - y1 * sn + x;
                vtx[0].sy = x1 * sn + y1 * c + y;
                vtx[1].sx = x2 * c - y1 * sn + x;
                vtx[1].sy = x2 * sn + y1 * c + y;
                vtx[2].sx = x1 * c - y2 * sn + x;
                vtx[2].sy = x1 * sn + y2 * c + y;
                vtx[3].sx = x2 * c - y2 * sn + x;
                vtx[3].sy = x2 * sn + y2 * c + y;
            } else {
                vtx[0].sx = s->left;
                vtx[0].sy = s->top;
                vtx[1].sx = s->right;
                vtx[1].sy = s->top;
                vtx[2].sx = s->left;
                vtx[2].sy = s->bottom;
                vtx[3].sx = s->right;
                vtx[3].sy = s->bottom;
            }
            for (int i = 0; i < 4; i++)
                vtx[i].specular = 0x80FFFFFF;
            vtx[0].sz = DepthFromRhw(s->rhwHead);
            vtx[0].rhw = s->rhwHead;
            vtx[0].color = s->colour;
            vtx[1].sz = DepthFromRhw(s->rhwHead);
            vtx[1].rhw = s->rhwHead;
            vtx[1].color = s->colour;
            vtx[2].sz = DepthFromRhw(s->rhw);
            vtx[2].rhw = s->rhw;
            vtx[2].color = s->colour;
            vtx[3].sz = DepthFromRhw(s->rhw);
            vtx[3].rhw = s->rhw;
            vtx[3].color = s->colour;
            if (g_o) {
                vtx[0].tu = 0;
                vtx[0].tv = 0;
                vtx[1].tu = (float)s->frame->GetWidth() / g_sharedDecal.m_width;
                vtx[1].tv = 0;
                vtx[2].tu = 0;
                vtx[2].tv = (float)s->frame->GetHeight() / g_sharedDecal.m_height;
                vtx[3].tu = (float)s->frame->GetWidth() / g_sharedDecal.m_width;
                vtx[3].tv = (float)s->frame->GetHeight() / g_sharedDecal.m_height;
            } else {
                vtx[0].tu = 0;
                vtx[0].tv = 0;
                vtx[1].tu = (float)s->frame->GetWidth() / s->frame->m_decal.m_width;
                vtx[1].tv = 0;
                vtx[2].tu = 0;
                vtx[2].tv = (float)s->frame->GetHeight() / s->frame->m_decal.m_height;
                vtx[3].tu = (float)s->frame->GetWidth() / s->frame->m_decal.m_width;
                vtx[3].tv = (float)s->frame->GetHeight() / s->frame->m_decal.m_height;
            }
            if (s->tinted) {
                BYTE alpha = (BYTE)(s->colour >> 24);
                m_device->SetRenderState(D3DRENDERSTATE_ALPHAREF, alpha);
                m_device->SetTextureStageState(0, D3DTSS_COLOROP, D3DTOP_SELECTARG2);
                hr = m_device->DrawPrimitive(D3DPT_TRIANGLESTRIP, D3DFVF_TLVERTEX, vtx, 4, 0);
                m_device->SetTextureStageState(0, D3DTSS_COLOROP, D3DTOP_MODULATE);
                g_facesDrawn++;
                m_device->SetRenderState(D3DRENDERSTATE_ALPHAREF, 0xF0);
                m_device->SetRenderState(D3DRENDERSTATE_ZFUNC, D3DCMP_LESSEQUAL);
            } else {
                hr = m_device->DrawPrimitive(D3DPT_TRIANGLESTRIP, D3DFVF_TLVERTEX, vtx, 4, 0);
                g_facesDrawn++;
            }
            cur++;
        }
    }
    m_depthSprites.erase(m_depthSprites.begin(), m_depthSprites.end());
}


// Despite the name, the ground shadow pass (m_shadows). Plain
// Alpha blending with no alpha test and no z writes, back to front when
// Z-buffer sorting is on.
void CRC::DrawShadows()
{
    HRESULT hr;
    if (g_m) {
        m_device->SetTextureStageState(0, D3DTSS_MINFILTER, D3DTFN_POINT);
        m_device->SetTextureStageState(0, D3DTSS_MAGFILTER, D3DTFG_POINT);
    } else {
        m_device->SetTextureStageState(0, D3DTSS_MINFILTER, D3DTFN_LINEAR);
        m_device->SetTextureStageState(0, D3DTSS_MAGFILTER, D3DTFG_LINEAR);
    }
    m_device->SetRenderState(D3DRENDERSTATE_ALPHAREF, 1);
    m_device->SetRenderState(D3DRENDERSTATE_SRCBLEND, D3DBLEND_SRCALPHA);
    m_device->SetRenderState(D3DRENDERSTATE_DESTBLEND, D3DBLEND_INVSRCALPHA);
    m_device->SetRenderState(D3DRENDERSTATE_ALPHATESTENABLE, FALSE);
    m_device->SetRenderState(D3DRENDERSTATE_ZWRITEENABLE, FALSE);
    if (g_zBufferSort) {
        CSprFrame* last = 0;
        std::multimap<float, CShadowPiece*> depth;
        CShadowPiece* sp = m_shadows.begin();
        while (sp != m_shadows.end()) {
            CShadowPiece& d = *sp;
            depth.insert(std::pair<float, CShadowPiece*>(d.rhwBottom, &d));
            sp++;
        }
        std::multimap<float, CShadowPiece*>::iterator it = depth.begin();
        while (it != depth.end()) {
            CShadowPiece* s = (*it).second;
            if (g_o) {
                g_sharedDecal.Upload(s->frame->m_width, s->frame->m_height, s->frame->m_pixels, -1);
                g_sharedDecal.Bind();
            } else if (last != s->frame) {
                s->frame->m_decal.Bind();
                last = s->frame;
            }
            CScreenVertex vtx[4];
            if (g_o) {
                vtx[0].sx = s->left;
                vtx[0].sy = s->top;
                vtx[0].sz = DepthFromRhw(s->rhwTop);
                vtx[0].rhw = s->rhwTop;
                vtx[0].tu = 0;
                vtx[0].tv = 0;
                vtx[0].color = s->colour;
                vtx[1].sx = s->right;
                vtx[1].sy = s->top;
                vtx[1].sz = DepthFromRhw(s->rhwTop);
                vtx[1].rhw = s->rhwTop;
                vtx[1].tu = (float)s->frame->GetWidth() / g_sharedDecal.m_width;
                vtx[1].tv = 0;
                vtx[1].color = s->colour;
                vtx[2].sx = s->left;
                vtx[2].sy = s->bottom;
                vtx[2].sz = DepthFromRhw(s->rhwBottom);
                vtx[2].rhw = s->rhwBottom;
                vtx[2].tu = 0;
                vtx[2].tv = (float)s->frame->GetHeight() / g_sharedDecal.m_height;
                vtx[2].color = s->colour;
                vtx[3].sx = s->right;
                vtx[3].sy = s->bottom;
                vtx[3].sz = DepthFromRhw(s->rhwBottom);
                vtx[3].rhw = s->rhwBottom;
                vtx[3].tu = (float)s->frame->GetWidth() / g_sharedDecal.m_width;
                vtx[3].tv = (float)s->frame->GetHeight() / g_sharedDecal.m_height;
                vtx[3].color = s->colour;
            } else {
                vtx[0].sx = s->left;
                vtx[0].sy = s->top;
                vtx[0].sz = DepthFromRhw(s->rhwTop);
                vtx[0].rhw = s->rhwTop;
                vtx[0].tu = 0;
                vtx[0].tv = 0;
                vtx[0].color = s->colour;
                vtx[1].sx = s->right;
                vtx[1].sy = s->top;
                vtx[1].sz = DepthFromRhw(s->rhwTop);
                vtx[1].rhw = s->rhwTop;
                vtx[1].tu = (float)s->frame->GetWidth() / s->frame->m_decal.m_width;
                vtx[1].tv = 0;
                vtx[1].color = s->colour;
                vtx[2].sx = s->left;
                vtx[2].sy = s->bottom;
                vtx[2].sz = DepthFromRhw(s->rhwBottom);
                vtx[2].rhw = s->rhwBottom;
                vtx[2].tu = 0;
                vtx[2].tv = (float)s->frame->GetHeight() / s->frame->m_decal.m_height;
                vtx[2].color = s->colour;
                vtx[3].sx = s->right;
                vtx[3].sy = s->bottom;
                vtx[3].sz = DepthFromRhw(s->rhwBottom);
                vtx[3].rhw = s->rhwBottom;
                vtx[3].tu = (float)s->frame->GetWidth() / s->frame->m_decal.m_width;
                vtx[3].tv = (float)s->frame->GetHeight() / s->frame->m_decal.m_height;
                vtx[3].color = s->colour;
            }
            for (int i = 0; i < 4; i++)
                vtx[i].specular = 0x80FFFFFF;
            hr = m_device->DrawPrimitive(D3DPT_TRIANGLESTRIP, D3DFVF_TLVERTEX, vtx, 4, 0);
            g_facesDrawn++;
            it++;
        }
    } else {
        CSprFrame* last = 0;
        CShadowPiece* sp = m_shadows.begin();
        while (sp != m_shadows.end()) {
            CShadowPiece* s = sp;
            if (g_o) {
                g_sharedDecal.Upload(s->frame->m_width, s->frame->m_height, s->frame->m_pixels, -1);
                g_sharedDecal.Bind();
            } else if (last != s->frame) {
                s->frame->m_decal.Bind();
                last = s->frame;
            }
            CScreenVertex vtx[4];
            if (g_o) {
                vtx[0].sx = s->left;
                vtx[0].sy = s->top;
                vtx[0].sz = DepthFromRhw(s->rhwTop);
                vtx[0].rhw = s->rhwTop;
                vtx[0].tu = 0;
                vtx[0].tv = 0;
                vtx[0].color = s->colour;
                vtx[1].sx = s->right;
                vtx[1].sy = s->top;
                vtx[1].sz = DepthFromRhw(s->rhwTop);
                vtx[1].rhw = s->rhwTop;
                vtx[1].tu = (float)s->frame->GetWidth() / g_sharedDecal.m_width;
                vtx[1].tv = 0;
                vtx[1].color = s->colour;
                vtx[2].sx = s->left;
                vtx[2].sy = s->bottom;
                vtx[2].sz = DepthFromRhw(s->rhwBottom);
                vtx[2].rhw = s->rhwBottom;
                vtx[2].tu = 0;
                vtx[2].tv = (float)s->frame->GetHeight() / g_sharedDecal.m_height;
                vtx[2].color = s->colour;
                vtx[3].sx = s->right;
                vtx[3].sy = s->bottom;
                vtx[3].sz = DepthFromRhw(s->rhwBottom);
                vtx[3].rhw = s->rhwBottom;
                vtx[3].tu = (float)s->frame->GetWidth() / g_sharedDecal.m_width;
                vtx[3].tv = (float)s->frame->GetHeight() / g_sharedDecal.m_height;
                vtx[3].color = s->colour;
            } else {
                vtx[0].sx = s->left;
                vtx[0].sy = s->top;
                vtx[0].sz = DepthFromRhw(s->rhwTop);
                vtx[0].rhw = s->rhwTop;
                vtx[0].tu = 0;
                vtx[0].tv = 0;
                vtx[0].color = s->colour;
                vtx[1].sx = s->right;
                vtx[1].sy = s->top;
                vtx[1].sz = DepthFromRhw(s->rhwTop);
                vtx[1].rhw = s->rhwTop;
                vtx[1].tu = (float)s->frame->GetWidth() / s->frame->m_decal.m_width;
                vtx[1].tv = 0;
                vtx[1].color = s->colour;
                vtx[2].sx = s->left;
                vtx[2].sy = s->bottom;
                vtx[2].sz = DepthFromRhw(s->rhwBottom);
                vtx[2].rhw = s->rhwBottom;
                vtx[2].tu = 0;
                vtx[2].tv = (float)s->frame->GetHeight() / s->frame->m_decal.m_height;
                vtx[2].color = s->colour;
                vtx[3].sx = s->right;
                vtx[3].sy = s->bottom;
                vtx[3].sz = DepthFromRhw(s->rhwBottom);
                vtx[3].rhw = s->rhwBottom;
                vtx[3].tu = (float)s->frame->GetWidth() / s->frame->m_decal.m_width;
                vtx[3].tv = (float)s->frame->GetHeight() / s->frame->m_decal.m_height;
                vtx[3].color = s->colour;
            }
            for (int i = 0; i < 4; i++)
                vtx[i].specular = 0x80FFFFFF;
            hr = m_device->DrawPrimitive(D3DPT_TRIANGLESTRIP, D3DFVF_TLVERTEX, vtx, 4, 0);
            g_facesDrawn++;
            sp++;
        }
    }
    m_shadows.erase(m_shadows.begin(), m_shadows.end());
    m_device->SetRenderState(D3DRENDERSTATE_ALPHAREF, 0xF0);
}


// The rotated textured quads (particles), whole texture per
// Quad, alpha blended without alpha test or z writes.
void CRC::DrawRotatedQuads()
{
    HRESULT hr;
    if (g_m) {
        m_device->SetTextureStageState(0, D3DTSS_MINFILTER, D3DTFN_POINT);
        m_device->SetTextureStageState(0, D3DTSS_MAGFILTER, D3DTFG_POINT);
    } else {
        m_device->SetTextureStageState(0, D3DTSS_MINFILTER, D3DTFN_LINEAR);
        m_device->SetTextureStageState(0, D3DTSS_MAGFILTER, D3DTFG_LINEAR);
    }
    m_device->SetRenderState(D3DRENDERSTATE_ALPHAREF, 1);
    m_device->SetRenderState(D3DRENDERSTATE_SRCBLEND, D3DBLEND_SRCALPHA);
    m_device->SetRenderState(D3DRENDERSTATE_DESTBLEND, D3DBLEND_INVSRCALPHA);
    m_device->SetRenderState(D3DRENDERSTATE_ALPHATESTENABLE, FALSE);
    m_device->SetRenderState(D3DRENDERSTATE_ZWRITEENABLE, FALSE);
    if (g_zBufferSort) {
        std::multimap<float, CTexQuad*> byDepth;
        CTexQuad* cur = m_texQuads.begin();
        while (cur != m_texQuads.end()) {
            CTexQuad& d = *cur;
            byDepth.insert(std::pair<float, CTexQuad*>(d.rhw, &d));
            cur++;
        }
        CTexture* last = 0;
        std::multimap<float, CTexQuad*>::iterator it = byDepth.begin();
        while (it != byDepth.end()) {
            CTexQuad* s = (*it).second;
            if (last != s->tex) {
                hr = m_device->SetTexture(0, s->tex->m_texture);
                last = s->tex;
            }
            CScreenVertex vtx[4];
            if (s->rotation) {
                float c = cos(DegToRad(s->rotation));
                float sn = sin(DegToRad(s->rotation));
                float w = s->right - s->left;
                float h = s->bottom - s->top;
                float x = w / 2 + s->left;
                float y = h / 2 + s->top;
                float x1 = -w / 2;
                float y1 = -h / 2;
                float x2 = w / 2;
                float y2 = h / 2;
                vtx[0].sx = x1 * c - y1 * sn + x;
                vtx[0].sy = x1 * sn + y1 * c + y;
                vtx[1].sx = x2 * c - y1 * sn + x;
                vtx[1].sy = x2 * sn + y1 * c + y;
                vtx[2].sx = x1 * c - y2 * sn + x;
                vtx[2].sy = x1 * sn + y2 * c + y;
                vtx[3].sx = x2 * c - y2 * sn + x;
                vtx[3].sy = x2 * sn + y2 * c + y;
            } else {
                vtx[0].sx = s->left;
                vtx[0].sy = s->top;
                vtx[1].sx = s->right;
                vtx[1].sy = s->top;
                vtx[2].sx = s->left;
                vtx[2].sy = s->bottom;
                vtx[3].sx = s->right;
                vtx[3].sy = s->bottom;
            }
            for (int i = 0; i < 4; i++)
                vtx[i].specular = 0x80FFFFFF;
            vtx[0].sz = DepthFromRhw(s->rhw);
            vtx[0].rhw = s->rhw;
            vtx[0].tu = 0;
            vtx[0].tv = 0;
            vtx[0].color = s->colour;
            vtx[1].sz = DepthFromRhw(s->rhw);
            vtx[1].rhw = s->rhw;
            vtx[1].tu = 1;
            vtx[1].tv = 0;
            vtx[1].color = s->colour;
            vtx[2].sz = DepthFromRhw(s->rhw);
            vtx[2].rhw = s->rhw;
            vtx[2].tu = 0;
            vtx[2].tv = 1;
            vtx[2].color = s->colour;
            vtx[3].sz = DepthFromRhw(s->rhw);
            vtx[3].rhw = s->rhw;
            vtx[3].tu = 1;
            vtx[3].tv = 1;
            vtx[3].color = s->colour;
            hr = m_device->DrawPrimitive(D3DPT_TRIANGLESTRIP, D3DFVF_TLVERTEX, vtx, 4, 0);
            g_facesDrawn++;
            it++;
        }
    } else {
        CTexture* last = 0;
        CTexQuad* cur = m_texQuads.begin();
        while (cur != m_texQuads.end()) {
            CTexQuad* s = cur;
            if (last != s->tex) {
                hr = m_device->SetTexture(0, s->tex->m_texture);
                last = s->tex;
            }
            CScreenVertex vtx[4];
            if (s->rotation) {
                float c = cos(DegToRad(s->rotation));
                float sn = sin(DegToRad(s->rotation));
                float w = s->right - s->left;
                float h = s->bottom - s->top;
                float x = w / 2 + s->left;
                float y = h / 2 + s->top;
                float x1 = -w / 2;
                float y1 = -h / 2;
                float x2 = w / 2;
                float y2 = h / 2;
                vtx[0].sx = x1 * c - y1 * sn + x;
                vtx[0].sy = x1 * sn + y1 * c + y;
                vtx[1].sx = x2 * c - y1 * sn + x;
                vtx[1].sy = x2 * sn + y1 * c + y;
                vtx[2].sx = x1 * c - y2 * sn + x;
                vtx[2].sy = x1 * sn + y2 * c + y;
                vtx[3].sx = x2 * c - y2 * sn + x;
                vtx[3].sy = x2 * sn + y2 * c + y;
            } else {
                vtx[0].sx = s->left;
                vtx[0].sy = s->top;
                vtx[1].sx = s->right;
                vtx[1].sy = s->top;
                vtx[2].sx = s->left;
                vtx[2].sy = s->bottom;
                vtx[3].sx = s->right;
                vtx[3].sy = s->bottom;
            }
            for (int i = 0; i < 4; i++)
                vtx[i].specular = 0x80FFFFFF;
            vtx[0].sz = DepthFromRhw(s->rhw);
            vtx[0].rhw = s->rhw;
            vtx[0].tu = 0;
            vtx[0].tv = 0;
            vtx[0].color = s->colour;
            vtx[1].sz = DepthFromRhw(s->rhw);
            vtx[1].rhw = s->rhw;
            vtx[1].tu = 1;
            vtx[1].tv = 0;
            vtx[1].color = s->colour;
            vtx[2].sz = DepthFromRhw(s->rhw);
            vtx[2].rhw = s->rhw;
            vtx[2].tu = 0;
            vtx[2].tv = 1;
            vtx[2].color = s->colour;
            vtx[3].sz = DepthFromRhw(s->rhw);
            vtx[3].rhw = s->rhw;
            vtx[3].tu = 1;
            vtx[3].tv = 1;
            vtx[3].color = s->colour;
            hr = m_device->DrawPrimitive(D3DPT_TRIANGLESTRIP, D3DFVF_TLVERTEX, vtx, 4, 0);
            g_facesDrawn++;
            cur++;
        }
    }
    m_texQuads.erase(m_texQuads.begin(), m_texQuads.end());
    m_device->SetRenderState(D3DRENDERSTATE_ALPHAREF, 0xF0);
}


// The same for RGBA sprite pieces (m_rgbaSprites). The top
// Edge takes the head depth, and the texture is mapped turned half way
// Round (u and vtx both run from 1 to 0).
void CRC::DrawRotatedQuads2()
{
    HRESULT hr;
    if (g_m) {
        m_device->SetTextureStageState(0, D3DTSS_MINFILTER, D3DTFN_POINT);
        m_device->SetTextureStageState(0, D3DTSS_MAGFILTER, D3DTFG_POINT);
    } else {
        m_device->SetTextureStageState(0, D3DTSS_MINFILTER, D3DTFN_LINEAR);
        m_device->SetTextureStageState(0, D3DTSS_MAGFILTER, D3DTFG_LINEAR);
    }
    m_device->SetRenderState(D3DRENDERSTATE_ALPHAREF, 1);
    m_device->SetRenderState(D3DRENDERSTATE_SRCBLEND, D3DBLEND_SRCALPHA);
    m_device->SetRenderState(D3DRENDERSTATE_DESTBLEND, D3DBLEND_INVSRCALPHA);
    m_device->SetRenderState(D3DRENDERSTATE_ALPHATESTENABLE, FALSE);
    m_device->SetRenderState(D3DRENDERSTATE_ZWRITEENABLE, FALSE);
    if (g_zBufferSort) {
        std::multimap<float, CRgbaPiece*> depth;
        CRgbaPiece* sp = m_rgbaSprites.begin();
        while (sp != m_rgbaSprites.end()) {
            CRgbaPiece& d = *sp;
            depth.insert(std::pair<float, CRgbaPiece*>(d.rhw, &d));
            sp++;
        }
        CSprRgbaFrame* prev = 0;
        std::multimap<float, CRgbaPiece*>::iterator node = depth.begin();
        while (node != depth.end()) {
            CRgbaPiece* s = (*node).second;
            if (prev != s->frame) {
                hr = m_device->SetTexture(0, s->frame->m_texture.m_texture);
                prev = s->frame;
            }
            CScreenVertex vtx[4];
            if (s->rotation) {
                float c = cos(DegToRad(s->rotation));
                float sn = sin(DegToRad(s->rotation));
                float w = s->right - s->left;
                float h = s->bottom - s->top;
                float x = w / 2 + s->left;
                float y = h / 2 + s->top;
                float x1 = -w / 2;
                float y1 = -h / 2;
                float x2 = w / 2;
                float y2 = h / 2;
                vtx[0].sx = x1 * c - y1 * sn + x;
                vtx[0].sy = x1 * sn + y1 * c + y;
                vtx[1].sx = x2 * c - y1 * sn + x;
                vtx[1].sy = x2 * sn + y1 * c + y;
                vtx[2].sx = x1 * c - y2 * sn + x;
                vtx[2].sy = x1 * sn + y2 * c + y;
                vtx[3].sx = x2 * c - y2 * sn + x;
                vtx[3].sy = x2 * sn + y2 * c + y;
            } else {
                vtx[0].sx = s->left;
                vtx[0].sy = s->top;
                vtx[1].sx = s->right;
                vtx[1].sy = s->top;
                vtx[2].sx = s->left;
                vtx[2].sy = s->bottom;
                vtx[3].sx = s->right;
                vtx[3].sy = s->bottom;
            }
            for (int i = 0; i < 4; i++)
                vtx[i].specular = 0x80FFFFFF;
            vtx[0].sz = DepthFromRhw(s->rhwHead);
            vtx[0].rhw = s->rhwHead;
            vtx[0].tu = 1;
            vtx[0].tv = 1;
            vtx[0].color = s->colour;
            vtx[1].sz = DepthFromRhw(s->rhwHead);
            vtx[1].rhw = s->rhwHead;
            vtx[1].tu = 0;
            vtx[1].tv = 1;
            vtx[1].color = s->colour;
            vtx[2].sz = DepthFromRhw(s->rhw);
            vtx[2].rhw = s->rhw;
            vtx[2].tu = 1;
            vtx[2].tv = 0;
            vtx[2].color = s->colour;
            vtx[3].sz = DepthFromRhw(s->rhw);
            vtx[3].rhw = s->rhw;
            vtx[3].tu = 0;
            vtx[3].tv = 0;
            vtx[3].color = s->colour;
            hr = m_device->DrawPrimitive(D3DPT_TRIANGLESTRIP, D3DFVF_TLVERTEX, vtx, 4, 0);
            g_facesDrawn++;
            node++;
        }
    } else {
        CSprRgbaFrame* prev = 0;
        CRgbaPiece* sp = m_rgbaSprites.begin();
        while (sp != m_rgbaSprites.end()) {
            CRgbaPiece* s = sp;
            if (prev != s->frame) {
                hr = m_device->SetTexture(0, s->frame->m_texture.m_texture);
                prev = s->frame;
            }
            CScreenVertex vtx[4];
            if (s->rotation) {
                float c = cos(DegToRad(s->rotation));
                float sn = sin(DegToRad(s->rotation));
                float w = s->right - s->left;
                float h = s->bottom - s->top;
                float x = w / 2 + s->left;
                float y = h / 2 + s->top;
                float x1 = -w / 2;
                float y1 = -h / 2;
                float x2 = w / 2;
                float y2 = h / 2;
                vtx[0].sx = x1 * c - y1 * sn + x;
                vtx[0].sy = x1 * sn + y1 * c + y;
                vtx[1].sx = x2 * c - y1 * sn + x;
                vtx[1].sy = x2 * sn + y1 * c + y;
                vtx[2].sx = x1 * c - y2 * sn + x;
                vtx[2].sy = x1 * sn + y2 * c + y;
                vtx[3].sx = x2 * c - y2 * sn + x;
                vtx[3].sy = x2 * sn + y2 * c + y;
            } else {
                vtx[0].sx = s->left;
                vtx[0].sy = s->top;
                vtx[1].sx = s->right;
                vtx[1].sy = s->top;
                vtx[2].sx = s->left;
                vtx[2].sy = s->bottom;
                vtx[3].sx = s->right;
                vtx[3].sy = s->bottom;
            }
            for (int i = 0; i < 4; i++)
                vtx[i].specular = 0x80FFFFFF;
            vtx[0].sz = DepthFromRhw(s->rhwHead);
            vtx[0].rhw = s->rhwHead;
            vtx[0].tu = 1;
            vtx[0].tv = 1;
            vtx[0].color = s->colour;
            vtx[1].sz = DepthFromRhw(s->rhwHead);
            vtx[1].rhw = s->rhwHead;
            vtx[1].tu = 0;
            vtx[1].tv = 1;
            vtx[1].color = s->colour;
            vtx[2].sz = DepthFromRhw(s->rhw);
            vtx[2].rhw = s->rhw;
            vtx[2].tu = 1;
            vtx[2].tv = 0;
            vtx[2].color = s->colour;
            vtx[3].sz = DepthFromRhw(s->rhw);
            vtx[3].rhw = s->rhw;
            vtx[3].tu = 0;
            vtx[3].tv = 0;
            vtx[3].color = s->colour;
            hr = m_device->DrawPrimitive(D3DPT_TRIANGLESTRIP, D3DFVF_TLVERTEX, vtx, 4, 0);
            g_facesDrawn++;
            sp++;
        }
    }
    m_rgbaSprites.erase(m_rgbaSprites.begin(), m_rgbaSprites.end());
    m_device->SetRenderState(D3DRENDERSTATE_ALPHAREF, 0xF0);
}


// The sprite layer pieces (m_sprites), rotated when asked,
// Alpha blended without alpha test or z writes.
void CRC::DrawRotatedSprites()
{
    HRESULT hr;
    if (g_n) {
        m_device->SetTextureStageState(0, D3DTSS_MINFILTER, D3DTFN_POINT);
        m_device->SetTextureStageState(0, D3DTSS_MAGFILTER, D3DTFG_POINT);
    } else {
        m_device->SetTextureStageState(0, D3DTSS_MINFILTER, D3DTFN_LINEAR);
        m_device->SetTextureStageState(0, D3DTSS_MAGFILTER, D3DTFG_LINEAR);
    }
    m_device->SetRenderState(D3DRENDERSTATE_ALPHAREF, 1);
    m_device->SetRenderState(D3DRENDERSTATE_SRCBLEND, D3DBLEND_SRCALPHA);
    m_device->SetRenderState(D3DRENDERSTATE_DESTBLEND, D3DBLEND_INVSRCALPHA);
    m_device->SetRenderState(D3DRENDERSTATE_ALPHATESTENABLE, FALSE);
    m_device->SetRenderState(D3DRENDERSTATE_ZWRITEENABLE, FALSE);
    if (g_zBufferSort) {
        std::multimap<float, CSpritePiece*> sorted;
        CSpritePiece* cur = m_sprites.begin();
        while (cur != m_sprites.end()) {
            CSpritePiece& d = *cur;
            sorted.insert(std::pair<float, CSpritePiece*>(d.rhw, &d));
            cur++;
        }
        CSprFrame* last = 0;
        std::multimap<float, CSpritePiece*>::iterator node = sorted.begin();
        while (node != sorted.end()) {
            CSpritePiece* s = (*node).second;
            if (g_o) {
                g_sharedDecal.Upload(s->frame->m_width, s->frame->m_height, s->frame->m_pixels, -1);
                g_sharedDecal.Bind();
            } else if (last != s->frame) {
                s->frame->m_decal.Bind();
                last = s->frame;
            }
            CScreenVertex vtx[4];
            if (s->rotation) {
                float c = cos(DegToRad(s->rotation));
                float sn = sin(DegToRad(s->rotation));
                float w = s->right - s->left;
                float h = s->bottom - s->top;
                float x = w / 2 + s->left;
                float y = h / 2 + s->top;
                float x1 = -w / 2;
                float y1 = -h / 2;
                float x2 = w / 2;
                float y2 = h / 2;
                vtx[0].sx = x1 * c - y1 * sn + x;
                vtx[0].sy = x1 * sn + y1 * c + y;
                vtx[1].sx = x2 * c - y1 * sn + x;
                vtx[1].sy = x2 * sn + y1 * c + y;
                vtx[2].sx = x1 * c - y2 * sn + x;
                vtx[2].sy = x1 * sn + y2 * c + y;
                vtx[3].sx = x2 * c - y2 * sn + x;
                vtx[3].sy = x2 * sn + y2 * c + y;
            } else {
                vtx[0].sx = s->left;
                vtx[0].sy = s->top;
                vtx[1].sx = s->right;
                vtx[1].sy = s->top;
                vtx[2].sx = s->left;
                vtx[2].sy = s->bottom;
                vtx[3].sx = s->right;
                vtx[3].sy = s->bottom;
            }
            for (int i = 0; i < 4; i++)
                vtx[i].specular = 0x80FFFFFF;
            vtx[0].sz = DepthFromRhw(s->rhwHead);
            vtx[0].rhw = s->rhwHead;
            vtx[0].color = s->colour;
            vtx[1].sz = DepthFromRhw(s->rhwHead);
            vtx[1].rhw = s->rhwHead;
            vtx[1].color = s->colour;
            vtx[2].sz = DepthFromRhw(s->rhw);
            vtx[2].rhw = s->rhw;
            vtx[2].color = s->colour;
            vtx[3].sz = DepthFromRhw(s->rhw);
            vtx[3].rhw = s->rhw;
            vtx[3].color = s->colour;
            if (g_o) {
                vtx[0].tu = 0;
                vtx[0].tv = 0;
                vtx[1].tu = (float)s->frame->GetWidth() / g_sharedDecal.m_width;
                vtx[1].tv = 0;
                vtx[2].tu = 0;
                vtx[2].tv = (float)s->frame->GetHeight() / g_sharedDecal.m_height;
                vtx[3].tu = (float)s->frame->GetWidth() / g_sharedDecal.m_width;
                vtx[3].tv = (float)s->frame->GetHeight() / g_sharedDecal.m_height;
            } else {
                vtx[0].tu = 0;
                vtx[0].tv = 0;
                vtx[1].tu = (float)s->frame->GetWidth() / s->frame->m_decal.m_width;
                vtx[1].tv = 0;
                vtx[2].tu = 0;
                vtx[2].tv = (float)s->frame->GetHeight() / s->frame->m_decal.m_height;
                vtx[3].tu = (float)s->frame->GetWidth() / s->frame->m_decal.m_width;
                vtx[3].tv = (float)s->frame->GetHeight() / s->frame->m_decal.m_height;
            }
            hr = m_device->DrawPrimitive(D3DPT_TRIANGLESTRIP, D3DFVF_TLVERTEX, vtx, 4, 0);
            g_facesDrawn++;
            node++;
        }
    } else {
        CSprFrame* last = 0;
        CSpritePiece* cur = m_sprites.begin();
        while (cur != m_sprites.end()) {
            CSpritePiece* s = cur;
            if (g_o) {
                g_sharedDecal.Upload(s->frame->m_width, s->frame->m_height, s->frame->m_pixels, -1);
                g_sharedDecal.Bind();
            } else if (last != s->frame) {
                s->frame->m_decal.Bind();
                last = s->frame;
            }
            CScreenVertex vtx[4];
            if (s->rotation) {
                float c = cos(DegToRad(s->rotation));
                float sn = sin(DegToRad(s->rotation));
                float w = s->right - s->left;
                float h = s->bottom - s->top;
                float x = w / 2 + s->left;
                float y = h / 2 + s->top;
                float x1 = -w / 2;
                float y1 = -h / 2;
                float x2 = w / 2;
                float y2 = h / 2;
                vtx[0].sx = x1 * c - y1 * sn + x;
                vtx[0].sy = x1 * sn + y1 * c + y;
                vtx[1].sx = x2 * c - y1 * sn + x;
                vtx[1].sy = x2 * sn + y1 * c + y;
                vtx[2].sx = x1 * c - y2 * sn + x;
                vtx[2].sy = x1 * sn + y2 * c + y;
                vtx[3].sx = x2 * c - y2 * sn + x;
                vtx[3].sy = x2 * sn + y2 * c + y;
            } else {
                vtx[0].sx = s->left;
                vtx[0].sy = s->top;
                vtx[1].sx = s->right;
                vtx[1].sy = s->top;
                vtx[2].sx = s->left;
                vtx[2].sy = s->bottom;
                vtx[3].sx = s->right;
                vtx[3].sy = s->bottom;
            }
            for (int i = 0; i < 4; i++)
                vtx[i].specular = 0x80FFFFFF;
            vtx[0].sz = DepthFromRhw(s->rhwHead);
            vtx[0].rhw = s->rhwHead;
            vtx[0].color = s->colour;
            vtx[1].sz = DepthFromRhw(s->rhwHead);
            vtx[1].rhw = s->rhwHead;
            vtx[1].color = s->colour;
            vtx[2].sz = DepthFromRhw(s->rhw);
            vtx[2].rhw = s->rhw;
            vtx[2].color = s->colour;
            vtx[3].sz = DepthFromRhw(s->rhw);
            vtx[3].rhw = s->rhw;
            vtx[3].color = s->colour;
            if (g_o) {
                vtx[0].tu = 0;
                vtx[0].tv = 0;
                vtx[1].tu = (float)s->frame->GetWidth() / g_sharedDecal.m_width;
                vtx[1].tv = 0;
                vtx[2].tu = 0;
                vtx[2].tv = (float)s->frame->GetHeight() / g_sharedDecal.m_height;
                vtx[3].tu = (float)s->frame->GetWidth() / g_sharedDecal.m_width;
                vtx[3].tv = (float)s->frame->GetHeight() / g_sharedDecal.m_height;
            } else {
                vtx[0].tu = 0;
                vtx[0].tv = 0;
                vtx[1].tu = (float)s->frame->GetWidth() / s->frame->m_decal.m_width;
                vtx[1].tv = 0;
                vtx[2].tu = 0;
                vtx[2].tv = (float)s->frame->GetHeight() / s->frame->m_decal.m_height;
                vtx[3].tu = (float)s->frame->GetWidth() / s->frame->m_decal.m_width;
                vtx[3].tv = (float)s->frame->GetHeight() / s->frame->m_decal.m_height;
            }
            hr = m_device->DrawPrimitive(D3DPT_TRIANGLESTRIP, D3DFVF_TLVERTEX, vtx, 4, 0);
            g_facesDrawn++;
            cur++;
        }
    }
    m_sprites.erase(m_sprites.begin(), m_sprites.end());
    m_device->SetRenderState(D3DRENDERSTATE_ALPHAREF, 0xF0);
}


// The overlay pieces (m_overlay, RGBA frames), drawn last with
// ZFUNC ALWAYS so they sit on top of everything; no sorting.
void CRC::DrawOverlay()
{
    HRESULT hr;
    if (g_m) {
        m_device->SetTextureStageState(0, D3DTSS_MINFILTER, D3DTFN_POINT);
        m_device->SetTextureStageState(0, D3DTSS_MAGFILTER, D3DTFG_POINT);
    } else {
        m_device->SetTextureStageState(0, D3DTSS_MINFILTER, D3DTFN_LINEAR);
        m_device->SetTextureStageState(0, D3DTSS_MAGFILTER, D3DTFG_LINEAR);
    }
    m_device->SetRenderState(D3DRENDERSTATE_ALPHAREF, 1);
    m_device->SetRenderState(D3DRENDERSTATE_SRCBLEND, D3DBLEND_SRCALPHA);
    m_device->SetRenderState(D3DRENDERSTATE_DESTBLEND, D3DBLEND_INVSRCALPHA);
    m_device->SetRenderState(D3DRENDERSTATE_ALPHATESTENABLE, FALSE);
    m_device->SetRenderState(D3DRENDERSTATE_ZWRITEENABLE, FALSE);
    m_device->SetRenderState(D3DRENDERSTATE_ZFUNC, D3DCMP_ALWAYS);
    CSprRgbaFrame* prev = 0;
    COverlayPiece* ps = m_overlay.begin();
    while (ps != m_overlay.end()) {
        COverlayPiece* s = ps;
        if (prev != s->frame) {
            hr = m_device->SetTexture(0, s->frame->m_texture.m_texture);
            prev = s->frame;
        }
        CScreenVertex vtx[4];
        if (s->rotation) {
            float c = cos(DegToRad(s->rotation));
            float sn = sin(DegToRad(s->rotation));
            float w = s->right - s->left;
            float h = s->bottom - s->top;
            float x = w / 2 + s->left;
            float y = h / 2 + s->top;
            float x1 = -w / 2;
            float y1 = -h / 2;
            float x2 = w / 2;
            float y2 = h / 2;
            vtx[0].sx = x1 * c - y1 * sn + x;
            vtx[0].sy = x1 * sn + y1 * c + y;
            vtx[1].sx = x2 * c - y1 * sn + x;
            vtx[1].sy = x2 * sn + y1 * c + y;
            vtx[2].sx = x1 * c - y2 * sn + x;
            vtx[2].sy = x1 * sn + y2 * c + y;
            vtx[3].sx = x2 * c - y2 * sn + x;
            vtx[3].sy = x2 * sn + y2 * c + y;
        } else {
            vtx[0].sx = s->left;
            vtx[0].sy = s->top;
            vtx[1].sx = s->right;
            vtx[1].sy = s->top;
            vtx[2].sx = s->left;
            vtx[2].sy = s->bottom;
            vtx[3].sx = s->right;
            vtx[3].sy = s->bottom;
        }
        for (int i = 0; i < 4; i++)
            vtx[i].specular = 0x80FFFFFF;
        vtx[0].sz = DepthFromRhw(s->rhwHead);
        vtx[0].rhw = s->rhwHead;
        vtx[0].tu = 1;
        vtx[0].tv = 1;
        vtx[0].color = s->colour;
        vtx[1].sz = DepthFromRhw(s->rhwHead);
        vtx[1].rhw = s->rhwHead;
        vtx[1].tu = 0;
        vtx[1].tv = 1;
        vtx[1].color = s->colour;
        vtx[2].sz = DepthFromRhw(s->rhw);
        vtx[2].rhw = s->rhw;
        vtx[2].tu = 1;
        vtx[2].tv = 0;
        vtx[2].color = s->colour;
        vtx[3].sz = DepthFromRhw(s->rhw);
        vtx[3].rhw = s->rhw;
        vtx[3].tu = 0;
        vtx[3].tv = 0;
        vtx[3].color = s->colour;
        hr = m_device->DrawPrimitive(D3DPT_TRIANGLESTRIP, D3DFVF_TLVERTEX, vtx, 4, 0);
        g_facesDrawn++;
        ps++;
    }
    m_overlay.erase(m_overlay.begin(), m_overlay.end());
    m_device->SetRenderState(D3DRENDERSTATE_ALPHAREF, 0xF0);
    m_device->SetRenderState(D3DRENDERSTATE_ZFUNC, D3DCMP_LESSEQUAL);
}


// Drop everything still queued without drawing it.
void CRC::Flush()
{
    g_textures.ClearQueues();
    m_cutoutTris.erase(m_cutoutTris.begin(), m_cutoutTris.end());
    m_blendTris.erase(m_blendTris.begin(), m_blendTris.end());
    m_highlightTris.erase(m_highlightTris.begin(), m_highlightTris.end());
    m_alphaTris.erase(m_alphaTris.begin(), m_alphaTris.end());
    m_whiteTris.erase(m_whiteTris.begin(), m_whiteTris.end());
    m_effectTris.erase(m_effectTris.begin(), m_effectTris.end());
    m_particleTris.erase(m_particleTris.begin(), m_particleTris.end());
    m_depthSprites.erase(m_depthSprites.begin(), m_depthSprites.end());
    m_shadows.erase(m_shadows.begin(), m_shadows.end());
    m_texQuads.erase(m_texQuads.begin(), m_texQuads.end());
    m_rgbaSprites.erase(m_rgbaSprites.begin(), m_rgbaSprites.end());
    m_sprites.erase(m_sprites.begin(), m_sprites.end());
    m_overlay.erase(m_overlay.begin(), m_overlay.end());
    CFlatTri** p = m_flatTris.begin();
    while (p != m_flatTris.end()) {
        delete *p;
#if !defined(ARC_FAMILY_2001)
        // The 2001 family does not store NULL after the delete.
        *p = NULL;
#endif
        p++;
    }
    m_flatTris.erase(m_flatTris.begin(), m_flatTris.end());
}


// Draw the queued faces of the transparent textures, alpha tested with z writes.
void CRC::FlushPass1()
{
    if (g_m) {
        m_device->SetTextureStageState(0, D3DTSS_MINFILTER, D3DTFN_POINT);
        m_device->SetTextureStageState(0, D3DTSS_MAGFILTER, D3DTFG_POINT);
    } else {
        m_device->SetTextureStageState(0, D3DTSS_MINFILTER, D3DTFN_LINEAR);
        m_device->SetTextureStageState(0, D3DTSS_MAGFILTER, D3DTFG_LINEAR);
    }
    m_device->SetRenderState(D3DRENDERSTATE_SRCBLEND, D3DBLEND_SRCALPHA);
    m_device->SetRenderState(D3DRENDERSTATE_DESTBLEND, D3DBLEND_INVSRCALPHA);
    m_device->SetRenderState(D3DRENDERSTATE_ALPHATESTENABLE, TRUE);
    m_device->SetRenderState(D3DRENDERSTATE_ZWRITEENABLE, TRUE);
    g_textures.FlushQueues(this, 1);
}


// Draw the queued faces of the opaque textures, alpha tested with z writes.
void CRC::FlushPass0()
{
    if (g_m) {
        m_device->SetTextureStageState(0, D3DTSS_MINFILTER, D3DTFN_POINT);
        m_device->SetTextureStageState(0, D3DTSS_MAGFILTER, D3DTFG_POINT);
    } else {
        m_device->SetTextureStageState(0, D3DTSS_MINFILTER, D3DTFN_LINEAR);
        m_device->SetTextureStageState(0, D3DTSS_MAGFILTER, D3DTFG_LINEAR);
    }
    m_device->SetRenderState(D3DRENDERSTATE_SRCBLEND, D3DBLEND_SRCALPHA);
    m_device->SetRenderState(D3DRENDERSTATE_DESTBLEND, D3DBLEND_INVSRCALPHA);
    m_device->SetRenderState(D3DRENDERSTATE_ALPHATESTENABLE, TRUE);
    m_device->SetRenderState(D3DRENDERSTATE_ZWRITEENABLE, TRUE);
    g_textures.FlushQueues(this, 0);
}


// Draw the queued faces of the alpha textures, blended, with z
// Writes only when `blend` is set.
void CRC::FlushQueued(int blend)
{
    if (g_m) {
        m_device->SetTextureStageState(0, D3DTSS_MINFILTER, D3DTFN_POINT);
        m_device->SetTextureStageState(0, D3DTSS_MAGFILTER, D3DTFG_POINT);
    } else {
        m_device->SetTextureStageState(0, D3DTSS_MINFILTER, D3DTFN_LINEAR);
        m_device->SetTextureStageState(0, D3DTSS_MAGFILTER, D3DTFG_LINEAR);
    }
    m_device->SetRenderState(D3DRENDERSTATE_ALPHAREF, 1);
    m_device->SetRenderState(D3DRENDERSTATE_SRCBLEND, D3DBLEND_SRCALPHA);
    m_device->SetRenderState(D3DRENDERSTATE_DESTBLEND, D3DBLEND_INVSRCALPHA);
    m_device->SetRenderState(D3DRENDERSTATE_ALPHATESTENABLE, FALSE);
    if (blend)
        m_device->SetRenderState(D3DRENDERSTATE_ZWRITEENABLE, TRUE);
    else
        m_device->SetRenderState(D3DRENDERSTATE_ZWRITEENABLE, FALSE);
    g_textures.FlushQueuesAlpha(this);
    m_device->SetRenderState(D3DRENDERSTATE_ALPHAREF, 0xF0);
}


// An empty member with no callers.
void CRC::Unused449216()
{
}


// The sky panorama, (cols + 2) x rows quads of `tex` scrolled
// With the camera: 60 degrees of yaw and 30 of pitch per tile.
void CRC::DrawSky(float yaw, float pitch, CTexture* tex)
{
    int   fog;
    int   k;
    float offY;
    int   len;
    int   y0;
    float offX;
    int   yN;
    HRESULT hres;
    int   xb;
    float spanY;
    float spanX;
    int   nx;
    CScreenVertex* v;
    int   row;
    int   col;
    spanX = 60.0f;
    spanY = 30.0f;
    nx = 6;
    yN = 6;
    len = (nx + 2) * (yN * 4);

    yaw = -yaw;
    xb = (int)yaw / (int)spanX;
    offX = (yaw - xb * spanX) * m_width / 360.0f;
    pitch = -pitch + 90.0f - spanY;
    y0 = (int)pitch / (int)spanY;
    offY = (pitch - y0 * spanY) * m_height / 180.0f;

    if (g_m) {
        m_device->SetTextureStageState(0, D3DTSS_MINFILTER, D3DTFN_POINT);
        m_device->SetTextureStageState(0, D3DTSS_MAGFILTER, D3DTFG_POINT);
    } else {
        m_device->SetTextureStageState(0, D3DTSS_MINFILTER, D3DTFN_LINEAR);
        m_device->SetTextureStageState(0, D3DTSS_MAGFILTER, D3DTFG_LINEAR);
    }

    v = new CScreenVertex[len];
    col = -1;
    row = 0;
    for (k = 0; k < len; k++) {
        if (k > 0) {
            col = k % (yN * 4) ? col : col + 1;
            row = k % (yN * 4) == 0 ? 0 : (k % 4 == 0 ? row + 1 : row);
        }
        float u = (float)(col + xb + (k & 1)) / (360.0f / spanX);
        float tv = (float)(row + y0 + ((k & 2) >> 1)) / (180.0f / spanY);
        u = u > 1.0f ? u - 1.0f : (u < 0.0f ? u + 1.0f : u);
        tv = tv > 1.0f ? tv - 1.0f : (tv < 0.0f ? tv + 1.0f : tv);
        if (u == 1.0f && !(k & 1))
            u = 0.0f;
        else if (u == 0.0f && !(k & 1) == 0)
            u = 1.0f;
        // BUG-GFX-023: DrawSky does not fix up the vertical texture-wrap seam.
        if (tv == 1.0f && !(k & 2))
            tv = 0.0f;
        else if (tv == 0.0f && (k & 2))
            tv = 1.0f;
        v[k].sx = (float)(col + (k & 1)) / nx * m_width - offX;
        v[k].sy = (float)(row + ((k & 2) >> 1)) / yN * m_height - offY - spanY;
        v[k].sz = 1.0f;
        v[k].rhw = 1.0f;
        v[k].color = 0xFFFFFFFF;
        v[k].specular = 0xFFFFFFFF;
        v[k].tu = u;
        v[k].tv = tv;
    }

    m_device->SetRenderState(D3DRENDERSTATE_ZENABLE, FALSE);
    m_device->SetRenderState(D3DRENDERSTATE_ALPHAREF, 1);
    m_device->SetRenderState(D3DRENDERSTATE_ALPHATESTENABLE, FALSE);
    fog = g_fogEnabled;
    SetFog(0);
    hres = m_device->SetTexture(0, tex->GetTexture());
    for (k = 0; k < (nx + 2) * yN; k++) {
        hres = m_device->DrawPrimitive(D3DPT_TRIANGLESTRIP, D3DFVF_TLVERTEX, &v[k * 4], 4, 0);
        g_facesDrawn++;
        if (hres != DD_OK)
            Trace(hres);
    }
    SetFog(fog);
    m_device->SetRenderState(D3DRENDERSTATE_ALPHAREF, 0xF0);
    m_device->SetRenderState(D3DRENDERSTATE_ZENABLE, g_zBufferEnabled);
    delete v;
    v = NULL;
}


// One quad of a full-screen picture: part 0-3 is a quarter
// (split at the screen centre), 4 the whole screen.
void CRC::DrawPicture(CTexture* tex, int part)
{
    HRESULT hr;
    CScreenVertex v[4];
    if (part < 0 || part > 4)
        part = 0;
    if (g_m) {
        m_device->SetTextureStageState(0, D3DTSS_MINFILTER, D3DTFN_POINT);
        m_device->SetTextureStageState(0, D3DTSS_MAGFILTER, D3DTFG_POINT);
    } else {
        m_device->SetTextureStageState(0, D3DTSS_MINFILTER, D3DTFN_LINEAR);
        m_device->SetTextureStageState(0, D3DTSS_MAGFILTER, D3DTFG_LINEAR);
    }
    switch (part) {
    case 0:
        v[0].sx = 0; v[0].sy = 0;
        v[1].sx = (float)m_halfWidth; v[1].sy = 0;
        v[2].sx = 0; v[2].sy = (float)m_halfHeight;
        v[3].sx = (float)m_halfWidth; v[3].sy = (float)m_halfHeight;
        break;
    case 1:
        v[0].sx = (float)m_halfWidth; v[0].sy = 0;
        v[1].sx = (float)m_width; v[1].sy = 0;
        v[2].sx = (float)m_halfWidth; v[2].sy = (float)m_halfHeight;
        v[3].sx = (float)m_width; v[3].sy = (float)m_halfHeight;
        break;
    case 2:
        v[0].sx = 0; v[0].sy = (float)m_halfHeight;
        v[1].sx = (float)m_halfWidth; v[1].sy = (float)m_halfHeight;
        v[2].sx = 0; v[2].sy = (float)m_height;
        v[3].sx = (float)m_halfWidth; v[3].sy = (float)m_height;
        break;
    case 3:
        v[0].sx = (float)m_halfWidth; v[0].sy = (float)m_halfHeight;
        v[1].sx = (float)m_width; v[1].sy = (float)m_halfHeight;
        v[2].sx = (float)m_halfWidth; v[2].sy = (float)m_height;
        v[3].sx = (float)m_width; v[3].sy = (float)m_height;
        break;
    case 4:
        v[0].sx = 0; v[0].sy = 0;
        v[1].sx = (float)m_width; v[1].sy = 0;
        v[2].sx = 0; v[2].sy = (float)m_height;
        v[3].sx = (float)m_width; v[3].sy = (float)m_height;
    }
    for (int idx = 0; idx < 4; idx++)
        v[idx].specular = 0xFFFFFFFF;
    v[0].sz = 1.0f; v[0].rhw = 1.0f; v[0].tu = 0.0f; v[0].tv = 0.0f; v[0].color = 0xFFFFFFFF;
    v[1].sz = 1.0f; v[1].rhw = 1.0f; v[1].tu = 1.0f; v[1].tv = 0.0f; v[1].color = 0xFFFFFFFF;
    v[2].sz = 1.0f; v[2].rhw = 1.0f; v[2].tu = 0.0f; v[2].tv = 1.0f; v[2].color = 0xFFFFFFFF;
    v[3].sz = 1.0f; v[3].rhw = 1.0f; v[3].tu = 1.0f; v[3].tv = 1.0f; v[3].color = 0xFFFFFFFF;
    m_device->SetRenderState(D3DRENDERSTATE_ZENABLE, FALSE);
    m_device->SetRenderState(D3DRENDERSTATE_ALPHAREF, 1);
    m_device->SetRenderState(D3DRENDERSTATE_ALPHATESTENABLE, FALSE);
    hr = m_device->SetTexture(0, tex->m_texture);
    hr = m_device->DrawPrimitive(D3DPT_TRIANGLESTRIP, D3DFVF_TLVERTEX, v, 4, 0);
    g_facesDrawn++;
    m_device->SetRenderState(D3DRENDERSTATE_ALPHAREF, 0xF0);
    m_device->SetRenderState(D3DRENDERSTATE_ZENABLE, g_zBufferEnabled);
}


// A textured quad over `rect`, tiled u x v times and flipped
// Vertically.
void CRC::DrawTexture(RECT* rect, CTexture* tex, float alpha, DWORD rgb,
                      int u, int v)
{
    HRESULT hr;
    CScreenVertex q[4];
    DWORD a = (int)(255.0f * alpha) << 24;
    q[0].sx = (float)rect->left; q[0].sy = (float)rect->top;
    q[0].sz = 0.000001f; q[0].rhw = 0.999999f;
    q[0].tu = 0.0f; q[0].tv = (float)v; q[0].color = rgb + a;
    q[1].sx = (float)rect->right; q[1].sy = (float)rect->top;
    q[1].sz = 0.000001f; q[1].rhw = 0.999999f;
    q[1].tu = (float)u; q[1].tv = (float)v; q[1].color = rgb + a;
    q[2].sx = (float)rect->left; q[2].sy = (float)rect->bottom;
    q[2].sz = 0.000001f; q[2].rhw = 0.999999f;
    q[2].tu = 0.0f; q[2].tv = 0.0f; q[2].color = rgb + a;
    q[3].sx = (float)rect->right; q[3].sy = (float)rect->bottom;
    q[3].sz = 0.000001f; q[3].rhw = 0.999999f;
    q[3].tu = (float)u; q[3].tv = 0.0f; q[3].color = rgb + a;
    for (int idx = 0; idx < 4; idx++)
        q[idx].specular = 0xFFFFFFFF;
    if (u != 1 || v != 1)
        m_device->SetTextureStageState(0, D3DTSS_ADDRESS, D3DTADDRESS_MIRROR);
    m_device->SetRenderState(D3DRENDERSTATE_ZENABLE, FALSE);
    m_device->SetRenderState(D3DRENDERSTATE_ALPHAREF, 1);
    m_device->SetRenderState(D3DRENDERSTATE_ALPHATESTENABLE, FALSE);
    hr = m_device->SetTexture(0, tex->m_texture);
    hr = m_device->DrawPrimitive(D3DPT_TRIANGLESTRIP, D3DFVF_TLVERTEX, q, 4, 0);
    g_facesDrawn++;
    m_device->SetRenderState(D3DRENDERSTATE_ALPHAREF, 0xF0);
    m_device->SetRenderState(D3DRENDERSTATE_ZENABLE, g_zBufferEnabled);
}


// An AVI frame in `rc`: the left and right halves come from two
// 256x256 textures, cropped to 160x240 and flipped vertically.
void CRC::DrawMovie(RECT* rc, IDirect3DTexture2* left, IDirect3DTexture2* right,
                    float alpha, DWORD rgb)
{
    HRESULT hr;
    CScreenVertex v[4];
    DWORD a = (int)(255.0f * alpha) << 24;
    m_device->SetRenderState(D3DRENDERSTATE_ZENABLE, FALSE);
    m_device->SetRenderState(D3DRENDERSTATE_ALPHAREF, 1);
    m_device->SetRenderState(D3DRENDERSTATE_ALPHATESTENABLE, FALSE);
    v[0].sx = (float)rc->left; v[0].sy = (float)rc->top;
    v[0].sz = 0.000001f; v[0].rhw = 0.999999f;
    v[0].tu = 0.0f; v[0].tv = 0.9375f; v[0].color = rgb + a;
    v[1].sx = (float)((rc->left + rc->right) / 2); v[1].sy = (float)rc->top;
    v[1].sz = 0.000001f; v[1].rhw = 0.999999f;
    v[1].tu = 0.625f; v[1].tv = 0.9375f; v[1].color = rgb + a;
    v[2].sx = (float)rc->left; v[2].sy = (float)rc->bottom;
    v[2].sz = 0.000001f; v[2].rhw = 0.999999f;
    v[2].tu = 0.0f; v[2].tv = 0.0f; v[2].color = rgb + a;
    v[3].sx = (float)((rc->left + rc->right) / 2); v[3].sy = (float)rc->bottom;
    v[3].sz = 0.000001f; v[3].rhw = 0.999999f;
    v[3].tu = 0.625f; v[3].tv = 0.0f; v[3].color = rgb + a;
    for (int idx = 0; idx < 4; idx++)
        v[idx].specular = 0xFFFFFFFF;
    hr = m_device->SetTexture(0, left);
    hr = m_device->DrawPrimitive(D3DPT_TRIANGLESTRIP, D3DFVF_TLVERTEX, v, 4, 0);
    v[0].sx = (float)((rc->left + rc->right) / 2);
    v[1].sx = (float)rc->right;
    v[2].sx = (float)((rc->left + rc->right) / 2);
    v[3].sx = (float)rc->right;
    hr = m_device->SetTexture(0, right);
    hr = m_device->DrawPrimitive(D3DPT_TRIANGLESTRIP, D3DFVF_TLVERTEX, v, 4, 0);
    m_device->SetRenderState(D3DRENDERSTATE_ALPHAREF, 0xF0);
    m_device->SetRenderState(D3DRENDERSTATE_ZENABLE, g_zBufferEnabled);
}


// A translucent blue box with a white outline and a grey inner
// Outline, Z off. No callers (an unused debug panel).
void CRC::DrawDebugBox(RECT* rc, float alpha)
{
    HRESULT hr;
    CScreenVertex v[5];
    DWORD a = (int)(255.0f * alpha) << 24;
    v[0].sx = (float)rc->left; v[0].sy = (float)rc->top;
    v[0].sz = 0.000001f; v[0].rhw = 0.999999f;
    v[0].tu = 0.0f; v[0].tv = 0.0f; v[0].color = a + 0xFF;
    v[1].sx = (float)rc->right; v[1].sy = (float)rc->top;
    v[1].sz = 0.000001f; v[1].rhw = 0.999999f;
    v[1].tu = 0.0f; v[1].tv = 0.0f; v[1].color = a + 0xFF;
    v[2].sx = (float)rc->left; v[2].sy = (float)rc->bottom;
    v[2].sz = 0.000001f; v[2].rhw = 0.999999f;
    v[2].tu = 0.0f; v[2].tv = 0.0f; v[2].color = a + 0x80;
    v[3].sx = (float)rc->right; v[3].sy = (float)rc->bottom;
    v[3].sz = 0.000001f; v[3].rhw = 0.999999f;
    v[3].tu = 0.0f; v[3].tv = 0.0f; v[3].color = a + 0x80;
    for (int idx = 0; idx < 5; idx++)
        v[idx].specular = 0xFFFFFFFF;
    m_device->SetRenderState(D3DRENDERSTATE_ZENABLE, FALSE);
    m_device->SetRenderState(D3DRENDERSTATE_ALPHAREF, 1);
    m_device->SetRenderState(D3DRENDERSTATE_ALPHATESTENABLE, FALSE);
    hr = m_device->SetTexture(0, NULL);
    hr = m_device->DrawPrimitive(D3DPT_TRIANGLESTRIP, D3DFVF_TLVERTEX, v, 4, 0);
    g_facesDrawn++;
    v[0].sx = (float)rc->left; v[0].sy = (float)rc->top;
    v[0].sz = 0.000001f; v[0].rhw = 0.999999f;
    v[0].tu = 0.0f; v[0].tv = 0.0f; v[0].color = 0xFFFFFFFF;
    v[1].sx = (float)rc->right; v[1].sy = (float)rc->top;
    v[1].sz = 0.000001f; v[1].rhw = 0.999999f;
    v[1].tu = 0.0f; v[1].tv = 0.0f; v[1].color = 0xFFFFFFFF;
    v[2].sx = (float)rc->right; v[2].sy = (float)rc->bottom;
    v[2].sz = 0.000001f; v[2].rhw = 0.999999f;
    v[2].tu = 0.0f; v[2].tv = 0.0f; v[2].color = 0xFFFFFFFF;
    v[3].sx = (float)rc->left; v[3].sy = (float)rc->bottom;
    v[3].sz = 0.000001f; v[3].rhw = 0.999999f;
    v[3].tu = 0.0f; v[3].tv = 0.0f; v[3].color = 0xFFFFFFFF;
    v[4].sx = (float)rc->left; v[4].sy = (float)rc->top;
    v[4].sz = 0.000001f; v[4].rhw = 0.999999f;
    v[4].tu = 0.0f; v[4].tv = 0.0f; v[4].color = 0xFFFFFFFF;
    hr = m_device->DrawPrimitive(D3DPT_LINESTRIP, D3DFVF_TLVERTEX, v, 5, 0);
    g_facesDrawn++;
    hr = m_device->DrawPrimitive(D3DPT_POINTLIST, D3DFVF_TLVERTEX, &v[2], 1, 0);
    g_facesDrawn++;
    v[0].sx = (float)(rc->left + 1); v[0].sy = (float)(rc->top + 1);
    v[0].sz = 0.000001f; v[0].rhw = 0.999999f;
    v[0].tu = 0.0f; v[0].tv = 0.0f; v[0].color = 0x80FFFFFF;
    v[1].sx = (float)(rc->right - 1); v[1].sy = (float)(rc->top + 1);
    v[1].sz = 0.000001f; v[1].rhw = 0.999999f;
    v[1].tu = 0.0f; v[1].tv = 0.0f; v[1].color = 0x80FFFFFF;
    v[2].sx = (float)(rc->right - 1); v[2].sy = (float)(rc->bottom - 1);
    v[2].sz = 0.000001f; v[2].rhw = 0.999999f;
    v[2].tu = 0.0f; v[2].tv = 0.0f; v[2].color = 0x80FFFFFF;
    v[3].sx = (float)(rc->left + 1); v[3].sy = (float)(rc->bottom - 1);
    v[3].sz = 0.000001f; v[3].rhw = 0.999999f;
    v[3].tu = 0.0f; v[3].tv = 0.0f; v[3].color = 0x80FFFFFF;
    v[4].sx = (float)(rc->left + 1); v[4].sy = (float)(rc->top + 1);
    v[4].sz = 0.0000001f; v[4].rhw = 0.999999f;
    v[4].tu = 0.0f; v[4].tv = 0.0f; v[4].color = 0x80FFFFFF;
    hr = m_device->DrawPrimitive(D3DPT_LINESTRIP, D3DFVF_TLVERTEX, v, 5, 0);
    g_facesDrawn++;
    hr = m_device->DrawPrimitive(D3DPT_POINTLIST, D3DFVF_TLVERTEX, &v[2], 1, 0);
    g_facesDrawn++;
    m_device->SetRenderState(D3DRENDERSTATE_ZENABLE, g_zBufferEnabled);
    m_device->SetRenderState(D3DRENDERSTATE_ALPHAREF, 0xF0);
}


// The outline of `rect` in one colour.
void CRC::DrawFrame(RECT* rect, DWORD colour)
{
    HRESULT hr;
    CScreenVertex v[5];
    m_device->SetRenderState(D3DRENDERSTATE_ZENABLE, FALSE);
    m_device->SetRenderState(D3DRENDERSTATE_ALPHAREF, 1);
    m_device->SetRenderState(D3DRENDERSTATE_ALPHATESTENABLE, FALSE);
    hr = m_device->SetTexture(0, NULL);
    v[0].sx = (float)rect->left; v[0].sy = (float)rect->top;
    v[0].sz = 0.000001f; v[0].rhw = 0.999999f;
    v[0].tu = 0.0f; v[0].tv = 0.0f; v[0].color = colour;
    v[1].sx = (float)rect->right; v[1].sy = (float)rect->top;
    v[1].sz = 0.000001f; v[1].rhw = 0.999999f;
    v[1].tu = 0.0f; v[1].tv = 0.0f; v[1].color = colour;
    v[2].sx = (float)rect->right; v[2].sy = (float)rect->bottom;
    v[2].sz = 0.000001f; v[2].rhw = 0.999999f;
    v[2].tu = 0.0f; v[2].tv = 0.0f; v[2].color = colour;
    v[3].sx = (float)rect->left; v[3].sy = (float)rect->bottom;
    v[3].sz = 0.000001f; v[3].rhw = 0.999999f;
    v[3].tu = 0.0f; v[3].tv = 0.0f; v[3].color = colour;
    v[4].sx = (float)rect->left; v[4].sy = (float)rect->top;
    v[4].sz = 0.000001f; v[4].rhw = 0.999999f;
    v[4].tu = 0.0f; v[4].tv = 0.0f; v[4].color = colour;
    for (int idx = 0; idx < 5; idx++)
        v[idx].specular = 0xFFFFFFFF;
    hr = m_device->DrawPrimitive(D3DPT_LINESTRIP, D3DFVF_TLVERTEX, v, 5, 0);
    g_facesDrawn++;
    hr = m_device->DrawPrimitive(D3DPT_POINTLIST, D3DFVF_TLVERTEX, &v[2], 1, 0);
    g_facesDrawn++;
    m_device->SetRenderState(D3DRENDERSTATE_ZENABLE, g_zBufferEnabled);
    m_device->SetRenderState(D3DRENDERSTATE_ALPHAREF, 0xF0);
}


// One line in screen pixels.
void CRC::DrawLine(int x0, int y0, int x1, int y1, DWORD colour)
{
    HRESULT hr;
    CScreenVertex v[2];
    m_device->SetRenderState(D3DRENDERSTATE_ZENABLE, FALSE);
    m_device->SetRenderState(D3DRENDERSTATE_ALPHAREF, 1);
    m_device->SetRenderState(D3DRENDERSTATE_ALPHATESTENABLE, FALSE);
    hr = m_device->SetTexture(0, NULL);
    v[0].sx = (float)x0; v[0].sy = (float)y0;
    v[0].sz = 0.000001f; v[0].rhw = 0.999999f;
    v[0].tu = 0.0f; v[0].tv = 0.0f; v[0].color = colour;
    v[1].sx = (float)x1; v[1].sy = (float)y1;
    v[1].sz = 0.000001f; v[1].rhw = 0.999999f;
    v[1].tu = 0.0f; v[1].tv = 0.0f; v[1].color = colour;
    hr = m_device->DrawPrimitive(D3DPT_LINESTRIP, D3DFVF_TLVERTEX, v, 2, 0);
    g_facesDrawn++;
    m_device->SetRenderState(D3DRENDERSTATE_ZENABLE, g_zBufferEnabled);
    m_device->SetRenderState(D3DRENDERSTATE_ALPHAREF, 0xF0);
}


// One untextured triangle from three screen vertices.
void CRC::FillTriangle(CScreenVertex* v)
{
    HRESULT hr;
    m_device->SetRenderState(D3DRENDERSTATE_ZENABLE, FALSE);
    m_device->SetRenderState(D3DRENDERSTATE_ALPHAREF, 1);
    m_device->SetRenderState(D3DRENDERSTATE_ALPHATESTENABLE, FALSE);
    hr = m_device->SetTexture(0, NULL);
    hr = m_device->DrawPrimitive(D3DPT_TRIANGLESTRIP, D3DFVF_TLVERTEX, v, 3, 0);
    g_facesDrawn++;
    m_device->SetRenderState(D3DRENDERSTATE_ZENABLE, g_zBufferEnabled);
    m_device->SetRenderState(D3DRENDERSTATE_ALPHAREF, 0xF0);
}


// An untextured rectangle shaded from `colourTop` on the left
// To `colourBottom` on the right (the names follow the callers).
void CRC::FillRect(RECT* rect, DWORD colourTop, DWORD colourBottom)
{
    CScreenVertex v[4];
    HRESULT hr;
    v[0].sx = (float)rect->left; v[0].sy = (float)rect->top;
    v[0].sz = 0.000001f; v[0].rhw = 0.999999f;
    v[0].tu = 0.0f; v[0].tv = 0.0f; v[0].color = colourTop;
    v[1].sx = (float)rect->right; v[1].sy = (float)rect->top;
    v[1].sz = 0.000001f; v[1].rhw = 0.999999f;
    v[1].tu = 0.0f; v[1].tv = 0.0f; v[1].color = colourBottom;
    v[2].sx = (float)rect->left; v[2].sy = (float)rect->bottom;
    v[2].sz = 0.000001f; v[2].rhw = 0.999999f;
    v[2].tu = 0.0f; v[2].tv = 0.0f; v[2].color = colourTop;
    v[3].sx = (float)rect->right; v[3].sy = (float)rect->bottom;
    v[3].sz = 0.000001f; v[3].rhw = 0.999999f;
    v[3].tu = 0.0f; v[3].tv = 0.0f; v[3].color = colourBottom;
    for (int idx = 0; idx < 4; idx++)
        v[idx].specular = 0xFFFFFFFF;
    m_device->SetRenderState(D3DRENDERSTATE_ZENABLE, FALSE);
    m_device->SetRenderState(D3DRENDERSTATE_ALPHAREF, 1);
    m_device->SetRenderState(D3DRENDERSTATE_ALPHATESTENABLE, FALSE);
    hr = m_device->SetTexture(0, NULL);
    hr = m_device->DrawPrimitive(D3DPT_TRIANGLESTRIP, D3DFVF_TLVERTEX, v, 4, 0);
    g_facesDrawn++;
    m_device->SetRenderState(D3DRENDERSTATE_ZENABLE, g_zBufferEnabled);
    m_device->SetRenderState(D3DRENDERSTATE_ALPHAREF, 0xF0);
}


int CRC::Lock()
{
    m_lockSurface = g_h.GetRenderTarget();
    DDSURFACEDESC2 ddsd;
    memset(&ddsd, 0, sizeof(ddsd));
    ddsd.dwSize = sizeof(ddsd);
    HRESULT hr = m_lockSurface->Lock(0, &ddsd, DDLOCK_WAIT, 0);
    if (hr == DD_OK)
    {
        g_pixels = (WORD*)ddsd.lpSurface;
        g_pitch = ddsd.lPitch / 2;
    }
    else
    {
        switch (hr)
        {
        case DDERR_INVALIDOBJECT:
            ShowError("DDERR_INVALIDOBJECT");
            break;
        case DDERR_INVALIDPARAMS:
            ShowError("DDERR_INVALIDPARAMS");
            break;
        case DDERR_OUTOFMEMORY:
            ShowError("DDERR_OUTOFMEMORY");
            break;
        case DDERR_SURFACEBUSY:
            ShowError("DDERR_SURFACEBUSY");
            break;
        case DDERR_SURFACELOST:
            return 0;
        case DDERR_WASSTILLDRAWING:
            ShowError("DDERR_WASSTILLDRAWING");
            break;
        default:
            ShowError("unknown error");
            break;
        }
    }
    g_backBufferLocked = 1;
    return 1;
}

// Push the fog settings to the device once they changed: table
// Fog when the card has it (with fixed 0.95..1.0 depths unless it does
// W-fog), else vertex fog (with range fog when offered). The two depths
// From DepthFromRhw are computed and never used.
void CRC::ApplyFog()
{
    if (m_fogDirty == 0)
        return;
    if (g_fogRender && g_fogEnabled) {
        DWORD cap = g_h.GetDeviceDesc().dpcTriCaps.dwRasterCaps;
        int tbl = (cap & D3DPRASTERCAPS_FOGTABLE) != 0;
        int fogVs = (cap & D3DPRASTERCAPS_FOGVERTEX) != 0;
        int rfog = (cap & D3DPRASTERCAPS_FOGRANGE) != 0;
        int canW = (cap & D3DPRASTERCAPS_WFOG) != 0;
        m_device->SetRenderState(D3DRENDERSTATE_FOGENABLE, TRUE);
        m_device->SetRenderState(D3DRENDERSTATE_FOGCOLOR, g_fogColor);
        float start = g_fogStart * 0.6f * (FAR_PLANE - CLIP_NEAR) + CLIP_NEAR;
        float fe = (FAR_PLANE - CLIP_NEAR) * g_fogEnd + CLIP_NEAR;
        float wBeg = 1.0f / start;
        float zn = DepthFromRhw(wBeg);
        float rEnd = 1.0f / fe;
        float zFar = DepthFromRhw(rEnd);
        if (tbl) {
            if (!canW) {
                start = 0.95f;
                fe = 1.0f;
            }
            m_device->SetRenderState(D3DRENDERSTATE_FOGVERTEXMODE, D3DFOG_NONE);
            m_device->SetRenderState(D3DRENDERSTATE_FOGTABLEMODE, D3DFOG_LINEAR);
            m_device->SetRenderState(D3DRENDERSTATE_FOGTABLESTART, *(DWORD*)&start);
            m_device->SetRenderState(D3DRENDERSTATE_FOGTABLEEND, *(DWORD*)&fe);
        } else if (fogVs) {
            m_device->SetRenderState(D3DRENDERSTATE_FOGTABLEMODE, D3DFOG_NONE);
            m_device->SetRenderState(D3DRENDERSTATE_FOGVERTEXMODE, D3DFOG_LINEAR);
            m_device->SetRenderState(D3DRENDERSTATE_FOGTABLESTART, *(DWORD*)&start);
            m_device->SetRenderState(D3DRENDERSTATE_FOGTABLEEND, *(DWORD*)&fe);
            if (rfog)
                m_device->SetRenderState(D3DRENDERSTATE_RANGEFOGENABLE, TRUE);
        }
    }
    m_fogDirty = 0;
}

void CRC::Present()
{
    m_frame++;
    g_facesDrawn = 0;
    g_h.ShowFrame();
}

void CRC::Unlock()
{
    g_backBufferLocked = 0;
    m_lockSurface->Unlock(0);
}

void __fastcall LoadDoubleByteFont(const char* name)
{
#if defined(ARC_RELEASE_ROTP) || defined(ARC_FAMILY_2001)
    // RotP: open name with no check, read
    // 0xB9E38 into g_glyphsArcfont, close; sprintf "%sfont\\jamo.fnt"
    // with g_basePath, open, ShowError on failure (no return),
    // read 0x75B4 into g_glyphsJamo. int ok is at function scope
    // and CDataFile/text live in an inner block so /Od places ok
    // at a small stack offset.
    int ok;
    {
        CDataFile file;
        char text[256];
        file.Open(name, 0);
        file.Read(g_glyphsArcfont, sizeof(g_glyphsArcfont));
        file.Close();
        sprintf(text, "%sfont\\jamo.fnt", g_basePath);
        ok = file.Open(text, 0);
        if (ok == 0)
            ShowError("font\\jamo.fnt \xb0\xa1 \xbe\xf8\xbd\xc0\xb4\xcf\xb4\xd9");
        file.Read(g_glyphsJamo, sizeof(g_glyphsJamo));
        file.Close();
    }
#else
    CDataFile file;
    int ok = file.Open(name, 0);
    if (ok == 0)
    {
        char text[256];
        sprintf(text, "%s \xb0\xa1\x20\xbe\xf8\xbd\xc0\xb4\xcf\xb4\xd9", name);   // "%s does not exist"
        ShowError(text);
        return;
    }
    file.Read(g_glyphs2, sizeof(g_glyphs2));
    file.Close();
#endif
}

#if defined(ARC_RELEASE_ROTP) || defined(ARC_FAMILY_2001)
// RotP: open arcfonth.dat with no check,
// Read 0x182A60 into g_glyphsHanja, close. Same shape as
// LoadSingleByteFont without the widths Read.
void __fastcall LoadHanjaFont(const char* name)
{
    CDataFile file;
    file.Open(name, 0);
    file.Read(g_glyphsHanja, sizeof(g_glyphsHanja));
    file.Close();
}
#endif

void __fastcall LoadSingleByteFont(const char* name)
{
    CDataFile file;
    file.Open(name, 0);
    file.Read(g_glyphs1, sizeof(g_glyphs1));
    file.Read(g_charWidths, sizeof(g_charWidths));
    file.Close();
}

void CRC::DrawStringRight0(int x, int y, const char* text, int clip,
                           int r, int g, int b)
{
    int w = 0;
    const char* str = text;
    BYTE c;
    while (*text)
    {
        c = *text++;
        if (c & 0x80)
        {
            text++;
#if defined(ARC_RELEASE_ROTP) || defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
            w += 17;
#else
            w += 15;
#endif
        }
        else if (c == '&')
            text++;
        else
            w += g_charWidths[c];
    }
    DrawString(x - w, y, str, clip, r, g, b);
}

// The bitmap-font text loop. A lead byte of 0x81 and up takes the next byte as its trail and
// Draws a 15-pixel double-byte glyph (a lead byte of exactly 0x80 also
// Skips its trail and advances 15 but draws nothing); "&" plus a letter
// Sets the colour, "<%" and "%>" switch to yellow and back to white, and
// "_" is a blank of the underscore's width.
void CRC::DrawString(int x, int y, const char* text, int clip,
                     int r, int g, int b)
{
#if defined(ARC_RELEASE_ROTP) || defined(ARC_FAMILY_2001)
    BYTE c;
#endif
    while (*text)
    {
#if defined(ARC_RELEASE_ROTP) || defined(ARC_FAMILY_2001)
        c = *text++;
#else
        BYTE c = *text++;
#endif
        if (c & 0x80)
        {
#if defined(ARC_RELEASE_ROTP) || defined(ARC_FAMILY_2001)
            int glyph;
            int trail;
            if (c > 0xCA)
            {
                glyph = KsGlyphHanja(c, *text);
                if (glyph < 0x1318)
                    DrawGlyphHanja(x, y, glyph, r, g, b, clip);
            }
            else if (c == 0xA4)
            {
                trail = (BYTE)*text;
                DrawGlyphJamo(x, y, trail - 0xA1, r, g, b, clip);
            }
            else
            {
                glyph = KsGlyphHangul(c, *text);
                if (glyph < 0x92E)
                    DrawGlyphHangul(x, y, glyph, r, g, b, clip);
            }
            text++;
            x += 17;
#else
            if (c >= 0x81)
            {
                int glyph = SjisGlyph(c, *text);
                DrawGlyph2(x, y, glyph, r, g, b, clip);
            }
            text++;
#if defined(ARC_RELEASE_CHINA)
            // China: the double-byte advance is 17, as in DrawStringInv.
            x += 17;
#else
            x += 15;
#endif
#endif
        }
        else if (c == '&')
        {
            switch (*text++)
            {
            case 'r': r = 255; g = 0;   b = 0;   break;
            case 'g': r = 0;   g = 255; b = 0;   break;
            case 'b': r = 0;   g = 0;   b = 255; break;
            case 'y': r = 255; g = 255; b = 0;   break;
            case 's': r = 0;   g = 255; b = 255; break;
            case 'm': r = 255; g = 0;   b = 255; break;
            case 'e': r = 0x88; g = 0x88; b = 0x88; break;
            case 'w': r = 255; g = 255; b = 255; break;
            }
        }
        else if (c == '<')
        {
            if (*text == '%')
            {
                r = 255; g = 255; b = 0;
                text++;
            }
        }
        else if (c == '%')
        {
            if (*text == '>')
            {
                r = 255; g = 255; b = 255;
                text++;
            }
        }
        else
        {
            if (c != '_')
                DrawGlyph1(x, y, c, r, g, b, clip);
            x += g_charWidths[c];
        }
    }
}

// DrawStringInv with the text's right edge at x. The width
// Skips "&x" but not "<%" / "%>" (bug).
void CRC::DrawStringRight(int x, int y, const char* text, int clip,
                          int r, int g, int b)
{
    int w = 0;
    const char* str = text;
    BYTE c;
    while (*text)
    {
        c = *text++;
        if (c & 0x80)
        {
            text++;
#if defined(ARC_RELEASE_ROTP) || defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
            w += 17;
#else
            w += 15;
#endif
        }
        else if (c == '&')
            text++;
        else
            w += g_charWidths[c];
    }
    DrawStringInv(x - w, y, str, clip, r, g, b);
}

// DrawString with the colour inverted (255 - r, ...); single
// Bytes go to the inverted glyph slot, double bytes to the normal one.
void CRC::DrawStringInv(int x, int y, const char* text, int clip,
                        int r, int g, int b)
{
#if defined(ARC_RELEASE_ROTP) || defined(ARC_FAMILY_2001)
    BYTE c;
#endif
    while (*text)
    {
#if defined(ARC_RELEASE_ROTP) || defined(ARC_FAMILY_2001)
        c = *text++;
#else
        BYTE c = *text++;
#endif
        if (c & 0x80)
        {
#if defined(ARC_FAMILY_2001)
            // The 2001 family uses the inverted slots [11]/[9]/[10],
            // no glyph bound checks, and
            // the trail byte is skipped only for Hanja and Hangul. The jamo branch does not advance,
            // so its trail byte is read again as the next character.
            if (c > 0xCA)
                DrawGlyphHanjaInv(x, y, KsGlyphHanja(c, *text++), 255 - r, 255 - g, 255 - b, clip);
            else if (c == 0xA4)
                DrawGlyphJamoInv(x, y, (BYTE)*text - 0xA1, r, g, b, clip);
            else
                DrawGlyphHangulInv(x, y, KsGlyphHangul(c, *text++), 255 - r, 255 - g, 255 - b, clip);
            x += 17;
#elif defined(ARC_RELEASE_ROTP)
            int glyph;
            int trail;
            if (c > 0xCA)
            {
                glyph = KsGlyphHanja(c, *text);
                if (glyph < 0x1318)
                    DrawGlyphHanja(x, y, glyph, 255 - r, 255 - g, 255 - b, clip);
            }
            else if (c == 0xA4)
            {
                trail = (BYTE)*text;
                DrawGlyphJamo(x, y, trail - 0xA1, r, g, b, clip);
            }
            else
            {
                glyph = KsGlyphHangul(c, *text);
                if (glyph < 0x92E)
                    DrawGlyphHangul(x, y, glyph, 255 - r, 255 - g, 255 - b, clip);
            }
            text++;
            x += 17;
#else
            if (c >= 0x81)
            {
                int glyph = SjisGlyph(c, *text);
                DrawGlyph2(x, y, glyph, 255 - r, 255 - g, 255 - b, clip);
            }
            text++;
#if defined(ARC_RELEASE_CHINA)
            // China: the
            // double-byte advance is 17, not 15.
            x += 17;
#else
            x += 15;
#endif
#endif
        }
        else if (c == '&')
        {
            switch (*text++)
            {
            case 'r': r = 255; g = 0;   b = 0;   break;
            case 'g': r = 0;   g = 255; b = 0;   break;
            case 'b': r = 0;   g = 0;   b = 255; break;
            case 'y': r = 255; g = 255; b = 0;   break;
            case 's': r = 0;   g = 255; b = 255; break;
            case 'm': r = 255; g = 0;   b = 255; break;
            case 'e': r = 0x88; g = 0x88; b = 0x88; break;
            case 'w': r = 255; g = 255; b = 255; break;
            }
        }
        else if (c == '<')
        {
            if (*text == '%')
            {
                r = 255; g = 255; b = 0;
                text++;
            }
        }
        else if (c == '%')
        {
            if (*text == '>')
            {
                r = 255; g = 255; b = 255;
                text++;
            }
        }
        else
        {
            if (c != '_')
                DrawGlyph1Inv(x, y, c, 255 - r, 255 - g, 255 - b, clip);
            x += g_charWidths[c];
        }
    }
}

// The DrawString width of `text` (RC.h); like the right-aligned
// Drawers it skips "&x" but counts "<%" and "%>" (bug).
int __fastcall GetStringWidth(const char* text)
{
    int w = 0;
    BYTE c;
    while (*text)
    {
        c = *text++;
        if (c & 0x80)
        {
            text++;
#if defined(ARC_RELEASE_ROTP) || defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
            w += 17;
#else
            w += 15;
#endif
        }
        else if (c == '&')
            text++;
        else
            w += g_charWidths[c];
    }
    return w;
}


void CRC::SetClip(int left, int top, int right, int bottom)
{
    m_clip.left = left;
    m_clip.top = top;
    m_clip.right = right;
    m_clip.bottom = bottom;
    m_clipOn = 1;
}

void CRC::ResetClip()
{
    m_clip.left = 0;
    m_clip.top = 0;
    m_clip.right = m_width;
    m_clip.bottom = m_height;
    m_clipOn = 0;
}

HRESULT CRC::MakeThumbnail()
{
    IDirectDrawSurface4* pSurface4 = 0;
    DDSURFACEDESC2 ddsd;
    D3DUtil_InitSurfaceDesc(ddsd, 0, 0);
    ddsd.dwFlags = DDSD_CAPS | DDSD_HEIGHT | DDSD_WIDTH;
    ddsd.ddsCaps.dwCaps = DDSCAPS_SYSTEMMEMORY;
    ddsd.dwWidth = 220;
    ddsd.dwHeight = 180;
    if (FAILED(g_h.GetDirectDraw()->CreateSurface(&ddsd, &pSurface4, 0)))
    {
        ShowError("Create tmp Surface Fail");
        return E_FAIL;
    }
    RECT srcRect, thumbRect;
    thumbRect.left = srcRect.left = 0;
    thumbRect.top = srcRect.top = 0;
    thumbRect.right = 220;
    thumbRect.bottom = 180;
    srcRect.right = m_width;
    srcRect.bottom = m_height;
    HRESULT result = pSurface4->Blt(&thumbRect, g_h.GetRenderTarget(), &srcRect, DDBLT_WAIT, 0);
    if (result != DD_OK)
        ShowError("Blt Error");

    std::list<WORD*>::iterator iter = m_thumbRows.begin();
    while (iter != m_thumbRows.end())
    {
        delete *iter;
#if !defined(ARC_FAMILY_2001)
        // The 2001 family does not store NULL after the delete.
        *iter = 0;
#endif
        iter++;
    }
    m_thumbRows.erase(m_thumbRows.begin(), m_thumbRows.end());

    pSurface4->Lock(0, &ddsd, DDLOCK_READONLY | DDLOCK_WAIT, 0);
    int width = 220;
    int height = 180;
    WORD* bits = (WORD*)ddsd.lpSurface;
    int rowStride = ddsd.lPitch / 2;
    for (int j = height - 1; j >= 0; j--)
    {
        WORD* row = new WORD[width];
        WORD* ln = bits + j * rowStride;
        memcpy(row, ln, width * 2);
        m_thumbRows.push_back(row);
    }
    pSurface4->Unlock(0);
    if (pSurface4)
    {
        pSurface4->Release();
        pSurface4 = 0;
    }
    return 1;
}

// One palette frame as a 4-vertex strip from (x, y) to
// (x + w * scale, y + h * scale); with an angle the corners are turned
// About the frame centre and drawn by DrawSprQuad.
void CRC::DrawSprFrame(int x, int y, CSprFrame* frame, float scale,
                       int angle, DWORD argb, int zWrite)
{
    if (angle)
    {
        float c = cos(DegToRad(angle));
        float s = sin(DegToRad(angle));
        int x0 = -frame->m_width / 2 * scale;
        int y0 = -frame->m_height / 2 * scale;
        int x1 = frame->m_width / 2 * scale;
        int y1 = frame->m_height / 2 * scale;
        DrawSprQuad((int)(x + (x0 * c - y0 * s)), (int)(y + (x0 * s + y0 * c)),
                    (int)(x + (x1 * c - y0 * s)), (int)(y + (x1 * s + y0 * c)),
                    (int)(x + (x1 * c - y1 * s)), (int)(y + (x1 * s + y1 * c)),
                    (int)(x + (x0 * c - y1 * s)), (int)(y + (x0 * s + y1 * c)),
                    frame, argb, 1);
    }
    else
    {
        if (zWrite)
            m_device->SetRenderState(D3DRENDERSTATE_ZWRITEENABLE, TRUE);
        else
            m_device->SetRenderState(D3DRENDERSTATE_ZWRITEENABLE, FALSE);
        m_device->SetRenderState(D3DRENDERSTATE_ALPHAREF, 1);
        m_device->SetRenderState(D3DRENDERSTATE_ALPHATESTENABLE, FALSE);
        m_device->SetTextureStageState(0, D3DTSS_MINFILTER, D3DTFN_POINT);
        m_device->SetTextureStageState(0, D3DTSS_MAGFILTER, D3DTFG_POINT);
        if (g_o)
        {
            g_sharedDecal.Upload(frame->m_width, frame->m_height, frame->m_pixels, -1);
            g_sharedDecal.Bind();
        }
        else
            frame->m_decal.Bind();
        CScreenVertex v[4];
        if (g_o)
        {
            v[0].sx = (float)x;
            v[0].sy = (float)y;
            v[0].sz = 0.00001f;
            v[0].rhw = 0.999999f;
            v[0].tu = g_texelOffset / g_sharedDecal.m_width;
            v[0].tv = g_texelOffset / g_sharedDecal.m_height;
            v[0].color = argb;
            v[1].sx = x + frame->m_width * scale;
            v[1].sy = (float)y;
            v[1].sz = 0.00001f;
            v[1].rhw = 0.999999f;
            v[1].tu = (frame->GetWidth() + g_texelOffset) / g_sharedDecal.m_width;
            v[1].tv = g_texelOffset / g_sharedDecal.m_height;
            v[1].color = argb;
            v[2].sx = (float)x;
            v[2].sy = y + frame->m_height * scale;
            v[2].sz = 0.00001f;
            v[2].rhw = 0.999999f;
            v[2].tu = g_texelOffset / g_sharedDecal.m_width;
            v[2].tv = (frame->GetHeight() + g_texelOffset) / g_sharedDecal.m_height;
            v[2].color = argb;
            v[3].sx = x + frame->m_width * scale;
            v[3].sy = y + frame->m_height * scale;
            v[3].sz = 0.00001f;
            v[3].rhw = 0.999999f;
            v[3].tu = (frame->GetWidth() + g_texelOffset) / g_sharedDecal.m_width;
            v[3].tv = (frame->GetHeight() + g_texelOffset) / g_sharedDecal.m_height;
            v[3].color = argb;
        }
        else
        {
            v[0].sx = (float)x;
            v[0].sy = (float)y;
            v[0].sz = 0.00001f;
            v[0].rhw = 0.999999f;
            v[0].tu = g_texelOffset / frame->m_decal.m_width;
            v[0].tv = g_texelOffset / frame->m_decal.m_height;
            v[0].color = argb;
            v[1].sx = x + frame->m_width * scale;
            v[1].sy = (float)y;
            v[1].sz = 0.00001f;
            v[1].rhw = 0.999999f;
            v[1].tu = (frame->GetWidth() + g_texelOffset) / frame->m_decal.m_width;
            v[1].tv = g_texelOffset / frame->m_decal.m_height;
            v[1].color = argb;
            v[2].sx = (float)x;
            v[2].sy = y + frame->m_height * scale;
            v[2].sz = 0.00001f;
            v[2].rhw = 0.999999f;
            v[2].tu = g_texelOffset / frame->m_decal.m_width;
            v[2].tv = (frame->GetHeight() + g_texelOffset) / frame->m_decal.m_height;
            v[2].color = argb;
            v[3].sx = x + frame->m_width * scale;
            v[3].sy = y + frame->m_height * scale;
            v[3].sz = 0.00001f;
            v[3].rhw = 0.999999f;
            v[3].tu = (frame->GetWidth() + g_texelOffset) / frame->m_decal.m_width;
            v[3].tv = (frame->GetHeight() + g_texelOffset) / frame->m_decal.m_height;
            v[3].color = argb;
        }
        for (int idx = 0; idx < 4; idx++)
            v[idx].specular = 0xFFFFFFFF;
        m_device->DrawPrimitive(D3DPT_TRIANGLESTRIP, D3DFVF_TLVERTEX, v, 4, 0);
        g_facesDrawn++;
        m_device->SetRenderState(D3DRENDERSTATE_ALPHAREF, 0xF0);
        m_device->SetRenderState(D3DRENDERSTATE_ZWRITEENABLE, TRUE);
    }
}

// DrawSprFrame with the right edge 64 pixels further out, so
// The frame is stretched 64 pixels wider; only DrawAct2 uses it.
void CRC::DrawSprFrameWide(int x, int y, CSprFrame* frame, float scale,
                           int angle, DWORD argb, int zWrite)
{
    if (angle)
    {
        float c = cos(DegToRad(angle));
        float s = sin(DegToRad(angle));
        int x0 = -frame->m_width / 2 * scale;
        int y0 = -frame->m_height / 2 * scale;
        int x1 = frame->m_width / 2 * scale;
        int y1 = frame->m_height / 2 * scale;
        DrawSprQuad((int)(x + (x0 * c - y0 * s)), (int)(y + (x0 * s + y0 * c)),
                    (int)(x + (x1 * c - y0 * s)), (int)(y + (x1 * s + y0 * c)),
                    (int)(x + (x1 * c - y1 * s)), (int)(y + (x1 * s + y1 * c)),
                    (int)(x + (x0 * c - y1 * s)), (int)(y + (x0 * s + y1 * c)),
                    frame, argb, 1);
    }
    else
    {
        if (zWrite)
            m_device->SetRenderState(D3DRENDERSTATE_ZWRITEENABLE, TRUE);
        else
            m_device->SetRenderState(D3DRENDERSTATE_ZWRITEENABLE, FALSE);
        m_device->SetRenderState(D3DRENDERSTATE_ALPHAREF, 1);
        m_device->SetRenderState(D3DRENDERSTATE_ALPHATESTENABLE, FALSE);
        m_device->SetTextureStageState(0, D3DTSS_MINFILTER, D3DTFN_POINT);
        m_device->SetTextureStageState(0, D3DTSS_MAGFILTER, D3DTFG_POINT);
        if (g_o)
        {
            g_sharedDecal.Upload(frame->m_width, frame->m_height, frame->m_pixels, -1);
            g_sharedDecal.Bind();
        }
        else
            frame->m_decal.Bind();
        CScreenVertex v[4];
        if (g_o)
        {
            v[0].sx = (float)x;
            v[0].sy = (float)y;
            v[0].sz = 0.00001f;
            v[0].rhw = 0.999999f;
            v[0].tu = g_texelOffset / g_sharedDecal.m_width;
            v[0].tv = g_texelOffset / g_sharedDecal.m_height;
            v[0].color = argb;
            v[1].sx = x + frame->m_width * scale + 64.0f;
            v[1].sy = (float)y;
            v[1].sz = 0.00001f;
            v[1].rhw = 0.999999f;
            v[1].tu = (frame->GetWidth() + g_texelOffset) / g_sharedDecal.m_width;
            v[1].tv = g_texelOffset / g_sharedDecal.m_height;
            v[1].color = argb;
            v[2].sx = (float)x;
            v[2].sy = y + frame->m_height * scale;
            v[2].sz = 0.00001f;
            v[2].rhw = 0.999999f;
            v[2].tu = g_texelOffset / g_sharedDecal.m_width;
            v[2].tv = (frame->GetHeight() + g_texelOffset) / g_sharedDecal.m_height;
            v[2].color = argb;
            v[3].sx = x + frame->m_width * scale + 64.0f;
            v[3].sy = y + frame->m_height * scale;
            v[3].sz = 0.00001f;
            v[3].rhw = 0.999999f;
            v[3].tu = (frame->GetWidth() + g_texelOffset) / g_sharedDecal.m_width;
            v[3].tv = (frame->GetHeight() + g_texelOffset) / g_sharedDecal.m_height;
            v[3].color = argb;
        }
        else
        {
            v[0].sx = (float)x;
            v[0].sy = (float)y;
            v[0].sz = 0.00001f;
            v[0].rhw = 0.999999f;
            v[0].tu = g_texelOffset / frame->m_decal.m_width;
            v[0].tv = g_texelOffset / frame->m_decal.m_height;
            v[0].color = argb;
            v[1].sx = x + frame->m_width * scale + 64.0f;
            v[1].sy = (float)y;
            v[1].sz = 0.00001f;
            v[1].rhw = 0.999999f;
            v[1].tu = (frame->GetWidth() + g_texelOffset) / frame->m_decal.m_width;
            v[1].tv = g_texelOffset / frame->m_decal.m_height;
            v[1].color = argb;
            v[2].sx = (float)x;
            v[2].sy = y + frame->m_height * scale;
            v[2].sz = 0.00001f;
            v[2].rhw = 0.999999f;
            v[2].tu = g_texelOffset / frame->m_decal.m_width;
            v[2].tv = (frame->GetHeight() + g_texelOffset) / frame->m_decal.m_height;
            v[2].color = argb;
            v[3].sx = x + frame->m_width * scale + 64.0f;
            v[3].sy = y + frame->m_height * scale;
            v[3].sz = 0.00001f;
            v[3].rhw = 0.999999f;
            v[3].tu = (frame->GetWidth() + g_texelOffset) / frame->m_decal.m_width;
            v[3].tv = (frame->GetHeight() + g_texelOffset) / frame->m_decal.m_height;
            v[3].color = argb;
        }
        for (int idx = 0; idx < 4; idx++)
            v[idx].specular = 0xFFFFFFFF;
        m_device->DrawPrimitive(D3DPT_TRIANGLESTRIP, D3DFVF_TLVERTEX, v, 4, 0);
        g_facesDrawn++;
        m_device->SetRenderState(D3DRENDERSTATE_ALPHAREF, 0xF0);
        m_device->SetRenderState(D3DRENDERSTATE_ZWRITEENABLE, TRUE);
    }
}

// A palette frame on four corners in the order top left, top
// Right, bottom right, bottom left (the turned path of DrawSprFrame).
// Unlike DrawSprFrame the UVs have no half-texel offset.
void CRC::DrawSprQuad(int x0, int y0, int x1, int y1, int x2, int y2,
                      int x3, int y3, CSprFrame* frame, DWORD argb,
                      int zWrite)
{
    if (zWrite)
        m_device->SetRenderState(D3DRENDERSTATE_ZWRITEENABLE, TRUE);
    else
        m_device->SetRenderState(D3DRENDERSTATE_ZWRITEENABLE, FALSE);
    m_device->SetRenderState(D3DRENDERSTATE_ALPHAREF, 1);
    m_device->SetRenderState(D3DRENDERSTATE_ALPHATESTENABLE, FALSE);
    m_device->SetTextureStageState(0, D3DTSS_MINFILTER, D3DTFN_POINT);
    m_device->SetTextureStageState(0, D3DTSS_MAGFILTER, D3DTFG_POINT);
    if (g_o)
    {
        g_sharedDecal.Upload(frame->m_width, frame->m_height, frame->m_pixels, -1);
        g_sharedDecal.Bind();
    }
    else
        frame->m_decal.Bind();
    CScreenVertex v[4];
    if (g_o)
    {
        v[0].sx = (float)x0;
        v[0].sy = (float)y0;
        v[0].sz = 0.000001f;
        v[0].rhw = 0.999999f;
        v[0].tu = 0;
        v[0].tv = 0;
        v[0].color = argb;
        v[1].sx = (float)x1;
        v[1].sy = (float)y1;
        v[1].sz = 0.000001f;
        v[1].rhw = 0.999999f;
        v[1].tu = (float)frame->GetWidth() / g_sharedDecal.m_width;
        v[1].tv = 0;
        v[1].color = argb;
        v[2].sx = (float)x3;
        v[2].sy = (float)y3;
        v[2].sz = 0.000001f;
        v[2].rhw = 0.999999f;
        v[2].tu = 0;
        v[2].tv = (float)frame->GetHeight() / g_sharedDecal.m_height;
        v[2].color = argb;
        v[3].sx = (float)x2;
        v[3].sy = (float)y2;
        v[3].sz = 0.000001f;
        v[3].rhw = 0.999999f;
        v[3].tu = (float)frame->GetWidth() / g_sharedDecal.m_width;
        v[3].tv = (float)frame->GetHeight() / g_sharedDecal.m_height;
        v[3].color = argb;
    }
    else
    {
        v[0].sx = (float)x0;
        v[0].sy = (float)y0;
        v[0].sz = 0.000001f;
        v[0].rhw = 0.999999f;
        v[0].tu = 0;
        v[0].tv = 0;
        v[0].color = argb;
        v[1].sx = (float)x1;
        v[1].sy = (float)y1;
        v[1].sz = 0.000001f;
        v[1].rhw = 0.999999f;
        v[1].tu = (float)frame->GetWidth() / frame->m_decal.m_width;
        v[1].tv = 0;
        v[1].color = argb;
        v[2].sx = (float)x3;
        v[2].sy = (float)y3;
        v[2].sz = 0.000001f;
        v[2].rhw = 0.999999f;
        v[2].tu = 0;
        v[2].tv = (float)frame->GetHeight() / frame->m_decal.m_height;
        v[2].color = argb;
        v[3].sx = (float)x2;
        v[3].sy = (float)y2;
        v[3].sz = 0.000001f;
        v[3].rhw = 0.999999f;
        v[3].tu = (float)frame->GetWidth() / frame->m_decal.m_width;
        v[3].tv = (float)frame->GetHeight() / frame->m_decal.m_height;
        v[3].color = argb;
    }
    for (int idx = 0; idx < 4; idx++)
        v[idx].specular = 0xFFFFFFFF;
    m_device->DrawPrimitive(D3DPT_TRIANGLESTRIP, D3DFVF_TLVERTEX, v, 4, 0);
    g_facesDrawn++;
    m_device->SetRenderState(D3DRENDERSTATE_ALPHAREF, 0xF0);
    m_device->SetRenderState(D3DRENDERSTATE_ZWRITEENABLE, TRUE);
}

// One RGBA frame as a 4-vertex strip with its own texture;
// No depth-write argument and no shared decal. The frames are stored
// Bottom-up, so the top vertices take the high v. The bottom vertices'
// Half-texel v divides by the texture width where the height is meant
// (too small to see). With an angle the corners go
// To DrawRgbaQuad.
void CRC::DrawRgbaFrame(int x, int y, CSprRgbaFrame* frame, float scale,
                        int angle, DWORD argb)
{
    if (angle)
    {
        float c = cos(DegToRad(angle));
        float s = sin(DegToRad(angle));
        int x0 = -frame->m_width / 2 * scale;
        int y0 = -frame->m_height / 2 * scale;
        int x1 = frame->m_width / 2 * scale;
        int y1 = frame->m_height / 2 * scale;
        DrawRgbaQuad((int)(x + (x0 * c - y0 * s)), (int)(y + (x0 * s + y0 * c)),
                     (int)(x + (x1 * c - y0 * s)), (int)(y + (x1 * s + y0 * c)),
                     (int)(x + (x1 * c - y1 * s)), (int)(y + (x1 * s + y1 * c)),
                     (int)(x + (x0 * c - y1 * s)), (int)(y + (x0 * s + y1 * c)),
                     frame, argb);
    }
    else
    {
        m_device->SetRenderState(D3DRENDERSTATE_ALPHAREF, 1);
        m_device->SetRenderState(D3DRENDERSTATE_ALPHATESTENABLE, FALSE);
        m_device->SetTextureStageState(0, D3DTSS_MINFILTER, D3DTFN_POINT);
        m_device->SetTextureStageState(0, D3DTSS_MAGFILTER, D3DTFG_POINT);
        m_device->SetTexture(0, frame->m_texture.m_texture);
        CScreenVertex v[4];
        v[0].sx = (float)x;
        v[0].sy = (float)y;
        v[0].sz = 0.00001f;
        v[0].rhw = 0.999999f;
        v[2].tu = g_texelOffset / frame->m_texture.m_width;
        v[2].tv = g_texelOffset / frame->m_texture.m_width;
        v[0].color = argb;
        v[1].sx = x + frame->m_width * scale;
        v[1].sy = (float)y;
        v[1].sz = 0.00001f;
        v[1].rhw = 0.999999f;
        v[3].tu = (frame->GetWidth() + g_texelOffset) / frame->m_texture.m_width;
        v[3].tv = g_texelOffset / frame->m_texture.m_width;
        v[1].color = argb;
        v[2].sx = (float)x;
        v[2].sy = y + frame->m_height * scale;
        v[2].sz = 0.00001f;
        v[2].rhw = 0.999999f;
        v[0].tu = g_texelOffset / frame->m_texture.m_width;
        v[0].tv = (frame->GetHeight() + g_texelOffset) / frame->m_texture.m_height;
        v[2].color = argb;
        v[3].sx = x + frame->m_width * scale;
        v[3].sy = y + frame->m_height * scale;
        v[3].sz = 0.00001f;
        v[3].rhw = 0.999999f;
        v[1].tu = (frame->GetWidth() + g_texelOffset) / frame->m_texture.m_width;
        v[1].tv = (frame->GetHeight() + g_texelOffset) / frame->m_texture.m_height;
        v[3].color = argb;
        for (int idx = 0; idx < 4; idx++)
            v[idx].specular = 0xFFFFFFFF;
        m_device->DrawPrimitive(D3DPT_TRIANGLESTRIP, D3DFVF_TLVERTEX, v, 4, 0);
        g_facesDrawn++;
        m_device->SetRenderState(D3DRENDERSTATE_ALPHAREF, 0xF0);
    }
}

// An RGBA frame on four corners (the turned path of
// DrawRgbaFrame), bottom-up like it and without the half-texel offset.
void CRC::DrawRgbaQuad(int x0, int y0, int x1, int y1, int x2, int y2,
                       int x3, int y3, CSprRgbaFrame* frame, DWORD argb)
{
    m_device->SetRenderState(D3DRENDERSTATE_ALPHAREF, 1);
    m_device->SetRenderState(D3DRENDERSTATE_ALPHATESTENABLE, FALSE);
    m_device->SetTextureStageState(0, D3DTSS_MINFILTER, D3DTFN_POINT);
    m_device->SetTextureStageState(0, D3DTSS_MAGFILTER, D3DTFG_POINT);
    m_device->SetTexture(0, frame->m_texture.m_texture);
    CScreenVertex v[4];
    v[0].sx = (float)x0;
    v[0].sy = (float)y0;
    v[0].sz = 0.000001f;
    v[0].rhw = 0.999999f;
    v[2].tu = 0;
    v[2].tv = 0;
    v[0].color = argb;
    v[1].sx = (float)x1;
    v[1].sy = (float)y1;
    v[1].sz = 0.000001f;
    v[1].rhw = 0.999999f;
    v[3].tu = (float)frame->GetWidth() / frame->m_texture.m_width;
    v[3].tv = 0;
    v[1].color = argb;
    v[2].sx = (float)x3;
    v[2].sy = (float)y3;
    v[2].sz = 0.000001f;
    v[2].rhw = 0.999999f;
    v[0].tu = 0;
    v[0].tv = (float)frame->GetHeight() / frame->m_texture.m_height;
    v[2].color = argb;
    v[3].sx = (float)x2;
    v[3].sy = (float)y2;
    v[3].sz = 0.000001f;
    v[3].rhw = 0.999999f;
    v[1].tu = (float)frame->GetWidth() / frame->m_texture.m_width;
    v[1].tv = (float)frame->GetHeight() / frame->m_texture.m_height;
    v[3].color = argb;
    for (int idx = 0; idx < 4; idx++)
        v[idx].specular = 0xFFFFFFFF;
    m_device->DrawPrimitive(D3DPT_TRIANGLESTRIP, D3DFVF_TLVERTEX, v, 4, 0);
    g_facesDrawn++;
    m_device->SetRenderState(D3DRENDERSTATE_ALPHAREF, 0xF0);
}

// Palette frame `index` of `spr` at scale 1, upright, with
// Depth writes on; a bad index only shows an error.
void CRC::DrawSpr(int x, int y, CSprRes* spr, int index, DWORD argb)
{
    CSprFrame* frame;
    if (index >= spr->m_count)
    {
        char msg[256];
        sprintf(msg, "Error : Sprite %s, illegal sprId: %d",
                GetResMgr()->FindName(spr).c_str(), index);
        ShowError(msg);
    }
    else
    {
        frame = spr->m_frames[index];
        DrawSprFrame(x, y, frame, 1.0f, 0, argb, 1);
    }
}

// One frame of an .act action, piece by piece (layer tint
// Times argb).
void CRC::DrawAct(int x, int y, CActRes* act, CSprRes* spr, int action,
               int frame, float scale, int angle, DWORD argb, int zWrite)
{
    CActFrame* actFrame;
    int i;
    if (action >= act->GetActionCount())
    {
        char msg[256];
        sprintf(msg, "Error : Action %s, illegal actId: %d",
                GetResMgr()->FindName(act).c_str(), action);
        ShowError(msg);
    }
    else if (frame >= act->GetFrameCount(action))
    {
        char msg[256];
        sprintf(msg, "Error : Action %s, illegal motId: %d",
                GetResMgr()->FindName(act).c_str(), frame);
        ShowError(msg);
    }
    else
    {
        actFrame = act->GetFrame(action, frame);
        for (i = 0; i < actFrame->m_layerCount; i++)
        {
            CActLayer* pLayer = actFrame->m_layers[i];
            DWORD layerA = pLayer->a;
            DWORD baseR = pLayer->r;
            DWORD lGreen = pLayer->g;
            DWORD baseB = pLayer->b;
            DWORD ta = (argb & 0xFF000000) >> 24;
            DWORD tr = (argb & 0x00FF0000) >> 16;
            DWORD tg = (argb & 0x0000FF00) >> 8;
            DWORD tb = argb & 0x000000FF;
            float resA = layerA / 255.0f;
            float r = baseR / 255.0f;
            float finalG = lGreen / 255.0f;
            float b = baseB / 255.0f;
            float fta = ta / 255.0f;
            float ftr = tr / 255.0f;
            float fg = tg / 255.0f;
            float ftb = tb / 255.0f;
            resA *= fta;
            r *= ftr;
            finalG *= fg;
            b *= ftb;
            DWORD color = ((int)(resA * 255.0f) << 24) + ((int)(r * 255.0f) << 16)
                        + ((int)(finalG * 255.0f) << 8) + (int)(b * 255.0f);
            if (pLayer->type == 0)
            {
                CSprFrame* sprFrame = spr->m_frames[pLayer->index];
                if (angle != 0)
                {
                    float c = cos(DegToRad(angle));
                    float s = sin(DegToRad(angle));
                    int x0 = (int)(pLayer->x * scale * pLayer->scale);
                    int y0 = (int)(pLayer->y * scale * pLayer->scale);
                    int x1 = (int)((pLayer->x + sprFrame->m_width - 1) * scale * pLayer->scale);
                    int y1 = (int)((pLayer->y + sprFrame->m_height - 1) * scale * pLayer->scale);
                    DrawSprQuad((int)(x + (x0 * c - y0 * s)), (int)(y + (x0 * s + y0 * c)),
                                (int)(x + (x1 * c - y0 * s)), (int)(y + (x1 * s + y0 * c)),
                                (int)(x + (x1 * c - y1 * s)), (int)(y + (x1 * s + y1 * c)),
                                (int)(x + (x0 * c - y1 * s)), (int)(y + (x0 * s + y1 * c)),
                                spr->m_frames[pLayer->index], color, zWrite);
                }
                else
                {
                    DrawSprFrame((int)(x + pLayer->x * scale * pLayer->scale),
                                 (int)(y + pLayer->y * scale * pLayer->scale),
                                 spr->m_frames[pLayer->index], scale * pLayer->scale,
                                 angle, color, zWrite);
                }
            }
            else
            {
                CSprRgbaFrame* rgbaFrame = spr->m_rgbaFrames[pLayer->index];
                if (angle != 0)
                {
                    float c = cos(DegToRad(angle));
                    float s = sin(DegToRad(angle));
                    int x0 = (int)(pLayer->x * scale * pLayer->scale);
                    int y0 = (int)(pLayer->y * scale * pLayer->scale);
                    int x1 = (int)((pLayer->x + rgbaFrame->m_width - 1) * scale * pLayer->scale);
                    int y1 = (int)((pLayer->y + rgbaFrame->m_height - 1) * scale * pLayer->scale);
                    DrawRgbaQuad((int)(x + (x0 * c - y0 * s)), (int)(y + (x0 * s + y0 * c)),
                                 (int)(x + (x1 * c - y0 * s)), (int)(y + (x1 * s + y0 * c)),
                                 (int)(x + (x1 * c - y1 * s)), (int)(y + (x1 * s + y1 * c)),
                                 (int)(x + (x0 * c - y1 * s)), (int)(y + (x0 * s + y1 * c)),
                                 spr->m_rgbaFrames[pLayer->index], color);
                }
                else
                {
                    DrawRgbaFrame((int)(x + pLayer->x * scale * pLayer->scale),
                                  (int)(y + pLayer->y * scale * pLayer->scale),
                                  spr->m_rgbaFrames[pLayer->index], scale * pLayer->scale,
                                  angle, color);
                }
            }
        }
    }
}

// DrawAct with the unturned palette pieces drawn by
// DrawSprFrameWide.
void CRC::DrawAct2(int x, int y, CActRes* act, CSprRes* spr, int action,
               int frame, float scale, int angle, DWORD argb, int zWrite)
{
    CActFrame* actFrame;
    int i;
    if (action >= act->GetActionCount())
    {
        char msg[256];
        sprintf(msg, "Error : Action %s, illegal actId: %d",
                GetResMgr()->FindName(act).c_str(), action);
        ShowError(msg);
    }
    else if (frame >= act->GetFrameCount(action))
    {
        char msg[256];
        sprintf(msg, "Error : Action %s, illegal motId: %d",
                GetResMgr()->FindName(act).c_str(), frame);
        ShowError(msg);
    }
    else
    {
        actFrame = act->GetFrame(action, frame);
        for (i = 0; i < actFrame->m_layerCount; i++)
        {
            CActLayer* pLayer = actFrame->m_layers[i];
            DWORD layerA = pLayer->a;
            DWORD baseR = pLayer->r;
            DWORD lGreen = pLayer->g;
            DWORD baseB = pLayer->b;
            DWORD ta = (argb & 0xFF000000) >> 24;
            DWORD tr = (argb & 0x00FF0000) >> 16;
            DWORD tg = (argb & 0x0000FF00) >> 8;
            DWORD tb = argb & 0x000000FF;
            float resA = layerA / 255.0f;
            float r = baseR / 255.0f;
            float finalG = lGreen / 255.0f;
            float b = baseB / 255.0f;
            float fta = ta / 255.0f;
            float ftr = tr / 255.0f;
            float fg = tg / 255.0f;
            float ftb = tb / 255.0f;
            resA *= fta;
            r *= ftr;
            finalG *= fg;
            b *= ftb;
            DWORD color = ((int)(resA * 255.0f) << 24) + ((int)(r * 255.0f) << 16)
                        + ((int)(finalG * 255.0f) << 8) + (int)(b * 255.0f);
            if (pLayer->type == 0)
            {
                CSprFrame* sprFrame = spr->m_frames[pLayer->index];
                if (angle != 0)
                {
                    float c = cos(DegToRad(angle));
                    float s = sin(DegToRad(angle));
                    int x0 = (int)(pLayer->x * scale * pLayer->scale);
                    int y0 = (int)(pLayer->y * scale * pLayer->scale);
                    int x1 = (int)((pLayer->x + sprFrame->m_width - 1) * scale * pLayer->scale);
                    int y1 = (int)((pLayer->y + sprFrame->m_height - 1) * scale * pLayer->scale);
                    DrawSprQuad((int)(x + (x0 * c - y0 * s)), (int)(y + (x0 * s + y0 * c)),
                                (int)(x + (x1 * c - y0 * s)), (int)(y + (x1 * s + y0 * c)),
                                (int)(x + (x1 * c - y1 * s)), (int)(y + (x1 * s + y1 * c)),
                                (int)(x + (x0 * c - y1 * s)), (int)(y + (x0 * s + y1 * c)),
                                spr->m_frames[pLayer->index], color, zWrite);
                }
                else
                {
                    DrawSprFrameWide((int)(x + pLayer->x * scale * pLayer->scale),
                                 (int)(y + pLayer->y * scale * pLayer->scale),
                                 spr->m_frames[pLayer->index], scale * pLayer->scale,
                                 angle, color, zWrite);
                }
            }
            else
            {
                CSprRgbaFrame* rgbaFrame = spr->m_rgbaFrames[pLayer->index];
                if (angle != 0)
                {
                    float c = cos(DegToRad(angle));
                    float s = sin(DegToRad(angle));
                    int x0 = (int)(pLayer->x * scale * pLayer->scale);
                    int y0 = (int)(pLayer->y * scale * pLayer->scale);
                    int x1 = (int)((pLayer->x + rgbaFrame->m_width - 1) * scale * pLayer->scale);
                    int y1 = (int)((pLayer->y + rgbaFrame->m_height - 1) * scale * pLayer->scale);
                    DrawRgbaQuad((int)(x + (x0 * c - y0 * s)), (int)(y + (x0 * s + y0 * c)),
                                 (int)(x + (x1 * c - y0 * s)), (int)(y + (x1 * s + y0 * c)),
                                 (int)(x + (x1 * c - y1 * s)), (int)(y + (x1 * s + y1 * c)),
                                 (int)(x + (x0 * c - y1 * s)), (int)(y + (x0 * s + y1 * c)),
                                 spr->m_rgbaFrames[pLayer->index], color);
                }
                else
                {
                    DrawRgbaFrame((int)(x + pLayer->x * scale * pLayer->scale),
                                  (int)(y + pLayer->y * scale * pLayer->scale),
                                  spr->m_rgbaFrames[pLayer->index], scale * pLayer->scale,
                                  angle, color);
                }
            }
        }
    }
}


int CRC::SaveRect(int slot, int left, int top, int right, int bottom)
{
    int width = right - left;
    int height = bottom - top;
    std::list<WORD*>::iterator it = m_saved[slot].begin();
    while (it != m_saved[slot].end())
    {
        delete *it;
#if !defined(ARC_FAMILY_2001)
        // The 2001 family does not store NULL after the delete.
        *it = 0;
#endif
        it++;
    }
    m_saved[slot].erase(m_saved[slot].begin(), m_saved[slot].end());
    for (int y = height - 1; y >= 0; y--)
    {
        WORD* row = new WORD[width];
        WORD* src = g_pixels + left + (y + top) * g_pitch;
        memcpy(row, src, width * 2);
        m_saved[slot].push_back(row);
    }
    return 1;
}

int CRC::RestoreRect(int slot, int left, int top, int right, int bottom)
{
    int width = right - left;
    int height = bottom - top;
    std::list<WORD*>::iterator it = m_saved[slot].begin();
    for (int y = height - 1; y >= 0; y--)
    {
        WORD* line = g_pixels + left + (y + top) * g_pitch;
        memcpy(line, *it, width * 2);
        it++;
    }
    return 1;
}

void CRC::FreeBuckets()
{
    for (int i = 0; i < 4; i++)
    {
        std::list<WORD*>::iterator it = m_saved[i].begin();
        while (it != m_saved[i].end())
        {
            delete *it;
#if !defined(ARC_FAMILY_2001)
            // The 2001 family does not store NULL after the delete.
            *it = 0;
#endif
            it++;
        }
        m_saved[i].erase(m_saved[i].begin(), m_saved[i].end());
    }
}

// The CRC565 slots: RGB565 pixels in the locked back buffer.

// Slot [5], one 16 x 18 double-byte glyph blended against the
// Average of four cell samples; `clip` keeps only the message window.
#if defined(ARC_RELEASE_ROTP) || defined(ARC_FAMILY_2001)
// RotP CRC565/555 slots [5]-[9]: DrawGlyph2 clones with
// The jamo, hangul (arcfont) and hanja buffers. Inv slots
// [8] and [9] are byte-identical to [5] and [6].
void CRC565::DrawGlyphJamo(int x, int y, int glyph, int r, int g, int b, int clip)
{
    int avgR = 0;
    int nr, nb;
    WORD* q;
    int val;
    int gAv = 0;
    int avgB = 0;
    int ii, yy, g2, cx, j, aa;
    for (ii = 0; ii < 2; ii++)
    {
        for (j = 0; j < 2; j++)
        {
#if defined(ARC_RELEASE_ROTP) || defined(ARC_FAMILY_2001)
            q = g_pixels + (x + ii * 6) + (j * 6 + y) * g_pitch;
#else
            q = g_pixels + (x + ii * 5) + (j * 6 + y) * g_pitch;
#endif
            val = *q;
            avgR += (val & 0xF800) >> 8;
            gAv += (val & 0x07E0) >> 3;
            avgB += (val & 0x001F) << 3;
        }
    }
    avgR >>= 2;
    gAv >>= 2;
    avgB >>= 2;
    for (yy = 0; yy < 18; yy++)
    {
        if (clip && y + yy < m_height - 0x75)
            continue;
        q = g_pixels + x + (y + yy) * g_pitch;
        val = *q;
#if defined(ARC_RELEASE_ROTP) || defined(ARC_FAMILY_2001)
        for (cx = 0; cx < 18; cx++)
#else
        for (cx = 0; cx < 16; cx++)
#endif
        {
            aa = g_glyphsJamo[glyph * 0x144 + cx * 0x12 + yy];
            if (aa)
            {
                nr = aa * r / 255 + (255 - aa) * avgR / 255;
                g2 = aa * g / 255 + (255 - aa) * gAv / 255;
                nb = aa * b / 255 + (255 - aa) * avgB / 255;
                *q = ((nr << 8) & 0xF800) | ((g2 << 3) & 0x07E0) | ((nb >> 3) & 0x001F);
            }
            q++;
        }
    }
}

void CRC565::DrawGlyphHangul(int x, int y, int glyph, int r, int g, int b, int clip)
{
    int avgR = 0;
    int nr, nb;
    WORD* q;
    int val;
    int gAv = 0;
    int avgB = 0;
    int ii, yy, g2, cx, j, aa;
    for (ii = 0; ii < 2; ii++)
    {
        for (j = 0; j < 2; j++)
        {
#if defined(ARC_RELEASE_ROTP) || defined(ARC_FAMILY_2001)
            q = g_pixels + (x + ii * 6) + (j * 6 + y) * g_pitch;
#else
            q = g_pixels + (x + ii * 5) + (j * 6 + y) * g_pitch;
#endif
            val = *q;
            avgR += (val & 0xF800) >> 8;
            gAv += (val & 0x07E0) >> 3;
            avgB += (val & 0x001F) << 3;
        }
    }
    avgR >>= 2;
    gAv >>= 2;
    avgB >>= 2;
    for (yy = 0; yy < 18; yy++)
    {
        if (clip && y + yy < m_height - 0x75)
            continue;
        q = g_pixels + x + (y + yy) * g_pitch;
        val = *q;
#if defined(ARC_RELEASE_ROTP) || defined(ARC_FAMILY_2001)
        for (cx = 0; cx < 18; cx++)
#else
        for (cx = 0; cx < 16; cx++)
#endif
        {
            aa = g_glyphsArcfont[glyph * 0x144 + cx * 0x12 + yy];
            if (aa)
            {
                nr = aa * r / 255 + (255 - aa) * avgR / 255;
                g2 = aa * g / 255 + (255 - aa) * gAv / 255;
                nb = aa * b / 255 + (255 - aa) * avgB / 255;
                *q = ((nr << 8) & 0xF800) | ((g2 << 3) & 0x07E0) | ((nb >> 3) & 0x001F);
            }
            q++;
        }
    }
}

void CRC565::DrawGlyphHanja(int x, int y, int glyph, int r, int g, int b, int clip)
{
    int avgR = 0;
    int nr, nb;
    WORD* q;
    int val;
    int gAv = 0;
    int avgB = 0;
    int ii, yy, g2, cx, j, aa;
    for (ii = 0; ii < 2; ii++)
    {
        for (j = 0; j < 2; j++)
        {
#if defined(ARC_RELEASE_ROTP) || defined(ARC_FAMILY_2001)
            q = g_pixels + (x + ii * 6) + (j * 6 + y) * g_pitch;
#else
            q = g_pixels + (x + ii * 5) + (j * 6 + y) * g_pitch;
#endif
            val = *q;
            avgR += (val & 0xF800) >> 8;
            gAv += (val & 0x07E0) >> 3;
            avgB += (val & 0x001F) << 3;
        }
    }
    avgR >>= 2;
    gAv >>= 2;
    avgB >>= 2;
    for (yy = 0; yy < 18; yy++)
    {
        if (clip && y + yy < m_height - 0x75)
            continue;
        q = g_pixels + x + (y + yy) * g_pitch;
        val = *q;
#if defined(ARC_RELEASE_ROTP) || defined(ARC_FAMILY_2001)
        for (cx = 0; cx < 18; cx++)
#else
        for (cx = 0; cx < 16; cx++)
#endif
        {
            aa = g_glyphsHanja[glyph * 0x144 + cx * 0x12 + yy];
            if (aa)
            {
                nr = aa * r / 255 + (255 - aa) * avgR / 255;
                g2 = aa * g / 255 + (255 - aa) * gAv / 255;
                nb = aa * b / 255 + (255 - aa) * avgB / 255;
                *q = ((nr << 8) & 0xF800) | ((g2 << 3) & 0x07E0) | ((nb >> 3) & 0x001F);
            }
            q++;
        }
    }
}

void CRC565::DrawGlyphJamoInv(int x, int y, int glyph, int r, int g, int b, int clip)
{
    int avgR = 0;
    int nr, nb;
    WORD* q;
    int val;
    int gAv = 0;
    int avgB = 0;
    int ii, yy, g2, cx, j, aa;
    for (ii = 0; ii < 2; ii++)
    {
        for (j = 0; j < 2; j++)
        {
#if defined(ARC_RELEASE_ROTP) || defined(ARC_FAMILY_2001)
            q = g_pixels + (x + ii * 6) + (j * 6 + y) * g_pitch;
#else
            q = g_pixels + (x + ii * 5) + (j * 6 + y) * g_pitch;
#endif
            val = *q;
            avgR += (val & 0xF800) >> 8;
            gAv += (val & 0x07E0) >> 3;
            avgB += (val & 0x001F) << 3;
        }
    }
    avgR >>= 2;
    gAv >>= 2;
    avgB >>= 2;
    for (yy = 0; yy < 18; yy++)
    {
        if (clip && y + yy < m_height - 0x75)
            continue;
        q = g_pixels + x + (y + yy) * g_pitch;
        val = *q;
#if defined(ARC_RELEASE_ROTP) || defined(ARC_FAMILY_2001)
        for (cx = 0; cx < 18; cx++)
#else
        for (cx = 0; cx < 16; cx++)
#endif
        {
            aa = g_glyphsJamo[glyph * 0x144 + cx * 0x12 + yy];
            if (aa)
            {
                nr = aa * r / 255 + (255 - aa) * avgR / 255;
                g2 = aa * g / 255 + (255 - aa) * gAv / 255;
                nb = aa * b / 255 + (255 - aa) * avgB / 255;
                *q = ((nr << 8) & 0xF800) | ((g2 << 3) & 0x07E0) | ((nb >> 3) & 0x001F);
            }
            q++;
        }
    }
}

void CRC565::DrawGlyphHangulInv(int x, int y, int glyph, int r, int g, int b, int clip)
{
    int avgR = 0;
    int nr, nb;
    WORD* q;
    int val;
    int gAv = 0;
    int avgB = 0;
    int ii, yy, g2, cx, j, aa;
    for (ii = 0; ii < 2; ii++)
    {
        for (j = 0; j < 2; j++)
        {
#if defined(ARC_RELEASE_ROTP) || defined(ARC_FAMILY_2001)
            q = g_pixels + (x + ii * 6) + (j * 6 + y) * g_pitch;
#else
            q = g_pixels + (x + ii * 5) + (j * 6 + y) * g_pitch;
#endif
            val = *q;
            avgR += (val & 0xF800) >> 8;
            gAv += (val & 0x07E0) >> 3;
            avgB += (val & 0x001F) << 3;
        }
    }
    avgR >>= 2;
    gAv >>= 2;
    avgB >>= 2;
    for (yy = 0; yy < 18; yy++)
    {
        if (clip && y + yy < m_height - 0x75)
            continue;
        q = g_pixels + x + (y + yy) * g_pitch;
        val = *q;
#if defined(ARC_RELEASE_ROTP) || defined(ARC_FAMILY_2001)
        for (cx = 0; cx < 18; cx++)
#else
        for (cx = 0; cx < 16; cx++)
#endif
        {
            aa = g_glyphsArcfont[glyph * 0x144 + cx * 0x12 + yy];
            if (aa)
            {
                nr = aa * r / 255 + (255 - aa) * avgR / 255;
                g2 = aa * g / 255 + (255 - aa) * gAv / 255;
                nb = aa * b / 255 + (255 - aa) * avgB / 255;
                *q = ((nr << 8) & 0xF800) | ((g2 << 3) & 0x07E0) | ((nb >> 3) & 0x001F);
            }
            q++;
        }
    }
}

#endif

#if defined(ARC_FAMILY_2001)
// The 2001 family: this body (the RotP hanja-buffer copy) is slot [11],
// The inverted hanja glyph; the 2001 family has no DrawGlyph2.
void CRC565::DrawGlyphHanjaInv(int x, int y, int glyph, int r, int g, int b, int clip)
#else
void CRC565::DrawGlyph2(int x, int y, int glyph, int r, int g, int b, int clip)
#endif
{
    int avgR = 0;
    int nr, nb;
    WORD* q;
    int val;
    int gAv = 0;
    int avgB = 0;
    int ii, yy, g2, cx, j, aa;
    for (ii = 0; ii < 2; ii++)
    {
        for (j = 0; j < 2; j++)
        {
#if defined(ARC_RELEASE_ROTP) || defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
            q = g_pixels + (x + ii * 6) + (j * 6 + y) * g_pitch;
#else
            q = g_pixels + (x + ii * 5) + (j * 6 + y) * g_pitch;
#endif
            val = *q;
            avgR += (val & 0xF800) >> 8;
            gAv += (val & 0x07E0) >> 3;
            avgB += (val & 0x001F) << 3;
        }
    }
    avgR >>= 2;
    gAv >>= 2;
    avgB >>= 2;
    for (yy = 0; yy < 18; yy++)
    {
        if (clip && y + yy < m_height - 0x75)
            continue;
        q = g_pixels + x + (y + yy) * g_pitch;
        val = *q;
#if defined(ARC_RELEASE_ROTP) || defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
        for (cx = 0; cx < 18; cx++)
#else
        for (cx = 0; cx < 16; cx++)
#endif
        {
#if defined(ARC_RELEASE_ROTP) || defined(ARC_FAMILY_2001)
            aa = g_glyphsHanja[glyph * 0x144 + cx * 0x12 + yy];
#else
            aa = g_glyphs2[glyph * 0x144 + cx * 0x12 + yy];
#endif
            if (aa)
            {
                nr = aa * r / 255 + (255 - aa) * avgR / 255;
                g2 = aa * g / 255 + (255 - aa) * gAv / 255;
                nb = aa * b / 255 + (255 - aa) * avgB / 255;
                *q = ((nr << 8) & 0xF800) | ((g2 << 3) & 0x07E0) | ((nb >> 3) & 0x001F);
            }
            q++;
        }
    }
}

// Slot [6], one single-byte glyph, as wide as its advance;
// The same code as slot [5] otherwise.
void CRC565::DrawGlyph1(int x, int y, int ch, int r, int g, int b, int clip)
{
    int avgR = 0;
    int nr, nb;
    WORD* q;
    int val;
    int gAv = 0;
    int avgB = 0;
    int ii, yy, g2, cx, j, aa;
    for (ii = 0; ii < 2; ii++)
    {
        for (j = 0; j < 2; j++)
        {
#if defined(ARC_RELEASE_ROTP) || defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
            q = g_pixels + (x + ii * 6) + (j * 6 + y) * g_pitch;
#else
            q = g_pixels + (x + ii * 5) + (j * 6 + y) * g_pitch;
#endif
            val = *q;
            avgR += (val & 0xF800) >> 8;
            gAv += (val & 0x07E0) >> 3;
            avgB += (val & 0x001F) << 3;
        }
    }
    avgR >>= 2;
    gAv >>= 2;
    avgB >>= 2;
    for (yy = 0; yy < 18; yy++)
    {
        if (clip && y + yy < m_height - 0x75)
            continue;
        q = g_pixels + x + (y + yy) * g_pitch;
        val = *q;
        for (cx = 0; cx < g_charWidths[ch]; cx++)
        {
            aa = g_glyphs1[ch * 0x10E + cx * 0x12 + yy];
            if (aa)
            {
                nr = aa * r / 255 + (255 - aa) * avgR / 255;
                g2 = aa * g / 255 + (255 - aa) * gAv / 255;
                nb = aa * b / 255 + (255 - aa) * avgB / 255;
                *q = ((nr << 8) & 0xF800) | ((g2 << 3) & 0x07E0) | ((nb >> 3) & 0x001F);
            }
            q++;
        }
    }
}

// Slot [7], one single-byte glyph, as wide as its advance;
// The same code as slot [5] otherwise (and byte for byte slot [6]).
void CRC565::DrawGlyph1Inv(int x, int y, int ch, int r, int g, int b, int clip)
{
    int avgR = 0;
    int nr, nb;
    WORD* q;
    int val;
    int gAv = 0;
    int avgB = 0;
    int ii, yy, g2, cx, j, aa;
    for (ii = 0; ii < 2; ii++)
    {
        for (j = 0; j < 2; j++)
        {
#if defined(ARC_RELEASE_ROTP) || defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
            q = g_pixels + (x + ii * 6) + (j * 6 + y) * g_pitch;
#else
            q = g_pixels + (x + ii * 5) + (j * 6 + y) * g_pitch;
#endif
            val = *q;
            avgR += (val & 0xF800) >> 8;
            gAv += (val & 0x07E0) >> 3;
            avgB += (val & 0x001F) << 3;
        }
    }
    avgR >>= 2;
    gAv >>= 2;
    avgB >>= 2;
    for (yy = 0; yy < 18; yy++)
    {
        if (clip && y + yy < m_height - 0x75)
            continue;
        q = g_pixels + x + (y + yy) * g_pitch;
        val = *q;
        for (cx = 0; cx < g_charWidths[ch]; cx++)
        {
            aa = g_glyphs1[ch * 0x10E + cx * 0x12 + yy];
            if (aa)
            {
                nr = aa * r / 255 + (255 - aa) * avgR / 255;
                g2 = aa * g / 255 + (255 - aa) * gAv / 255;
                nb = aa * b / 255 + (255 - aa) * avgB / 255;
                *q = ((nr << 8) & 0xF800) | ((g2 << 3) & 0x07E0) | ((nb >> 3) & 0x001F);
            }
            q++;
        }
    }
}

// Slot [1], a CBitmapRes into the locked back buffer at (x, y),
// Every pixel `scale` times. The run decoder is the one CDispBmp::Load
// Uses; only kind 2 runs look at the clip rectangle.
void CRC565::DrawBitmap(int x, int y, CBitmapRes* bmp, int scale)
{
    int   sumR;
    int   sumB;
    WORD  xPos;
    int   oldPixel;
    int   alpha;
    BYTE* row;
    int   oldG;
    WORD* dest;
    WORD  runCount;
    int   sR;
    int   sB;
    int   runColumn;
    int   sumG;
    WORD* runStart;
    int   lc;
    int   j;
    int   sG;
    WORD  len;
    int   oldR;
    int   oldB;
    WORD* tgt;
    int   dy;
    int   xx;
    WORD  rp;
    WORD* rowStart;
    BYTE  kind;
    BYTE  highPart;
    BYTE  lowPart;

    // The background colour starts as the pixel under the bitmap's centre.
    dest     = g_pixels + (bmp->m_width / 2 + x) + (bmp->m_height / 2 + y) * g_pitch;
    rowStart = g_pixels + x + y * g_pitch;
    xPos     = 0;
    oldPixel = *dest;
    oldR     = (oldPixel & 0xF800) >> 8;
    oldG     = (oldPixel & 0x07E0) >> 3;
    oldB     = (oldPixel & 0x001F) << 3;
    sR = 0;
    sG = 0;
    sB = 0;

    for (lc = 0; lc < bmp->m_height; lc++)
    {
        if (y + lc > m_height)
            break;
        dest     = g_pixels + x + (y + lc * scale) * g_pitch;
        rowStart = g_pixels + x + (y + lc * scale) * g_pitch;
        row      = bmp->m_rows[lc];
        xPos     = 0;
        rp       = 0;
        while (xPos < ((bmp->m_width + 3) & ~3))
        {
            kind     = row[rp++];
            lowPart  = row[rp++];
            highPart = row[rp++];
            len      = MAKEWORD(lowPart, highPart);

            runColumn = (dest - g_pixels) % g_pitch;
            runStart  = dest;
            runCount  = len;

            switch (kind)
            {
            case 0:
                dest += len * scale;
                break;
            case 1:
                for (j = 0; j < len; j++)
                {
                    oldPixel = *dest;
                    oldR = (oldPixel & 0xF800) >> 8;
                    oldG = (oldPixel & 0x07E0) >> 3;
                    oldB = (oldPixel & 0x001F) << 3;
                    alpha = row[rp++];
                    sB = row[rp++];
                    sG = row[rp++];
                    sR = row[rp++];
                    sumR = (alpha * sR + (255 - alpha) * oldR) / 255;
                    sumG = (alpha * sG + (255 - alpha) * oldG) / 255;
                    sumB = (alpha * sB + (255 - alpha) * oldB) / 255;
                    *dest = ((sumR << 8) & 0xF800) | ((sumG << 3) & 0x07E0) |
                            ((sumB >> 3) & 0x001F);
                    dest++;
                    dest += scale - 1;
                }
                break;
            case 2:
                if (!m_clipOn)
                {
                    if (scale != 1)
                    {
                        for (j = 0; j < len * scale; j += scale)
                            for (xx = 0; xx < scale; xx++)
                                memcpy(dest + j + xx, row + rp + j / scale * 2, 2);
                    }
                    else
                    {
                        memcpy(dest, row + rp, len * 2);
                    }
                }
                // Bug: the row test and the left clamp are the
                // wrong way round (no caller ever sets the clip).
                else if ((dest >= g_pixels + m_clip.top * g_pitch &&
                          dest >= g_pixels + m_clip.right + m_clip.bottom * g_pitch) ||
                         (runColumn + len >= m_clip.left && runColumn <= m_clip.right))
                {
                    runStart = runColumn > m_clip.left
                             ? dest - runColumn + m_clip.left : dest;
                    runCount = runColumn + len > m_clip.right
                             ? dest - runColumn + m_clip.right - runStart : len;
                    memcpy(runStart, row + rp + (runStart - dest) * 2, runCount * 2);
                }
                rp += len * 2;
                dest += len * scale;
                break;
            case 3:
                for (j = 0; j < len; j++)
                {
                    alpha = row[rp++];
                    sumR = (alpha * sR + (255 - alpha) * oldR) / 255;
                    sumG = (alpha * sG + (255 - alpha) * oldG) / 255;
                    sumB = (alpha * sB + (255 - alpha) * oldB) / 255;
                    *dest = ((sumR << 8) & 0xF800) | ((sumG << 3) & 0x07E0) |
                            ((sumB >> 3) & 0x001F);
                    dest++;
                    dest += scale - 1;
                }
                break;
            }
            xPos += len;
        }
        if (scale != 1)
        {
            for (dy = 1; dy < scale; dy++)
            {
                tgt = g_pixels + x + (y + lc * scale + dy) * g_pitch;
                memcpy(tgt, rowStart, xPos * 2 * scale);
            }
        }
    }
}

// Slot [2], an opacity-only bitmap in one colour, rgb as 0x00RRGGBB.
// Only kind 3 runs (an alpha byte per pixel) are drawn; kinds 1 and 2 carry
// Colour data and stop with an error box.
void CRC565::DrawOpacityBitmap(int x, int y, CBitmapRes* bmp, DWORD rgb, int scale)
{
    int   sumR;
    int   sumB;
    WORD  xPos;
    int   oldPixel;
    int   alpha;
    BYTE* row;
    int   oldG;
    WORD* dest;
    int   sR;
    int   sB;
    int   sumG;
    int   lc;
    int   j;
    int   sG;
    WORD  len;
    int   oldR;
    int   oldB;
    WORD* tgt;
    int   dy;
    WORD  rp;
    WORD* rowStart;
    BYTE  kind;
    BYTE  highPart;
    BYTE  lowPart;

    dest     = g_pixels + (bmp->m_width / 2 + x) + (bmp->m_height / 2 + y) * g_pitch;
    rowStart = g_pixels + x + y * g_pitch;
    xPos     = 0;
    oldPixel = *dest;
    oldR     = (oldPixel & 0xF800) >> 8;
    oldG     = (oldPixel & 0x07E0) >> 3;
    oldB     = (oldPixel & 0x001F) << 3;
    // One source for every release: the bytes come from the windef.h macros.
    // VC98 (DVD, China) and the February 2003 Platform SDK (RotP) expand HIWORD/LOWORD differently.
    sR = HIWORD(rgb) & 0xFF;
    sG = LOWORD(rgb) >> 8;
    sB = LOWORD(rgb) & 0xFF;

    for (lc = 0; lc < bmp->m_height; lc++)
    {
        if (y + lc > m_height)
            break;
        dest     = g_pixels + x + (y + lc * scale) * g_pitch;
        rowStart = g_pixels + x + (y + lc * scale) * g_pitch;
        row      = bmp->m_rows[lc];
        xPos     = 0;
        rp       = 0;
        while (xPos < ((bmp->m_width + 3) & ~3))
        {
            kind     = row[rp++];
            lowPart  = row[rp++];
            highPart = row[rp++];
            len      = MAKEWORD(lowPart, highPart);

            switch (kind)
            {
            case 0:
                dest += len * scale;
                break;
            case 3:
                for (j = 0; j < len; j++)
                {
                    alpha = row[rp++];
                    sumR = (alpha * sR + (255 - alpha) * oldR) / 255;
                    sumG = (alpha * sG + (255 - alpha) * oldG) / 255;
                    sumB = (alpha * sB + (255 - alpha) * oldB) / 255;
                    *dest = ((sumR << 8) & 0xF800) | ((sumG << 3) & 0x07E0) |
                            ((sumB >> 3) & 0x001F);
                    dest++;
                    dest += scale - 1;
                }
                break;
            case 1:
            case 2:
                ShowError("Only 8bit Opacity format supported");
                break;
            }
            xPos += len;
        }
        if (scale != 1)
        {
            for (dy = 1; dy < scale; dy++)
            {
                tgt = g_pixels + x + (y + lc * scale + dy) * g_pitch;
                memcpy(tgt, rowStart, xPos * 2 * scale);
            }
        }
    }
}

// Slot [0], the locked back buffer as a 24-bit bottom-up .bmp.
// Returns 0 (after an error box) when the file cannot be created.
int CRC565::SaveScreenshot(const char* path)
{
    CDataFile ofile;
    BITMAPFILEHEADER bf;
#if defined(ARC_FAMILY_2001)
    // The 2001 family uses a BITMAPINFO (header plus one RGBQUAD), with
    // the 4 extra bytes above the header.
    BITMAPINFO bmi;
#else
    BITMAPINFOHEADER bi;
#endif
    BYTE  line[1024 * 3];
    int   w;
    int   yRow;
    WORD* in;
    int   i;
    int   pixel;
    int   r0;
    int   green;
    int   blue;

    if (!ofile.Open(path, 0x1001))
    {
        ShowError("open failed");
        return 0;
    }
    bf.bfType      = 0x4D42;            // "BM"
    bf.bfReserved1 = 0;
    bf.bfReserved2 = 0;
    bf.bfSize      = m_width * m_height * 3 + 0x36;
    bf.bfOffBits   = 0x36;
    ofile.Write(&bf, sizeof(BITMAPFILEHEADER));
#if defined(ARC_FAMILY_2001)
    bmi.bmiHeader.biPlanes        = 1;
    bmi.bmiHeader.biXPelsPerMeter = 0;
    bmi.bmiHeader.biYPelsPerMeter = 0;
    bmi.bmiHeader.biSize          = sizeof(BITMAPINFOHEADER);
    bmi.bmiHeader.biCompression   = 0;
    bmi.bmiHeader.biSizeImage     = 0;
    bmi.bmiHeader.biClrImportant  = 0;
    bmi.bmiHeader.biClrUsed       = 0;
    bmi.bmiHeader.biBitCount      = 24;
    bmi.bmiHeader.biWidth         = m_width;
    bmi.bmiHeader.biHeight        = m_height;
    ofile.Write(&bmi, sizeof(BITMAPINFOHEADER));
#else
    bi.biPlanes        = 1;
    bi.biXPelsPerMeter = 0;
    bi.biYPelsPerMeter = 0;
    bi.biSize          = sizeof(BITMAPINFOHEADER);
    bi.biCompression   = 0;
    bi.biSizeImage     = 0;
    bi.biClrImportant  = 0;
    bi.biClrUsed       = 0;
    bi.biBitCount      = 24;
    bi.biWidth         = m_width;
    bi.biHeight        = m_height;
    ofile.Write(&bi, sizeof(BITMAPINFOHEADER));
#endif

    Lock();
    for (yRow = m_height - 1; yRow >= 0; yRow--)
    {
        in = g_pixels + yRow * g_pitch;
        for (i = 0; i < m_width; i++)
        {
            pixel = *in;
            r0 = (pixel & 0xF800) >> 8;
            green = (pixel & 0x07E0) >> 3;
            blue = (pixel & 0x001F) << 3;
            line[i * 3]     = blue;
            line[i * 3 + 1] = green;
            line[i * 3 + 2] = r0;
            in++;
        }
        ofile.Write(line, m_width * 3);
    }
    Unlock();
    ofile.Close();
    return 1;
}

// Slot [3], the 220 x 180 thumbnail from MakeThumbnail as raw
// 24-bit BGR rows (the .srs file). The fopen result is not checked.
int CRC565::SaveThumbnail(const char* path)
{
    BYTE  line[220 * 3];
    int   width = 220;
    int   height = 180;
    FILE* fp = fopen(path, "wb");
    std::list<WORD*>::iterator it = m_thumbRows.begin();
    WORD  px[220];

    for (int y = 0; y < height; y++)
    {
        memcpy(px, *it, width * 2);
        for (int x = 0; x < width; x++)
        {
            int val = px[x];
            int r = (val & 0xF800) >> 8;
            int gn = (val & 0x07E0) >> 3;
            int b = (val & 0x001F) << 3;
            line[x * 3]     = b;
            line[x * 3 + 1] = gn;
            line[x * 3 + 2] = r;
        }
        fwrite(line, 3, width, fp);
        it++;
    }
    fclose(fp);
    return 1;
}

// Slot [4], a 220 x 180 thumbnail at (x, y): the one in memory
// When path is 0 (nothing if there is none), else a .srs file.
void CRC565::DrawThumbnail(int x, int y, const char* path)
{
    int width = 220;
    int height = 180;
    FILE* fp;
    BYTE  line[220 * 3];
    if (path == 0)
    {
        if (!m_thumbRows.size())
            return;
        std::list<WORD*>::iterator it = m_thumbRows.begin();
        for (int row = height - 1; row >= 0; row--)
        {
            WORD* dest = g_pixels + x + (row + y) * g_pitch;
            memcpy(dest, *it, width * 2);
            it++;
        }
    }
    else
    {
        fp = fopen(path, "rb");
        for (int row = height - 1; row >= 0; row--)
        {
            fread(line, 3, width, fp);
            WORD* dest = g_pixels + x + (row + y) * g_pitch;
            for (int i = 0; i < width; i++)
            {
                int b = line[i * 3];
                int g = line[i * 3 + 1];
                int r = line[i * 3 + 2];
                dest[i] = ((r << 8) & 0xF800) | ((g << 3) & 0x07E0) | ((b >> 3) & 0x001F);
            }
        }
        fclose(fp);
    }
}

// The CRC555 slots: the CRC565 code again with RGB555 masks and shifts.

// Slot [5], as CRC565::DrawGlyph2.
#if defined(ARC_RELEASE_ROTP) || defined(ARC_FAMILY_2001)
// RotP CRC565/555 slots [5]-[9]: DrawGlyph2 clones with
// The jamo, hangul (arcfont) and hanja buffers. Inv slots
// [8] and [9] are byte-identical to [5] and [6].
void CRC555::DrawGlyphJamo(int x, int y, int glyph, int r, int g, int b, int clip)
{
    int avgR = 0;
    int nr, nb;
    WORD* q;
    int val;
    int gAv = 0;
    int avgB = 0;
    int ii, yy, g2, cx, j, aa;
    for (ii = 0; ii < 2; ii++)
    {
        for (j = 0; j < 2; j++)
        {
#if defined(ARC_RELEASE_ROTP) || defined(ARC_FAMILY_2001)
            q = g_pixels + (x + ii * 6) + (j * 6 + y) * g_pitch;
#else
            q = g_pixels + (x + ii * 5) + (j * 6 + y) * g_pitch;
#endif
            val = *q;
            avgR += (val & 0x7C00) >> 7;
            gAv += (val & 0x03E0) >> 2;
            avgB += (val & 0x001F) << 3;
        }
    }
    avgR >>= 2;
    gAv >>= 2;
    avgB >>= 2;
    for (yy = 0; yy < 18; yy++)
    {
        if (clip && y + yy < m_height - 0x75)
            continue;
        q = g_pixels + x + (y + yy) * g_pitch;
        val = *q;
#if defined(ARC_RELEASE_ROTP) || defined(ARC_FAMILY_2001)
        for (cx = 0; cx < 18; cx++)
#else
        for (cx = 0; cx < 16; cx++)
#endif
        {
            aa = g_glyphsJamo[glyph * 0x144 + cx * 0x12 + yy];
            if (aa)
            {
                nr = aa * r / 255 + (255 - aa) * avgR / 255;
                g2 = aa * g / 255 + (255 - aa) * gAv / 255;
                nb = aa * b / 255 + (255 - aa) * avgB / 255;
                *q = ((nr << 7) & 0x7C00) | ((g2 << 2) & 0x03E0) | ((nb >> 3) & 0x001F);
            }
            q++;
        }
    }
}

void CRC555::DrawGlyphHangul(int x, int y, int glyph, int r, int g, int b, int clip)
{
    int avgR = 0;
    int nr, nb;
    WORD* q;
    int val;
    int gAv = 0;
    int avgB = 0;
    int ii, yy, g2, cx, j, aa;
    for (ii = 0; ii < 2; ii++)
    {
        for (j = 0; j < 2; j++)
        {
#if defined(ARC_RELEASE_ROTP) || defined(ARC_FAMILY_2001)
            q = g_pixels + (x + ii * 6) + (j * 6 + y) * g_pitch;
#else
            q = g_pixels + (x + ii * 5) + (j * 6 + y) * g_pitch;
#endif
            val = *q;
            avgR += (val & 0x7C00) >> 7;
            gAv += (val & 0x03E0) >> 2;
            avgB += (val & 0x001F) << 3;
        }
    }
    avgR >>= 2;
    gAv >>= 2;
    avgB >>= 2;
    for (yy = 0; yy < 18; yy++)
    {
        if (clip && y + yy < m_height - 0x75)
            continue;
        q = g_pixels + x + (y + yy) * g_pitch;
        val = *q;
#if defined(ARC_RELEASE_ROTP) || defined(ARC_FAMILY_2001)
        for (cx = 0; cx < 18; cx++)
#else
        for (cx = 0; cx < 16; cx++)
#endif
        {
            aa = g_glyphsArcfont[glyph * 0x144 + cx * 0x12 + yy];
            if (aa)
            {
                nr = aa * r / 255 + (255 - aa) * avgR / 255;
                g2 = aa * g / 255 + (255 - aa) * gAv / 255;
                nb = aa * b / 255 + (255 - aa) * avgB / 255;
                *q = ((nr << 7) & 0x7C00) | ((g2 << 2) & 0x03E0) | ((nb >> 3) & 0x001F);
            }
            q++;
        }
    }
}

void CRC555::DrawGlyphHanja(int x, int y, int glyph, int r, int g, int b, int clip)
{
    int avgR = 0;
    int nr, nb;
    WORD* q;
    int val;
    int gAv = 0;
    int avgB = 0;
    int ii, yy, g2, cx, j, aa;
    for (ii = 0; ii < 2; ii++)
    {
        for (j = 0; j < 2; j++)
        {
#if defined(ARC_RELEASE_ROTP) || defined(ARC_FAMILY_2001)
            q = g_pixels + (x + ii * 6) + (j * 6 + y) * g_pitch;
#else
            q = g_pixels + (x + ii * 5) + (j * 6 + y) * g_pitch;
#endif
            val = *q;
            avgR += (val & 0x7C00) >> 7;
            gAv += (val & 0x03E0) >> 2;
            avgB += (val & 0x001F) << 3;
        }
    }
    avgR >>= 2;
    gAv >>= 2;
    avgB >>= 2;
    for (yy = 0; yy < 18; yy++)
    {
        if (clip && y + yy < m_height - 0x75)
            continue;
        q = g_pixels + x + (y + yy) * g_pitch;
        val = *q;
#if defined(ARC_RELEASE_ROTP) || defined(ARC_FAMILY_2001)
        for (cx = 0; cx < 18; cx++)
#else
        for (cx = 0; cx < 16; cx++)
#endif
        {
            aa = g_glyphsHanja[glyph * 0x144 + cx * 0x12 + yy];
            if (aa)
            {
                nr = aa * r / 255 + (255 - aa) * avgR / 255;
                g2 = aa * g / 255 + (255 - aa) * gAv / 255;
                nb = aa * b / 255 + (255 - aa) * avgB / 255;
                *q = ((nr << 7) & 0x7C00) | ((g2 << 2) & 0x03E0) | ((nb >> 3) & 0x001F);
            }
            q++;
        }
    }
}

void CRC555::DrawGlyphJamoInv(int x, int y, int glyph, int r, int g, int b, int clip)
{
    int avgR = 0;
    int nr, nb;
    WORD* q;
    int val;
    int gAv = 0;
    int avgB = 0;
    int ii, yy, g2, cx, j, aa;
    for (ii = 0; ii < 2; ii++)
    {
        for (j = 0; j < 2; j++)
        {
#if defined(ARC_RELEASE_ROTP) || defined(ARC_FAMILY_2001)
            q = g_pixels + (x + ii * 6) + (j * 6 + y) * g_pitch;
#else
            q = g_pixels + (x + ii * 5) + (j * 6 + y) * g_pitch;
#endif
            val = *q;
            avgR += (val & 0x7C00) >> 7;
            gAv += (val & 0x03E0) >> 2;
            avgB += (val & 0x001F) << 3;
        }
    }
    avgR >>= 2;
    gAv >>= 2;
    avgB >>= 2;
    for (yy = 0; yy < 18; yy++)
    {
        if (clip && y + yy < m_height - 0x75)
            continue;
        q = g_pixels + x + (y + yy) * g_pitch;
        val = *q;
#if defined(ARC_RELEASE_ROTP) || defined(ARC_FAMILY_2001)
        for (cx = 0; cx < 18; cx++)
#else
        for (cx = 0; cx < 16; cx++)
#endif
        {
            aa = g_glyphsJamo[glyph * 0x144 + cx * 0x12 + yy];
            if (aa)
            {
                nr = aa * r / 255 + (255 - aa) * avgR / 255;
                g2 = aa * g / 255 + (255 - aa) * gAv / 255;
                nb = aa * b / 255 + (255 - aa) * avgB / 255;
                *q = ((nr << 7) & 0x7C00) | ((g2 << 2) & 0x03E0) | ((nb >> 3) & 0x001F);
            }
            q++;
        }
    }
}

void CRC555::DrawGlyphHangulInv(int x, int y, int glyph, int r, int g, int b, int clip)
{
    int avgR = 0;
    int nr, nb;
    WORD* q;
    int val;
    int gAv = 0;
    int avgB = 0;
    int ii, yy, g2, cx, j, aa;
    for (ii = 0; ii < 2; ii++)
    {
        for (j = 0; j < 2; j++)
        {
#if defined(ARC_RELEASE_ROTP) || defined(ARC_FAMILY_2001)
            q = g_pixels + (x + ii * 6) + (j * 6 + y) * g_pitch;
#else
            q = g_pixels + (x + ii * 5) + (j * 6 + y) * g_pitch;
#endif
            val = *q;
            avgR += (val & 0x7C00) >> 7;
            gAv += (val & 0x03E0) >> 2;
            avgB += (val & 0x001F) << 3;
        }
    }
    avgR >>= 2;
    gAv >>= 2;
    avgB >>= 2;
    for (yy = 0; yy < 18; yy++)
    {
        if (clip && y + yy < m_height - 0x75)
            continue;
        q = g_pixels + x + (y + yy) * g_pitch;
        val = *q;
#if defined(ARC_RELEASE_ROTP) || defined(ARC_FAMILY_2001)
        for (cx = 0; cx < 18; cx++)
#else
        for (cx = 0; cx < 16; cx++)
#endif
        {
            aa = g_glyphsArcfont[glyph * 0x144 + cx * 0x12 + yy];
            if (aa)
            {
                nr = aa * r / 255 + (255 - aa) * avgR / 255;
                g2 = aa * g / 255 + (255 - aa) * gAv / 255;
                nb = aa * b / 255 + (255 - aa) * avgB / 255;
                *q = ((nr << 7) & 0x7C00) | ((g2 << 2) & 0x03E0) | ((nb >> 3) & 0x001F);
            }
            q++;
        }
    }
}

#endif

#if defined(ARC_FAMILY_2001)
// The 2001 family: this body (the RotP hanja-buffer copy) is slot [11],
// The inverted hanja glyph; the 2001 family has no DrawGlyph2.
void CRC555::DrawGlyphHanjaInv(int x, int y, int glyph, int r, int g, int b, int clip)
#else
void CRC555::DrawGlyph2(int x, int y, int glyph, int r, int g, int b, int clip)
#endif
{
    int avgR = 0;
    int nr, nb;
    WORD* q;
    int val;
    int gAv = 0;
    int avgB = 0;
    int ii, yy, g2, cx, j, aa;
    for (ii = 0; ii < 2; ii++)
    {
        for (j = 0; j < 2; j++)
        {
#if defined(ARC_RELEASE_ROTP) || defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
            q = g_pixels + (x + ii * 6) + (j * 6 + y) * g_pitch;
#else
            q = g_pixels + (x + ii * 5) + (j * 6 + y) * g_pitch;
#endif
            val = *q;
            avgR += (val & 0x7C00) >> 7;
            gAv += (val & 0x03E0) >> 2;
            avgB += (val & 0x001F) << 3;
        }
    }
    avgR >>= 2;
    gAv >>= 2;
    avgB >>= 2;
    for (yy = 0; yy < 18; yy++)
    {
        if (clip && y + yy < m_height - 0x75)
            continue;
        q = g_pixels + x + (y + yy) * g_pitch;
        val = *q;
#if defined(ARC_RELEASE_ROTP) || defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
        for (cx = 0; cx < 18; cx++)
#else
        for (cx = 0; cx < 16; cx++)
#endif
        {
#if defined(ARC_RELEASE_ROTP) || defined(ARC_FAMILY_2001)
            aa = g_glyphsHanja[glyph * 0x144 + cx * 0x12 + yy];
#else
            aa = g_glyphs2[glyph * 0x144 + cx * 0x12 + yy];
#endif
            if (aa)
            {
                nr = aa * r / 255 + (255 - aa) * avgR / 255;
                g2 = aa * g / 255 + (255 - aa) * gAv / 255;
                nb = aa * b / 255 + (255 - aa) * avgB / 255;
                *q = ((nr << 7) & 0x7C00) | ((g2 << 2) & 0x03E0) | ((nb >> 3) & 0x001F);
            }
            q++;
        }
    }
}

// Slot [6], as CRC565::DrawGlyph1.
void CRC555::DrawGlyph1(int x, int y, int ch, int r, int g, int b, int clip)
{
    int avgR = 0;
    int nr, nb;
    WORD* q;
    int val;
    int gAv = 0;
    int avgB = 0;
    int ii, yy, g2, cx, j, aa;
    for (ii = 0; ii < 2; ii++)
    {
        for (j = 0; j < 2; j++)
        {
#if defined(ARC_RELEASE_ROTP) || defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
            q = g_pixels + (x + ii * 6) + (j * 6 + y) * g_pitch;
#else
            q = g_pixels + (x + ii * 5) + (j * 6 + y) * g_pitch;
#endif
            val = *q;
            avgR += (val & 0x7C00) >> 7;
            gAv += (val & 0x03E0) >> 2;
            avgB += (val & 0x001F) << 3;
        }
    }
    avgR >>= 2;
    gAv >>= 2;
    avgB >>= 2;
    for (yy = 0; yy < 18; yy++)
    {
        if (clip && y + yy < m_height - 0x75)
            continue;
        q = g_pixels + x + (y + yy) * g_pitch;
        val = *q;
        for (cx = 0; cx < g_charWidths[ch]; cx++)
        {
            aa = g_glyphs1[ch * 0x10E + cx * 0x12 + yy];
            if (aa)
            {
                nr = aa * r / 255 + (255 - aa) * avgR / 255;
                g2 = aa * g / 255 + (255 - aa) * gAv / 255;
                nb = aa * b / 255 + (255 - aa) * avgB / 255;
                *q = ((nr << 7) & 0x7C00) | ((g2 << 2) & 0x03E0) | ((nb >> 3) & 0x001F);
            }
            q++;
        }
    }
}

// Slot [7], as CRC565::DrawGlyph1Inv.
void CRC555::DrawGlyph1Inv(int x, int y, int ch, int r, int g, int b, int clip)
{
    int avgR = 0;
    int nr, nb;
    WORD* q;
    int val;
    int gAv = 0;
    int avgB = 0;
    int ii, yy, g2, cx, j, aa;
    for (ii = 0; ii < 2; ii++)
    {
        for (j = 0; j < 2; j++)
        {
#if defined(ARC_RELEASE_ROTP) || defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
            q = g_pixels + (x + ii * 6) + (j * 6 + y) * g_pitch;
#else
            q = g_pixels + (x + ii * 5) + (j * 6 + y) * g_pitch;
#endif
            val = *q;
            avgR += (val & 0x7C00) >> 7;
            gAv += (val & 0x03E0) >> 2;
            avgB += (val & 0x001F) << 3;
        }
    }
    avgR >>= 2;
    gAv >>= 2;
    avgB >>= 2;
    for (yy = 0; yy < 18; yy++)
    {
        if (clip && y + yy < m_height - 0x75)
            continue;
        q = g_pixels + x + (y + yy) * g_pitch;
        val = *q;
        for (cx = 0; cx < g_charWidths[ch]; cx++)
        {
            aa = g_glyphs1[ch * 0x10E + cx * 0x12 + yy];
            if (aa)
            {
                nr = aa * r / 255 + (255 - aa) * avgR / 255;
                g2 = aa * g / 255 + (255 - aa) * gAv / 255;
                nb = aa * b / 255 + (255 - aa) * avgB / 255;
                *q = ((nr << 7) & 0x7C00) | ((g2 << 2) & 0x03E0) | ((nb >> 3) & 0x001F);
            }
            q++;
        }
    }
}

// Slot [1], as CRC565::DrawBitmap.
void CRC555::DrawBitmap(int x, int y, CBitmapRes* bmp, int scale)
{
    int   sumR;
    int   sumB;
    WORD  xPos;
    int   oldPixel;
    int   alpha;
    BYTE* row;
    int   oldG;
    WORD* dest;
    WORD  runCount;
    int   sR;
    int   sB;
    int   runColumn;
    int   sumG;
    WORD* runStart;
    int   lc;
    int   j;
    int   sG;
    WORD  len;
    int   oldR;
    int   oldB;
    WORD* tgt;
    int   dy;
    int   xx;
    WORD  rp;
    WORD* rowStart;
    BYTE  kind;
    BYTE  highPart;
    BYTE  lowPart;

    // The background colour starts as the pixel under the bitmap's centre.
    dest     = g_pixels + (bmp->m_width / 2 + x) + (bmp->m_height / 2 + y) * g_pitch;
    rowStart = g_pixels + x + y * g_pitch;
    xPos     = 0;
    oldPixel = *dest;
    oldR     = (oldPixel & 0x7C00) >> 7;
    oldG     = (oldPixel & 0x03E0) >> 2;
    oldB     = (oldPixel & 0x001F) << 3;
    sR = 0;
    sG = 0;
    sB = 0;

    for (lc = 0; lc < bmp->m_height; lc++)
    {
        if (y + lc > m_height)
            break;
        dest     = g_pixels + x + (y + lc * scale) * g_pitch;
        rowStart = g_pixels + x + (y + lc * scale) * g_pitch;
        row      = bmp->m_rows[lc];
        xPos     = 0;
        rp       = 0;
        while (xPos < ((bmp->m_width + 3) & ~3))
        {
            kind     = row[rp++];
            lowPart  = row[rp++];
            highPart = row[rp++];
            len      = MAKEWORD(lowPart, highPart);

            runColumn = (dest - g_pixels) % g_pitch;
            runStart  = dest;
            runCount  = len;

            switch (kind)
            {
            case 0:
                dest += len * scale;
                break;
            case 1:
                for (j = 0; j < len; j++)
                {
                    oldPixel = *dest;
                    oldR = (oldPixel & 0x7C00) >> 7;
                    oldG = (oldPixel & 0x03E0) >> 2;
                    oldB = (oldPixel & 0x001F) << 3;
                    alpha = row[rp++];
                    sB = row[rp++];
                    sG = row[rp++];
                    sR = row[rp++];
                    sumR = (alpha * sR + (255 - alpha) * oldR) / 255;
                    sumG = (alpha * sG + (255 - alpha) * oldG) / 255;
                    sumB = (alpha * sB + (255 - alpha) * oldB) / 255;
                    *dest = ((sumR << 7) & 0x7C00) | ((sumG << 2) & 0x03E0) |
                            ((sumB >> 3) & 0x001F);
                    dest++;
                    dest += scale - 1;
                }
                break;
            case 2:
                if (!m_clipOn)
                {
                    if (scale != 1)
                    {
                        for (j = 0; j < len * scale; j += scale)
                            for (xx = 0; xx < scale; xx++)
                                memcpy(dest + j + xx, row + rp + j / scale * 2, 2);
                    }
                    else
                    {
                        memcpy(dest, row + rp, len * 2);
                    }
                }
                // Bug: the row test and the left clamp are the
                // wrong way round (no caller ever sets the clip).
                else if ((dest >= g_pixels + m_clip.top * g_pitch &&
                          dest >= g_pixels + m_clip.right + m_clip.bottom * g_pitch) ||
                         (runColumn + len >= m_clip.left && runColumn <= m_clip.right))
                {
                    runStart = runColumn > m_clip.left
                             ? dest - runColumn + m_clip.left : dest;
                    runCount = runColumn + len > m_clip.right
                             ? dest - runColumn + m_clip.right - runStart : len;
                    memcpy(runStart, row + rp + (runStart - dest) * 2, runCount * 2);
                }
                rp += len * 2;
                dest += len * scale;
                break;
            case 3:
                for (j = 0; j < len; j++)
                {
                    alpha = row[rp++];
                    sumR = (alpha * sR + (255 - alpha) * oldR) / 255;
                    sumG = (alpha * sG + (255 - alpha) * oldG) / 255;
                    sumB = (alpha * sB + (255 - alpha) * oldB) / 255;
                    *dest = ((sumR << 7) & 0x7C00) | ((sumG << 2) & 0x03E0) |
                            ((sumB >> 3) & 0x001F);
                    dest++;
                    dest += scale - 1;
                }
                break;
            }
            xPos += len;
        }
        if (scale != 1)
        {
            for (dy = 1; dy < scale; dy++)
            {
                tgt = g_pixels + x + (y + lc * scale + dy) * g_pitch;
                memcpy(tgt, rowStart, xPos * 2 * scale);
            }
        }
    }
}

// Slot [2], as CRC565::DrawOpacityBitmap.
void CRC555::DrawOpacityBitmap(int x, int y, CBitmapRes* bmp, DWORD rgb, int scale)
{
    int   sumR;
    int   sumB;
    WORD  xPos;
    int   oldPixel;
    int   alpha;
    BYTE* row;
    int   oldG;
    WORD* dest;
    int   sR;
    int   sB;
    int   sumG;
    int   lc;
    int   j;
    int   sG;
    WORD  len;
    int   oldR;
    int   oldB;
    WORD* tgt;
    int   dy;
    WORD  rp;
    WORD* rowStart;
    BYTE  kind;
    BYTE  highPart;
    BYTE  lowPart;

    dest     = g_pixels + (bmp->m_width / 2 + x) + (bmp->m_height / 2 + y) * g_pitch;
    rowStart = g_pixels + x + y * g_pitch;
    xPos     = 0;
    oldPixel = *dest;
    oldR     = (oldPixel & 0x7C00) >> 7;
    oldG     = (oldPixel & 0x03E0) >> 2;
    oldB     = (oldPixel & 0x001F) << 3;
    // One source for every release: the bytes come from the windef.h macros.
    // VC98 (DVD, China) and the February 2003 Platform SDK (RotP) expand HIWORD/LOWORD differently.
    sR = HIWORD(rgb) & 0xFF;
    sG = LOWORD(rgb) >> 8;
    sB = LOWORD(rgb) & 0xFF;

    for (lc = 0; lc < bmp->m_height; lc++)
    {
        if (y + lc > m_height)
            break;
        dest     = g_pixels + x + (y + lc * scale) * g_pitch;
        rowStart = g_pixels + x + (y + lc * scale) * g_pitch;
        row      = bmp->m_rows[lc];
        xPos     = 0;
        rp       = 0;
        while (xPos < ((bmp->m_width + 3) & ~3))
        {
            kind     = row[rp++];
            lowPart  = row[rp++];
            highPart = row[rp++];
            len      = MAKEWORD(lowPart, highPart);

            switch (kind)
            {
            case 0:
                dest += len * scale;
                break;
            case 3:
                for (j = 0; j < len; j++)
                {
                    alpha = row[rp++];
                    sumR = (alpha * sR + (255 - alpha) * oldR) / 255;
                    sumG = (alpha * sG + (255 - alpha) * oldG) / 255;
                    sumB = (alpha * sB + (255 - alpha) * oldB) / 255;
                    *dest = ((sumR << 7) & 0x7C00) | ((sumG << 2) & 0x03E0) |
                            ((sumB >> 3) & 0x001F);
                    dest++;
                    dest += scale - 1;
                }
                break;
            case 1:
            case 2:
                ShowError("Only 8bit Opacity format supported");
                break;
            }
            xPos += len;
        }
        if (scale != 1)
        {
            for (dy = 1; dy < scale; dy++)
            {
                tgt = g_pixels + x + (y + lc * scale + dy) * g_pitch;
                memcpy(tgt, rowStart, xPos * 2 * scale);
            }
        }
    }
}

// Slot [0], as CRC565::SaveScreenshot.
int CRC555::SaveScreenshot(const char* path)
{
    CDataFile ofile;
    BITMAPFILEHEADER bf;
#if defined(ARC_FAMILY_2001)
    // The 2001 family uses a BITMAPINFO (header plus one RGBQUAD), with
    // the 4 extra bytes above the header.
    BITMAPINFO bmi;
#else
    BITMAPINFOHEADER bi;
#endif
    BYTE  line[1024 * 3];
    int   w;
    int   yRow;
    WORD* in;
    int   i;
    int   pixel;
    int   r0;
    int   green;
    int   blue;

    if (!ofile.Open(path, 0x1001))
    {
        ShowError("open failed");
        return 0;
    }
    bf.bfType      = 0x4D42;            // "BM"
    bf.bfReserved1 = 0;
    bf.bfReserved2 = 0;
    bf.bfSize      = m_width * m_height * 3 + 0x36;
    bf.bfOffBits   = 0x36;
    ofile.Write(&bf, sizeof(BITMAPFILEHEADER));
#if defined(ARC_FAMILY_2001)
    bmi.bmiHeader.biPlanes        = 1;
    bmi.bmiHeader.biXPelsPerMeter = 0;
    bmi.bmiHeader.biYPelsPerMeter = 0;
    bmi.bmiHeader.biSize          = sizeof(BITMAPINFOHEADER);
    bmi.bmiHeader.biCompression   = 0;
    bmi.bmiHeader.biSizeImage     = 0;
    bmi.bmiHeader.biClrImportant  = 0;
    bmi.bmiHeader.biClrUsed       = 0;
    bmi.bmiHeader.biBitCount      = 24;
    bmi.bmiHeader.biWidth         = m_width;
    bmi.bmiHeader.biHeight        = m_height;
    ofile.Write(&bmi, sizeof(BITMAPINFOHEADER));
#else
    bi.biPlanes        = 1;
    bi.biXPelsPerMeter = 0;
    bi.biYPelsPerMeter = 0;
    bi.biSize          = sizeof(BITMAPINFOHEADER);
    bi.biCompression   = 0;
    bi.biSizeImage     = 0;
    bi.biClrImportant  = 0;
    bi.biClrUsed       = 0;
    bi.biBitCount      = 24;
    bi.biWidth         = m_width;
    bi.biHeight        = m_height;
    ofile.Write(&bi, sizeof(BITMAPINFOHEADER));
#endif

    Lock();
    for (yRow = m_height - 1; yRow >= 0; yRow--)
    {
        in = g_pixels + yRow * g_pitch;
        for (i = 0; i < m_width; i++)
        {
            pixel = *in;
            r0 = (pixel & 0x7C00) >> 7;
            green = (pixel & 0x03E0) >> 2;
            blue = (pixel & 0x001F) << 3;
            line[i * 3]     = blue;
            line[i * 3 + 1] = green;
            line[i * 3 + 2] = r0;
            in++;
        }
        ofile.Write(line, m_width * 3);
    }
    Unlock();
    ofile.Close();
    return 1;
}

// Slot [3], as CRC565::SaveThumbnail.
int CRC555::SaveThumbnail(const char* path)
{
    BYTE  line[220 * 3];
    int   width = 220;
    int   height = 180;
    FILE* fp = fopen(path, "wb");
    std::list<WORD*>::iterator it = m_thumbRows.begin();
    WORD  px[220];

    for (int y = 0; y < height; y++)
    {
        memcpy(px, *it, width * 2);
        for (int x = 0; x < width; x++)
        {
            int val = px[x];
            int r = (val & 0x7C00) >> 7;
            int gn = (val & 0x03E0) >> 2;
            int b = (val & 0x001F) << 3;
            line[x * 3]     = b;
            line[x * 3 + 1] = gn;
            line[x * 3 + 2] = r;
        }
        fwrite(line, 3, width, fp);
        it++;
    }
    fclose(fp);
    return 1;
}

// Slot [4], as CRC565::DrawThumbnail.
void CRC555::DrawThumbnail(int x, int y, const char* path)
{
    int width = 220;
    int height = 180;
    FILE* fp;
    BYTE  line[220 * 3];
    if (path == 0)
    {
        if (!m_thumbRows.size())
            return;
        std::list<WORD*>::iterator it = m_thumbRows.begin();
        for (int row = height - 1; row >= 0; row--)
        {
            WORD* dest = g_pixels + x + (row + y) * g_pitch;
            memcpy(dest, *it, width * 2);
            it++;
        }
    }
    else
    {
        fp = fopen(path, "rb");
        for (int row = height - 1; row >= 0; row--)
        {
            fread(line, 3, width, fp);
            WORD* dest = g_pixels + x + (row + y) * g_pitch;
            for (int i = 0; i < width; i++)
            {
                int b = line[i * 3];
                int g = line[i * 3 + 1];
                int r = line[i * 3 + 2];
                dest[i] = ((r << 7) & 0x7C00) | ((g << 2) & 0x03E0) | ((b >> 3) & 0x001F);
            }
        }
        fclose(fp);
    }
}

