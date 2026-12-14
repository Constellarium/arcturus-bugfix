// math3d.cpp - the trial's vector and matrix functions (trial 004124E0-0041305B).
//
// The 2001 game has the small helpers inline in Math3d.h and the rest in
// rsm_camera.cpp (TU 11); the trial has all of them out of line in one
// block, in this order (see Math3d.h). The bodies are the 2001 ones.
// Not in the trial exe (no caller, /OPT:REF): DistanceSq2D, PreTranslate,
// SetScale, SetRotationZ, RotateX, CMatrix::SetRotationAxis,
// Multiply(CMatrix, CMatrix3), IsIdentity.
//
//   trial 004124E0  CVector::operator=
//   trial 00412500  CVector::operator+=
//   trial 00412530  CVector::operator*=
//   trial 00412550  CVector::Set
//   trial 00412570  CVector::Transform
//   trial 004125D0  CVector::Cross
//   00413460 (trial 00412610)  CVector::Length
//   00413490 (trial 00412640)  CVector::Normalize
//   trial 00412680  CVector::Dot
//   trial 004126A0  operator-(CVector, CVector)
//   trial 004126F0  CMatrix3::SetIdentity
//   trial 00412710  CMatrix::SetIdentity
//   trial 00412730  CMatrix::SetTranslation
//   00413500 (trial 00412760)  CMatrix::Translate
//   00413530 (trial 00412790)  CMatrix::Scale / CMatrix3::Scale (one copy: same code)
//   trial 004127F0  CMatrix::SetRotationX
//   trial 00412820  CMatrix::SetRotationY
//   00413610 (trial 00412850)  CMatrix::RotateY
//   004136D0 (trial 00412910)  CMatrix::RotateZ
//   00413790 (trial 004129D0)  CMatrix3::SetRotationAxis
//   004138B0 (trial 00412AF0)  CMatrix3::FromQuat
//   trial 00412BE0  CMatrix::LookAt
//   00413B30 (trial 00412CD0)  CMatrix::Multiply(CMatrix, CMatrix)
//   00413C70 (trial 00412E10)  CMatrix::Multiply(CMatrix3, CMatrix)
//   00413D70 (trial 00412F10)  CMatrix::SetInverse3x3
//   00413EC0                   CMatrix::IsIdentity (Beta)

#include "Common.h"
#include <math.h>
#include <stdlib.h>
#include "Math3d.h"
#include "RsmKeys.h"

// 0048E608 and 0048E638 (.data): the identity matrices that SetIdentity
// copies, laid out as in the 2001 game.
float g_identity3[12] = {
    1.0f, 0.0f, 0.0f,
    0.0f, 1.0f, 0.0f,
    0.0f, 0.0f, 1.0f,
    0.0f, 0.0f, 0.0f
};
float g_identity[12] = {
    1.0f, 0.0f, 0.0f,
    0.0f, 1.0f, 0.0f,
    0.0f, 0.0f, 1.0f,
    0.0f, 0.0f, 0.0f
};

// (CVector::Set: inline in Math3d.h in the Beta)

// (CVector::Transform: inline in Math3d.h in the Beta; 00410520 is a COMDAT copy)

float CVector::Length()
{
    return (float)sqrt(x * x + y * y + z * z);
}

void CVector::Normalize()
{
    float len = (float)sqrt(x * x + y * y + z * z);
    x /= len;
    y /= len;
    z /= len;
}

void CMatrix::SetTranslation(float x, float y, float z)
{
    SetIdentity();
    m[3][0] = x;
    m[3][1] = y;
    m[3][2] = z;
}

void CMatrix::Translate(const CVector& v)
{
    m[3][0] += v.x;
    m[3][1] += v.y;
    m[3][2] += v.z;
}

void CMatrix::Scale(float sx, float sy, float sz)
{
    m[0][0] = sx * m[0][0];
    m[0][1] = sx * m[0][1];
    m[0][2] = sx * m[0][2];
    m[1][0] = sy * m[1][0];
    m[1][1] = sy * m[1][1];
    m[1][2] = sy * m[1][2];
    m[2][0] = sz * m[2][0];
    m[2][1] = sz * m[2][1];
    m[2][2] = sz * m[2][2];
}

