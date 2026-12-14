// ground.cpp - C3dGround (.gnd terrain), CGroundPick and C3dGroundPickInfo.
// Code 00415B20 (trial 004144E0)-00415E40 (trial 00414810) (registrar, constructor, Alloc/Free), Load
// 00415E40 (trial 00414810), BuildLighting trial 00414B40, GetCellColour trial 00414ED0, Draw trial 00414F70,
// DrawPick trial 004185B0 and the pick list 0041AF40 (trial 0041D2F0)-0041D4FF.
//
// Draw and DrawPick are the same code except for the part that fills the
// pick list; as in the binary, each has its own copy (the shared
// DrawCells body is written out in both).
//
// Where the code is compared with the later game's ground.cpp, the later one
// has grown the water set, the wave height, a margin on the visible window
// and a per cell flag. None of them is in this version.

#include "Common.h"
#include "Ground.h"
#include "Actor3d.h"
#include "FileStream.h"
#include "TextureMgr.h"
#include "TexCache.h"
#include "window.h"
#include <math.h>                      // build fix: sin

IMPLEMENT_RESOURCE(C3dGround, "gnd")        // static registrar at 004A6170, built by 00415A70 (trial 00414430)

// g_groundPicks is defined in battle_menu.cpp (Beta 0057FA40, static constructor 0044FFD0).

#define DEG_TO_RAD 0.017453289f    // 00483490; a literal (see BUILD.md)
#define CLIP_NEAR 1.0f                // 00483394: nearest z a corner is projected at; a literal (see BUILD.md)

// The texture names a .gnd file lists (1000 slots, built by 00415DD0 (trial 004147A0) and taken
// down by trial 004147D0); a cell holds an index into this table while it loads.
static std::string s_gndTextures[1000];     // 004A22F0

// ---- the map -----------------------------------------------------------
// 004196D0 (trial 0041BCE0), defined before its first use: the array news call it
// directly and with no unwind frame (exp/na2.cpp)
// 004196D0 (trial 0041BCE0) (one copy for every empty constructor)
C3dGroundCell::C3dGroundCell()
{
}


void C3dGround::Alloc(int width, int height)
{
    Free();
    m_cells = new C3dGroundCell[width * height];
    m_width = width;
    m_height = height;
}

// trial 00414760. C3dAttr::Free (res_pal.cpp) is this same body: both classes keep
// the same four fields, and the compiler shared the code.
void C3dGround::Free()
{
    if (m_cells != NULL)
    {
        delete[] m_cells;
        m_cells = NULL;
    }
    m_width = 0;
    m_height = 0;
}

// The file (see C3dGroundCell for where each value goes):
//   int textureCount, width, height
//   textureCount * char[0x50]   texture names (each is loaded into the texture manager here)
//   width * height * 0x84 bytes, one cell each, row by row:
//     int   topTexture, sideTexture, frontTexture   index into the names, -1 for none
//     float height[4]
//     DWORD colour
//     int   value
//     float topUv[4][2], sideUv[4][2], frontUv[4][2]
bool C3dGround::Load(const char* name)
{
    // 00415E40 (Beta): the textures go to the list cache (g_textureList), .bmp only
    CFileStream file;
    file.Open(name, 0);

    int textureCount, width, height;
    struct
    {
        int   texture[3];           // top, side, front
        float height[4];
        DWORD colour;
        int   value;
        CGndUV topUV[4];
        CGndUV sideUV[4];
        CGndUV frontUV[4];
    } record;
    file.Read(&textureCount, 4);
    file.Read(&width, 4);
    file.Read(&height, 4);

    char textureName[80];
    int i;
    int x;
    C3dGroundCell* cell;
    int c;
    for (i = 0; i < textureCount; i++)
    {
        file.Read(textureName, 0x50);
        g_textureList.Load(textureName);
        s_gndTextures[i] = std::string(textureName);
    }

    Alloc(width, height);

    for (i = 0; i < m_height; i++)
    {
        for (x = 0; x < m_width; x++)
        {
            file.Read(&record, 0x84);

            cell = CellAt(x, i);
            if (record.texture[0] == -1)
                cell->top.texture = NULL;
            else
                cell->top.texture = g_textureList.Get(s_gndTextures[record.texture[0]].c_str());
            if (record.texture[2] == -1)
                cell->front.texture = NULL;
            else
                cell->front.texture = g_textureList.Get(s_gndTextures[record.texture[2]].c_str());
            if (record.texture[1] == -1)
                cell->side.texture = NULL;
            else
                cell->side.texture = g_textureList.Get(s_gndTextures[record.texture[1]].c_str());
            for (c = 0; c < 4; c++)
            {
                cell->top.uv[c] = record.topUV[c];
                cell->side.uv[c] = record.sideUV[c];
                cell->front.uv[c] = record.frontUV[c];
            }
            cell->colour = record.colour;
            cell->m_value = record.value;
            cell->height[0] = record.height[0];
            cell->height[1] = record.height[1];
            cell->height[2] = record.height[2];
            cell->height[3] = record.height[3];
        }
    }
    file.Close();
    return true;
}

// ---- lighting ----------------------------------------------------------

void C3dGround::BuildLighting(const CVector* lightDir, const CVector* diffuse, const CVector* ambient)
{
    // First the normals of the two triangles of every cell. Their corners
    // are (0,0) (1,0) (0,1) and (1,0) (0,1) (1,1) of the cell.
    int z, x;
    for (z = 0; z < m_height; z++)
    {
        for (x = 0; x < m_width; x++)
        {
            C3dGroundCell* cell = CellAt(x, z);
            CVector p0, p1, p2, p3;
            p0.Set(0.0f, cell->height[0], 0.0f);
            p1.Set((float)m_unit, cell->height[1], 0.0f);
            p2.Set(0.0f, cell->height[2], (float)m_unit);
            p3.Set((float)m_unit, cell->height[3], (float)m_unit);
            cell->normal1.Cross(p2 - p1, p2 - p0);
            cell->normal1.Normalize();
            cell->normal2.Cross(p3 - p1, p3 - p2);
            cell->normal2.Normalize();
        }
    }

    // Then the colour of the corner (0,0) of every cell: the corner is shared
    // by this cell's first triangle, both of the cell to the left and above,
    // and the second triangle of the cell diagonally above-left. The sum of
    // their normals is the corner's normal.
    for (z = 0; z < m_height; z++)
    {
        for (x = 0; x < m_width; x++)
        {
            C3dGroundCell* cell = CellAt(x, z);
            CVector normal = cell->normal1;
            if (x >= 1)
            {
                C3dGroundCell* left = CellAt(x - 1, z);
                normal += left->normal1;
                normal += left->normal2;
                if (z > 0)
                    normal += CellAt(x - 1, z - 1)->normal2;
            }
            if (z > 0)
            {
                C3dGroundCell* above = CellAt(x, z - 1);
                normal += above->normal1;
                normal += above->normal2;
            }
            normal.Normalize();

            float d = normal.z * lightDir->z + normal.y * lightDir->y + normal.x * lightDir->x;
            if (d < 0.0f)
                d = 0.0f;
            else if (d > 1.0f)
                d = 1.0f;

            float r = d * diffuse->x + ambient->x;
            if (r > 1.0f)
                r = 1.0f;
            float g = d * diffuse->y + ambient->y;
            if (g > 1.0f)
                g = 1.0f;
            float b = d * diffuse->z + ambient->z;
            if (b > 1.0f)
                b = 1.0f;

            DWORD colour = cell->colour;
            DWORD red = (DWORD)((float)((colour >> 16) & 0xFF) * r);
            DWORD green = (DWORD)((float)((colour >> 8) & 0xFF) * g);
            DWORD blue = (DWORD)((float)(colour & 0xFF) * b);
            cell->lit = (((red | 0xFFFFFF00) << 8 | green) << 8) | blue;
        }
    }
}

int C3dGround::GetCellColour(float x, float z)
{
    int cx = (int)(((float)m_unit * (float)m_width * 0.5f + x) / (float)m_unit);
    int cz = (int)(((float)m_unit * (float)m_height * 0.5f + z) / (float)m_unit);
    if (cx < 0 || cz < 0 || cx >= m_width || cz >= m_height)
    {
        ErrorBoxCaption((int)x);
        ErrorBoxCaption((int)z);
        return -1;
    }
    return (int)CellAt(cx, cz)->colour;
}

