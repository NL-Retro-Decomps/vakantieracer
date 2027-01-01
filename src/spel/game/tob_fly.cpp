// Objects that fly away when a car hits them. The file has no known name, so this one is ours, like the
// other names.
//
// D3DVAL is the cast to float of Direct3D. The values are floats already, but without it, or without some
// brackets that look like too many, the compiler puts the instructions in another order.
#include "../dxdraw/initlib.h"
#include "../engine/ifc_main.h"
#include "../engine/math3d.h"
#include "../engine/mesh.h"
#include "../engine/object.h"
#include "../engine/rd_main.h"
#include "../engine/timing.h"
#include "../engine/waypoint.h"
#include "plr_car.h"
#include "tob_main.h"

// Lets an object fly up when the player's car, or what hangs behind it, touches it. The message calls it
// object_flyup_check_collision, but HitObject has the same message.
// FUNCTION: SPEL 0x0043ddf0
int FlyUpObject(int object, float mass)
{
    int other = g_playerObject;
    if (mass == 0.0f)
        FatalError("(object_flyup_check_collision) massa is zero\n");

    if (TouchesPlayer(object, &other))
    {
        Vector3 speed = g_objects[other].GetVelocity();
        int turn = 125 - rand() % 250;
        int angle = (int)g_objectTypes[g_objects[other].m_type].m_angle + turn;
        if (angle > g_sineCount)
            angle -= g_sineCount;
        g_objects[object].m_sideSpeed = Cosine(angle) * speed.x - Sine(angle) * speed.z * 1.5f;
        g_objects[object].m_speed = D3DVAL(Sine(angle) * speed.x) + Cosine(angle) * speed.z * 1.5f;
        g_objects[object].m_unk0xb4 = (speed.z + speed.x) / mass;
        g_objects[object].m_gravity = 1.0f;
        g_objects[object].m_state = 1;
        return 1;
    }
    return 0;
}

// Member by member: with += MoveFlyingObject does not match.
inline void Move(Vector3& position, const Vector3& move)
{
    position.x += move.x;
    position.y += move.y;
    position.z += move.z;
}

// Moves an object that flew up, until it does not bounce any more.
// FUNCTION: SPEL 0x0043df80
int MoveFlyingObject(int object, int angle, float height)
{
    int isDown = 0;
    g_objects[object].m_sideSpeed *= 0.98f;
    g_objects[object].m_speed *= 0.98f;
    g_objects[object].m_unk0xb4 -= D3DVAL(g_objects[object].m_gravity);
    Move(g_objectTypes[g_objects[object].m_type].m_position, g_objects[object].GetVelocity());
    UpdateChunk(object);

    int chunk = g_chunkOrder[g_objects[object].m_chunk];
    float ground = g_chunks[chunk].GetHeight((g_objectTypes[g_objects[object].m_type].m_position.x),
                                             (g_objectTypes[g_objects[object].m_type].m_position.z));
    int mesh = g_objects[object].GetMesh();
    float distance = g_objectTypes[g_objects[object].m_type].m_position.y - ground;
    if (distance * distance < g_meshes[mesh].m_bounds.m_radius * g_meshes[mesh].m_bounds.m_radius)
    {
        g_objects[object].m_unk0xb4 *= -0.6f;
        g_objectTypes[g_objects[object].m_type].m_position.y = ground + 1.0f;
        if (g_objects[object].m_unk0xb4 < 2.0)
        {
            g_objectTypes[g_objects[object].m_type].m_position.y = ground + height;
            g_objects[object].m_state = 2;
            g_objectTypes[g_objects[object].m_type].m_pitch = angle;
            g_objectTypes[g_objects[object].m_type].m_roll = 0.0f;
        }
        g_objects[object].m_gravity *= 0.5f;
        isDown = 1;
    }
    g_objectTypes[g_objects[object].m_type].m_pitch += 64.0f;
    g_objectTypes[g_objects[object].m_type].m_angle += 32.0f;
    g_objectTypes[g_objects[object].m_type].m_roll += 48.0f;
    g_objectTypes[g_objects[object].m_type].UpdateMatrix();
    return isDown;
}

inline int IsHit(int object, int* other, float distance)
{
    if (distance == 0.0f)
        return TouchesPlayer(object, other);
    return IsNear(object, *other, distance);
}

// Lets an object fly away when the player's car, or what hangs behind it, hits it. Without a
// distance the two have to touch.
// FUNCTION: SPEL 0x0043e240
int HitObject(int object, float mass, float distance)
{
    int other = g_playerObject;
    if (mass == 0.0f)
        FatalError("(object_flyup_check_collision) massa is zero\n");

    int isHit = IsHit(object, &other, distance);
    if (!isHit && g_objects[other].m_unk0x40 != -1)
    {
        other = g_objects[other].m_unk0x40;
        isHit = IsHit(object, &other, distance);
    }
    if (isHit)
    {
        Vector3 speed;
        speed.x = g_objects[other].m_sideSpeed * 3.0f;
        speed.z = g_objects[other].m_speed * 3.0f;
        speed.x /= mass;
        speed.z /= mass;
        int angle = (int)g_objectTypes[g_objects[other].m_type].m_angle;
        g_objects[object].m_sideSpeed = Cosine(angle) * speed.x - Sine(angle) * speed.z;
        g_objects[object].m_speed = Cosine(angle) * speed.z + Sine(angle) * speed.x;
        g_objects[object].m_unk0xb4 = (speed.z + speed.x) * 0.25f;
        g_objects[object].m_sideSpeed *= rand() % 256 / 512.0f + 0.75f;
        g_objects[object].m_unk0xb4 *= rand() % 256 / 512.0f + 0.75f;
        g_objects[object].m_speed *= rand() % 256 / 512.0f + 0.75f;

        angle = -(int)g_objectTypes[g_objects[object].m_type].m_angle;
        g_objects[object].m_pitchSpeed = Cosine(angle) * g_objects[object].m_sideSpeed
                                         - Sine(angle) * g_objects[object].m_speed;
        g_objects[object].m_rollSpeed = Sine(angle) * g_objects[object].m_sideSpeed
                                        + Cosine(angle) * g_objects[object].m_speed;
        g_objects[object].m_gravity = -45.0f;
        g_objects[object].m_state = 1;
        return 1;
    }
    return 0;
}

