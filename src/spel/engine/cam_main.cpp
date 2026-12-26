// The camera. Original file: RED\Engine\prog\cam_main.cpp.
// The class and its member names are ours.

struct Vector3
{
    float x, y, z;
};

// GLOBAL: SPEL 0x00569760
Vector3 g_unk0x569760;

class Camera
{
public:
    void ClearUnk0xb8();

    char m_unk0x00[0x74];
    int m_unk0x74; // set to 1 together with the two members below, by 0x47f290
    char m_unk0x78[0xb8 - 0x78];
    int m_unk0xb8;
    Vector3 m_unk0xbc;
};

// FUNCTION: SPEL 0x0047f360
void Camera::ClearUnk0xb8()
{
    m_unk0x74 = 0;
    m_unk0xb8 = -1;
    m_unk0xbc = g_unk0x569760;
}
