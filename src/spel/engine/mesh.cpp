// The meshes. Original file: C:\libraries\dx3d\Mesh.cpp. The names are ours, except T_ARRAY.
//
// FatalError gets the path and the line of the original source, so they are written out here.
#define ARRAY_CHECKS

#include "mesh.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "../dxdraw/initlib.h"
#include "d3dev.h"
#include "math3d.h"

#define SOURCE "C:\\libraries\\dx3d\\Mesh.cpp"

FILE* OpenFileForReading(const char* name); // 0x004935d0
void CloseFile(FILE* file);                 // 0x00493740

// A triangle that is sorted by its depth.
struct SortedTriangle
{
    int m_vertices[3];
    float m_depth; // of the third corner
};

// The triangles of the files.
#pragma pack(push, 1)
struct MeshTriangle
{
    WORD m_vertices[3];
    char m_unk0x06[3];
};

struct MeshFileVertex
{
    MeshVertex m_vertex;
    char m_unk0x20;
};
#pragma pack(pop)

// With -1 the farthest triangle is drawn last.
// GLOBAL: SPEL 0x0050920c
int g_sortDirection = 1;

// GLOBAL: SPEL 0x0058af28
// g_meshArray
T_ARRAY<Mesh> g_meshArray("c_mesh", "_d3d_mesh_ptr");

// With 1 the program calculates the corners on the screen, and not Direct3D.
// GLOBAL: SPEL 0x0058af70
int g_isTransformedHere = 0;

// With 1 DrawMesh takes the corners out of the main texture again. Nothing sets it.
// GLOBAL: SPEL 0x0058af74
int g_isMovedBackAfterDraw = 0;

// FUNCTION: SPEL 0x004890a0
void AllocateMeshes(int count)
{
    g_meshArray.Allocate(count);
}

// FUNCTION: SPEL 0x004890b0
int NewMesh()
{
    return g_meshArray.New();
}

// FUNCTION: SPEL 0x00489150
int LoadMesh(int vertexType, const char* name)
{
    int mesh = NewMesh();
    g_meshArray.GetData(mesh, SOURCE, 64).SetType(vertexType);
    g_meshArray.GetData(mesh, SOURCE, 65).Load(name);
    return mesh;
}

// FUNCTION: SPEL 0x004892a0
int CopyMesh(int source)
{
    int mesh = NewMesh();
    int vertexType = g_meshArray.GetData(source, SOURCE, 74).m_vertexType;
    g_meshArray.GetData(mesh, SOURCE, 74).SetType(vertexType);
    g_meshArray.GetData(mesh, SOURCE, 75).Copy(source);
    g_meshArray.GetData(mesh, SOURCE, 76).m_name = "copy mesh";
    return mesh;
}

// FUNCTION: SPEL 0x00489540
int CreateMesh(D3DLVERTEX* vertices, int vertexCount, WORD* indices, int indexCount)
{
    int mesh = NewMesh();
    g_meshArray.GetData(mesh, SOURCE, 125).SetType(MESH_LVERTEX);
    g_meshArray.GetData(mesh, SOURCE, 126).Allocate(vertexCount, indexCount);
    int i;
    for (i = 0; i < vertexCount; i++)
        g_meshArray.GetData(mesh, SOURCE, 130).SetVertex(i, vertices[i]);
    for (i = 0; i < indexCount; i++)
        g_meshArray.GetData(mesh, SOURCE, 133).SetIndex(i, indices[i]);
    g_meshArray.GetData(mesh, SOURCE, 135).SetBounds();
    g_meshArray.GetData(mesh, SOURCE, 136).m_name = "static mesh";
    return mesh;
}