inline Vector3 GetDrag(int object, float factor)
{
    return -g_objects[object].GetVelocity() * factor;
}

// Moves an object that was hit, until it lies on the road. Here m_fadeOutTime is the acceleration of
// the fall, which HitObject sets to -45.
// FUNCTION: SPEL 0x0043e540
int FlyObject(int object, int, float height)
{
    int isDown = 0;
    Vector3 drag = GetDrag(object, 0.6f);
    g_objects[object].m_sideSpeed += g_timing.GetElapsed() * drag.x;
    g_objects[object].m_speed += D3DVAL(g_timing.GetElapsed() * drag.z);
    float& upSpeed = g_objects[object].m_unk0xb4;
    upSpeed += D3DVAL(g_timing.GetElapsed() * g_objects[object].m_gravity);
    g_objectTypes[g_objects[object].m_type].m_position += g_objects[object].GetVelocity();
    UpdateChunk(object);

    int chunk = g_chunkOrder[g_objects[object].m_chunk];
    float ground = g_chunks[chunk].GetHeight((g_objectTypes[g_objects[object].m_type].m_position.x),
                                             (g_objectTypes[g_objects[object].m_type].m_position.z));
    int mesh = g_objects[object].GetMesh();
    float distance = g_objectTypes[g_objects[object].m_type].m_position.y - ground;
    if (distance * distance < g_meshes[mesh].m_bounds.m_radius * g_meshes[mesh].m_bounds.m_radius)
    {
        g_objects[object].m_unk0xb4 *= -0.7f;
        g_objects[object].m_pitchSpeed *= -1.0f;
        g_objects[object].m_rollSpeed *= -1.0f;
        g_objectTypes[g_objects[object].m_type].m_position.y = ground + height;
        if (g_objects[object].m_unk0xb4 < height)
        {
            g_objectTypes[g_objects[object].m_type].m_position.y = ground + height;
            g_objects[object].m_state = 3;
        }
        isDown = 1;
    }
    float& pitch = g_objectTypes[g_objects[object].m_type].m_pitch;
    pitch += g_timing.GetElapsed() * g_objects[object].m_rollSpeed * 80.0f;
    float& roll = g_objectTypes[g_objects[object].m_type].m_roll;
    roll -= g_timing.GetElapsed() * g_objects[object].m_pitchSpeed * 80.0f;
    g_objectTypes[g_objects[object].m_type].UpdateMatrix();
    return isDown;
}

// Lets an object that came down fall over, until it lies at the angle.
// FUNCTION: SPEL 0x0043e890
int RollObject(int object, int angle)
{
    Vector3 drag = GetDrag(object, 0.8f);
    g_objects[object].m_sideSpeed += g_timing.GetElapsed() * drag.x;
    g_objects[object].m_speed += g_timing.GetElapsed() * drag.z;
    g_objectTypes[g_objects[object].m_type].m_position.x += D3DVAL(g_objects[object].m_sideSpeed);
    g_objectTypes[g_objects[object].m_type].m_position.z += g_objects[object].m_speed;
    g_objects[object].m_pitchSpeed *= 1.15f;
    g_objects[object].m_rollSpeed *= 1.15f;
    float& pitch = g_objectTypes[g_objects[object].m_type].m_pitch;
    pitch += g_timing.GetElapsed() * g_objects[object].m_rollSpeed * 50.0f;
    float& roll = g_objectTypes[g_objects[object].m_type].m_roll;
    roll -= g_timing.GetElapsed() * g_objects[object].m_pitchSpeed * 50.0f;
    g_objectTypes[g_objects[object].m_type].UpdateMatrix();

    if (g_objectTypes[g_objects[object].m_type].m_pitch > angle || g_objectTypes[g_objects[object].m_type].m_roll > angle
        || g_objectTypes[g_objects[object].m_type].m_pitch < -angle
        || g_objectTypes[g_objects[object].m_type].m_roll < -angle)
    {
        if (g_objectTypes[g_objects[object].m_type].m_pitch > angle)
        {
            g_objectTypes[g_objects[object].m_type].m_pitch = angle;
            g_objectTypes[g_objects[object].m_type].m_roll = 0.0f;
        }
        if (g_objectTypes[g_objects[object].m_type].m_pitch < -angle)
        {
            g_objectTypes[g_objects[object].m_type].m_pitch = -angle;
            g_objectTypes[g_objects[object].m_type].m_roll = 0.0f;
        }
        if (g_objectTypes[g_objects[object].m_type].m_roll > angle)
        {
            g_objectTypes[g_objects[object].m_type].m_pitch = 0.0f;
            g_objectTypes[g_objects[object].m_type].m_roll = angle;
        }
        if (g_objectTypes[g_objects[object].m_type].m_roll < -angle)
        {
            g_objectTypes[g_objects[object].m_type].m_pitch = 0.0f;
            g_objectTypes[g_objects[object].m_type].m_roll = -angle;
        }
        g_objects[object].m_state = 2;
        return 1;
    }
    return 0;
}

// SYNTHETIC: SPEL 0x0043ec30
// $CRT_CPP_Initializer