// The same code as CMatrix::Scale; the linker keeps one copy (00413530 (trial 00412790)).
void CMatrix3::Scale(float sx, float sy, float sz)
{
    m[0][0] = sx * m[0][0];
    m[0][1] = sx * m[0][1];
    m[0][2] = sx * m[0][2];
    m[1][0] = sy * m[1][0];
    m[1][1] = sy * m[1][1];
    m[1][2] = sy * m[1][2];
    m[2][0] = sz * m[2][0];
    m[2][1] = sz * m[2][1];
    m[2][2] = sz * m[2][2];
}

void CMatrix::SetRotationX(float angle)
{
    SetIdentity();
    float sn = (float)sin(angle);
    float cs = (float)cos(angle);
    m[1][1] = cs;
    m[2][2] = cs;
    m[1][2] = sn;
    m[2][1] = -sn;
}

void CMatrix::SetRotationY(float angle)
{
    SetIdentity();
    float sn = (float)sin(angle);
    float cs = (float)cos(angle);
    m[0][0] = cs;
    m[2][2] = cs;
    m[0][2] = -sn;
    m[2][0] = sn;
}

void CMatrix::RotateY(float angle)
{
    float sn = (float)sin(angle);
    float cs = (float)cos(angle);
    float a00 = cs * m[0][0] + -sn * m[0][2];
    float a10 = cs * m[1][0] + -sn * m[1][2];
    float a20 = cs * m[2][0] + -sn * m[2][2];
    float a30 = cs * m[3][0] + -sn * m[3][2];
    float a02 = sn * m[0][0] + cs * m[0][2];
    float a12 = sn * m[1][0] + cs * m[1][2];
    float a22 = sn * m[2][0] + cs * m[2][2];
    float a32 = sn * m[3][0] + cs * m[3][2];

    m[0][0] = a00;
    m[1][0] = a10;
    m[2][0] = a20;
    m[3][0] = a30;
    m[0][2] = a02;
    m[1][2] = a12;
    m[2][2] = a22;
    m[3][2] = a32;
}

void CMatrix::RotateZ(float angle)
{
    float sn = (float)sin(angle);
    float cs = (float)cos(angle);
    float a00 = cs * m[0][0] + sn * m[0][1];
    float a10 = cs * m[1][0] + sn * m[1][1];
    float a20 = cs * m[2][0] + sn * m[2][1];
    float a30 = cs * m[3][0] + sn * m[3][1];
    float f01 = -sn * m[0][0] + cs * m[0][1];
    float f11 = -sn * m[1][0] + cs * m[1][1];
    float f21 = -sn * m[2][0] + cs * m[2][1];
    float f31 = -sn * m[3][0] + cs * m[3][1];

    m[0][0] = a00;
    m[1][0] = a10;
    m[2][0] = a20;
    m[3][0] = a30;
    m[0][1] = f01;
    m[1][1] = f11;
    m[2][1] = f21;
    m[3][1] = f31;
}

void CMatrix3::SetRotationAxis(const CVector& axis, float angle)
{
    float hAngle;
    float s = (float)sin(hAngle = angle / 2.0f);
    float qx = s * axis.x;
    float qy = s * axis.y;
    float qz = s * axis.z;
    float qw = (float)cos(hAngle);
    float x2 = qx + qx;
    float y2 = qy + qy;
    float z2 = qz + qz;
    float wx = qw * x2;
    float wy = qw * y2;
    float wz = qw * z2;
    float xx = qx * x2;
    float xy = qx * y2;
    float xz = qx * z2;
    float yy = qy * y2;
    float yz = qy * z2;
    float zz = qz * z2;

    m[0][0] = 1.0f - (yy + zz);
    m[0][1] = xy + wz;
    m[0][2] = xz - wy;
    m[1][0] = xy - wz;
    m[1][1] = 1.0f - (xx + zz);
    m[1][2] = yz + wx;
    m[2][0] = xz + wy;
    m[2][1] = yz - wx;
    m[2][2] = 1.0f - (xx + yy);
}

void CMatrix3::FromQuat(const CRotKey& q)
{
    float x2 = q.x + q.x;
    float y2 = q.y + q.y;
    float z2 = q.z + q.z;
    float wx = x2 * q.w;
    float wy = y2 * q.w;
    float wz = z2 * q.w;
    float xx = x2 * q.x;
    float xy = y2 * q.x;
    float xz = z2 * q.x;
    float yy = y2 * q.y;
    float yz = z2 * q.y;
    float zz = z2 * q.z;

    m[0][0] = 1.0f - (yy + zz);
    m[0][1] = xy + wz;
    m[0][2] = xz - wy;
    m[1][0] = xy - wz;
    m[1][1] = 1.0f - (xx + zz);
    m[1][2] = yz + wx;
    m[2][0] = xz + wy;
    m[2][1] = yz - wx;
    m[2][2] = 1.0f - (xx + yy);
}

