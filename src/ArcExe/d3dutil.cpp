// d3dutil.cpp - the d3dutil helpers of the DirectX 6 SDK sample framework (D3DFrame).
//
// The display set-up calls two of them: D3DUtil_InitSurfaceDesc (from 9
// functions) and D3DUtil_InitViewport. The other 13 have
// no caller and no pointer in the game; they are dead code that came in
// with the framework sources. The file has no
// <string> marker; it is the second of two such runs (with d3denum).
//
// Three facts set how the file has to be written:
//   - It was compiled with /Gr. Every function, including the vector
//     operators of d3dvec.inl, takes its first two integer or pointer
//     arguments in ecx and edx. The first line of this file asks
//     tools/ArcExe/build.sh for that flag.
//   - The sine and cosine calls are the double functions, cast to FLOAT
//     (sinf/cosf would be calls to the inline wrappers at /Od).
//   - The constants are FLOAT: 1e-6f in the view matrix and 0.01f in
// The projection matrix (stored as the double 0.0099999998).
//


#include "D3DUtil.h"

// Zero a device description and fill in the size of it and of the
// structures inside it.
VOID D3DUtil_InitDeviceDesc(D3DDEVICEDESC& ddDevDesc)
{
    ZeroMemory(&ddDevDesc, sizeof(D3DDEVICEDESC));
    ddDevDesc.dwSize                  = sizeof(D3DDEVICEDESC);
    ddDevDesc.dtcTransformCaps.dwSize = sizeof(D3DTRANSFORMCAPS);
    ddDevDesc.dlcLightingCaps.dwSize  = sizeof(D3DLIGHTINGCAPS);
    ddDevDesc.dpcLineCaps.dwSize      = sizeof(D3DPRIMCAPS);
    ddDevDesc.dpcTriCaps.dwSize       = sizeof(D3DPRIMCAPS);
}

// Zero a surface description and set its flags and caps.
VOID D3DUtil_InitSurfaceDesc(DDSURFACEDESC2& ddsd, DWORD dwFlags, DWORD dwCaps)
{
    ZeroMemory(&ddsd, sizeof(DDSURFACEDESC2));
    ddsd.dwSize                 = sizeof(DDSURFACEDESC2);
    ddsd.dwFlags                = dwFlags;
    ddsd.ddsCaps.dwCaps         = dwCaps;
    ddsd.ddpfPixelFormat.dwSize = sizeof(DDPIXELFORMAT);
}

// A viewport of the given size, depth 0 to 1, clip volume -1..1 in x
// and 1..-1 in y.
VOID D3DUtil_InitViewport(D3DVIEWPORT2& vp, DWORD dwWidth, DWORD dwHeight)
{
    ZeroMemory(&vp, sizeof(D3DVIEWPORT2));
    vp.dwSize   = sizeof(D3DVIEWPORT2);
    vp.dwWidth  = dwWidth;
    vp.dwHeight = dwHeight;
    vp.dvMaxZ   = 1.0f;

    vp.dvClipX      = -1.0f;
    vp.dvClipWidth  = 2.0f;
    vp.dvClipY      = 1.0f;
    vp.dvClipHeight = 2.0f;
}

// A material whose diffuse and ambient colours are (r, g, b), with the
// default ramp size of 16.
VOID D3DUtil_InitMaterial(D3DMATERIAL& mtrl, FLOAT r, FLOAT g, FLOAT b)
{
    ZeroMemory(&mtrl, sizeof(D3DMATERIAL));
    mtrl.dwSize       = sizeof(D3DMATERIAL);
    mtrl.dcvDiffuse.r = mtrl.dcvAmbient.r = r;
    mtrl.dcvDiffuse.g = mtrl.dcvAmbient.g = g;
    mtrl.dcvDiffuse.b = mtrl.dcvAmbient.b = b;
    mtrl.dwRampSize   = 16L;
}

// A white light of the given type; position and direction are both
// (x, y, z).
VOID D3DUtil_InitLight(D3DLIGHT& light, D3DLIGHTTYPE ltType,
                       FLOAT x, FLOAT y, FLOAT z)
{
    ZeroMemory(&light, sizeof(D3DLIGHT));
    light.dwSize       = sizeof(D3DLIGHT);
    light.dltType      = ltType;
    light.dcvColor.r   = 1.0f;
    light.dcvColor.g   = 1.0f;
    light.dcvColor.b   = 1.0f;
    light.dvPosition.x = light.dvDirection.x = x;
    light.dvPosition.y = light.dvDirection.y = y;
    light.dvPosition.z = light.dvDirection.z = z;
}

