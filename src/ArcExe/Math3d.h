// Math3d.h - the vector, matrix and plane types of the 3D code.
//
// Only the members that the reconstructed files use are declared. The
// inline functions are written here because the binary has them as
// COMDATs: the linker keeps one copy, placed after the first object file
// that used it. That position says which file used each of them first.
// The empty default constructors of CVector and CPlane compile to the same
// bytes as D3DVECTOR's (D3D_OVERLOADS), so the linker folded them all
// into one function.

#ifndef ARC_MATH3D_H
#define ARC_MATH3D_H

#include <string.h>

class CMatrix;
class CMatrix3;
class CRotKey;

// Identity matrices in the data section, copied by the SetIdentity
// functions below. Defined in rsm_camera.cpp.
// Stored as float[12]: identity3 carries a 12-byte .data pad so
// g_identity lands at +0x30.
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

    CVector& operator=(const CVector& v)
    {
        x = v.x;
        y = v.y;
        z = v.z;
        return *this;
    }

    void Set(float ax, float ay, float az) { x = ax; y = ay; z = az; }
    // this = v turned by the 3x3 part of m (no translation).
    // Each row of m is dotted with v, so this is the transpose of the
    // turn Transform does.
    inline void Rotate(const CMatrix& m, const CVector& v);

    CVector& operator+=(const CVector& v)
    {
        x += v.x;
        y += v.y;
        z += v.z;
        return *this;
    }

    CVector& operator-=(const CVector& v)
    {
        x -= v.x;
        y -= v.y;
        z -= v.z;
        return *this;
    }

    // The factor is taken by reference, so a caller that passes
    // an expression gets a temporary on its stack.
    CVector& operator*=(const float& s)
    {
        x *= s;
        y *= s;
        z *= s;
        return *this;
    }

    // this = a x b (the cross product). It returns nothing.
    void Cross(const CVector& a, const CVector& b)
    {
        x = a.y * b.z - a.z * b.y;
        y = a.z * b.x - a.x * b.z;
        z = a.x * b.y - a.y * b.x;
    }

    // The dot product with v.
    float Dot(const CVector& v) { return x * v.x + y * v.y + z * v.z; }

    // Out of line.
    float Length();                                    // 004258F0
    // Divide by the length. A zero vector becomes NaNs: there is no check.
    void Normalize();                                  // 00425934

    // this = v moved by the 4x3 matrix m (row vector times matrix; the
    // fourth row is the translation).
    void Transform(const CVector& v, const CMatrix& m);

    float x, y, z;
};

// Written __fastcall: the result buffer goes in ecx, `a` in edx
// and `b` on the stack. The game declares a few other helpers the same
// way (for example the mesh renderer). The original code is
// the D3DVECTOR operator- of the SDK header d3dvec.inl, as compiled in
// d3dutil.cpp, which is built with /Gr. Most likely the linker folded this
// identical function into that copy (/OPT:ICF), which only works if the
// game's version is __fastcall too.
inline CVector __fastcall operator-(const CVector& a, const CVector& b)
{
    return CVector(a.x - b.x, a.y - b.y, a.z - b.z);
}

// __fastcall like operator- above.
inline CVector __fastcall operator+(const CVector& a, const CVector& b)
{
    return CVector(a.x + b.x, a.y + b.y, a.z + b.z);
}

// A 2D point (the ground picks use it for screen points).
struct CPoint2
{
    CPoint2() {}                    // folded with the other empty ctors (00462830)
    void Set(float px, float py) { x = px; y = py; }   // 0041B030
    float x, y;
};

// The squared distance of two 2D points. No caller is
// known. __fastcall: a in ecx, b in edx.
float __fastcall DistanceSq2D(const CPoint2& a, const CPoint2& b);

// A 4x3 affine matrix: three rows of rotation and scale, then one row of
// translation. It has no constructor, so a member or local starts with
// whatever was in memory until one of the Set functions fills it.
class CMatrix
{
public:
    void SetIdentity() { memcpy(this, g_identity, sizeof(CMatrix)); }
    void SetTranslation(float x, float y, float z);   // 004259E5
    void SetTranslation(const CVector& v)              // 0040B7A0
    {
        SetTranslation(v.x, v.y, v.z);
    }
    // Move v through the matrix (as CVector::Transform does) and store the
    // result in the translation row. No caller is known.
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
    // 1 when the matrix is the identity, else 0.
    // Bug: integer abs truncates each difference, so values within 1 still pass.
    int IsIdentity();                                  // 00426EB6

    float m[4][3];
};

inline void CVector::Rotate(const CMatrix& m, const CVector& v)
{
    x = v.x * m.m[0][0] + v.y * m.m[0][1] + v.z * m.m[0][2];
    y = v.x * m.m[1][0] + v.y * m.m[1][1] + v.z * m.m[1][2];
    z = v.x * m.m[2][0] + v.y * m.m[2][1] + v.z * m.m[2][2];
}

// A 3x3 rotation matrix (the rotation part of an .rsm node, instance
// +0x7C).
class CMatrix3
{
public:
    void SetIdentity() { memcpy(this, g_identity3, sizeof(CMatrix3)); }
    // The rotation of the unit quaternion in key q (out of line).
    void FromQuat(const CRotKey& q);                   // 00426402
    // Multiply rows 0, 1 and 2 by sx, sy and sz, in place.
    void Scale(float sx, float sy, float sz);          // 00425BD1
    // Scale by s[0], s[1] and s[2].
    void Scale(const float* s) { Scale(s[0], s[1], s[2]); }
    // A rotation of `angle` radians about the unit vector `axis`.
    void SetRotationAxis(const CVector& axis, float angle);  // 004262B6

    float m[3][3];
};

inline void CVector::Transform(const CVector& v, const CMatrix& mat)
{
    x = v.x * mat.m[0][0] + v.y * mat.m[1][0] + v.z * mat.m[2][0] + mat.m[3][0];
    y = v.x * mat.m[0][1] + v.y * mat.m[1][1] + v.z * mat.m[2][1] + mat.m[3][1];
    z = v.x * mat.m[0][2] + v.y * mat.m[1][2] + v.z * mat.m[2][2] + mat.m[3][2];
}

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
