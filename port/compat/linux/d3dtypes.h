// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2027 The vakantieracer contributors
// Additional attribution term under GPL section 7(b): see NOTICE.md
#ifndef PORT_D3DTYPES_H
#define PORT_D3DTYPES_H

// The types of Direct3D 5 that the game uses, with the numbers of Windows.

#include <windows.h>
#include <ddraw.h>

typedef float D3DVALUE;
typedef LONG D3DFIXED;
typedef DWORD D3DCOLOR;
typedef DWORD D3DTEXTUREHANDLE;
typedef DWORD D3DMATERIALHANDLE;

#define D3DVAL(value) ((float) (value))
#define D3DRGB(r, g, b) \
    (0xff000000 | (DWORD) (LONG) ((r) * 255) << 16 | (DWORD) (LONG) ((g) * 255) << 8 | (DWORD) (LONG) ((b) * 255))
#define D3DRGBA(r, g, b, a) \
    ((DWORD) (LONG) ((a) * 255) << 24 | (DWORD) (LONG) ((r) * 255) << 16 | (DWORD) (LONG) ((g) * 255) << 8 | \
     (DWORD) (LONG) ((b) * 255))

#define RGB_MAKE(r, g, b) ((D3DCOLOR) ((r) << 16 | (g) << 8 | (b)))
#define RGBA_MAKE(r, g, b, a) ((D3DCOLOR) ((DWORD) (a) << 24 | (r) << 16 | (g) << 8 | (b)))
#define RGBA_GETALPHA(color) ((color) >> 24)
#define RGBA_GETRED(color) ((color) >> 16 & 0xff)
#define RGBA_GETGREEN(color) ((color) >> 8 & 0xff)
#define RGBA_GETBLUE(color) ((color) & 0xff)
#define RGBA_SETALPHA(color, a) ((DWORD) (a) << 24 | ((color) & 0xffffff))

struct D3DVECTOR
{
    union { D3DVALUE x; D3DVALUE dvX; };
    union { D3DVALUE y; D3DVALUE dvY; };
    union { D3DVALUE z; D3DVALUE dvZ; };

    // Microsoft's leaves them as they are. The game works with parts that it never set: the height of a vector that
    // TurnVector turned, in every collision. In the original they are what other functions left in memory. With GCC that
    // can be a huge number, and then a bump throws the car off the road.
    D3DVECTOR() : x(0.0f), y(0.0f), z(0.0f) {}
    D3DVECTOR(D3DVALUE value) : x(value), y(value), z(value) {}
    D3DVECTOR(const D3DVALUE* values) : x(values[0]), y(values[1]), z(values[2]) {}
    D3DVECTOR(D3DVALUE x, D3DVALUE y, D3DVALUE z) : x(x), y(y), z(z) {}
    const D3DVALUE& operator[](int index) const { return (&x)[index]; }
    D3DVALUE& operator[](int index) { return (&x)[index]; }
    D3DVECTOR& operator+=(const D3DVECTOR& v) { x += v.x; y += v.y; z += v.z; return *this; }
    D3DVECTOR& operator-=(const D3DVECTOR& v) { x -= v.x; y -= v.y; z -= v.z; return *this; }
    D3DVECTOR& operator*=(D3DVALUE s) { x *= s; y *= s; z *= s; return *this; }
    D3DVECTOR& operator/=(D3DVALUE s) { x /= s; y /= s; z /= s; return *this; }
};
typedef D3DVECTOR* LPD3DVECTOR;