// The DirectDraw object behind a device, found through its render
// target. The caller gets a reference (GetDDInterface adds one).
LPDIRECTDRAW4 D3DUtil_GetDirectDrawFromDevice(LPDIRECT3DDEVICE3 pd3dDevice)
{
    LPDIRECTDRAW4        pDD = NULL;
    LPDIRECTDRAWSURFACE4 pddsRender;

    if (pd3dDevice)
    {
        if (SUCCEEDED(pd3dDevice->GetRenderTarget(&pddsRender)))
        {
            pddsRender->GetDDInterface((VOID**)&pDD);
            pddsRender->Release();
        }
    }

    return pDD;
}

// Where a device wants its textures: video memory for a hardware device
// (its hardware description has flags), system memory otherwise.
DWORD D3DUtil_GetDeviceMemoryType(LPDIRECT3DDEVICE3 pd3dDevice)
{
    D3DDEVICEDESC dHWDesc, dHELDesc;
    dHWDesc.dwSize  = sizeof(D3DDEVICEDESC);
    dHELDesc.dwSize = sizeof(D3DDEVICEDESC);
    if (FAILED(pd3dDevice->GetCaps(&dHWDesc, &dHELDesc)))
        return 0L;

    if (dHWDesc.dwFlags)
        return DDSCAPS_VIDEOMEMORY;

    return DDSCAPS_SYSTEMMEMORY;
}

// A view matrix looking from vFrom to vAt. The up vector is made
// orthogonal to the view direction; when it is (nearly) parallel, the
// y axis and then the z axis are tried instead.
HRESULT D3DUtil_SetViewMatrix(D3DMATRIX& mat, D3DVECTOR& vFrom,
                              D3DVECTOR& vAt, D3DVECTOR& vWorldUp)
{
    // The z basis vector points from the eye to the look-at point.
    D3DVECTOR vView = vAt - vFrom;

    FLOAT fLength = Magnitude(vView);
    if (fLength < 1e-6f)
        return E_INVALIDARG;

    vView /= fLength;

    // The y basis vector is the up vector minus its projection on z.
    FLOAT fDotProduct = DotProduct(vWorldUp, vView);

    D3DVECTOR vUp = vWorldUp - fDotProduct * vView;

    if (1e-6f > (fLength = Magnitude(vUp)))
    {
        vUp = D3DVECTOR(0.0f, 1.0f, 0.0f) - vView.y * vView;

        if (1e-6f > (fLength = Magnitude(vUp)))
        {
            vUp = D3DVECTOR(0.0f, 0.0f, 1.0f) - vView.z * vView;

            if (1e-6f > (fLength = Magnitude(vUp)))
                return E_INVALIDARG;
        }
    }

    vUp /= fLength;

    // The x basis vector is the cross product of y and z.
    D3DVECTOR vRight = CrossProduct(vUp, vView);

    D3DUtil_SetIdentityMatrix(mat);
    mat._11 = vRight.x;    mat._12 = vUp.x;    mat._13 = vView.x;
    mat._21 = vRight.y;    mat._22 = vUp.y;    mat._23 = vView.y;
    mat._31 = vRight.z;    mat._32 = vUp.z;    mat._33 = vView.z;

    // The translation (the rotation stays about the eye point).
    mat._41 = - DotProduct(vFrom, vRight);
    mat._42 = - DotProduct(vFrom, vUp);
    mat._43 = - DotProduct(vFrom, vView);

    return S_OK;
}

// A perspective projection matrix with field of view fFOV (radians) and
// the given aspect ratio and clip planes.
HRESULT D3DUtil_SetProjectionMatrix(D3DMATRIX& mat, FLOAT fFOV, FLOAT fAspect,
                                    FLOAT fNearPlane, FLOAT fFarPlane)
{
    if (fabs(fFarPlane - fNearPlane) < 0.01f)
        return E_INVALIDARG;
    if (fabs(sin(fFOV/2)) < 0.01f)
        return E_INVALIDARG;

    FLOAT w = fAspect * (FLOAT)(cos(fFOV/2) / sin(fFOV/2));
    FLOAT h =   1.0f  * (FLOAT)(cos(fFOV/2) / sin(fFOV/2));
    FLOAT Q = fFarPlane / (fFarPlane - fNearPlane);

    ZeroMemory(&mat, sizeof(D3DMATRIX));
    mat._11 = w;
    mat._22 = h;
    mat._33 = Q;
    mat._34 = 1.0f;
    mat._43 = -Q * fNearPlane;
    return S_OK;
}

