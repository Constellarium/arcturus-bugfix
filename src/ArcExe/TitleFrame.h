// TitleFrame.h - CTitleFrame, CLogoFrame and CWorldMapFrame, three of the
// top-level screens.

#ifndef ARC_TITLEFRAME_H
#define ARC_TITLEFRAME_H

#include "Frame3d.h"

class UIDesktop;

// The title screen: the start menu over title.bmp (page 0) and the load
// game window (page 1). The menu fields are those of a general list box
// (rows, a scroll offset and a scroll-arrow zone), of which the title
// screen uses only a fixed three-entry list.
class CTitleFrame : public C3dFrame         // vtable 006420B8, 0x68 bytes
{
    DECLARE_FACTORY(CTitleFrame)            // registrar 00601AC0

public:
    CTitleFrame();                          // 005FFF0D
    virtual ~CTitleFrame();                 // 005FFF2C

    virtual void Begin();                   // slot 3, 005FFF9D
    virtual void Run();                     // slot 4, 0060053C
    virtual void End();                     // slot 5, 005FFF48

    void InsertDisc();                      // 006000FB: "insert the disc" screen
    int  ConfirmQuit();                     // 0060029A: the Escape dialog, IDYES = 6
    void DrawMenuText();                    // 006005B5: the entries and the version
    int  HitTest();                         // 0060081B: the menu zone under the mouse
    void ClampPosition();                   // 00600A17: no callers
    void HandleInput();                     // 00600ACA: keys and clicks of page 0
    void UpdateMenuPage();                  // 00600EBF: one frame of page 0
    void UpdateLoadPage();                  // 00601267: one frame of page 1
    void CreateLoadMenu();                  // 00601543: build the page 1 desktop

public:
    int  m_menuX;                           // +0x34 top-left corner of the
    int  m_menuY;                           // +0x38 first entry, in pixels
    int  m_menuColumns;                     // +0x3C width in 20-pixel cells (6)
    int  m_menuRows;                        // +0x40 visible rows (3)
    int  m_selection;                       // +0x44 highlighted row
    int  m_itemCount;                       // +0x48 entries in the list (3)
    int  m_scrollZone;                      // +0x4C always -1 (never set elsewhere)
    int  m_scroll;                          // +0x50 first visible entry
    int  m_unused54;                        // +0x54 set to 0 by Begin, not read
    int  m_unused58;                        // +0x58 ditto
    int  m_frameCount;                      // +0x5C frames since Begin
    UIDesktop* m_desktop;                   // +0x60 the load window (page 1)
    int  m_page;                            // +0x64 0 menu, 1 load window
};

// The logo sequence before the intro movie: gravity.bmp, sonnori.bmp and
// notice.bmp, each faded in and out through a white overlay.
class CLogoFrame : public C3dFrame          // vtable 006420D8, 0x38 bytes
{
    DECLARE_FACTORY(CLogoFrame)             // registrar 00601C30

public:
    CLogoFrame();                           // 006016E8
    virtual ~CLogoFrame();                  // 00601707

    virtual void Begin();                   // slot 3, 00601723
    virtual void Run();                     // slot 4, 00601745

public:
    int  m_frameCount;                      // +0x34 frames since Begin
};

// The world map screen.
class CWorldMapFrame : public C3dFrame      // vtable 0064242C
{
    DECLARE_FACTORY(CWorldMapFrame)         // registrar 0060D0C0

public:
    CWorldMapFrame();                       // 0060C0B0
    virtual ~CWorldMapFrame();              // 0060C0CF

    virtual void Begin();                   // slot 3, 0060C1D0
    virtual void Run();                     // slot 4, 0060C3FB
    virtual void End();                     // slot 5, 0060CCDE

    // The visible location under the map point (x, y), or -1.
    int  HitTest(int x, int y);
    void CheckScreenshot();                 // 0060CCC8: the screenshot key
    int  ConfirmQuit();                     // 0060CD1A: the Escape dialog, IDYES = 6

public:
    int  m_frameCount;                      // +0x34 counted, never read
    int  m_scrollX;                         // +0x38 map pixel at the screen's
    int  m_scrollY;                         // +0x3C top-left corner
};

#endif // ARC_TITLEFRAME_H
