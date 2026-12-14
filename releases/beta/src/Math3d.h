// Math3d.h - the vector, matrix and plane types of the 3D code: the 1999
// trial's version of src/ArcExe/Math3d.h.
//
// The trial has the small CVector/CMatrix helpers that the 2001 header
// defines inline as ordinary functions of one file (math3d.cpp,
// trial 004124E0-0041305B): every user calls them (CVector::Set has 117 call
// sites, operator= 70, Transform 83) and they sit together in one block in
// declaration order, which COMDAT copies of inline functions would not.
// So they are only declared here. operator- is a plain (__cdecl) function
// returning the vector through a hidden pointer. The trial's LookAt
// (trial 00412BE0) calls these helpers instead of inlining them.
// Members with no copy in the trial exe (it is linked with /OPT:REF) and
// no trial caller are left as the 2001 header has them.

#ifndef ARC_MATH3D_H
#define ARC_MATH3D_H

#include <string.h>

class CMatrix;
class CMatrix3;
class CRotKey;

// 00664230 and 00664200: identity matrices in the data section, copied by
// the SetIdentity functions below. Placeholder names; defined in
// math3d.cpp (trial: 0048E608 and 0048E638, the same layout).
// Stored as float[12]: identity3 carries a 12-byte .data pad so g_identity
// lands at +0x30 (fan/DVD @ 00664200 / 00664230).
extern float g_identity[12];
extern float g_identity3[12];

// Degrees to radians. It takes no `this` and removes its own argument
// (ret 4), so it was declared __stdcall.
inline float __stdcall DegToRad(float deg)
{
    return deg / 180.0f * 3.141592f;
}

// A point or direction, 12 bytes.
class CVector
{
public:
    CVector() {}
    CVector(float ax, float ay, float az) { x = ax; y = ay; z = az; }

    // Inline in the Beta (LookAt 004139A0 copies in place; trial 004124E0).
    CVector& operator=(const CVector& v) { x = v.x; y = v.y; z = v.z; return *this; }

    // Beta: inline (as in the later game, src/ArcExe/Math3d.h); the one out-of-line copy
    // (00460F80) is the COMDAT the big 0045E3D0 keeps (the trial had it out of line, 00412550).
    void Set(float ax, float ay, float az) { x = ax; y = ay; z = az; }
    // 0049BF50: this = v turned by the 3x3 part of m (no translation).
    // Each row of m is dotted with v, so this is the transpose of the
    // turn Transform does.
    inline void Rotate(const CMatrix& m, const CVector& v);

    // Inline in the Beta (no out-of-line copy; trial 00412500).
    CVector& operator+=(const CVector& v) { x += v.x; y += v.y; z += v.z; return *this; }

    // 0049BFF0.
    CVector& operator-=(const CVector& v)
    {
        x -= v.x;
        y -= v.y;
        z -= v.z;
        return *this;
    }

    // The factor is taken by reference, so a caller that passes an
    // expression gets a temporary on its stack.
    CVector& operator*=(const float& s) { x *= s; y *= s; z *= s; return *this; }   // inline in the Beta (trial 00412530)

    // this = a x b (the cross product). It returns nothing.
    // Inline in the Beta (LookAt 004139A0 has it written out; trial 004125D0).
    void Cross(const CVector& a, const CVector& b)
    {
        x = a.y * b.z - a.z * b.y;
        y = a.z * b.x - a.x * b.z;
        z = a.x * b.y - a.y * b.x;
    }

    float Length();                                    // 00413460 (trial 00412610)
    // Divide by the length. A zero vector becomes NaNs: there is no check.
    void Normalize();                                  // 00413490 (trial 00412640)
    // The dot product with v.
    float Dot(const CVector& v) { return x * v.x + y * v.y + z * v.z; }   // inline in the Beta (trial 00412680)

    // this = v moved by the 4x3 matrix m (row vector times matrix; the
    // fourth row is the translation). Inline in the Beta, as in the later
    // header (C3dView::BuildMatrix 00414570 has it written out); the one
    // out-of-line copy 00410520 (trial 00412570) is a COMDAT that only the
    // unwritten 00410120 calls.
    inline void Transform(const CVector& v, const CMatrix& m);

    float x, y, z;
};

// a - b. Inline in the Beta (LookAt 004139A0 has it written out); trial 004126A0
// was an ordinary __cdecl function.
inline CVector operator-(const CVector& a, const CVector& b)
{
    return CVector(a.x - b.x, a.y - b.y, a.z - b.z);
}

// 2001: 0049BF00, __fastcall (TU 42 emits the copy). No copy in the trial.
inline CVector __fastcall operator+(const CVector& a, const CVector& b)
{
    return CVector(a.x + b.x, a.y + b.y, a.z + b.z);
}

// A 2D point (the ground picks use it for screen points); placeholder
// name.
struct CPoint2
{
    CPoint2() {}                    // folded with the other empty ctors (00462830)
    void Set(float px, float py) { x = px; y = py; }   // 0041B030
    float x, y;
};

// 004259A3 (TU 11). The squared distance of two 2D points. No caller is
// known. __fastcall: a in ecx, b in edx.
float __fastcall DistanceSq2D(const CPoint2& a, const CPoint2& b);

