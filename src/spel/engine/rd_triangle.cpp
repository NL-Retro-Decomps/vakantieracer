// A triangle of the road. The code lies between Rd_main.cpp and Bbox.cpp, and the program has no file name for
// it. That it is a file of its own is a guess. The names are ours.
#include "triangle.h"

#include <string.h>
#include <string> // the original has its start-up function here (0x0047ced0)

// FUNCTION: SPEL 0x0047ce60
Triangle::Triangle()
{
    memset(m_vertices, 0, sizeof(m_vertices));
    memset(&m_normal, 0, sizeof(m_normal));
    m_distance = 0.0f;
}

// The original has one function for all empty destructors, 0x004b80b0, and that one has another name here.
Triangle::~Triangle()
{
}

// FUNCTION: SPEL 0x0047ce80
void Triangle::SetVertex(int index, D3DLVERTEX* vertex)
{
    if (vertex)
        m_vertices[index] = *vertex;
}

// FUNCTION: SPEL 0x0047cea0
void Triangle::SetNormal(Vector3* normal)
{
    if (normal)
        m_normal = *normal;
}

// FUNCTION: SPEL 0x0047cec0
void Triangle::SetDistance(float distance)
{
    m_distance = distance;
}

// SYNTHETIC: SPEL 0x0047ced0
// $CRT_CPP_Initializer