// ---- drawing -----------------------------------------------------------

// Build fix (see Ground.h): the Beta's single ground draw 00416A30 is not written.
void C3dGround::Draw(CRC* rc, const CMatrix* view, float eyeHeight, float waterLevel,
                     CGroundPick* picks, int cursorX, int cursorZ)
{
    if (picks != NULL)
        DrawPick(rc, view, eyeHeight, waterLevel, picks, cursorX, cursorZ);
    else
        DrawPlain(rc, view, eyeHeight, waterLevel);
}

// trial 00414F70: the terrain and the water (the trial's Draw).
void C3dGround::DrawPlain(CRC* rc, const CMatrix* view, float eyeHeight, float waterLevel)
{
    static int s_waterFrame;        // 004A6184
    static int s_wavePhase;         // 004A6188
    // The water texture: water000.bmp .. water031.bmp, a new one every
    // three frames (the counter runs 0..0x5F).
    s_waterFrame++;
    if (s_waterFrame > 0x5F)
        s_waterFrame = 0;
    char waterName[20];
    if (s_waterFrame / 3 < 10)
        sprintf(waterName, "water00%d.bmp", s_waterFrame / 3);
    else
        sprintf(waterName, "water0%d.bmp", s_waterFrame / 3);
    CTexture* waterTexture = g_textures.Get(waterName);
    s_wavePhase += 2;

    // Where the screen's corners look at the ground: send a ray through each
    // corner of the screen and meet it with the plane y = 0. The inverse of the
    // view's rotation turns the ray from view space to world space.
    CMatrix inv;
    inv.SetInverse3x3(*view);
    float left = -(float)rc->m_centerX / (rc->m_aspect * rc->m_scaleX);
    float right = (float)rc->m_centerX / (rc->m_aspect * rc->m_scaleX);
    float top = -(float)rc->m_centerY / rc->m_scaleY;
    float bottom = (float)rc->m_centerY / rc->m_scaleY;

    float cornerX[5], cornerZ[5];
    const float rayX[4] = { left, right, left, right };
    const float rayY[4] = { top, top, bottom, bottom };
    int i;
    for (i = 0; i < 4; i++)
    {
        float t = -inv.m[3][1] / (inv.m[0][1] * rayX[i] + inv.m[1][1] * rayY[i] + inv.m[2][1]);
        cornerX[i] = inv.m[2][0] * t + inv.m[0][0] * t * rayX[i] + inv.m[1][0] * t * rayY[i] + inv.m[3][0];
        cornerZ[i] = inv.m[2][2] * t + inv.m[0][2] * t * rayX[i] + inv.m[1][2] * t * rayY[i] + inv.m[3][2];
    }
    // and the point at the bottom of the screen, in the middle, on the plane
    // at the camera target's height
    {
        float t = (eyeHeight - inv.m[3][1]) / (inv.m[1][1] * bottom + inv.m[2][1]);
        cornerX[4] = inv.m[2][0] * t + inv.m[1][0] * t * bottom + inv.m[3][0];
        cornerZ[4] = inv.m[2][2] * t + inv.m[1][2] * t * bottom + inv.m[3][2];
    }

    float minX = cornerX[0], maxX = cornerX[0], minZ = cornerZ[0], maxZ = cornerZ[0];
    for (i = 1; i < 5; i++)
    {
        if (cornerX[i] < minX)
            minX = cornerX[i];
        if (cornerX[i] > maxX)
            maxX = cornerX[i];
        if (cornerZ[i] < minZ)
            minZ = cornerZ[i];
        if (cornerZ[i] > maxZ)
            maxZ = cornerZ[i];
    }

    // The window of cells that those points span, as cell numbers.
    float halfWidth = (float)(m_width * m_unit / 2);
    float halfHeight = (float)(m_height * m_unit / 2);
    float unit = (float)m_unit;
    float v;
    v = (halfWidth + minX) / unit;
    int x0 = (int)(v > 0.0f ? v : 0.0f);
    v = (halfWidth + maxX) / unit;
    int x1 = (int)(v < (float)(m_width - 1) ? v : (float)(m_width - 1));
    v = (halfHeight + minZ) / unit;
    int z0 = (int)(v > 0.0f ? v : 0.0f);
    v = (halfHeight + maxZ) / unit;
    int z1 = (int)(v < (float)(m_height - 1) ? v : (float)(m_height - 1));

    // The window is only a guess (the plane is flat, the ground is not): grow
    // it by a cell on every side that has a cell on the screen in its outer
    // row or column, until none has. Row and column 0 and the last are never
    // drawn (the walls and the lighting look one cell further).
    for (;;)
    {
        int found = 0;
        int clamped = 0;
        int x, z;
        for (x = x0; x <= x1; x++)                  // the top row
        {
            bool onScreen = false;
            {
                CVector edge[4];
                const C3dGroundCell* c = CellAt(x, z0);
                edge[0].Set(WorldX(x),     c->height[0], WorldZ(z0));
                edge[1].Set(WorldX(x + 1), c->height[1], WorldZ(z0));
                edge[2].Set(WorldX(x),     c->height[2], WorldZ(z0 + 1));
                edge[3].Set(WorldX(x + 1), c->height[3], WorldZ(z0 + 1));
                for (int k = 0; k < 4; k++)
                {
                    CGroundVertex v;
                    CVector t;
                    t.Transform(edge[k], *view);
                    if (t.z < CLIP_NEAR)
                        t.z = CLIP_NEAR;
                    float rhw = 1.0f / t.z;
                    v.sx = t.x * rc->m_scaleX * rhw + (float)rc->m_projX;
                    v.sy = t.y * rhw * rc->m_scaleY + (float)rc->m_projY;
                    if (v.sx < (float)rc->m_width && v.sx >= 0.0f && v.sy < (float)rc->m_height && v.sy >= 0.0f)
                    {
                        onScreen = true;
                        break;
                    }
                }
            }
            if (onScreen)
            {
                found |= 1;
                break;
            }
        }
        for (z = z0 + 1; z <= z1; z++)              // the left column
        {
            bool onScreen = false;
            {
                CVector edge[4];
                const C3dGroundCell* c = CellAt(x0, z);
                edge[0].Set(WorldX(x0),     c->height[0], WorldZ(z));
                edge[1].Set(WorldX(x0 + 1), c->height[1], WorldZ(z));
                edge[2].Set(WorldX(x0),     c->height[2], WorldZ(z + 1));
                edge[3].Set(WorldX(x0 + 1), c->height[3], WorldZ(z + 1));
                for (int k = 0; k < 4; k++)
                {
                    CGroundVertex v;
                    CVector t;
                    t.Transform(edge[k], *view);
                    if (t.z < CLIP_NEAR)
                        t.z = CLIP_NEAR;
                    float rhw = 1.0f / t.z;
                    v.sx = t.x * rc->m_scaleX * rhw + (float)rc->m_projX;
                    v.sy = t.y * rhw * rc->m_scaleY + (float)rc->m_projY;
                    if (v.sx < (float)rc->m_width && v.sx >= 0.0f && v.sy < (float)rc->m_height && v.sy >= 0.0f)
                    {
                        onScreen = true;
                        break;
                    }
                }
            }
            if (onScreen)
            {
                found |= 2;
                break;
            }
        }
        for (z = z0 + 1; z <= z1; z++)              // the right column
        {
            bool onScreen = false;
            {
                CVector edge[4];
                const C3dGroundCell* c = CellAt(x1, z);
                edge[0].Set(WorldX(x1),     c->height[0], WorldZ(z));
                edge[1].Set(WorldX(x1 + 1), c->height[1], WorldZ(z));
                edge[2].Set(WorldX(x1),     c->height[2], WorldZ(z + 1));
                edge[3].Set(WorldX(x1 + 1), c->height[3], WorldZ(z + 1));
                for (int k = 0; k < 4; k++)
                {
                    CGroundVertex v;
                    CVector t;
                    t.Transform(edge[k], *view);
                    if (t.z < CLIP_NEAR)
                        t.z = CLIP_NEAR;
                    float rhw = 1.0f / t.z;
                    v.sx = t.x * rc->m_scaleX * rhw + (float)rc->m_projX;
                    v.sy = t.y * rhw * rc->m_scaleY + (float)rc->m_projY;
                    if (v.sx < (float)rc->m_width && v.sx >= 0.0f && v.sy < (float)rc->m_height && v.sy >= 0.0f)
                    {
                        onScreen = true;
                        break;
                    }
                }
            }
            if (onScreen)
            {
                found |= 4;
                break;
            }
        }
        for (x = x0 + 1; x < x1; x++)               // the bottom row
        {
            bool onScreen = false;
            {
                CVector edge[4];
                const C3dGroundCell* c = CellAt(x, z1);
                edge[0].Set(WorldX(x),     c->height[0], WorldZ(z1));
                edge[1].Set(WorldX(x + 1), c->height[1], WorldZ(z1));
                edge[2].Set(WorldX(x),     c->height[2], WorldZ(z1 + 1));
                edge[3].Set(WorldX(x + 1), c->height[3], WorldZ(z1 + 1));
                for (int k = 0; k < 4; k++)
                {
                    CGroundVertex v;
                    CVector t;
                    t.Transform(edge[k], *view);
                    if (t.z < CLIP_NEAR)
                        t.z = CLIP_NEAR;
                    float rhw = 1.0f / t.z;
                    v.sx = t.x * rc->m_scaleX * rhw + (float)rc->m_projX;
                    v.sy = t.y * rhw * rc->m_scaleY + (float)rc->m_projY;
                    if (v.sx < (float)rc->m_width && v.sx >= 0.0f && v.sy < (float)rc->m_height && v.sy >= 0.0f)
                    {
                        onScreen = true;
                        break;
                    }
                }
            }
            if (onScreen)
            {
                found |= 8;
                break;
            }
        }
        if (found == 0)
            break;
        if (found & 1)
            z0--;
        if (found & 2)
            x0--;
        if (found & 4)
            x1++;
        if (found & 8)
            z1++;
        if (x0 < 1)
        {
            clamped = 2;
            x0 = 1;
        }
        if (z0 < 1)
        {
            clamped |= 1;
            z0 = 1;
        }
        if (x1 > m_width - 2)
        {
            clamped |= 4;
            x1 = m_width - 2;
        }
        if (z1 > m_height - 2)
        {
            clamped |= 8;
            z1 = m_height - 2;
        }
        if (found == clamped)
            break;
    }

    for (int z = z0; z <= z1; z++)
    {
        for (int x = x0; x <= x1; x++)
        {
            // The water height at the cell's corners: the cell's own row of
            // the wave, and one step before and after.
            int angle = s_wavePhase + (x + z) * 50;
            while (angle > 360)
                angle -= 360;
            float mate = (float)((float)sin((float)angle * DEG_TO_RAD) + waterLevel);
            angle = s_wavePhase + (x + z - 1) * 50;
            while (angle > 360)
                angle -= 360;
            float spot = (float)((float)sin((float)angle * DEG_TO_RAD) + waterLevel);
            angle = s_wavePhase + (x + z + 1) * 50;
            while (angle > 360)
                angle -= 360;
            float yes = (float)((float)sin((float)angle * DEG_TO_RAD) + waterLevel);

            C3dGroundCell* cell = CellAt(x, z);
            C3dGroundCell* right = CellAt(x + 1, z);
            C3dGroundCell* below = CellAt(x, z + 1);
            C3dGroundCell* diagonal = CellAt(x + 1, z + 1);

            CGroundVertex screen[4];
            CVector corner[4];

            // The water, where a corner of the cell is under the surface.
            // (y grows downward: a height greater than the water's is lower.)
            if (mate < cell->height[0] || mate < cell->height[1] || mate < cell->height[2] || mate < cell->height[3])
            {
                corner[0].Set(WorldX(x),     spot, WorldZ(z));
                corner[1].Set(WorldX(x + 1), mate, WorldZ(z));
                corner[2].Set(WorldX(x),     mate, WorldZ(z + 1));
                corner[3].Set(WorldX(x + 1), yes,  WorldZ(z + 1));
                for (i = 0; i < 4; i++)
                    {
                        CVector t;
                        t.Transform(corner[i], *view);
                        if (t.z < CLIP_NEAR)
                            t.z = CLIP_NEAR;
                        float rhw = 1.0f / t.z;
                        screen[i].sx = t.x * rc->m_scaleX * rhw + (float)rc->m_projX;
                        screen[i].sy = t.y * rhw * rc->m_scaleY + (float)rc->m_projY;
                        screen[i].rhw = rhw;
                    }

                // Under the surface the water is translucent (alpha 0xC0), where
                // the ground rises out of it it is opaque.
                DWORD colour[4];
                for (i = 0; i < 4; i++)
                    colour[i] = (cell->height[i] <= mate) ? 0xFFFFFFFF : 0xC0FFFFFF;
                // Four cells of the texture repeat across the map.
                float u = (float)(x % 4);
                float vv = (float)(z % 4);

                if ((screen[2].sy - screen[0].sy) * (screen[1].sx - screen[0].sx) < (screen[1].sy - screen[0].sy) * (screen[2].sx - screen[0].sx))
                {
                    CTlTriangle tri;
                    for (i = 0; i < 3; i++)
                    {
                        tri.v[i].x = screen[i].sx;
                        tri.v[i].y = screen[i].sy;
                        tri.v[i].z = 10.0f * screen[i].rhw;
                        tri.v[i].rhw = screen[i].rhw;
                        tri.v[i].color = colour[i];
                    }
                    tri.v[0].u = u * 0.25f;         tri.v[0].v = vv * 0.25f;
                    tri.v[1].u = (u + 1.0f) * 0.25f; tri.v[1].v = vv * 0.25f;
                    tri.v[2].u = u * 0.25f;         tri.v[2].v = (vv + 1.0f) * 0.25f;
                    rc->m_blendTris[waterTexture].push_back(tri);   // build fix: the Beta ground is not written from its bytes yet; the water goes to the blended map
                }
                if ((screen[2].sy - screen[1].sy) * (screen[3].sx - screen[1].sx) < (screen[3].sy - screen[1].sy) * (screen[2].sx - screen[1].sx))
                {
                    CTlTriangle tri;
                    for (i = 0; i < 3; i++)
                    {
                        tri.v[i].x = screen[i + 1].sx;
                        tri.v[i].y = screen[i + 1].sy;
                        tri.v[i].z = 10.0f * screen[i + 1].rhw;
                        tri.v[i].rhw = screen[i + 1].rhw;
                        tri.v[i].color = colour[i + 1];
                    }
                    tri.v[0].u = (u + 1.0f) * 0.25f; tri.v[0].v = vv * 0.25f;
                    tri.v[1].u = u * 0.25f;         tri.v[1].v = (vv + 1.0f) * 0.25f;
                    tri.v[2].u = (u + 1.0f) * 0.25f; tri.v[2].v = (vv + 1.0f) * 0.25f;
                    rc->m_blendTris[waterTexture].push_back(tri);   // build fix: the Beta ground is not written from its bytes yet; the water goes to the blended map
                }
            }

            // The top of the cell.
            corner[0].Set(WorldX(x),     cell->height[0], WorldZ(z));
            corner[1].Set(WorldX(x + 1), cell->height[1], WorldZ(z));
            corner[2].Set(WorldX(x),     cell->height[2], WorldZ(z + 1));
            corner[3].Set(WorldX(x + 1), cell->height[3], WorldZ(z + 1));
            for (i = 0; i < 4; i++)
                {
                    CVector t;
                    t.Transform(corner[i], *view);
                    if (t.z < CLIP_NEAR)
                        t.z = CLIP_NEAR;
                    float rhw = 1.0f / t.z;
                    screen[i].sx = t.x * rc->m_scaleX * rhw + (float)rc->m_projX;
                    screen[i].sy = t.y * rhw * rc->m_scaleY + (float)rc->m_projY;
                    screen[i].rhw = rhw;
                }

            if (((screen[0].sy >= 0.0f || screen[1].sy >= 0.0f || screen[2].sy >= 0.0f || screen[3].sy >= 0.0f)
                 && (screen[0].sy <= (float)rc->m_height || screen[1].sy <= (float)rc->m_height || screen[2].sy <= (float)rc->m_height || screen[3].sy <= (float)rc->m_height)
                 && (screen[0].sx >= 0.0f || screen[1].sx >= 0.0f || screen[2].sx >= 0.0f || screen[3].sx >= 0.0f)
                 && (screen[0].sx <= (float)rc->m_width || screen[1].sx <= (float)rc->m_width || screen[2].sx <= (float)rc->m_width || screen[3].sx <= (float)rc->m_width)))
            {
                // Triangle (0) (1) (2), lit by the colours of the cell and the
                // cells to its right and below.
                if ((screen[2].sy - screen[0].sy) * (screen[1].sx - screen[0].sx) < (screen[1].sy - screen[0].sy) * (screen[2].sx - screen[0].sx))
                {
                    if (cell->top.texture != NULL)
                    {
                        CTlTriangle tri;
                        tri.v[0].x = screen[0].sx;
                        tri.v[0].y = screen[0].sy;
                        tri.v[0].z = 10.0f * screen[0].rhw;
                        tri.v[0].rhw = screen[0].rhw;
                        tri.v[0].color = cell->lit;
                        tri.v[0].u = cell->top.uv[0].u;
                        tri.v[0].v = cell->top.uv[0].v;
                        tri.v[1].x = screen[1].sx;
                        tri.v[1].y = screen[1].sy;
                        tri.v[1].z = 10.0f * screen[1].rhw;
                        tri.v[1].rhw = screen[1].rhw;
                        tri.v[1].color = right->lit;
                        tri.v[1].u = cell->top.uv[1].u;
                        tri.v[1].v = cell->top.uv[1].v;
                        tri.v[2].x = screen[2].sx;
                        tri.v[2].y = screen[2].sy;
                        tri.v[2].z = 10.0f * screen[2].rhw;
                        tri.v[2].rhw = screen[2].rhw;
                        tri.v[2].color = below->lit;
                        tri.v[2].u = cell->top.uv[2].u;
                        tri.v[2].v = cell->top.uv[2].v;
                        rc->QueueTriangle(cell->top.texture, tri);
                    }
                }
                // Triangle (1) (3) (2); the order of the corners is the other way
                // round, so it faces the other way too.
                if ((screen[2].sy - screen[1].sy) * (screen[3].sx - screen[1].sx) < (screen[3].sy - screen[1].sy) * (screen[2].sx - screen[1].sx))
                {
                    if (cell->top.texture != NULL)
                    {
                        CTlTriangle tri;
                        tri.v[0].x = screen[1].sx;
                        tri.v[0].y = screen[1].sy;
                        tri.v[0].z = 10.0f * screen[1].rhw;
                        tri.v[0].rhw = screen[1].rhw;
                        tri.v[0].color = right->lit;
                        tri.v[0].u = cell->top.uv[1].u;
                        tri.v[0].v = cell->top.uv[1].v;
                        tri.v[1].x = screen[3].sx;
                        tri.v[1].y = screen[3].sy;
                        tri.v[1].z = 10.0f * screen[3].rhw;
                        tri.v[1].rhw = screen[3].rhw;
                        tri.v[1].color = diagonal->lit;
                        tri.v[1].u = cell->top.uv[3].u;
                        tri.v[1].v = cell->top.uv[3].v;
                        tri.v[2].x = screen[2].sx;
                        tri.v[2].y = screen[2].sy;
                        tri.v[2].z = 10.0f * screen[2].rhw;
                        tri.v[2].rhw = screen[2].rhw;
                        tri.v[2].color = below->lit;
                        tri.v[2].u = cell->top.uv[2].u;
                        tri.v[2].v = cell->top.uv[2].v;
                        rc->QueueTriangle(cell->top.texture, tri);
                    }
                }
            }

            // The wall to the next row (z + 1), where the next cell's top edge
            // is not at the same heights as this cell's bottom edge.
            if (z < m_height - 1 && (cell->height[2] != below->height[0] || cell->height[3] != below->height[1]))
            {
                corner[0].Set(WorldX(x),     cell->height[2],  WorldZ(z + 1));
                corner[1].Set(WorldX(x + 1), cell->height[3],  WorldZ(z + 1));
                corner[2].Set(WorldX(x),     below->height[0], WorldZ(z + 1));
                corner[3].Set(WorldX(x + 1), below->height[1], WorldZ(z + 1));
                for (i = 0; i < 4; i++)
                    {
                        CVector t;
                        t.Transform(corner[i], *view);
                        if (t.z < CLIP_NEAR)
                            t.z = CLIP_NEAR;
                        float rhw = 1.0f / t.z;
                        screen[i].sx = t.x * rc->m_scaleX * rhw + (float)rc->m_projX;
                        screen[i].sy = t.y * rhw * rc->m_scaleY + (float)rc->m_projY;
                        screen[i].rhw = rhw;
                    }
                if (((screen[0].sy >= 0.0f || screen[1].sy >= 0.0f || screen[2].sy >= 0.0f || screen[3].sy >= 0.0f)
                 && (screen[0].sy <= (float)rc->m_height || screen[1].sy <= (float)rc->m_height || screen[2].sy <= (float)rc->m_height || screen[3].sy <= (float)rc->m_height)
                 && (screen[0].sx >= 0.0f || screen[1].sx >= 0.0f || screen[2].sx >= 0.0f || screen[3].sx >= 0.0f)
                 && (screen[0].sx <= (float)rc->m_width || screen[1].sx <= (float)rc->m_width || screen[2].sx <= (float)rc->m_width || screen[3].sx <= (float)rc->m_width)) && cell->front.texture != NULL)
                {
                    if ((screen[2].sy - screen[0].sy) * (screen[1].sx - screen[0].sx) < (screen[1].sy - screen[0].sy) * (screen[2].sx - screen[0].sx))
                    {
                        CTlTriangle tri;
                        for (i = 0; i < 3; i++)
                            tri.v[i].x = screen[i].sx;
                            tri.v[i].y = screen[i].sy;
                            tri.v[i].z = 10.0f * screen[i].rhw;
                            tri.v[i].rhw = screen[i].rhw;
                            tri.v[i].color = 0xFFFFFFFF;
                            tri.v[i].u = cell->front.uv[i].u;
                            tri.v[i].v = cell->front.uv[i].v;
                        rc->QueueTriangle(cell->front.texture, tri);
                    }
                    if ((screen[2].sy - screen[1].sy) * (screen[3].sx - screen[1].sx) < (screen[3].sy - screen[1].sy) * (screen[2].sx - screen[1].sx))
                    {
                        CTlTriangle tri;
                        for (i = 0; i < 3; i++)
                            tri.v[i].x = screen[i + 1].sx;
                            tri.v[i].y = screen[i + 1].sy;
                            tri.v[i].z = 10.0f * screen[i + 1].rhw;
                            tri.v[i].rhw = screen[i + 1].rhw;
                            tri.v[i].color = 0xFFFFFFFF;
                            tri.v[i].u = cell->front.uv[i + 1].u;
                            tri.v[i].v = cell->front.uv[i + 1].v;
                        rc->QueueTriangle(cell->front.texture, tri);
                    }
                }
            }

            // The wall to the next column (x + 1).
            if (x < m_width - 1 && (cell->height[1] != right->height[0] || cell->height[3] != right->height[2]))
            {
                corner[0].Set(WorldX(x + 1), cell->height[3],  WorldZ(z + 1));
                corner[1].Set(WorldX(x + 1), cell->height[1],  WorldZ(z));
                corner[2].Set(WorldX(x + 1), right->height[2], WorldZ(z + 1));
                corner[3].Set(WorldX(x + 1), right->height[0], WorldZ(z));
                for (i = 0; i < 4; i++)
                    {
                        CVector t;
                        t.Transform(corner[i], *view);
                        if (t.z < CLIP_NEAR)
                            t.z = CLIP_NEAR;
                        float rhw = 1.0f / t.z;
                        screen[i].sx = t.x * rc->m_scaleX * rhw + (float)rc->m_projX;
                        screen[i].sy = t.y * rhw * rc->m_scaleY + (float)rc->m_projY;
                        screen[i].rhw = rhw;
                    }
                if (((screen[0].sy >= 0.0f || screen[1].sy >= 0.0f || screen[2].sy >= 0.0f || screen[3].sy >= 0.0f)
                 && (screen[0].sy <= (float)rc->m_height || screen[1].sy <= (float)rc->m_height || screen[2].sy <= (float)rc->m_height || screen[3].sy <= (float)rc->m_height)
                 && (screen[0].sx >= 0.0f || screen[1].sx >= 0.0f || screen[2].sx >= 0.0f || screen[3].sx >= 0.0f)
                 && (screen[0].sx <= (float)rc->m_width || screen[1].sx <= (float)rc->m_width || screen[2].sx <= (float)rc->m_width || screen[3].sx <= (float)rc->m_width)) && cell->side.texture != NULL)
                {
                    if ((screen[2].sy - screen[0].sy) * (screen[1].sx - screen[0].sx) < (screen[1].sy - screen[0].sy) * (screen[2].sx - screen[0].sx))
                    {
                        CTlTriangle tri;
                        for (i = 0; i < 3; i++)
                            tri.v[i].x = screen[i].sx;
                            tri.v[i].y = screen[i].sy;
                            tri.v[i].z = 10.0f * screen[i].rhw;
                            tri.v[i].rhw = screen[i].rhw;
                            tri.v[i].color = 0xFFFFFFFF;
                            tri.v[i].u = cell->side.uv[i].u;
                            tri.v[i].v = cell->side.uv[i].v;
                        rc->QueueTriangle(cell->side.texture, tri);
                    }
                    if ((screen[2].sy - screen[1].sy) * (screen[3].sx - screen[1].sx) < (screen[3].sy - screen[1].sy) * (screen[2].sx - screen[1].sx))
                    {
                        CTlTriangle tri;
                        for (i = 0; i < 3; i++)
                            tri.v[i].x = screen[i + 1].sx;
                            tri.v[i].y = screen[i + 1].sy;
                            tri.v[i].z = 10.0f * screen[i + 1].rhw;
                            tri.v[i].rhw = screen[i + 1].rhw;
                            tri.v[i].color = 0xFFFFFFFF;
                            tri.v[i].u = cell->side.uv[i + 1].u;
                            tri.v[i].v = cell->side.uv[i + 1].v;
                        rc->QueueTriangle(cell->side.texture, tri);
                    }
                }
            }
        }
    }}