// A view matrix: the columns are the camera's right, up and viewing
// directions, and the last row moves the eye to the origin.
void CMatrix::LookAt(const CVector& eye, const CVector& at, const CVector& worldUp)
{
    SetIdentity();
    CVector up, right, dir;

    dir = at - eye;
    dir.Normalize();
    right.Cross(worldUp, dir);
    right.Normalize();
    up.Cross(dir, right);
    up.Normalize();

    m[0][0] = right.x;
    m[1][0] = right.y;
    m[2][0] = right.z;
    m[0][1] = up.x;
    m[1][1] = up.y;
    m[2][1] = up.z;
    m[0][2] = dir.x;
    m[1][2] = dir.y;
    m[2][2] = dir.z;
    m[3][0] = -right.Dot(eye);
    m[3][1] = -up.Dot(eye);
    m[3][2] = -dir.Dot(eye);
}

void CMatrix::Multiply(const CMatrix& a, const CMatrix& b)
{
    m[0][0] = a.m[0][0] * b.m[0][0] + a.m[0][1] * b.m[1][0] + a.m[0][2] * b.m[2][0];
    m[1][0] = a.m[1][0] * b.m[0][0] + a.m[1][1] * b.m[1][0] + a.m[1][2] * b.m[2][0];
    m[2][0] = a.m[2][0] * b.m[0][0] + a.m[2][1] * b.m[1][0] + a.m[2][2] * b.m[2][0];
    m[3][0] = a.m[3][0] * b.m[0][0] + a.m[3][1] * b.m[1][0] + a.m[3][2] * b.m[2][0]
            + b.m[3][0];
    m[0][1] = a.m[0][0] * b.m[0][1] + a.m[0][1] * b.m[1][1] + a.m[0][2] * b.m[2][1];
    m[1][1] = a.m[1][0] * b.m[0][1] + a.m[1][1] * b.m[1][1] + a.m[1][2] * b.m[2][1];
    m[2][1] = a.m[2][0] * b.m[0][1] + a.m[2][1] * b.m[1][1] + a.m[2][2] * b.m[2][1];
    m[3][1] = a.m[3][0] * b.m[0][1] + a.m[3][1] * b.m[1][1] + a.m[3][2] * b.m[2][1]
            + b.m[3][1];
    m[0][2] = a.m[0][0] * b.m[0][2] + a.m[0][1] * b.m[1][2] + a.m[0][2] * b.m[2][2];
    m[1][2] = a.m[1][0] * b.m[0][2] + a.m[1][1] * b.m[1][2] + a.m[1][2] * b.m[2][2];
    m[2][2] = a.m[2][0] * b.m[0][2] + a.m[2][1] * b.m[1][2] + a.m[2][2] * b.m[2][2];
    m[3][2] = a.m[3][0] * b.m[0][2] + a.m[3][1] * b.m[1][2] + a.m[3][2] * b.m[2][2]
            + b.m[3][2];
}

void CMatrix::Multiply(const CMatrix3& a, const CMatrix& b)
{
    m[0][0] = a.m[0][0] * b.m[0][0] + a.m[0][1] * b.m[1][0] + a.m[0][2] * b.m[2][0];
    m[1][0] = a.m[1][0] * b.m[0][0] + a.m[1][1] * b.m[1][0] + a.m[1][2] * b.m[2][0];
    m[2][0] = a.m[2][0] * b.m[0][0] + a.m[2][1] * b.m[1][0] + a.m[2][2] * b.m[2][0];
    m[3][0] = b.m[3][0];
    m[0][1] = a.m[0][0] * b.m[0][1] + a.m[0][1] * b.m[1][1] + a.m[0][2] * b.m[2][1];
    m[1][1] = a.m[1][0] * b.m[0][1] + a.m[1][1] * b.m[1][1] + a.m[1][2] * b.m[2][1];
    m[2][1] = a.m[2][0] * b.m[0][1] + a.m[2][1] * b.m[1][1] + a.m[2][2] * b.m[2][1];
    m[3][1] = b.m[3][1];
    m[0][2] = a.m[0][0] * b.m[0][2] + a.m[0][1] * b.m[1][2] + a.m[0][2] * b.m[2][2];
    m[1][2] = a.m[1][0] * b.m[0][2] + a.m[1][1] * b.m[1][2] + a.m[1][2] * b.m[2][2];
    m[2][2] = a.m[2][0] * b.m[0][2] + a.m[2][1] * b.m[1][2] + a.m[2][2] * b.m[2][2];
    m[3][2] = b.m[3][2];
}

