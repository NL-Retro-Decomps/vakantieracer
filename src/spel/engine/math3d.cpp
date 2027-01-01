// What the 3D code calculates with. Original file: C:\libraries\dx3d\Math3d.cpp. The names are ours.
// Functions before 0x00485c90 lie between Animsys.cpp and this file, so for those the file is a guess.
#include "../dxdraw/initlib.h"
#include "math3d.h"

#define SOURCE "C:\\libraries\\dx3d\\Math3d.cpp"

// GLOBAL: SPEL 0x00508db0
int g_sineCount = 1024;

// GLOBAL: SPEL 0x00508db4
float g_sineScale = 1024.0f;

// GLOBAL: SPEL 0x00508db8
int g_sineMask = 1023;

// GLOBAL: SPEL 0x0058acd0
float* g_sines;

// GLOBAL: SPEL 0x0058acd8
D3DMATRIX g_identityMatrix;

// GLOBAL: SPEL 0x0058ad18
float* g_cosines;

// GLOBAL: SPEL 0x0058ad20
D3DMATRIX g_zeroMatrix;

// GLOBAL: SPEL 0x0058ad60
int g_isMath3dReady;

// SYNTHETIC: SPEL 0x00485b80
// $CRT_CPP_Initializer

// SYNTHETIC: SPEL 0x00485b90
// $CRT_CPP_Initializer

// SYNTHETIC: SPEL 0x00485ba0
// $CRT_CPP_Initializer

// SYNTHETIC: SPEL 0x00485bb0
// $CRT_CPP_Initializer

// FUNCTION: SPEL 0x00485bc0
int IsPowerOfTwo(int number)
{
    int count = 0;
    int bit = 1;
    for (int i = 0; i < 32; i++)
    {
        if (number & bit)
        {
            count++;
            if (count > 1)
                return 0;
        }
        bit <<= 1;
    }
    return count == 1;
}

// The number of the lowest bit that is set.
// FUNCTION: SPEL 0x00485bf0
int GetLowestBit(int number)
{
    int result = 0;
    int bit = 1;
    for (int i = 0; i < 32; i++)
    {
        if (number & bit)
            break;
        result++;
        bit <<= 1;
    }
    return result;
}

// FUNCTION: SPEL 0x00485c10
D3DMATRIX GetIdentityMatrix()
{
    D3DMATRIX result;
    for (int i = 0; i < 4; i++)
    {
        for (int j = 0; j < 4; j++)
            result(i, j) = 0.0f;
        result(i, i) = 1.0f;
    }
    return result;
}

// FUNCTION: SPEL 0x00485c60
D3DMATRIX GetZeroMatrix()
{
    D3DMATRIX result;
    for (int i = 0; i < 4; i++)
    {
        for (int j = 0; j < 4; j++)
            result(i, j) = 0.0f;
    }
    return result;
}

// Makes the tables, for a circle of this many steps.
// FUNCTION: SPEL 0x00485c90
void InitMath3d(int count)
{
    if (!IsPowerOfTwo(count))
        FatalError("nb_table_entries (%d) moet een macht zijn van 2! (256,512,1024,etc)\n", count);
    g_sineCount = count;
    g_sineMask = count - 1;
    g_sineScale = (float)count;
    g_sines = (float*)LocalAlloc(LPTR, count * sizeof(float));
    if (!g_sines)
        FatalError(" %s(%d) : error allocating cos/sin table\n", SOURCE, 111);
    g_cosines = (float*)LocalAlloc(LPTR, g_sineCount * sizeof(float));
    if (!g_cosines)
        FatalError(" %s(%d) : error allocating cos/sin table\n", SOURCE, 115);
    for (int i = 0; i < g_sineCount; i++)
    {
        g_sines[i] = (float)sin((float)i / g_sineCount * TWO_PI);
        g_cosines[i] = (float)cos((float)i / g_sineCount * TWO_PI);
    }
    g_isMath3dReady = 1;
    g_identityMatrix = GetIdentityMatrix();
    g_zeroMatrix = GetZeroMatrix();
}

// Moves a point by a matrix.
// FUNCTION: SPEL 0x00485dd0
void TransformPoint(Vector3* result, const Vector3* point, const D3DMATRIX* matrix)
{
    result->x = point->x * matrix->_11 + point->y * matrix->_21 + point->z * matrix->_31 + matrix->_41;
    result->y = point->x * matrix->_12 + point->y * matrix->_22 + point->z * matrix->_32 + matrix->_42;
    result->z = point->x * matrix->_13 + point->y * matrix->_23 + point->z * matrix->_33 + matrix->_43;
}