// FUNCTION: SPEL 0x00489ac0
void DrawMesh(int mesh, int texture)
{
    if (!g_textures.GetData(texture, SOURCE, 207).m_isInMainTexture)
    {
        g_materials.GetData(g_defaultMaterial, SOURCE, 208)->SetTexture(texture);
        g_d3dDevice.SetTexture(texture);
    }
    else if (g_meshArray.GetData(mesh, SOURCE, 211).m_texture != texture)
    {
        g_meshArray.GetData(mesh, SOURCE, 212).MoveToMainTexture(texture);
        g_meshArray.GetData(mesh, SOURCE, 213).m_texture = texture;
    }

    if (g_isTransformedHere)
        g_meshArray.GetData(mesh, SOURCE, 219).DrawTransformed();
    else
        g_meshArray.GetData(mesh, SOURCE, 221).Draw();

    if (g_isMovedBackAfterDraw)
    {
        if (g_textures.GetData(texture, SOURCE, 225).m_isInMainTexture)
        {
            g_meshArray.GetData(mesh, SOURCE, 226).MoveFromMainTexture(texture);
            g_meshArray.GetData(mesh, SOURCE, 227).m_texture = -1;
        }
    }
}

// FUNCTION: SPEL 0x00489eb0
void DrawMesh(int mesh)
{
    if (g_isTransformedHere)
        g_meshArray.GetData(mesh, SOURCE, 238).DrawTransformed();
    else
        g_meshArray.GetData(mesh, SOURCE, 240).Draw();
}

// FUNCTION: SPEL 0x0048a000
Mesh::Mesh()
{
    m_vertexType = 0;
    m_allocated = 0;
    m_fillMode = 0;
    m_normalVertices = 0;
    m_normalVertexCount = 0;
    m_vertices = 0;
    m_vertexCount = 0;
    m_screenVertices = 0;
    m_screenVertexCount = 0;
    m_indices = 0;
    m_indexCount = 0;
    m_screenIndices = 0;
    m_screenIndexCount = 0;
    m_texture = -1;
}

// FUNCTION: SPEL 0x0048a0a0
Mesh::~Mesh()
{
    FreeVertices();
    FreeIndices();
}

// FUNCTION: SPEL 0x0048a110
void Mesh::Allocate(int vertexCount, int indexCount)
{
    if (!m_vertexType)
        FatalError(" %s(%d) : error unknown mesh type init\n", SOURCE, 288);
    AllocateVertices(vertexCount);
    AllocateIndices(indexCount);
}

// FUNCTION: SPEL 0x0048a150
void Mesh::Free()
{
    FreeVertices();
    FreeIndices();
}

// The message has the old count, also in the original.
// FUNCTION: SPEL 0x0048a170
int Mesh::AllocateVertices(int count)
{
    if (count <= 0)
        FatalError(" %s(%d) : trying to allocate negative or zero vertices %d\n", SOURCE, 308, m_normalVertexCount);
    FreeVertices();
    switch (m_vertexType)
    {
    case MESH_LVERTEX:
        m_vertices = new D3DLVERTEX[count];
        m_vertexCount = count;
        m_allocated = MESH_LVERTEX;
        break;
    case MESH_VERTEX:
        m_normalVertices = new D3DVERTEX[count];
        m_normalVertexCount = count;
        m_allocated = MESH_VERTEX;
        break;
    }
    m_screenVertices = new D3DTLVERTEX[count];
    m_isOnScreen = new BYTE[count];
    m_unk0x94 = new BYTE[count];
    m_screenVertexCount = count;
    return 0;
}

// FUNCTION: SPEL 0x0048a250
int Mesh::AllocateIndices(int count)
{
    FreeIndices();
    m_indices = new short[count];
    m_indexCount = count;
    m_screenIndices = new short[count];
    m_screenIndexCount = count;
    return 0;
}

// The two arrays with a byte for each corner are not freed, also not in the original.
// FUNCTION: SPEL 0x0048a290
void Mesh::FreeVertices()
{
    switch (m_allocated)
    {
    case MESH_LVERTEX:
        if (m_vertexCount)
        {
            delete[] m_vertices;
            m_vertexCount = 0;
            m_vertices = 0;
        }
        break;
    case MESH_VERTEX:
        if (m_normalVertexCount)
        {
            delete[] m_normalVertices;
            m_normalVertexCount = 0;
            m_normalVertices = 0;
        }
        break;
    }
    if (m_screenVertexCount)
    {
        delete[] m_screenVertices;
        m_screenVertexCount = 0;
        m_screenVertices = 0;
    }
    m_allocated = 0;
}