void C3dGround::DrawPick(CRC* rc, const CMatrix* view, float eyeHeight, float waterLevel,
                         CGroundPick* picks, int cursorX, int cursorZ)
{
    static int s_waterFrame;        // 004A618C
    static int s_wavePhase;         // 004A6190
    picks->Clear();

    // The water texture: water000.bmp .. water031.bmp, a new one every
    // three frames (the counter runs 0..0x5F).
    s_waterFrame++;
    if (s_waterFrame > 0x5F)
        s_waterFrame = 0;
    char waterName[20];
    if (s_waterFrame / 3 < 10)
        sprintf(waterName, "water00%d.bmp", s_waterFrame / 3);
    else
        sprintf(waterName, "water0%d.bmp", s_waterFrame / 3);
    CTexture* waterTexture = g_textures.Get(waterName);
    s_wavePhase += 2;

    // Where the screen's corners look at the ground: send a ray through each
    // corner of the screen and meet it with the plane y = 0. The inverse of the
    // view's rotation turns the ray from view space to world space.
    CMatrix inv;
    inv.SetInverse3x3(*view);
    float left = -(float)rc->m_centerX / (rc->m_aspect * rc->m_scaleX);
    float right = (float)rc->m_centerX / (rc->m_aspect * rc->m_scaleX);
    float top = -(float)rc->m_centerY / rc->m_scaleY;
    float bottom = (float)rc->m_centerY / rc->m_scaleY;

    float cornerX[5], cornerZ[5];
    const float rayX[4] = { left, right, left, right };
    const float rayY[4] = { top, top, bottom, bottom };
    int i;
    for (i = 0; i < 4; i++)
    {
        float t = -inv.m[3][1] / (inv.m[0][1] * rayX[i] + inv.m[1][1] * rayY[i] + inv.m[2][1]);
        cornerX[i] = inv.m[2][0] * t + inv.m[0][0] * t * rayX[i] + inv.m[1][0] * t * rayY[i] + inv.m[3][0];
        cornerZ[i] = inv.m[2][2] * t + inv.m[0][2] * t * rayX[i] + inv.m[1][2] * t * rayY[i] + inv.m[3][2];
    }
    // and the point at the bottom of the screen, in the middle, on the plane
    // at the camera target's height
    {
        float t = (eyeHeight - inv.m[3][1]) / (inv.m[1][1] * bottom + inv.m[2][1]);
        cornerX[4] = inv.m[2][0] * t + inv.m[1][0] * t * bottom + inv.m[3][0];
        cornerZ[4] = inv.m[2][2] * t + inv.m[1][2] * t * bottom + inv.m[3][2];
    }

    float minX = cornerX[0], maxX = cornerX[0], minZ = cornerZ[0], maxZ = cornerZ[0];
    for (i = 1; i < 5; i++)
    {
        if (cornerX[i] < minX)
            minX = cornerX[i];
        if (cornerX[i] > maxX)
            maxX = cornerX[i];
        if (cornerZ[i] < minZ)
            minZ = cornerZ[i];
        if (cornerZ[i] > maxZ)
            maxZ = cornerZ[i];
    }

    // The window of cells that those points span, as cell numbers.
    float halfWidth = (float)(m_width * m_unit / 2);
    float halfHeight = (float)(m_height * m_unit / 2);
    float unit = (float)m_unit;
    float v;
    v = (halfWidth + minX) / unit;
    int x0 = (int)(v > 0.0f ? v : 0.0f);
    v = (halfWidth + maxX) / unit;
    int x1 = (int)(v < (float)(m_width - 1) ? v : (float)(m_width - 1));
    v = (halfHeight + minZ) / unit;
    int z0 = (int)(v > 0.0f ? v : 0.0f);
    v = (halfHeight + maxZ) / unit;
    int z1 = (int)(v < (float)(m_height - 1) ? v : (float)(m_height - 1));

    // The window is only a guess (the plane is flat, the ground is not): grow
    // it by a cell on every side that has a cell on the screen in its outer
    // row or column, until none has. Row and column 0 and the last are never
    // drawn (the walls and the lighting look one cell further).
    for (;;)
    {
        int found = 0;
        int clamped = 0;
        int x, z;
        for (x = x0; x <= x1; x++)                  // the top row
        {
            bool onScreen = false;
            {
                CVector edge[4];
                const C3dGroundCell* c = CellAt(x, z0);
                edge[0].Set(WorldX(x),     c->height[0], WorldZ(z0));
                edge[1].Set(WorldX(x + 1), c->height[1], WorldZ(z0));
                edge[2].Set(WorldX(x),     c->height[2], WorldZ(z0 + 1));
                edge[3].Set(WorldX(x + 1), c->height[3], WorldZ(z0 + 1));
                for (int k = 0; k < 4; k++)
                {
                    CGroundVertex v;
                    CVector t;
                    t.Transform(edge[k], *view);
                    if (t.z < CLIP_NEAR)
                        t.z = CLIP_NEAR;
                    float rhw = 1.0f / t.z;
                    v.sx = t.x * rc->m_scaleX * rhw + (float)rc->m_projX;
                    v.sy = t.y * rhw * rc->m_scaleY + (float)rc->m_projY;
                    if (v.sx < (float)rc->m_width && v.sx >= 0.0f && v.sy < (float)rc->m_height && v.sy >= 0.0f)
                    {
                        onScreen = true;
                        break;
                    }
                }
            }
            if (onScreen)
            {
                found |= 1;
                break;
            }
        }
        for (z = z0 + 1; z <= z1; z++)              // the left column
        {
            bool onScreen = false;
            {
                CVector edge[4];
                const C3dGroundCell* c = CellAt(x0, z);
                edge[0].Set(WorldX(x0),     c->height[0], WorldZ(z));
                edge[1].Set(WorldX(x0 + 1), c->height[1], WorldZ(z));
                edge[2].Set(WorldX(x0),     c->height[2], WorldZ(z + 1));
                edge[3].Set(WorldX(x0 + 1), c->height[3], WorldZ(z + 1));
                for (int k = 0; k < 4; k++)
                {
                    CGroundVertex v;
                    CVector t;
                    t.Transform(edge[k], *view);
                    if (t.z < CLIP_NEAR)
                        t.z = CLIP_NEAR;
                    float rhw = 1.0f / t.z;
                    v.sx = t.x * rc->m_scaleX * rhw + (float)rc->m_projX;
                    v.sy = t.y * rhw * rc->m_scaleY + (float)rc->m_projY;
                    if (v.sx < (float)rc->m_width && v.sx >= 0.0f && v.sy < (float)rc->m_height && v.sy >= 0.0f)
                    {
                        onScreen = true;
                        break;
                    }
                }
            }
            if (onScreen)
            {
                found |= 2;
                break;
            }
        }
        for (z = z0 + 1; z <= z1; z++)              // the right column
        {
            bool onScreen = false;
            {
                CVector edge[4];
                const C3dGroundCell* c = CellAt(x1, z);
                edge[0].Set(WorldX(x1),     c->height[0], WorldZ(z));
                edge[1].Set(WorldX(x1 + 1), c->height[1], WorldZ(z));
                edge[2].Set(WorldX(x1),     c->height[2], WorldZ(z + 1));
                edge[3].Set(WorldX(x1 + 1), c->height[3], WorldZ(z + 1));
                for (int k = 0; k < 4; k++)
                {
                    CGroundVertex v;
                    CVector t;
                    t.Transform(edge[k], *view);
                    if (t.z < CLIP_NEAR)
                        t.z = CLIP_NEAR;
                    float rhw = 1.0f / t.z;
                    v.sx = t.x * rc->m_scaleX * rhw + (float)rc->m_projX;
                    v.sy = t.y * rhw * rc->m_scaleY + (float)rc->m_projY;
                    if (v.sx < (float)rc->m_width && v.sx >= 0.0f && v.sy < (float)rc->m_height && v.sy >= 0.0f)
                    {
                        onScreen = true;
                        break;
                    }
                }
            }
            if (onScreen)
            {
                found |= 4;
                break;
            }
        }
        for (x = x0 + 1; x < x1; x++)               // the bottom row
        {
            bool onScreen = false;
            {
                CVector edge[4];
                const C3dGroundCell* c = CellAt(x, z1);
                edge[0].Set(WorldX(x),     c->height[0], WorldZ(z1));
                edge[1].Set(WorldX(x + 1), c->height[1], WorldZ(z1));
                edge[2].Set(WorldX(x),     c->height[2], WorldZ(z1 + 1));
                edge[3].Set(WorldX(x + 1), c->height[3], WorldZ(z1 + 1));
                for (int k = 0; k < 4; k++)
                {
                    CGroundVertex v;
                    CVector t;
                    t.Transform(edge[k], *view);
                    if (t.z < CLIP_NEAR)
                        t.z = CLIP_NEAR;
                    float rhw = 1.0f / t.z;
                    v.sx = t.x * rc->m_scaleX * rhw + (float)rc->m_projX;
                    v.sy = t.y * rhw * rc->m_scaleY + (float)rc->m_projY;
                    if (v.sx < (float)rc->m_width && v.sx >= 0.0f && v.sy < (float)rc->m_height && v.sy >= 0.0f)
                    {
                        onScreen = true;
                        break;
                    }
                }
            }
            if (onScreen)
            {
                found |= 8;
                break;
            }
        }
        if (found == 0)
            break;
        if (found & 1)
            z0--;
        if (found & 2)
            x0--;
        if (found & 4)
            x1++;
        if (found & 8)
            z1++;
        if (x0 < 1)
        {
            clamped = 2;
            x0 = 1;
        }
        if (z0 < 1)
        {
            clamped |= 1;
            z0 = 1;
        }
        if (x1 > m_width - 2)
        {
            clamped |= 4;
            x1 = m_width - 2;
        }
        if (z1 > m_height - 2)
        {
            clamped |= 8;
            z1 = m_height - 2;
        }
        if (found == clamped)
            break;
    }

    for (int z = z0; z <= z1; z++)
    {
        for (int x = x0; x <= x1; x++)
        {
            // The water height at the cell's corners: the cell's own row of
            // the wave, and one step before and after.
            int angle = s_wavePhase + (x + z) * 50;
            while (angle > 360)
                angle -= 360;
            float mate = (float)((float)sin((float)angle * DEG_TO_RAD) + waterLevel);
            angle = s_wavePhase + (x + z - 1) * 50;
            while (angle > 360)
                angle -= 360;
            float spot = (float)((float)sin((float)angle * DEG_TO_RAD) + waterLevel);
            angle = s_wavePhase + (x + z + 1) * 50;
            while (angle > 360)
                angle -= 360;
            float yes = (float)((float)sin((float)angle * DEG_TO_RAD) + waterLevel);

            C3dGroundCell* cell = CellAt(x, z);
            C3dGroundCell* right = CellAt(x + 1, z);
            C3dGroundCell* below = CellAt(x, z + 1);
            C3dGroundCell* diagonal = CellAt(x + 1, z + 1);

            CGroundVertex screen[4];
            CVector corner[4];

            // The water, where a corner of the cell is under the surface.
            // (y grows downward: a height greater than the water's is lower.)
            if (mate < cell->height[0] || mate < cell->height[1] || mate < cell->height[2] || mate < cell->height[3])
            {
                corner[0].Set(WorldX(x),     spot, WorldZ(z));
                corner[1].Set(WorldX(x + 1), mate, WorldZ(z));
                corner[2].Set(WorldX(x),     mate, WorldZ(z + 1));
                corner[3].Set(WorldX(x + 1), yes,  WorldZ(z + 1));
                for (i = 0; i < 4; i++)
                    {
                        CVector t;
                        t.Transform(corner[i], *view);
                        if (t.z < CLIP_NEAR)
                            t.z = CLIP_NEAR;
                        float rhw = 1.0f / t.z;
                        screen[i].sx = t.x * rc->m_scaleX * rhw + (float)rc->m_projX;
                        screen[i].sy = t.y * rhw * rc->m_scaleY + (float)rc->m_projY;
                        screen[i].rhw = rhw;
                    }

                // Under the surface the water is translucent (alpha 0xC0), where
                // the ground rises out of it it is opaque.
                DWORD colour[4];
                for (i = 0; i < 4; i++)
                    colour[i] = (cell->height[i] <= mate) ? 0xFFFFFFFF : 0xC0FFFFFF;
                // Four cells of the texture repeat across the map.
                float u = (float)(x % 4);
                float vv = (float)(z % 4);

                if ((screen[2].sy - screen[0].sy) * (screen[1].sx - screen[0].sx) < (screen[1].sy - screen[0].sy) * (screen[2].sx - screen[0].sx))
                {
                    CTlTriangle tri;
                    for (i = 0; i < 3; i++)
                    {
                        tri.v[i].x = screen[i].sx;
                        tri.v[i].y = screen[i].sy;
                        tri.v[i].z = 10.0f * screen[i].rhw;
                        tri.v[i].rhw = screen[i].rhw;
                        tri.v[i].color = colour[i];
                    }
                    tri.v[0].u = u * 0.25f;         tri.v[0].v = vv * 0.25f;
                    tri.v[1].u = (u + 1.0f) * 0.25f; tri.v[1].v = vv * 0.25f;
                    tri.v[2].u = u * 0.25f;         tri.v[2].v = (vv + 1.0f) * 0.25f;
                    rc->m_blendTris[waterTexture].push_back(tri);   // build fix: the Beta ground is not written from its bytes yet; the water goes to the blended map
                }
                if ((screen[2].sy - screen[1].sy) * (screen[3].sx - screen[1].sx) < (screen[3].sy - screen[1].sy) * (screen[2].sx - screen[1].sx))
                {
                    CTlTriangle tri;
                    for (i = 0; i < 3; i++)
                    {
                        tri.v[i].x = screen[i + 1].sx;
                        tri.v[i].y = screen[i + 1].sy;
                        tri.v[i].z = 10.0f * screen[i + 1].rhw;
                        tri.v[i].rhw = screen[i + 1].rhw;
                        tri.v[i].color = colour[i + 1];
                    }
                    tri.v[0].u = (u + 1.0f) * 0.25f; tri.v[0].v = vv * 0.25f;
                    tri.v[1].u = u * 0.25f;         tri.v[1].v = (vv + 1.0f) * 0.25f;
                    tri.v[2].u = (u + 1.0f) * 0.25f; tri.v[2].v = (vv + 1.0f) * 0.25f;
                    rc->m_blendTris[waterTexture].push_back(tri);   // build fix: the Beta ground is not written from its bytes yet; the water goes to the blended map
                }
            }

            // The top of the cell.
            corner[0].Set(WorldX(x),     cell->height[0], WorldZ(z));
            corner[1].Set(WorldX(x + 1), cell->height[1], WorldZ(z));
            corner[2].Set(WorldX(x),     cell->height[2], WorldZ(z + 1));
            corner[3].Set(WorldX(x + 1), cell->height[3], WorldZ(z + 1));
            for (i = 0; i < 4; i++)
                {
                    CVector t;
                    t.Transform(corner[i], *view);
                    if (t.z < CLIP_NEAR)
                        t.z = CLIP_NEAR;
                    float rhw = 1.0f / t.z;
                    screen[i].sx = t.x * rc->m_scaleX * rhw + (float)rc->m_projX;
                    screen[i].sy = t.y * rhw * rc->m_scaleY + (float)rc->m_projY;
                    screen[i].rhw = rhw;
                }

            if (((screen[0].sy >= 0.0f || screen[1].sy >= 0.0f || screen[2].sy >= 0.0f || screen[3].sy >= 0.0f)
                 && (screen[0].sy <= (float)rc->m_height || screen[1].sy <= (float)rc->m_height || screen[2].sy <= (float)rc->m_height || screen[3].sy <= (float)rc->m_height)
                 && (screen[0].sx >= 0.0f || screen[1].sx >= 0.0f || screen[2].sx >= 0.0f || screen[3].sx >= 0.0f)
                 && (screen[0].sx <= (float)rc->m_width || screen[1].sx <= (float)rc->m_width || screen[2].sx <= (float)rc->m_width || screen[3].sx <= (float)rc->m_width)))
            {
                // Triangle (0) (1) (2), lit by the colours of the cell and the
                // cells to its right and below.
                if ((screen[2].sy - screen[0].sy) * (screen[1].sx - screen[0].sx) < (screen[1].sy - screen[0].sy) * (screen[2].sx - screen[0].sx))
                {
                    if (cell->top.texture != NULL)
                    {
                        CTlTriangle tri;
                        tri.v[0].x = screen[0].sx;
                        tri.v[0].y = screen[0].sy;
                        tri.v[0].z = 10.0f * screen[0].rhw;
                        tri.v[0].rhw = screen[0].rhw;
                        tri.v[0].color = cell->lit;
                        tri.v[0].u = cell->top.uv[0].u;
                        tri.v[0].v = cell->top.uv[0].v;
                        tri.v[1].x = screen[1].sx;
                        tri.v[1].y = screen[1].sy;
                        tri.v[1].z = 10.0f * screen[1].rhw;
                        tri.v[1].rhw = screen[1].rhw;
                        tri.v[1].color = right->lit;
                        tri.v[1].u = cell->top.uv[1].u;
                        tri.v[1].v = cell->top.uv[1].v;
                        tri.v[2].x = screen[2].sx;
                        tri.v[2].y = screen[2].sy;
                        tri.v[2].z = 10.0f * screen[2].rhw;
                        tri.v[2].rhw = screen[2].rhw;
                        tri.v[2].color = below->lit;
                        tri.v[2].u = cell->top.uv[2].u;
                        tri.v[2].v = cell->top.uv[2].v;
                        rc->QueueTriangle(cell->top.texture, tri);
                    }
                    if (cursorX == x && cursorZ == z)
                        {
                            CFlatTriangle* mark = new CFlatTriangle;
                            mark->v[0].x = screen[0].sx;
                            mark->v[0].y = screen[0].sy;
                            mark->v[0].z = 10.0f * screen[0].rhw;
                            mark->v[0].rhw = screen[0].rhw;
                            mark->v[0].color = 0xFFFFFFFF;
                            mark->v[1].x = screen[1].sx;
                            mark->v[1].y = screen[1].sy;
                            mark->v[1].z = 10.0f * screen[1].rhw;
                            mark->v[1].rhw = screen[1].rhw;
                            mark->v[1].color = 0xFFFFFFFF;
                            mark->v[2].x = screen[2].sx;
                            mark->v[2].y = screen[2].sy;
                            mark->v[2].z = 10.0f * screen[2].rhw;
                            mark->v[2].rhw = screen[2].rhw;
                            mark->v[2].color = 0xFFFFFFFF;
                            rc->QueueAdditive(mark);
                        }
                    {
                        C3dGroundPickInfo* info = new C3dGroundPickInfo;
                        info->m_v[0].sx = screen[0].sx;
                        info->m_v[0].sy = screen[0].sy;
                        info->m_v[0].rhw = screen[0].rhw;
                        info->m_v[1].sx = screen[1].sx;
                        info->m_v[1].sy = screen[1].sy;
                        info->m_v[1].rhw = screen[1].rhw;
                        info->m_v[2].sx = screen[2].sx;
                        info->m_v[2].sy = screen[2].sy;
                        info->m_v[2].rhw = screen[2].rhw;
                        info->m_cellX = x;
                        info->m_cellZ = z;
                        picks->push_back(info);
                    }
                }
                // Triangle (1) (3) (2); the order of the corners is the other way
                // round, so it faces the other way too.
                if ((screen[2].sy - screen[1].sy) * (screen[3].sx - screen[1].sx) < (screen[3].sy - screen[1].sy) * (screen[2].sx - screen[1].sx))
                {
                    if (cell->top.texture != NULL)
                    {
                        CTlTriangle tri;
                        tri.v[0].x = screen[1].sx;
                        tri.v[0].y = screen[1].sy;
                        tri.v[0].z = 10.0f * screen[1].rhw;
                        tri.v[0].rhw = screen[1].rhw;
                        tri.v[0].color = right->lit;
                        tri.v[0].u = cell->top.uv[1].u;
                        tri.v[0].v = cell->top.uv[1].v;
                        tri.v[1].x = screen[3].sx;
                        tri.v[1].y = screen[3].sy;
                        tri.v[1].z = 10.0f * screen[3].rhw;
                        tri.v[1].rhw = screen[3].rhw;
                        tri.v[1].color = diagonal->lit;
                        tri.v[1].u = cell->top.uv[3].u;
                        tri.v[1].v = cell->top.uv[3].v;
                        tri.v[2].x = screen[2].sx;
                        tri.v[2].y = screen[2].sy;
                        tri.v[2].z = 10.0f * screen[2].rhw;
                        tri.v[2].rhw = screen[2].rhw;
                        tri.v[2].color = below->lit;
                        tri.v[2].u = cell->top.uv[2].u;
                        tri.v[2].v = cell->top.uv[2].v;
                        rc->QueueTriangle(cell->top.texture, tri);
                        if (cursorX == x && cursorZ == z)
                            {
                                CFlatTriangle* mark = new CFlatTriangle;
                                mark->v[0].x = screen[1].sx;
                                mark->v[0].y = screen[1].sy;
                                mark->v[0].z = 10.0f * screen[1].rhw;
                                mark->v[0].rhw = screen[1].rhw;
                                mark->v[0].color = 0xFFFFFFFF;
                                mark->v[1].x = screen[2].sx;
                                mark->v[1].y = screen[2].sy;
                                mark->v[1].z = 10.0f * screen[2].rhw;
                                mark->v[1].rhw = screen[2].rhw;
                                mark->v[1].color = 0xFFFFFFFF;
                                mark->v[2].x = screen[3].sx;
                                mark->v[2].y = screen[3].sy;
                                mark->v[2].z = 10.0f * screen[3].rhw;
                                mark->v[2].rhw = screen[3].rhw;
                                mark->v[2].color = 0xFFFFFFFF;
                                rc->QueueAdditive(mark);
                            }
                    }
                    {
                        C3dGroundPickInfo* info = new C3dGroundPickInfo;
                        info->m_v[0].sx = screen[1].sx;
                        info->m_v[0].sy = screen[1].sy;
                        info->m_v[0].rhw = screen[1].rhw;
                        info->m_v[1].sx = screen[3].sx;
                        info->m_v[1].sy = screen[3].sy;
                        info->m_v[1].rhw = screen[3].rhw;
                        info->m_v[2].sx = screen[2].sx;
                        info->m_v[2].sy = screen[2].sy;
                        info->m_v[2].rhw = screen[2].rhw;
                        info->m_cellX = x;
                        info->m_cellZ = z;
                        picks->push_back(info);
                    }
                }
            }

            // The wall to the next row (z + 1), where the next cell's top edge
            // is not at the same heights as this cell's bottom edge.
            if (z < m_height - 1 && (cell->height[2] != below->height[0] || cell->height[3] != below->height[1]))
            {
                corner[0].Set(WorldX(x),     cell->height[2],  WorldZ(z + 1));
                corner[1].Set(WorldX(x + 1), cell->height[3],  WorldZ(z + 1));
                corner[2].Set(WorldX(x),     below->height[0], WorldZ(z + 1));
                corner[3].Set(WorldX(x + 1), below->height[1], WorldZ(z + 1));
                for (i = 0; i < 4; i++)
                    {
                        CVector t;
                        t.Transform(corner[i], *view);
                        if (t.z < CLIP_NEAR)
                            t.z = CLIP_NEAR;
                        float rhw = 1.0f / t.z;
                        screen[i].sx = t.x * rc->m_scaleX * rhw + (float)rc->m_projX;
                        screen[i].sy = t.y * rhw * rc->m_scaleY + (float)rc->m_projY;
                        screen[i].rhw = rhw;
                    }
                if (((screen[0].sy >= 0.0f || screen[1].sy >= 0.0f || screen[2].sy >= 0.0f || screen[3].sy >= 0.0f)
                 && (screen[0].sy <= (float)rc->m_height || screen[1].sy <= (float)rc->m_height || screen[2].sy <= (float)rc->m_height || screen[3].sy <= (float)rc->m_height)
                 && (screen[0].sx >= 0.0f || screen[1].sx >= 0.0f || screen[2].sx >= 0.0f || screen[3].sx >= 0.0f)
                 && (screen[0].sx <= (float)rc->m_width || screen[1].sx <= (float)rc->m_width || screen[2].sx <= (float)rc->m_width || screen[3].sx <= (float)rc->m_width)) && cell->front.texture != NULL)
                {
                    if ((screen[2].sy - screen[0].sy) * (screen[1].sx - screen[0].sx) < (screen[1].sy - screen[0].sy) * (screen[2].sx - screen[0].sx))
                    {
                        CTlTriangle tri;
                        for (i = 0; i < 3; i++)
                            tri.v[i].x = screen[i].sx;
                            tri.v[i].y = screen[i].sy;
                            tri.v[i].z = 10.0f * screen[i].rhw;
                            tri.v[i].rhw = screen[i].rhw;
                            tri.v[i].color = 0xFFFFFFFF;
                            tri.v[i].u = cell->front.uv[i].u;
                            tri.v[i].v = cell->front.uv[i].v;
                        rc->QueueTriangle(cell->front.texture, tri);
                    }
                    if ((screen[2].sy - screen[1].sy) * (screen[3].sx - screen[1].sx) < (screen[3].sy - screen[1].sy) * (screen[2].sx - screen[1].sx))
                    {
                        CTlTriangle tri;
                        for (i = 0; i < 3; i++)
                            tri.v[i].x = screen[i + 1].sx;
                            tri.v[i].y = screen[i + 1].sy;
                            tri.v[i].z = 10.0f * screen[i + 1].rhw;
                            tri.v[i].rhw = screen[i + 1].rhw;
                            tri.v[i].color = 0xFFFFFFFF;
                            tri.v[i].u = cell->front.uv[i + 1].u;
                            tri.v[i].v = cell->front.uv[i + 1].v;
                        rc->QueueTriangle(cell->front.texture, tri);
                    }
                }
            }

            // The wall to the next column (x + 1).
            if (x < m_width - 1 && (cell->height[1] != right->height[0] || cell->height[3] != right->height[2]))
            {
                corner[0].Set(WorldX(x + 1), cell->height[3],  WorldZ(z + 1));
                corner[1].Set(WorldX(x + 1), cell->height[1],  WorldZ(z));
                corner[2].Set(WorldX(x + 1), right->height[2], WorldZ(z + 1));
                corner[3].Set(WorldX(x + 1), right->height[0], WorldZ(z));
                for (i = 0; i < 4; i++)
                    {
                        CVector t;
                        t.Transform(corner[i], *view);
                        if (t.z < CLIP_NEAR)
                            t.z = CLIP_NEAR;
                        float rhw = 1.0f / t.z;
                        screen[i].sx = t.x * rc->m_scaleX * rhw + (float)rc->m_projX;
                        screen[i].sy = t.y * rhw * rc->m_scaleY + (float)rc->m_projY;
                        screen[i].rhw = rhw;
                    }
                if (((screen[0].sy >= 0.0f || screen[1].sy >= 0.0f || screen[2].sy >= 0.0f || screen[3].sy >= 0.0f)
                 && (screen[0].sy <= (float)rc->m_height || screen[1].sy <= (float)rc->m_height || screen[2].sy <= (float)rc->m_height || screen[3].sy <= (float)rc->m_height)
                 && (screen[0].sx >= 0.0f || screen[1].sx >= 0.0f || screen[2].sx >= 0.0f || screen[3].sx >= 0.0f)
                 && (screen[0].sx <= (float)rc->m_width || screen[1].sx <= (float)rc->m_width || screen[2].sx <= (float)rc->m_width || screen[3].sx <= (float)rc->m_width)) && cell->side.texture != NULL)
                {
                    if ((screen[2].sy - screen[0].sy) * (screen[1].sx - screen[0].sx) < (screen[1].sy - screen[0].sy) * (screen[2].sx - screen[0].sx))
                    {
                        CTlTriangle tri;
                        for (i = 0; i < 3; i++)
                            tri.v[i].x = screen[i].sx;
                            tri.v[i].y = screen[i].sy;
                            tri.v[i].z = 10.0f * screen[i].rhw;
                            tri.v[i].rhw = screen[i].rhw;
                            tri.v[i].color = 0xFFFFFFFF;
                            tri.v[i].u = cell->side.uv[i].u;
                            tri.v[i].v = cell->side.uv[i].v;
                        rc->QueueTriangle(cell->side.texture, tri);
                    }
                    if ((screen[2].sy - screen[1].sy) * (screen[3].sx - screen[1].sx) < (screen[3].sy - screen[1].sy) * (screen[2].sx - screen[1].sx))
                    {
                        CTlTriangle tri;
                        for (i = 0; i < 3; i++)
                            tri.v[i].x = screen[i + 1].sx;
                            tri.v[i].y = screen[i + 1].sy;
                            tri.v[i].z = 10.0f * screen[i + 1].rhw;
                            tri.v[i].rhw = screen[i + 1].rhw;
                            tri.v[i].color = 0xFFFFFFFF;
                            tri.v[i].u = cell->side.uv[i + 1].u;
                            tri.v[i].v = cell->side.uv[i + 1].v;
                        rc->QueueTriangle(cell->side.texture, tri);
                    }
                }
            }
        }
    }}

