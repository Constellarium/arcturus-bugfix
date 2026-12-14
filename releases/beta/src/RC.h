// RC.h - the render context of the trial (004303B0 (trial 0042FBA0)-004332E0 (trial 00432D80)): one object
// per frame that owns the Direct3D 7 device state, the screen size, the
// polygon queues that CRC::Flush draws, and the software 2D layer (text,
// bitmaps) that writes straight into the locked back buffer.
//
// The name is the DVD's (src/ArcExe/RC.h); in the trial the class is much
// smaller (0xB8 bytes) and is made by the DirectX 7 sample framework object
// at 004A6B40.

#ifndef TRIAL_RC_H
#define TRIAL_RC_H

#include "Common.h"
#include <ddraw.h>
#include <d3d.h>
#include "Device.h"                     // src/ArcExe: C3dDevice (the Beta's device class)

class CSprRes;
struct CSprRgbaFrame;
class CBitmapRes;
class CActRes;

// A Direct3D texture the 3D models and fades draw with. 0xE8 bytes with no
// vtable, made and cached by the texture manager (TextureMgr.h,
// texture.cpp). The render context only reads the surface pointer.
struct CTexture
{
    // 0042B9F0 (trial 0042BB80). throw(): both Beta new CTexture sites (CTextureList::Load
    // 0042D4B0, CTextureMgr::Load 0042DBC0) keep no EH state around the new, while the body is in
    // another unit (CSprMgr::GetAct 00422D00 shows the Beta does set it otherwise).
    CTexture() throw();
    // trial 00433A30 (the code shared with CSoundBuffer::Release): release the
    // surface.
    void Release();
    // 0042BAE0 (trial 0042BC40): make the 16 bit texture surface (a format with 1 bit alpha).
    HRESULT CreateSurfaces();
    // 0042C640 (trial 0042C780): the same, with a 4444 format (for the .tga textures).
    HRESULT CreateAlphaSurfaces();
    // 0042BC60 (trial 0042BDA0): read a .bmp (8 bit with palette, or 24 bit, power of two sizes).
    HRESULT LoadBmp(const char* name);
    // 0042C7C0 (trial 0042C8E0): read a .tga (type 2 or 10, 24 or 32 bit).
    HRESULT LoadTga(const char* name);

    IDirectDrawSurface4* m_surface;     // +0x00 (DX6 interfaces in the Beta)
    IDirect3DTexture2* m_texture;       // +0x04 Beta: the surface's texture interface (CreateSurfaces
                                        //  0042BAE0 QueryInterface's into this+4); trial: m_flags
    BYTE  m_pad08[0x30 - 0x08];         // +0x08 never touched
    DDSURFACEDESC2 m_ddsd;              // +0x30 the surface description
    char  m_name[40];                   // +0xAC the file name, lower case
    DWORD m_width;                      // +0xD4
    DWORD m_height;                     // +0xD8
    DWORD m_bpp;                        // +0xDC 32 for .bmp, the file's for .tga
    int   m_transparent;                // +0xE0 magenta texels turned transparent (.bmp), always 1 for .tga
    int   m_alpha;                      // +0xE4 1 for .tga (a 4444 surface)
    union
    {
        DWORD m_flags;                  // +0xE8 Beta (trial +0x04): what the caller of CTextureMgr::Load passed;
        struct CQueuedFace* m_faces;    //  for the textures of g_textureList (texcache.cpp), the queue of
                                        //  transparent faces CTextureList::FlushFaces draws
    };                                  //  0xEC bytes (operator new in 0042DBC0)
};

// FVF of the pre-transformed, lit, textured vertex (XYZRHW | DIFFUSE | TEX1).
// A header constant: rc.cpp and crc2d.cpp both push 0x144 as an immediate
// (00430BFB), so neither reads it from memory (it was `extern const`, a
// build fix).
const DWORD FVF_TL = 0x144;

// Pre-transformed, lit and textured vertex (FVF 0x144: XYZRHW | DIFFUSE |
// TEX1), 28 bytes.
struct CTlVertex
{
    float x, y;             // screen position
    float z;                // 10 * rhw in the queues, 0.9999 for sprites
    float rhw;
    DWORD color;            // ARGB
    float u, v;
};