// FUNCTION: SPEL 0x0048a310
void Mesh::FreeIndices()
{
    if (m_indexCount)
    {
        delete[] m_indices;
        m_indexCount = 0;
        m_indices = 0;
        delete[] m_screenIndices;
        m_screenIndexCount = 0;
        m_screenIndices = 0;
    }
}

// FUNCTION: SPEL 0x0048a360
void Mesh::Copy(int source)
{
    int vertexCount = 0;
    Free();
    int indexCount = g_meshArray.GetData(source, SOURCE, 406).m_indexCount;
    switch (g_meshArray.GetData(source, SOURCE, 408).m_vertexType)
    {
    case MESH_VERTEX:
        vertexCount = g_meshArray.GetData(source, SOURCE, 410).m_normalVertexCount;
        break;
    case MESH_LVERTEX:
        vertexCount = g_meshArray.GetData(source, SOURCE, 413).m_vertexCount;
        break;
    default:
        FatalError(" %s(%d) : corrupt mesh type, during copy : filename[%s] mesh number [%d]\n", SOURCE, 416,
                   g_meshArray.GetData(source, SOURCE, 416).m_name.GetText(), source);
        break;
    }
    Allocate(vertexCount, indexCount);
    int i;
    for (i = 0; i < vertexCount; i++)
    {
        if (g_meshArray.GetData(source, SOURCE, 423).m_vertexType == MESH_VERTEX)
            SetVertex(i, g_meshArray.GetData(source, SOURCE, 424).GetNormalVertex(i));
        else
            SetVertex(i, g_meshArray.GetData(source, SOURCE, 426).GetVertex(i));
    }
    for (i = 0; i < indexCount; i++)
        SetIndex(i, g_meshArray.GetData(source, SOURCE, 432).GetIndex(i));
    SetBounds();
}

// FUNCTION: SPEL 0x0048aa10
int CompareTriangles(const void* first, const void* second)
{
    const SortedTriangle* a = (const SortedTriangle*)first;
    const SortedTriangle* b = (const SortedTriangle*)second;
    if (a->m_depth < b->m_depth)
        return g_sortDirection;
    // The original multiplies here; a test for the same depth gives other code.
    return -((a->m_depth != b->m_depth) * g_sortDirection);
}

// These three return a copy, as in the original.
inline D3DMATRIX GetProjection()
{
    return g_d3dDevice.m_projection;
}

inline D3DMATRIX GetView()
{
    return g_d3dDevice.m_view;
}

inline D3DMATRIX GetWorld()
{
    return g_d3dDevice.m_world;
}

// The second one is applied first.
inline D3DMATRIX Multiply(const D3DMATRIX& a, const D3DMATRIX& b)
{
    D3DMATRIX result = g_zeroMatrix;
    for (int i = 0; i < 4; i++)
        for (int j = 0; j < 4; j++)
            for (int k = 0; k < 4; k++)
                result(i, j) += a(k, j) * b(i, k);
    return result;
}

// A corner with its w, for the product with a matrix.
struct Vector4
{
    Vector4()
    {
        x = 0.0f;
        y = 0.0f;
        z = 0.0f;
        w = 1.0f;
    }

    float& operator[](int index) { return (&x)[index]; }
    float operator[](int index) const { return (&x)[index]; }

    float x, y, z, w;
};

// The code of the original has this test in two forms, so the one of the y is written out in Transform.
inline int IsOutside(float place, int size)
{
    return place < 0.0 || place > size;
}

