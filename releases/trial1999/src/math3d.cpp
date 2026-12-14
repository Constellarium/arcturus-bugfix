// math3d.cpp - the trial's vector and matrix functions (004124E0-0041305B).
//
// The 2001 game has the small helpers inline in Math3d.h and the rest in
// rsm_camera.cpp (TU 11); the trial has all of them out of line in one
// block, in this order (see Math3d.h). The bodies are the 2001 ones.
// Not in the trial exe (no caller, /OPT:REF): DistanceSq2D, PreTranslate,
// SetScale, SetRotationZ, RotateX, CMatrix::SetRotationAxis,
// Multiply(CMatrix, CMatrix3), IsIdentity.
//
//   004124E0  CVector::operator=
//   00412500  CVector::operator+=
//   00412530  CVector::operator*=
//   00412550  CVector::Set
//   00412570  CVector::Transform
//   004125D0  CVector::Cross
//   00412610  CVector::Length
//   00412640  CVector::Normalize
//   00412680  CVector::Dot
//   004126A0  operator-(CVector, CVector)
//   004126F0  CMatrix3::SetIdentity
//   00412710  CMatrix::SetIdentity
//   00412730  CMatrix::SetTranslation
//   00412760  CMatrix::Translate
//   00412790  CMatrix::Scale / CMatrix3::Scale (one copy: same code)
//   004127F0  CMatrix::SetRotationX
//   00412820  CMatrix::SetRotationY
//   00412850  CMatrix::RotateY
//   00412910  CMatrix::RotateZ
//   004129D0  CMatrix3::SetRotationAxis
//   00412AF0  CMatrix3::FromQuat
//   00412BE0  CMatrix::LookAt
//   00412CD0  CMatrix::Multiply(CMatrix, CMatrix)
//   00412E10  CMatrix::Multiply(CMatrix3, CMatrix)
//   00412F10  CMatrix::SetInverse3x3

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

CVector& CVector::operator=(const CVector& v)
{
    x = v.x;
    y = v.y;
    z = v.z;
    return *this;
}

CVector& CVector::operator+=(const CVector& v)
{
    x += v.x;
    y += v.y;
    z += v.z;
    return *this;
}

CVector& CVector::operator*=(const float& s)
{
    x *= s;
    y *= s;
    z *= s;
    return *this;
}

void CVector::Set(float ax, float ay, float az)
{
    x = ax;
    y = ay;
    z = az;
}

// this = v moved by the 4x3 matrix m (row vector times matrix; the fourth
// row is the translation).
void CVector::Transform(const CVector& v, const CMatrix& mat)
{
    x = v.x * mat.m[0][0] + v.y * mat.m[1][0] + v.z * mat.m[2][0] + mat.m[3][0];
    y = v.x * mat.m[0][1] + v.y * mat.m[1][1] + v.z * mat.m[2][1] + mat.m[3][1];
    z = v.x * mat.m[0][2] + v.y * mat.m[1][2] + v.z * mat.m[2][2] + mat.m[3][2];
}

void CVector::Cross(const CVector& a, const CVector& b)
{
    x = a.y * b.z - a.z * b.y;
    y = a.z * b.x - a.x * b.z;
    z = a.x * b.y - a.y * b.x;
}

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

float CVector::Dot(const CVector& v)
{
    return x * v.x + y * v.y + z * v.z;
}

CVector operator-(const CVector& a, const CVector& b)
{
    return CVector(a.x - b.x, a.y - b.y, a.z - b.z);
}

void CMatrix3::SetIdentity()
{
    memcpy(this, g_identity3, sizeof(CMatrix3));
}

void CMatrix::SetIdentity()
{
    memcpy(this, g_identity, sizeof(CMatrix));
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

// The same code as CMatrix::Scale; the linker keeps one copy (00412790).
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