inline D3DVECTOR operator+(const D3DVECTOR& a, const D3DVECTOR& b) { return D3DVECTOR(a.x + b.x, a.y + b.y, a.z + b.z); }
inline D3DVECTOR operator-(const D3DVECTOR& a, const D3DVECTOR& b) { return D3DVECTOR(a.x - b.x, a.y - b.y, a.z - b.z); }
inline D3DVECTOR operator-(const D3DVECTOR& v) { return D3DVECTOR(-v.x, -v.y, -v.z); }
inline D3DVECTOR operator*(const D3DVECTOR& v, D3DVALUE s) { return D3DVECTOR(v.x * s, v.y * s, v.z * s); }
inline D3DVECTOR operator*(D3DVALUE s, const D3DVECTOR& v) { return v * s; }
inline D3DVECTOR operator/(const D3DVECTOR& v, D3DVALUE s) { return D3DVECTOR(v.x / s, v.y / s, v.z / s); }
inline D3DVECTOR operator*(const D3DVECTOR& a, const D3DVECTOR& b) { return D3DVECTOR(a.x * b.x, a.y * b.y, a.z * b.z); }
inline bool operator==(const D3DVECTOR& a, const D3DVECTOR& b) { return a.x == b.x && a.y == b.y && a.z == b.z; }
inline D3DVALUE SquareMagnitude(const D3DVECTOR& v) { return v.x * v.x + v.y * v.y + v.z * v.z; }
inline D3DVALUE Magnitude(const D3DVECTOR& v) { return (D3DVALUE) sqrt(SquareMagnitude(v)); }
inline D3DVECTOR Normalize(const D3DVECTOR& v) { return v / Magnitude(v); }
inline D3DVALUE DotProduct(const D3DVECTOR& a, const D3DVECTOR& b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline D3DVECTOR CrossProduct(const D3DVECTOR& a, const D3DVECTOR& b)
{
    return D3DVECTOR(a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x);
}

struct D3DMATRIX
{
    D3DVALUE _11, _12, _13, _14;
    D3DVALUE _21, _22, _23, _24;
    D3DVALUE _31, _32, _33, _34;
    D3DVALUE _41, _42, _43, _44;

    D3DMATRIX() {}
    D3DVALUE& operator()(int row, int column) { return (&_11)[row * 4 + column]; }
    const D3DVALUE& operator()(int row, int column) const { return (&_11)[row * 4 + column]; }
};

struct D3DCOLORVALUE
{
    union { D3DVALUE r; D3DVALUE dvR; };
    union { D3DVALUE g; D3DVALUE dvG; };
    union { D3DVALUE b; D3DVALUE dvB; };
    union { D3DVALUE a; D3DVALUE dvA; };
};

struct D3DRECT
{
    union { LONG x1; LONG lX1; };
    union { LONG y1; LONG lY1; };
    union { LONG x2; LONG lX2; };
    union { LONG y2; LONG lY2; };
};

struct D3DVIEWPORT2
{
    DWORD dwSize;
    DWORD dwX;
    DWORD dwY;
    DWORD dwWidth;
    DWORD dwHeight;
    D3DVALUE dvClipX;
    D3DVALUE dvClipY;
    D3DVALUE dvClipWidth;
    D3DVALUE dvClipHeight;
    D3DVALUE dvMinZ;
    D3DVALUE dvMaxZ;
};

struct D3DMATERIAL
{
    DWORD dwSize;
    union { D3DCOLORVALUE diffuse; D3DCOLORVALUE dcvDiffuse; };
    union { D3DCOLORVALUE ambient; D3DCOLORVALUE dcvAmbient; };
    union { D3DCOLORVALUE specular; D3DCOLORVALUE dcvSpecular; };
    union { D3DCOLORVALUE emissive; D3DCOLORVALUE dcvEmissive; };
    union { D3DVALUE power; D3DVALUE dvPower; };
    D3DTEXTUREHANDLE hTexture;
    DWORD dwRampSize;
};

// A vertex that Direct3D lights and transforms.
struct D3DVERTEX
{
    union { D3DVALUE x; D3DVALUE dvX; };
    union { D3DVALUE y; D3DVALUE dvY; };
    union { D3DVALUE z; D3DVALUE dvZ; };
    union { D3DVALUE nx; D3DVALUE dvNX; };
    union { D3DVALUE ny; D3DVALUE dvNY; };
    union { D3DVALUE nz; D3DVALUE dvNZ; };
    union { D3DVALUE tu; D3DVALUE dvTU; };
    union { D3DVALUE tv; D3DVALUE dvTV; };

    D3DVERTEX() {}
};

// One that has its light.
struct D3DLVERTEX
{
    union { D3DVALUE x; D3DVALUE dvX; };
    union { D3DVALUE y; D3DVALUE dvY; };
    union { D3DVALUE z; D3DVALUE dvZ; };
    DWORD dwReserved;
    union { D3DCOLOR color; D3DCOLOR dcColor; };
    union { D3DCOLOR specular; D3DCOLOR dcSpecular; };
    union { D3DVALUE tu; D3DVALUE dvTU; };
    union { D3DVALUE tv; D3DVALUE dvTV; };

    D3DLVERTEX() {}
};

// One that is in its place on the screen too.
struct D3DTLVERTEX
{
    union { D3DVALUE sx; D3DVALUE dvSX; };
    union { D3DVALUE sy; D3DVALUE dvSY; };
    union { D3DVALUE sz; D3DVALUE dvSZ; };
    union { D3DVALUE rhw; D3DVALUE dvRHW; };
    union { D3DCOLOR color; D3DCOLOR dcColor; };
    union { D3DCOLOR specular; D3DCOLOR dcSpecular; };
    union { D3DVALUE tu; D3DVALUE dvTU; };
    union { D3DVALUE tv; D3DVALUE dvTV; };

    D3DTLVERTEX() {}
};

enum D3DPRIMITIVETYPE
{
    D3DPT_LINELIST = 2,
    D3DPT_TRIANGLELIST = 4,
    D3DPT_TRIANGLESTRIP,
    D3DPT_TRIANGLEFAN
};

enum D3DVERTEXTYPE
{
    D3DVT_VERTEX = 1,
    D3DVT_LVERTEX,
    D3DVT_TLVERTEX
};

enum D3DTRANSFORMSTATETYPE
{
    D3DTRANSFORMSTATE_WORLD = 1,
    D3DTRANSFORMSTATE_VIEW,
    D3DTRANSFORMSTATE_PROJECTION
};

enum D3DLIGHTSTATETYPE
{
    D3DLIGHTSTATE_MATERIAL = 1,
    D3DLIGHTSTATE_FOGMODE = 4,
    D3DLIGHTSTATE_FOGSTART,
    D3DLIGHTSTATE_FOGEND,
    D3DLIGHTSTATE_FOGDENSITY
};

enum D3DRENDERSTATETYPE
{
    D3DRENDERSTATE_TEXTUREHANDLE = 1,
    D3DRENDERSTATE_TEXTUREPERSPECTIVE = 4,
    D3DRENDERSTATE_ZENABLE = 7,
    D3DRENDERSTATE_FILLMODE,
    D3DRENDERSTATE_SHADEMODE,
    D3DRENDERSTATE_ZWRITEENABLE = 14,
    D3DRENDERSTATE_TEXTUREMAG = 17,
    D3DRENDERSTATE_TEXTUREMIN,
    D3DRENDERSTATE_SRCBLEND,
    D3DRENDERSTATE_DESTBLEND,
    D3DRENDERSTATE_TEXTUREMAPBLEND,
    D3DRENDERSTATE_ALPHABLENDENABLE = 27,
    D3DRENDERSTATE_FOGENABLE,
    D3DRENDERSTATE_FOGCOLOR = 34,
    D3DRENDERSTATE_COLORKEYENABLE = 41,
    D3DRENDERSTATE_ZBIAS = 47
};

enum D3DBLEND
{
    D3DBLEND_ZERO = 1,
    D3DBLEND_ONE,
    D3DBLEND_SRCCOLOR,
    D3DBLEND_INVSRCCOLOR,
    D3DBLEND_SRCALPHA,
    D3DBLEND_INVSRCALPHA
};

enum D3DFILLMODE
{
    D3DFILL_POINT = 1,
    D3DFILL_WIREFRAME,
    D3DFILL_SOLID
};

enum D3DSHADEMODE
{
    D3DSHADE_FLAT = 1,
    D3DSHADE_GOURAUD
};

enum D3DTEXTUREFILTER
{
    D3DFILTER_NEAREST = 1,
    D3DFILTER_LINEAR
};

enum D3DTEXTUREBLEND
{
    D3DTBLEND_DECAL = 1,
    D3DTBLEND_MODULATE,
    D3DTBLEND_COPY = 7
};

#define D3DCLEAR_TARGET 0x1
#define D3DCLEAR_ZBUFFER 0x2
#define D3DDP_WAIT 0x1
#define D3DDP_DONOTUPDATEEXTENTS 0x8
#define D3DENUMRET_CANCEL 0
#define D3DENUMRET_OK 1
#define D3DPAL_READONLY 0x40
#define D3DPAL_RESERVED 0x80

#endif