// Pre-transformed and lit vertex without texture (FVF 0x44), 20 bytes.
struct CFlatVertex
{
    float x, y, z, rhw;
    DWORD color;
};

struct CTlTriangle { CTlVertex v[3]; };     // 0x54
struct CTlQuad { CTlVertex v[4]; };         // 0x70, a triangle strip
struct CFlatTriangle { CFlatVertex v[3]; }; // 0x3C, allocated one by one

// One queued face: a pre-transformed triangle and the next face (0x58 bytes). A model
// instance keeps one per mesh face (C3dInstance::m_records, filled by Light and Draw) and
// links the visible ones onto its texture (CTexture::m_faces); CRC::Flush draws them with
// CTextureList::FlushFaces. The CRC's first map holds them by value (Flush 004307E0 steps
// its vectors by 0x58).
struct CQueuedFace
{
    CTlTriangle  m_tri;             // +0x00
    CQueuedFace* m_next;            // +0x54
};

// Queued sprite for the depth tested pass (0x24). Drawn by Flush as a
// strip; when m_secondPass is set it is drawn a second time, untextured,
// with the depth test set to "equal" (so only where the first pass wrote
// the same depth).
struct CQueuedSprite
{
    float top, left, bottom, right;     // +0x00 (y, x, y, x)
    float rhwBottom;                    // +0x10 1/z at the bottom edge
    float rhwTop;                       // +0x14
    int   m_secondPass;                 // +0x18
    DWORD color;                        // +0x1C
    CSprRgbaFrame* frame;               // +0x20
};                                      // 0x24 bytes in the Beta (Flush 004307E0 steps by 0x24;
                                        //  the trial's had an int at +0x18 the actors filled)

// Queued sprite for the blended pass (0x20): no Z test.
struct CQueuedQuad
{
    float top, left, bottom, right;     // +0x00
    float rhwBottom;                    // +0x10
    float rhwTop;                       // +0x14
    DWORD color;                        // +0x18
    CSprRgbaFrame* frame;               // +0x1C
};

// Queued rotated rectangle (0x20), drawn last with Z writes off.
struct CQueuedRotQuad
{
    float top, left, bottom, right;     // +0x00 (y0, x0, y1, x1)
    float rhw;                          // +0x10
    int   angle;                        // +0x14 degrees, 0 = no rotation
    DWORD color;                        // +0x18
    CTexture* texture;                  // +0x1C
};

// The text and bitmap tables (004AD164..004B5A64). Loaded by
// CRC::LoadFont*.
extern BYTE  g_koreanGlyphs[2350 * 18 * 18];    // 004B5A64 18x18 alpha per KS X 1001 syllable
extern BYTE  g_asciiGlyphs[128 * 270];          // 004AD364 15x18 alpha per character
extern int   g_asciiWidths[128];                // 004AD164 advance per character
extern int   g_pointFilter;                     // 004ACBFC 1 = point sampled textures
extern WORD* g_backBits;                        // 0056F8A0 while the back buffer is locked
extern int   g_backPitch;                       // 0056F89C pixels per row

class CRC
{
public:
    CRC();                          // 004303B0 (trial 0042FBA0)
    ~CRC();                         // 004304E0 (trial 0042FD70) (no body of its own; the member containers free themselves)

    // 00430630 (trial 0042FEF0): set the screen size and the projection scale. The
    // projection is tan(15 * 0.0087266) (constants 00483690 / 00483694):
    // a field of view of 15 degrees across and down.
    void SetSize(int width, int height);

    // trial 0042FF90: clear the back buffer (and the Z buffer when withColor).
    // The call is IDirect3DDevice7::Clear with flags 2 or 3.
    void Clear(int withColor);
    // 004307A0 (trial 0042FFD0): IDirect3DDevice7::BeginScene, nonzero when it succeeded (an
    // int: setge dl; mov eax, edx, and the callers test eax).
    int  BeginScene();
    // 004307C0 (trial 0042FFF0): Flush, then IDirect3DDevice7::EndScene.
    void EndScene();
    // trial 00430010: draw everything that was queued, in a fixed order.
    void Flush();