// A 4x3 affine matrix: three rows of rotation and scale, then one row of
// translation. It has no constructor, so a member or local starts with
// whatever was in memory until one of the Set functions fills it.
// The out-of-line members are in TU 11.
class CMatrix
{
public:
    // Inline in the Beta (as the later game): 004134D0 SetTranslation copies g_identity
    // with rep movsd itself. The trial called it (trial 00412710).
    void SetIdentity() { memcpy(this, g_identity, sizeof(CMatrix)); }
    void SetTranslation(float x, float y, float z);   // trial 00412730
    void SetTranslation(const CVector& v)              // 0040B7A0
    {
        SetTranslation(v.x, v.y, v.z);
    }
    // Move v through the matrix (as CVector::Transform does) and store the
    // result in the translation row. No caller is known. Placeholder name.
    void PreTranslate(const CVector& v);               // 00425A15
    // Add v to the translation row.
    void Translate(const CVector& v);                  // 00425ACE
    // Identity with sx, sy, sz on the diagonal.
    void SetScale(float sx, float sy, float sz);       // 00425B10
    // Identity, then a rotation of `angle` radians about x.
    void SetRotationX(float angle);                    // 00425C63
    // Identity, then a rotation of `angle` radians about y.
    void SetRotationY(float angle);                    // 00425CC8
    // Identity, then a rotation of `angle` radians about z. No caller is
    // known.
    void SetRotationZ(float angle);                    // 00425D2C
    // A rotation of `angle` radians about the unit vector `axis` (by way of
    // a quaternion), with `pos` as the translation row.
    void SetRotationAxis(const CVector& pos, const CVector& axis, float angle);  // 00426147
    // Multiply the first three rows by sx, sy and sz, in place.
    void Scale(float sx, float sy, float sz);          // 00425B3F
    // The 3x3 part of this = the inverse of the 3x3 part of m, by
    // cofactors over the determinant (no test for 0).
    void SetInverse3x3(const CMatrix& m);              // 00426C66
    // Rotate this matrix about x, y or z, in place.
    void RotateX(float angle);                         // 00425D90
    void RotateY(float angle);                         // 00425ECF
    void RotateZ(float angle);                         // 0042600B
    // View matrix for a camera at `eye` looking at `at`.
    void LookAt(const CVector& eye, const CVector& at, const CVector& worldUp);  // 00426527
    // this = a x b.
    void Multiply(const CMatrix& a, const CMatrix& b); // 00426632
    // this = a x b, where b has no translation row: the translation of a
    // is rotated but nothing is added to it. No caller is known.
    void Multiply(const CMatrix& a, const CMatrix3& b); // 00426871
    // this = a x b, where a has no translation row: the translation of
    // this is b's.
    void Multiply(const CMatrix3& a, const CMatrix& b); // 00426A9E
    // 1 when the matrix is the identity, else 0. See BUG-RES-007.
    int IsIdentity();                                  // 00413EC0 (later game 00426EB6)

    float m[4][3];
};


inline void CVector::Transform(const CVector& v, const CMatrix& mat)
{
    x = v.x * mat.m[0][0] + v.y * mat.m[1][0] + v.z * mat.m[2][0] + mat.m[3][0];
    y = v.x * mat.m[0][1] + v.y * mat.m[1][1] + v.z * mat.m[2][1] + mat.m[3][1];
    z = v.x * mat.m[0][2] + v.y * mat.m[1][2] + v.z * mat.m[2][2] + mat.m[3][2];
}

inline void CVector::Rotate(const CMatrix& m, const CVector& v)
{
    x = v.x * m.m[0][0] + v.y * m.m[0][1] + v.z * m.m[0][2];
    y = v.x * m.m[1][0] + v.y * m.m[1][1] + v.z * m.m[1][2];
    z = v.x * m.m[2][0] + v.y * m.m[2][1] + v.z * m.m[2][2];
}

// A 3x3 rotation matrix (the rotation part of an .rsm node, instance
// +0x7C). See notes/game/ArcExe/rsm-actors.md.
class CMatrix3
{
public:
    void SetIdentity() { memcpy(this, g_identity3, sizeof(CMatrix3)); }  // inline in the Beta (trial 004126F0)
    // The rotation of the unit quaternion in key q (out of line in TU 11).
    void FromQuat(const CRotKey& q);                   // 00426402
    // Multiply rows 0, 1 and 2 by sx, sy and sz, in place.
    void Scale(float sx, float sy, float sz);          // 00425BD1
    // 0040B770: scale by s[0], s[1] and s[2].
    void Scale(const float* s) { Scale(s[0], s[1], s[2]); }
    // A rotation of `angle` radians about the unit vector `axis`.
    void SetRotationAxis(const CVector& axis, float angle);  // 004262B6

    float m[3][3];
};

// A plane a*x + b*y + c*z + d = 0, 16 bytes. A point is in front of the
// plane when a*x + b*y + c*z + d > 0.
class CPlane
{
public:
    CPlane() {}

    void Set(float pa, float pb, float pc, float pd)
    {
        a = pa;
        b = pb;
        c = pc;
        d = pd;
    }

    // this = p moved by the matrix mat. The normal (a, b, c) is multiplied
    // by the 3x3 part one row at a time, and d gains the dot product with
    // the translation row.
    void Transform(const CMatrix& mat, const CPlane& p)
    {
        a = p.a * mat.m[0][0] + p.b * mat.m[0][1] + p.c * mat.m[0][2];
        b = p.a * mat.m[1][0] + p.b * mat.m[1][1] + p.c * mat.m[1][2];
        c = p.a * mat.m[2][0] + p.b * mat.m[2][1] + p.c * mat.m[2][2];
        d = p.a * mat.m[3][0] + p.b * mat.m[3][1] + p.c * mat.m[3][2] + p.d;
    }

    float a, b, c, d;
};

#endif // ARC_MATH3D_H
