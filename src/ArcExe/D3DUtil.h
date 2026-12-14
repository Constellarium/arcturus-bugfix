// D3DUtil.h - the d3dutil helpers of the DirectX 6 SDK sample framework.
//
// The game links a copy of the SDK's d3dutil.cpp as its own file. The
// display set-up uses D3DUtil_InitSurfaceDesc and D3DUtil_InitViewport;
// nothing calls the rest. The vector operators come from the SDK header
// d3dvec.inl (D3D_OVERLOADS).
//
// d3dutil.cpp was compiled with /Gr (__fastcall by default), like the
// whole project. The declarations below say __fastcall as well, so that
// they read the same when compiled without /Gr.

#ifndef ARC_D3DUTIL_H
#define ARC_D3DUTIL_H

#define D3D_OVERLOADS
#include <ddraw.h>
#include <d3d.h>
#include <math.h>
#include <stdio.h>

// Initialise the size fields of Direct3D and DirectDraw structures.
VOID __fastcall D3DUtil_InitDeviceDesc(D3DDEVICEDESC& ddDevDesc);                        // 00439460
VOID __fastcall D3DUtil_InitSurfaceDesc(DDSURFACEDESC2& ddsd, DWORD dwFlags,
                             DWORD dwCaps);                                   // 004394AF
VOID __fastcall D3DUtil_InitViewport(D3DVIEWPORT2& vp, DWORD dwWidth, DWORD dwHeight);   // 004394F6
VOID __fastcall D3DUtil_InitMaterial(D3DMATERIAL& mtrl, FLOAT r, FLOAT g, FLOAT b);      // 00439565
VOID __fastcall D3DUtil_InitLight(D3DLIGHT& light, D3DLIGHTTYPE ltType,
                       FLOAT x, FLOAT y, FLOAT z);                            // 004395CB

// Device queries.
LPDIRECTDRAW4 __fastcall D3DUtil_GetDirectDrawFromDevice(LPDIRECT3DDEVICE3 pd3dDevice); // 00439653
DWORD __fastcall D3DUtil_GetDeviceMemoryType(LPDIRECT3DDEVICE3 pd3dDevice);             // 004396A3
DWORD __fastcall D3DUtil_GetDisplayDepth(LPDIRECTDRAW4 pDD4);                           // 00439D6F

// Matrix builders.
HRESULT __fastcall D3DUtil_SetViewMatrix(D3DMATRIX& mat, D3DVECTOR& vFrom,
                              D3DVECTOR& vAt, D3DVECTOR& vWorldUp);           // 00439707
HRESULT __fastcall D3DUtil_SetProjectionMatrix(D3DMATRIX& mat, FLOAT fFOV,
                                    FLOAT fAspect, FLOAT fNearPlane,
                                    FLOAT fFarPlane);                         // 0043993A
VOID __fastcall D3DUtil_SetRotateXMatrix(D3DMATRIX& mat, FLOAT fRads);                   // 00439A77
VOID __fastcall D3DUtil_SetRotateYMatrix(D3DMATRIX& mat, FLOAT fRads);                   // 00439AEF
VOID __fastcall D3DUtil_SetRotateZMatrix(D3DMATRIX& mat, FLOAT fRads);                   // 00439B66
VOID __fastcall D3DUtil_SetRotationMatrix(D3DMATRIX& mat, D3DVECTOR& vDir, FLOAT fRads); // 00439BDD

inline VOID D3DUtil_SetIdentityMatrix(D3DMATRIX& m)
{
    m._12 = m._13 = m._14 = m._21 = m._23 = m._24 = 0.0f;
    m._31 = m._32 = m._34 = m._41 = m._42 = m._43 = 0.0f;
    m._11 = m._22 = m._33 = m._44 = 1.0f;
}

// Debug output in the style of DXTrace.
HRESULT __fastcall _DbgOut(TCHAR* strFile, DWORD dwLine, HRESULT hr, TCHAR* strMsg);    // 00439E38

#endif