    // ---- immediate Direct3D 2D drawing (0042 ZENABLE off where stated) ----
    // 004310C0 (trial 00430A70): a textured rectangle of the screen, the texture drawn upside
    // down (v from 1 at the top), white with alpha. z and rhw are 1.0.
    void DrawFlippedTexture(const RECT* rect, CTexture* texture, float alpha);
    // 00431210 (trial 00430BC0): one flat-shaded triangle from three CTlVertex, no texture.
    void DrawTriangle(const CTlVertex* vertices);
    // 00431270 (trial 00430C20): a rectangle filled with a horizontal gradient (the left
    // colour on the left edge, the right colour on the right edge).
    void FillRectGradient(const RECT* rect, DWORD leftColor, DWORD rightColor);
    // 004322E0 (trial 00431C40): a sprite frame at (x, y) (its top left corner) scaled
    // by `scale`; with an angle (degrees) it turns about its centre and
    // (x, y) is the centre.
    void DrawSprite(int x, int y, CSprRgbaFrame* frame, float scale, int angle, DWORD color);
    // 00432630 (trial 00431F90): the frame on any four corners, in the order top left, top
    // right, bottom right, bottom left.
    void DrawQuad(int x0, int y0, int x1, int y1, int x2, int y2, int x3, int y3,
                  CSprRgbaFrame* frame, DWORD color);
    // 004327A0 (trial 00432100): sprite number `index` of a sheet at scale 1, no angle.
    void DrawSpriteIndex(int x, int y, CSprRes* sprites, int index, DWORD color);
    // 004327D0 (trial 00432130): every layer of one frame of an animation, at (x, y). With an
    // angle the layers' rectangles are turned about (x, y).
    void DrawActFrame(int x, int y, CActRes* act, CSprRes* sprites, int action, int frame,
                      float scale, int angle, DWORD color);

    // ---- software 2D layer (16 bit, 5-5-5 with red in the top bits) ----
    // 004313B0 (trial 00430D60): lock the back buffer and publish its bits and pitch in the
    // globals. 1 on success; 0 when the surface was lost.
    int  LockBackBuffer();
    // 004314C0 (trial 00430E70): show the frame (g_framework.Present). Every frame loop calls
    // it through its render context.
    void Present();
    void UnlockBackBuffer();        // 004314E0 (trial 00430E80)
    // 004314F0 (trial 00430E90): the 2,350 Korean glyphs (18 x 18 alpha bytes each, stored
    // by column), 761,400 bytes.
    static void LoadHangulFont(const char* file);
    // 00431570 (trial 00430F10): the ASCII glyphs and their advances (15 x 18 alpha per
    // character, 270 bytes each; then 128 ints).
    static void LoadAsciiFont(const char* file);
    // trial 00430FA0: draw text at (x, y). "&b" "&g" "&r" "&w" "&y" in the text
    // switch the colour (blue, green, red, white (the start), yellow).
    // When clipToBottom is set only the rows in the bottom 117 rows of the
    // screen are drawn (the message window).
    void DrawText(int x, int y, const char* text, int clipToBottom);
    // trial 00431100: the same with every colour inverted (a dark text).
    void DrawTextInverse(int x, int y, const char* text, int clipToBottom);
    // 00431930 (trial 00431290): width of the text in pixels.
    static int TextWidth(const char* text);
    // the glyphs (members, ecx = this; two identical pairs, one for each text function)
    void DrawHangulGlyph(int x, int y, int glyph, int r, int g, int b, int clip) const;          // 00431970 (trial 004312D0)
    void DrawAsciiGlyph(int x, int y, int ch, int r, int g, int b, int clip) const;              // 00431B20 (trial 00431480)
    void DrawHangulGlyphInverse(int x, int y, int glyph, int r, int g, int b, int clip) const;   // 00431CF0 (trial 00431650)
    void DrawAsciiGlyphInverse(int x, int y, int ch, int r, int g, int b, int clip) const;       // 00431EA0 (trial 00431800)
    // 00432070 (trial 004319D0): a run-length coded .bmp at (x, y), clipped at the bottom only.
    void DrawBitmap(int x, int y, CBitmapRes* bitmap);
    // 00432A00 (trial 00432360): write the back buffer as a 24 bit .bmp file. 0 on failure.
    int  SaveScreenshot(const char* file);

