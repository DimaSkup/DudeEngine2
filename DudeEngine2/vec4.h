/**********************************************************************************\

    ******    **    **  ******    ********
    **    **  **    **  **    **  **
    **    **  **    **  **    **  **
    **    **  **    **  **    **  ********
    **    **  **    **  **    **  **
    **    **  **    **  **    **  **
    ******     ******   ******    ********

    Filename:   vec4.h
    Desc:       4d vectors
    Created:    18.12.2026 by DimaSkup
\**********************************************************************************/

//---------------------------------------------------------
// a vector of 4 floats
//---------------------------------------------------------
class Vec4
{
public:
    union {
        struct { float x, y, z, w; };
        struct { float r, g, b, a; };
    };

public:
    Vec4() {}
    Vec4(const float x_, const float y_, const float z_, const float w_) :
        x(x_), y(y_), z(z_), w(w_) {}
};

//---------------------------------------------------------
// a vector of 4 integeres
//---------------------------------------------------------
class Vec4i
{
public:
    union {
        struct { int x, y, z, w; };
        struct { int r, g, b, a; };     // for channels in range [0,255]
    };

public:
    Vec4i() {}
    Vec4i(const int x_, const int y_, const int z_, const int w_) :
          x(x_), y(y_), z(z_), w(w_) {}
};

//---------------------------------------------------------
// a vector of 4 unsigned integers
//---------------------------------------------------------
class Vec4ui
{
public:
    union {
        struct { unsigned int x, y, z, w; };
        struct { unsigned int r, g, b, a; };     // for channels in range [0,255]
    };

public:
    Vec4ui() {}
    Vec4ui(const unsigned int x_, const unsigned int y_, const unsigned int z_, const unsigned int w_) :
           x(x_), y(y_), z(z_), w(w_) {}
};

//---------------------------------------------------------
// converters
//---------------------------------------------------------
Vec4 ToVec4(const Vec4i& v)     { return Vec4((float)v.x, (float)v.y, (float)v.z, (float)v.w); }
Vec4 ToVec4(const Vec4ui& v)    { return Vec4((float)v.x, (float)v.y, (float)v.z, (float)v.w); }

Vec4i ToVec4i(const Vec4& v)    { return Vec4i((int)v.x, (int)v.y, (int)v.z, (int)v.w); }
Vec4i ToVec4i(const Vec4ui& v)  { return Vec4i((int)v.x, (int)v.y, (int)v.z, (int)v.w); }

Vec4ui ToVec4ui(const Vec4& v)  { return Vec4ui((unsigned int)v.x, (unsigned int)v.y, (unsigned int)v.z, (unsigned int)v.w); }
Vec4ui ToVec4ui(const Vec4i& v) { return Vec4ui((unsigned int)v.x, (unsigned int)v.y, (unsigned int)v.z, (unsigned int)v.w); }