inline Vector4 Multiply(const D3DMATRIX& matrix, const Vector4& vector)
{
    Vector4 result;
    for (int i = 0; i < 4; i++)
    {
        float sum = 0.0f;
        for (int j = 0; j < 4; j++)
            sum += matrix(j, i) * vector[j];
        result[i] = sum;
    }
    return result;
}

// Calculates the corners on the screen, and the triangles that have at least one of them there. Without
// a Z buffer the triangles are sorted by their depth.
// FUNCTION: SPEL 0x0048aa60
void Mesh::Transform()
{
    float halfWidth = g_screenWidth / 2;
    float halfHeight = g_screenHeight / 2;
    D3DMATRIX matrix = Multiply(GetView(), GetWorld());
    matrix = Multiply(GetProjection(), matrix);
    memset(m_isOnScreen, 0, m_screenVertexCount);
    memset(m_unk0x94, 0, m_screenVertexCount);
    int i;
    for (i = 0; i < m_screenVertexCount; i++)
    {
        BYTE isOnScreen = 1;
        Vector4 corner;
        if (m_vertexType == MESH_LVERTEX)
        {
            corner.x = m_vertices[i].x;
            corner.y = m_vertices[i].y;
            corner.z = m_vertices[i].z;
            corner.w = 1.0f;
        }
        else
        {
            corner.x = m_normalVertices[i].x;
            corner.y = m_normalVertices[i].y;
            corner.z = m_normalVertices[i].z;
            corner.w = 1.0f;
        }
        corner = Multiply(matrix, corner);
        float scale = halfWidth / corner.w;
        m_screenVertices[i].sx = corner.x * scale + halfWidth;
        if (IsOutside(m_screenVertices[i].sx, g_screenWidth))
            isOnScreen = 0;
        m_screenVertices[i].sy = corner.y * scale + halfHeight;
        float y = m_screenVertices[i].sy;
        m_screenVertices[i].sz = corner.z;
        if (y < 0.0 || y > g_screenHeight)
            isOnScreen = 0;
        if (corner.w < 1.0)
        {
            isOnScreen = 0;
            if (corner.w >= 0.0)
                corner.w = 1.0f;
            if (corner.w >= -1.0 && corner.w < 0.0)
                corner.w = -1.0f;
        }
        m_screenVertices[i].rhw = scale;
        if (m_vertexType == MESH_LVERTEX)
        {
            m_screenVertices[i].color = m_vertices[i].color;
            m_screenVertices[i].specular = m_vertices[i].specular;
            m_screenVertices[i].tu = m_vertices[i].tu;
            m_screenVertices[i].tv = m_vertices[i].tv;
        }
        else
        {
            m_screenVertices[i].color = 0xffffff;
            m_screenVertices[i].specular = 0xff000000;
            m_screenVertices[i].tu = m_normalVertices[i].tu;
            m_screenVertices[i].tv = m_normalVertices[i].tv;
        }
        m_isOnScreen[i] = isOnScreen;
    }

    // The message lacks its file and line, also in the original.
    int triangleCount = m_indexCount / 3;
    if (triangleCount * 3 != m_indexCount)
        FatalError(" %s(%d) : illegal index count\n");

    if (g_d3dDevice.m_isZBufferOn)
    {
        int count = 0;
        for (i = 0; i < triangleCount; i++)
        {
            int a = m_indices[i * 3];
            int b = m_indices[i * 3 + 1];
            int c = m_indices[i * 3 + 2];
            if (m_isOnScreen[a] + m_isOnScreen[b] + m_isOnScreen[c])
            {
                m_screenIndices[count++] = a;
                m_screenIndices[count++] = b;
                m_screenIndices[count++] = c;
            }
        }
        m_screenIndexCount = count;
    }
    else
    {
        int count = 0;
        SortedTriangle* triangles = new SortedTriangle[triangleCount];
        for (i = 0; i < triangleCount; i++)
        {
            int a = m_indices[i * 3];
            int b = m_indices[i * 3 + 1];
            int c = m_indices[i * 3 + 2];
            if (m_isOnScreen[a] + m_isOnScreen[b] + m_isOnScreen[c])
            {
                triangles[count].m_vertices[0] = a;
                triangles[count].m_vertices[1] = b;
                triangles[count].m_vertices[2] = c;
                triangles[count].m_depth = m_screenVertices[c].sz;
                count++;
            }
        }
        qsort(triangles, count, sizeof(SortedTriangle), CompareTriangles);
        int indexCount = 0;
        for (i = 0; i < count; i++)
        {
            m_screenIndices[indexCount++] = triangles[i].m_vertices[0];
            m_screenIndices[indexCount++] = triangles[i].m_vertices[1];
            m_screenIndices[indexCount++] = triangles[i].m_vertices[2];
        }
        m_screenIndexCount = indexCount;
        delete[] triangles;
    }
}

