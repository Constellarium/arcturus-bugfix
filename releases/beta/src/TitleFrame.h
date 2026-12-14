// TitleFrame.h - CLogoFrame and CTitleFrame, the first two screens of the
// trial: the three company logos, then the title with a three entry start
// menu. Code 0046EAE0 (trial 004661F0)-trial 00467900 (the title screen's own functions; the
// stretch before it, trial 00465830-0046EB40 (trial 00466250), is the particle code).
//
// Like the later game's title (src/ArcExe/title.cpp) the screen is drawn
// in two passes: the 2D bitmaps through the software layer (lock the back
// buffer, draw, unlock), then the Direct3D overlay (fade rectangle, TGA
// logos, dialog frame, mouse cursor). The trial's has no load-game window,
// no disc check and no quit dialog.

#ifndef TRIAL_TITLEFRAME_H
#define TRIAL_TITLEFRAME_H

#include "Frame3d.h"

// 0x68 bytes, vtable 00483EDC. Wizard, Sonnori and Gravity logos in turn,
// each fading in and out, then on to the title scene.
class CLogoFrame : public C3dFrame
{
    DECLARE_FACTORY(CLogoFrame)     // registrar 0046F810 (trial 004672D0), Create 0046F890 (trial 00467350), IsKindOf trial 004673B0

public:
    CLogoFrame();                   // 0046F950 (trial 00467410)
    virtual ~CLogoFrame();          // 0046F970 (trial 00467430) (scalar deleting 0046F910 (trial 004673D0))

    virtual void Begin();           // slot 3, 0046F980 (trial 00467440)
    virtual void Run();             // slot 4, trial 00467460

    int m_frameCount;               // +0x64 frames since Begin
};

// 0x90 bytes, vtable 00483EBC. The menu fields are those of a general list
// box (rows, a scroll offset and a scroll arrow zone) of which the title
// uses a fixed list of three entries; same layout as the later game's.
class CTitleFrame : public C3dFrame
{
    DECLARE_FACTORY(CTitleFrame)    // registrar 0046EB40 (trial 00466250), Create 0046EBC0 (trial 004662D0), IsKindOf trial 00466330

public:
    CTitleFrame();                  // 0046EC80 (trial 00466390)
    virtual ~CTitleFrame();         // 0046ECA0 (trial 004663B0) (scalar deleting 0046EC40 (trial 00466350))

    virtual void Begin();           // slot 3, 0046ECB0 (trial 004663C0)
    virtual void Run();             // slot 4, trial 00466430

    // trial 004667C0: the dialog frame around the menu: a grid of 9 pieces of
    // system/dlgFrame (corners, edges, middle), `columns` x `rows` cells
    // of 20 pixels.
    void DrawBox(int x, int y, int columns, int rows);
    // 0046F0D0 (trial 00466B90): the entries; the highlighted one in red.
    void DrawMenuText();
    // 0046F2B0 (trial 00466D70): the menu zone under the mouse: the row number, or -97 (the
    // header strip above the list), -98 / -99 / -100 (the scroll bar, its
    // lower and upper arrow), 100 + n (the strip below the list), -1 none.
    int  HitTest();
    // 0046F3F0 (trial 00466EB0): mouse and keys of the menu, and the choice itself.
    void HandleInput();

    int m_menuX;                    // +0x64 top left corner of the first entry
    int m_menuY;                    // +0x68
    int m_menuColumns;              // +0x6C width in 20 pixel cells (8)
    int m_menuRows;                 // +0x70 visible rows (3)
    int m_selection;                // +0x74 highlighted row
    int m_itemCount;                // +0x78 entries in the list (3)
    int m_scrollZone;               // +0x7C always -1 (nothing sets it)
    int m_scroll;                   // +0x80 first visible entry
    int m_unused84;                 // +0x84 set to 0 by Begin, never read
    int m_unused88;                 // +0x88 ditto
    int m_frameCount;               // +0x8C frames since Begin
};

#endif // TRIAL_TITLEFRAME_H