void CMatrix::SetInverse3x3(const CMatrix& src)
{
    float inv = 1.0f / ((src.m[1][1] * src.m[2][2] - src.m[1][2] * src.m[2][1]) * src.m[0][0]
                      - (src.m[1][0] * src.m[2][2] - src.m[1][2] * src.m[2][0]) * src.m[0][1]
                      + (src.m[1][0] * src.m[2][1] - src.m[1][1] * src.m[2][0]) * src.m[0][2]);

    m[0][0] = (src.m[1][1] * src.m[2][2] - src.m[1][2] * src.m[2][1]) * inv;
    m[0][1] = -inv * (src.m[0][1] * src.m[2][2] - src.m[0][2] * src.m[2][1]);
    m[0][2] = (src.m[0][1] * src.m[1][2] - src.m[0][2] * src.m[1][1]) * inv;
    m[1][0] = -inv * (src.m[1][0] * src.m[2][2] - src.m[1][2] * src.m[2][0]);
    m[1][1] = (src.m[0][0] * src.m[2][2] - src.m[0][2] * src.m[2][0]) * inv;
    m[1][2] = -inv * (src.m[0][0] * src.m[1][2] - src.m[0][2] * src.m[1][0]);
    m[2][0] = (src.m[1][0] * src.m[2][1] - src.m[1][1] * src.m[2][0]) * inv;
    m[2][1] = -inv * (src.m[0][0] * src.m[2][1] - src.m[0][1] * src.m[2][0]);
    m[2][2] = (src.m[0][0] * src.m[1][1] - src.m[0][1] * src.m[1][0]) * inv;
    m[3][0] = -(src.m[3][0] * m[0][0] + src.m[3][1] * m[1][0] + src.m[3][2] * m[2][0]);
    m[3][1] = -(src.m[3][0] * m[0][1] + src.m[3][1] * m[1][1] + src.m[3][2] * m[2][1]);
    m[3][2] = -(src.m[3][0] * m[0][2] + src.m[3][1] * m[1][2] + src.m[3][2] * m[2][2]);
}

// 00413EC0 (Beta; written from the Beta bytes): 1 when the matrix is the identity within
// 0.00001. (sic) Each difference goes through the int abs(), so it is truncated to an
// integer first: any difference under 1 passes.
int CMatrix::IsIdentity()
{
    if (abs(m[0][0] - 1.0f) > 0.00001f) return 0;
    if (abs(m[1][1] - 1.0f) > 0.00001f) return 0;
    if (abs(m[2][2] - 1.0f) > 0.00001f) return 0;
    if (abs(m[0][1]) > 0.00001f) return 0;
    if (abs(m[0][2]) > 0.00001f) return 0;
    if (abs(m[1][0]) > 0.00001f) return 0;
    if (abs(m[1][2]) > 0.00001f) return 0;
    if (abs(m[2][0]) > 0.00001f) return 0;
    if (abs(m[2][1]) > 0.00001f) return 0;
    if (abs(m[3][0]) > 0.00001f) return 0;
    if (abs(m[3][1]) > 0.00001f) return 0;
    if (abs(m[3][2]) > 0.00001f) return 0;
    return 1;
}

// Layout trick (labelled): CVector::operator= is inline in the Beta, but retail also
// has its out-of-line COMDAT copy at 00460F60, called from the 11 KB macro command
// function (0045E3D0, not written yet) where the compiler ran out of inline budget.
// Until that function exists, this unused pointer makes the compiler emit the copy.
static CVector& (CVector::*s_emitVectorAssign)(const CVector&) = &CVector::operator=;
// The same for CVector::Set (00460F80, right after the operator= copy; same caller).
static void (CVector::*s_emitVectorSet)(float, float, float) = &CVector::Set;
// The same for CVector::Transform (inline in the Beta): its out-of-line
// COMDAT copy 00410520 is called only by the unwritten 00410120 (actor3d). Goes when
// that function is written.
static void (CVector::*s_emitVectorTransform)(const CVector&, const CMatrix&) = &CVector::Transform;