// The corners get their place in the texture that holds the small pictures.
// FUNCTION: SPEL 0x0048b030
void Mesh::MoveToMainTexture(int texture)
{
    int i;
    if (m_vertexType == MESH_LVERTEX)
    {
        for (i = 0; i < m_vertexCount; i++)
        {
            m_vertices[i].tu = (fabs(m_vertices[i].tu) * g_mainTexturePartWidth) +
                               g_textures.GetData(texture, SOURCE, 624).m_left;
            m_vertices[i].tv = (fabs(m_vertices[i].tv) * g_mainTexturePartHeight) +
                               g_textures.GetData(texture, SOURCE, 625).m_top;
        }
    }
    else
    {
        for (i = 0; i < m_normalVertexCount; i++)
        {
            m_normalVertices[i].tu = (fabs(m_normalVertices[i].tu) * g_mainTexturePartWidth) +
                                     g_textures.GetData(texture, SOURCE, 629).m_left;
            m_normalVertices[i].tv = (fabs(m_normalVertices[i].tv) * g_mainTexturePartHeight) +
                                     g_textures.GetData(texture, SOURCE, 630).m_top;
        }
    }
}

// The parentheses around m_left and m_top give the order of the original.
// FUNCTION: SPEL 0x0048b350
void Mesh::MoveFromMainTexture(int texture)
{
    int i;
    if (m_vertexType == MESH_LVERTEX)
    {
        for (i = 0; i < m_vertexCount; i++)
        {
            m_vertices[i].tu -= (g_textures.GetData(texture, SOURCE, 639).m_left);
            m_vertices[i].tv -= (g_textures.GetData(texture, SOURCE, 640).m_top);
            m_vertices[i].tu = fabs(m_vertices[i].tu) / g_mainTexturePartWidth;
            m_vertices[i].tv = fabs(m_vertices[i].tv) / g_mainTexturePartHeight;
        }
    }
    else
    {
        for (i = 0; i < m_normalVertexCount; i++)
        {
            m_normalVertices[i].tu -= (g_textures.GetData(texture, SOURCE, 646).m_left);
            m_normalVertices[i].tv -= (g_textures.GetData(texture, SOURCE, 647).m_top);
            m_normalVertices[i].tu = fabs(m_normalVertices[i].tu) / g_mainTexturePartWidth;
            m_normalVertices[i].tv = fabs(m_normalVertices[i].tv) / g_mainTexturePartHeight;
        }
    }
}