    float m_scaleX;                 // +0x00 projection scale across
    float m_scaleY;                 // +0x04 projection scale down
    float m_planeX;                 // Beta +0x08 frustum side-plane factor, tan(90 - 7.5 degrees) * aspect
    float m_planeY;                 // Beta +0x0C frustum top/bottom factor (C3dView::CollectVisible 00414610;
                                    //  the later game's m_projX / m_projY, SetSize 00430630)
    float m_aspect;                 // Beta +0x10 height / width (the trial's +0x08)
                                    // (offsets below are the trial's; Beta m_width is at +0x14:
                                    //  CMouse::Reset 0042F92A, CRC 2D code)
    int   m_width;                  // +0x0C 640
    int   m_height;                 // +0x10 480
    int   m_centerX;                // +0x14 width / 2
    int   m_centerY;                // +0x18 height / 2
    int   m_projX;                  // +0x1C screen x of the view axis (= width / 2)
    int   m_projY;                  // +0x20 screen y of the view axis: height / 2 less 35 pixels (7/96 of the height), so the
                                    //       ground the camera looks at sits a little below the middle
    int   m_frameCount;             // Beta +0x2C: new; frames shown (Present 004314C0 increments it,
                                    //  the ctor clears it at 00430462)
    float m_viewPitch;              // Beta +0x30 (trial +0x24) set by C3dView::Draw (Beta 00414390
    float m_viewDistance;           //  stores pitch to +0x30, distance to +0x34; trial +0x28)
                                    // (the device then sits at +0x38, the back buffer at +0x3C:
                                    //  LockBackBuffer 004313BA; the first triangle map at +0x40)
    IDirect3DDevice3* m_device;     // +0x2C
    IDirectDrawSurface4* m_backBuffer;  // +0x30 the framework's back buffer, for the 2D layer

    // The queues Flush 004307E0 empties. Between them it draws the queued faces of the
    // textures (CTextureList::FlushFaces): the opaque ones first, the transparent ones
    // with the alpha test on.
    typedef std::map<CTexture*, std::vector<CQueuedFace> > FaceMap;
    typedef std::map<CTexture*, std::vector<CTlTriangle> > TriMap;
    FaceMap m_faces;                // +0x40 textured triangles drawn after the opaque queued
                                    //  faces (the constructor 004303B0 builds it first)
    TriMap  m_blendTris;            // +0x50 blended textured triangles drawn without the alpha
                                    //  test after the sprites (the trial's m_blendTrisNoTest)
    std::vector<CFlatTriangle*>   m_additiveTris;   // +0x60 additive flat triangles
    std::vector<CQueuedSprite>    m_sprites;        // +0x70
    std::vector<CQueuedQuad>      m_quadSprites;    // +0x80
    std::vector<CQueuedRotQuad>   m_rotQuads;       // +0x90
    int     m_padB4;                // +0xA0 (the object is 0xA4 bytes)

    // trial 00418350 (the compiler kept one out-of-line copy of this inline
    // function): queue a triangle for its texture, in the opaque queue or,
    // when the texture has a transparent colour, the alpha tested one.
    void QueueTriangle(CTexture* texture, const CTlTriangle& tri)
    {
        // build fix: the Beta's models link their own face records onto the textures
        // (C3dInstance::Draw 0040F0C0); the ground (C3dGround::Draw 00416A30, not written
        // from the Beta bytes yet) still calls this. Its triangles go to the first map.
        CQueuedFace face;
        face.m_tri = tri;
        face.m_next = 0;
        m_faces[texture].push_back(face);
    }

    // trial 0041BB30 (also kept out of line once): queue a flat triangle for the
    // additive pass. The queue owns it from now on.
    void QueueAdditive(CFlatTriangle* tri)
    {
        m_additiveTris.push_back(tri);
    }
};

// The DirectX SDK sample framework's own error codes (d3dframe.h, 0x82000000 + n;
// the header is not in this SDK copy). Retail returns 0x8200000E from
// CD3DFramework::Present when there is no primary surface.
#ifndef D3DFWERR_NOTINITIALIZED
#define D3DFWERR_NOTINITIALIZED 0x8200000E
#endif

// The Beta's device is the later game's C3dDevice (src/ArcExe/Device.h; code in
// device.cpp), not the trial's DX7 CD3DFramework: GetRC / DeleteRC / ShowFrame are
// the trial's CreateRC / DestroyRC / Present.


#endif