// ---- the pick list -----------------------------------------------------

int C3dGroundPickInfo::Contains(float x, float y) const    // int: mov eax,1 / xor eax,eax
{
    if (PointLeftOfEdge(m_v[0].sx, m_v[0].sy, m_v[1].sx, m_v[1].sy, x, y)
        && PointLeftOfEdge(m_v[1].sx, m_v[1].sy, m_v[2].sx, m_v[2].sy, x, y)
        && PointLeftOfEdge(m_v[2].sx, m_v[2].sy, m_v[0].sx, m_v[0].sy, x, y))
        return 1;
    return 0;
}

void CGroundPick::Clear()
{
    iterator it;
    for (it = begin(); it != end(); it++)
        delete *it;
    erase(begin(), end());
}

C3dGroundPickInfo* CGroundPick::Pick(float x, float y)
{
    C3dGroundPickInfo* best = NULL;
    float bestDepth = 0.0f;
    iterator it;
    for (it = begin(); it != end(); it++)
    {
        C3dGroundPickInfo* info = *it;
        if (info->Contains(x, y))
        {
            float depth = info->m_v[0].rhw + info->m_v[1].rhw + info->m_v[2].rhw;
            if (depth > bestDepth)      // retail fcom best / test ah,0x41
            {
                bestDepth = depth;
                best = info;
            }
        }
    }
    return best;
}

// 00415CC0 (trial 00414680) (Create calls it, so it is not inline)
C3dGround::C3dGround()            // 00415CC0 (Beta: the water settings added)
{
    m_cells = NULL;
    m_width = 0;
    m_height = 0;
    m_unit = 10;
    m_waterType = 3;
    m_waterSpeed = 0x32;
    m_waterFrames = 2;
    m_waterHeight = 1.0f;
}

// 0041AF40 (trial 0041D2F0)
C3dGroundPickInfo::C3dGroundPickInfo()
{
}