// Rotations about the x, y and z axes.
VOID D3DUtil_SetRotateXMatrix(D3DMATRIX& mat, FLOAT fRads)
{
    D3DUtil_SetIdentityMatrix(mat);
    mat._22 =  (FLOAT)cos(fRads);
    mat._23 =  (FLOAT)sin(fRads);
    mat._32 = -(FLOAT)sin(fRads);
    mat._33 =  (FLOAT)cos(fRads);
}

VOID D3DUtil_SetRotateYMatrix(D3DMATRIX& mat, FLOAT fRads)
{
    D3DUtil_SetIdentityMatrix(mat);
    mat._11 =  (FLOAT)cos(fRads);
    mat._13 = -(FLOAT)sin(fRads);
    mat._31 =  (FLOAT)sin(fRads);
    mat._33 =  (FLOAT)cos(fRads);
}

VOID D3DUtil_SetRotateZMatrix(D3DMATRIX& mat, FLOAT fRads)
{
    D3DUtil_SetIdentityMatrix(mat);
    mat._11 =  (FLOAT)cos(fRads);
    mat._12 =  (FLOAT)sin(fRads);
    mat._21 = -(FLOAT)sin(fRads);
    mat._22 =  (FLOAT)cos(fRads);
}

// A rotation by fRads about the axis vDir (normalised first).
VOID D3DUtil_SetRotationMatrix(D3DMATRIX& mat, D3DVECTOR& vDir, FLOAT fRads)
{
    FLOAT     fCos = (FLOAT)cos(fRads);
    FLOAT     fSin = (FLOAT)sin(fRads);
    D3DVECTOR v    = Normalize(vDir);

    mat._11 = (v.x * v.x) * (1.0f - fCos) + fCos;
    mat._12 = (v.x * v.y) * (1.0f - fCos) - (v.z * fSin);
    mat._13 = (v.x * v.z) * (1.0f - fCos) + (v.y * fSin);

    mat._21 = (v.y * v.x) * (1.0f - fCos) + (v.z * fSin);
    mat._22 = (v.y * v.y) * (1.0f - fCos) + fCos;
    mat._23 = (v.y * v.z) * (1.0f - fCos) - (v.x * fSin);

    mat._31 = (v.z * v.x) * (1.0f - fCos) - (v.y * fSin);
    mat._32 = (v.z * v.y) * (1.0f - fCos) + (v.x * fSin);
    mat._33 = (v.z * v.z) * (1.0f - fCos) + fCos;

    mat._14 = mat._24 = mat._34 = 0.0f;
    mat._41 = mat._42 = mat._43 = 0.0f;
    mat._44 = 1.0f;
}

// The bit depth of the display mode. Without a DirectDraw object a
// temporary one is created (DirectDraw 1, asked for IDirectDraw4).
DWORD D3DUtil_GetDisplayDepth(LPDIRECTDRAW4 pDD4)
{
    if (NULL == pDD4)
    {
        LPDIRECTDRAW pDD1;
        if (FAILED(DirectDrawCreate(NULL, &pDD1, NULL)))
            return 0L;

        HRESULT hr = pDD1->QueryInterface(IID_IDirectDraw4, (VOID**)&pDD4);
        pDD1->Release();
        if (FAILED(hr))
            return 0L;
    }
    else
        pDD4->AddRef();

    DDSURFACEDESC2 ddsd;
    ZeroMemory(&ddsd, sizeof(DDSURFACEDESC2));
    ddsd.dwSize = sizeof(DDSURFACEDESC2);
    pDD4->GetDisplayMode(&ddsd);
    pDD4->Release();

    return ddsd.ddpfPixelFormat.dwRGBBitCount;
}

// "file(line): message", then "(hr=xxxxxxxx)" when hr is not S_OK, to
// the debugger. Returns hr.
HRESULT _DbgOut(TCHAR* strFile, DWORD dwLine, HRESULT hr, TCHAR* strMsg)
{
    TCHAR buffer[256];
    sprintf(buffer, "%s(%ld): ", strFile, dwLine);
    OutputDebugString(buffer);
    OutputDebugString(strMsg);

    if (hr)
    {
        sprintf(buffer, "(hr=%08lx)\n", hr);
        OutputDebugString(buffer);
    }

    OutputDebugString("\n");

    return hr;
}