// FUNCTION: SPEL 0x0048b6a0
void Mesh::Draw()
{
    int fillMode = g_d3dDevice.m_fillMode;
    int isChanged = 0;
    switch (m_fillMode)
    {
    case 2:
        if (fillMode != D3DFILL_POINT)
        {
            g_d3dDevice.SetFillMode(D3DFILL_POINT);
            isChanged = 1;
        }
        break;
    case 1:
        if (fillMode != D3DFILL_WIREFRAME)
        {
            g_d3dDevice.SetFillMode(D3DFILL_WIREFRAME);
            isChanged = 1;
        }
        break;
    }

    int error;
    switch (m_vertexType)
    {
    case MESH_VERTEX:
        error = g_d3dDevice.m_device->DrawIndexedPrimitive(D3DPT_TRIANGLELIST, D3DVT_VERTEX, m_normalVertices,
                                                           m_normalVertexCount, (WORD*)m_indices, m_indexCount,
                                                           D3DDP_DONOTUPDATEEXTENTS);
        if (error)
            FatalError(" %s(%d) : D3DError DrawPrimitive (mesh:%s): %s\n", SOURCE, 693, m_name.GetText(),
                       GetDirect3DError(error));
        break;
    case MESH_LVERTEX:
        error = g_d3dDevice.m_device->DrawIndexedPrimitive(D3DPT_TRIANGLELIST, D3DVT_LVERTEX, m_vertices,
                                                           m_vertexCount, (WORD*)m_indices, m_indexCount,
                                                           D3DDP_DONOTUPDATEEXTENTS);
        if (error)
            FatalError(" %s(%d) : D3DError DrawPrimitive (mesh:%s): %s\n", SOURCE, 705, m_name.GetText(),
                       GetDirect3DError(error));
        break;
    }
    if (isChanged)
        g_d3dDevice.SetFillMode(fillMode);
}

// FUNCTION: SPEL 0x0048b8f0
void Mesh::DrawTransformed()
{
    Transform();
    int fillMode = g_d3dDevice.m_fillMode;
    int isChanged = 0;
    switch (m_fillMode)
    {
    case 2:
        if (fillMode != D3DFILL_POINT)
        {
            g_d3dDevice.SetFillMode(D3DFILL_POINT);
            isChanged = 1;
        }
        break;
    case 1:
        if (fillMode != D3DFILL_WIREFRAME)
        {
            g_d3dDevice.SetFillMode(D3DFILL_WIREFRAME);
            isChanged = 1;
        }
        break;
    }

    if (m_screenIndexCount)
    {
        switch (m_vertexType)
        {
        case MESH_VERTEX:
        case MESH_LVERTEX:
            int error = g_d3dDevice.m_device->DrawIndexedPrimitive(D3DPT_TRIANGLELIST, D3DVT_TLVERTEX, m_screenVertices,
                                                                   m_screenVertexCount, (WORD*)m_screenIndices,
                                                                   m_screenIndexCount, D3DDP_DONOTUPDATEEXTENTS);
            if (error)
                FatalError(" %s(%d) : D3DError DrawPrimitive : %s\n", SOURCE, 761, GetDirect3DError(error));
            break;
        }
    }
    if (isChanged)
        g_d3dDevice.SetFillMode(fillMode);
}

// FUNCTION: SPEL 0x0048bac0
int Mesh::Load(const char* name)
{
    m_name = name;
    Log("**** LOADING MESH ****\n");
    Log("mesh      : [%s]\n", name);
    FILE* file = OpenFileForReading(name);
    if (!file)
        FatalError("%s(%d) : Unable to load object, can't open file %s", SOURCE, 792, name);

    // The oldest files have no version: they start with the number of corners.
    int version;
    int vertexCount;
    int triangleCount;
    fread(&version, 1, 4, file);
    if (version >= 0)
    {
        vertexCount = version;
        version = 0;
    }
    else
        fread(&vertexCount, 1, 4, file);
    fread(&triangleCount, 1, 4, file);
    Allocate(vertexCount, triangleCount * 3);
    Log("vertices  : %d\n", vertexCount);
    Log("triangles : %d\n", triangleCount);

    Log("load vertex data {\n");
    int i;
    for (i = 0; i < vertexCount; i++)
    {
        switch (version)
        {
        case 0:
        {
            MeshFileVertex vertex;
            fread(&vertex, 1, sizeof(vertex), file);
            SetVertex(i, vertex.m_vertex);
            break;
        }
        case -1:
        {
            ColorMeshVertex vertex;
            fread(&vertex, 1, sizeof(vertex), file);
            SetVertex(i, vertex);
            break;
        }
        default:
            FatalError(" %s(%d) : unsupported version number (%d) in <%s>\n", SOURCE, 834, version, name);
            break;
        }
        if (ferror(file))
            FatalError(" %s(%d) : error reading <%s>\n", SOURCE, 839, name);
    }
    Log("}\n");

    Log("loading triangle data {\n");
    for (i = 0; i < triangleCount; i++)
    {
        MeshTriangle triangle;
        fread(&triangle, 1, sizeof(triangle), file);
        m_indices[i * 3] = triangle.m_vertices[0];
        m_indices[i * 3 + 1] = triangle.m_vertices[1];
        m_indices[i * 3 + 2] = triangle.m_vertices[2];
        if (ferror(file))
            FatalError(" %s(%d) : error reading <%s>\n", SOURCE, 854, name);
    }
    Log("}\n");
    SetBounds();
    CloseFile(file);
    return 0;
}

// FUNCTION: SPEL 0x0048c030
void Mesh::SetBounds()
{
    if (!m_vertexType)
        FatalError(" %s(%d) : error unknown mesh type init\n", SOURCE, 872);
    switch (m_vertexType)
    {
    case MESH_LVERTEX:
        m_bounds.Set((D3DVERTEX*)m_vertices, m_vertexCount);
        break;
    case MESH_VERTEX:
        m_bounds.Set(m_normalVertices, m_normalVertexCount);
        break;
    }
}

// FUNCTION: SPEL 0x0048c090
Bounds::Bounds()
{
    m_isSet = 0;
}

// The original has one function for all empty destructors, 0x004b80b0, and that one has another name here.
Bounds::~Bounds()
{
}

// FUNCTION: SPEL 0x0048c0a0
void Bounds::Set(const D3DVERTEX* vertices, int count)
{
    float minX = vertices[0].x;
    float maxX = vertices[0].x;
    float minY = vertices[0].y;
    float maxY = vertices[0].y;
    float minZ = vertices[0].z;
    float maxZ = vertices[0].z;
    for (int i = 0; i < count; i++)
    {
        if (minX > vertices[i].x)
            minX = vertices[i].x;
        if (minY > vertices[i].y)
            minY = vertices[i].y;
        if (minZ > vertices[i].z)
            minZ = vertices[i].z;
        if (maxX < vertices[i].x)
            maxX = vertices[i].x;
        if (maxY < vertices[i].y)
            maxY = vertices[i].y;
        if (maxZ < vertices[i].z)
            maxZ = vertices[i].z;
    }
    m_corners[0].x = minX;
    m_corners[0].y = minY;
    m_corners[0].z = minZ;
    m_corners[1].x = maxX;
    m_corners[1].y = minY;
    m_corners[1].z = minZ;
    m_corners[2].x = maxX;
    m_corners[2].y = maxY;
    m_corners[2].z = minZ;
    m_corners[3].x = minX;
    m_corners[3].y = maxY;
    m_corners[3].z = minZ;
    m_corners[4].x = minX;
    m_corners[4].y = minY;
    m_corners[4].z = maxZ;
    m_corners[5].x = maxX;
    m_corners[5].y = minY;
    m_corners[5].z = maxZ;
    m_corners[6].x = maxX;
    m_corners[6].y = maxY;
    m_corners[6].z = maxZ;
    m_corners[7].x = minX;
    m_corners[7].y = maxY;
    m_corners[7].z = maxZ;
    float halfWidth = (maxX - minX) * 0.5f;
    float halfDepth = (maxZ - minZ) * 0.5f;
    m_radius = (float)sqrt((halfWidth * halfWidth) + (halfDepth * halfDepth));
    m_isSet = 1;
}

// TEMPLATE: SPEL 0x00483500
// T_ARRAY<Mesh>::GetData

// TEMPLATE: SPEL 0x0048c210
// T_ARRAY<Mesh>::Allocate
