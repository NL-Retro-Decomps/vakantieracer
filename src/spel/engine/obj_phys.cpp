// Collisions of objects. Original file: RED\Engine\prog\obj_phys.CPP. The names are ours.
#include "../dxdraw/initlib.h"
#include "collision.h"
#include "math3d.h"
#include "object.h"

#define SOURCE "D:\\Work\\RED\\Engine\\prog\\obj_phys.CPP"

// GLOBAL: SPEL 0x00565b30
Collision g_collision;

// GLOBAL: SPEL 0x00565b58
float g_hitForce = 0.0f;

// The operators of the vectors in CollideWithRail call the constructor of a vector, as in the original,
// because of these functions: the compiler stops copying functions into a caller after so many of them.
inline float GetInverseMass(int object)
{
    return g_objects[object].m_inverseMass;
}

inline float GetInverseInertia(int object)
{
    return g_objects[object].m_inverseInertia;
}

inline float GetRestitution(int object)
{
    return g_objects[object].m_restitution;
}

inline void AddTurnSpeed(int object, float speed)
{
    g_objects[object].m_turnSpeed += speed;
}

inline void AddPitchSpeed(int object, float speed)
{
    g_objects[object].m_pitchSpeed += speed;
}

inline void SubtractRollSpeed(int object, float speed)
{
    g_objects[object].m_rollSpeed -= speed;
}

inline void SetUpSpeed(int object, float value)
{
    g_objects[object].m_upSpeed = value;
}

// Turns a vector about the vertical axis. It leaves the height of the result unset.
// FUNCTION: SPEL 0x0047a650
Vector3 TurnVector(Vector3 vector, int angle)
{
    float sine = Sine(angle);
    float cosine = Cosine(angle);
    Vector3 result;
    result.x = vector.x * cosine - vector.z * sine;
    result.z = (vector.z * cosine) + vector.x * sine;
    return result;
}

// The same for an angle with a known sine and cosine. That it is a function is a guess.
inline Vector3 TurnVectorBy(Vector3 vector, float a, float b)
{
    float sine = a;
    float cosine = b;
    Vector3 result;
    result.x = vector.x * cosine - vector.z * sine;
    result.z = vector.z * cosine + vector.x * sine;
    return result;
}

// DotProduct of d3dtypes.h adds the parts in another order here. That it is a function is a guess.
inline float GetDotProduct(const Vector3& a, const Vector3& b)
{
    float sum = a.x * b.x + a.y * b.y;
    return sum + a.z * b.z;
}

// Pushes two objects that hit each other apart. The push also turns and tilts them. The locals that are declared
// before their value is known, the brackets and D3DVAL give the order of the original.
// FUNCTION: SPEL 0x0047a6c0
void CollideWithObject(Collision* collision)
{
    int object;
    int other;
    int type;
    int otherType;
    int angle;
    int otherAngle;
    Vector3 normal;
    float* sine;
    float* cosine;
    Vector3 place;
    Vector3 velocity;
    Vector3 otherVelocity;
    Vector3 difference;
    Vector3 otherPlace;
    Vector3 arm;
    Vector3 otherArm;
    Vector3 otherNormal;
    float lever;
    float otherLever;
    Vector3 relative;
    float restitution;
    float impulse;
    float mass;
    Vector3 push;
    Vector3 otherPush;
    float turn;
    float otherTurn;
    Vector3 change;
    Vector3 otherChange;
    object = collision->m_object;
    other = collision->m_other;
    type = g_objects[object].m_type;
    otherType = g_objects[other].m_type;
    angle = g_objectTypes[type].m_angle;
    otherAngle = g_objectTypes[otherType].m_angle;
    normal = TurnVectorBy(collision->m_normal, Sine(angle), Cosine(angle));
    sine = &g_sines[angle & g_sineMask];
    cosine = &g_cosines[angle & g_sineMask];
    place = collision->m_place * 0.1f;
    place = TurnVectorBy(place, *sine, *cosine);
    velocity = g_objects[object].GetVelocity();
    velocity = TurnVectorBy(velocity, *sine, *cosine);
    otherVelocity = g_objects[other].GetVelocity();
    otherVelocity = TurnVectorBy(otherVelocity, Sine(otherAngle), Cosine(otherAngle));
    difference = (g_objectTypes[g_objects[object].m_type].m_position -
                  g_objectTypes[g_objects[other].m_type].m_position) * 0.1f;
    otherPlace = place + difference;
    arm.x = -place.z;
    arm.y = 0.0f;
    arm.z = place.x;
    velocity = arm * (g_objects[object].m_turnSpeed) + velocity;
    otherArm.x = -otherPlace.z;
    otherArm.y = 0.0f;
    otherArm.z = otherPlace.x;
    otherVelocity = otherArm * (g_objects[other].m_turnSpeed) + otherVelocity;
    lever = DotProduct(arm, normal);
    otherLever = DotProduct(otherArm, normal);
    relative = velocity - otherVelocity;
    restitution = ((GetRestitution(other)) + GetRestitution(object)) * 0.5f;
    impulse = -((1.0f + restitution) * GetDotProduct(normal, relative));
    mass = GetInverseMass(other) + GetInverseMass(object);
    if (mass != 0.0f)
        impulse /= mass;
    g_hitForce = impulse;
    push = normal * (GetInverseMass(object) * impulse);
    otherPush = normal * (GetInverseMass(other) * impulse);
    turn = GetInverseInertia(object) * impulse * lever * 0.34f;
    otherTurn = GetInverseInertia(other) * impulse * otherLever * 0.34f;
    if (turn > 6.0f)
        turn = 6.0f;
    else if (turn < -6.0f)
        turn = -6.0f;
    if (otherTurn > 6.0f)
        otherTurn = 6.0f;
    else if (otherTurn < -6.0f)
        otherTurn = -6.0f;
    change = TurnVector(push, -angle);
    otherChange = TurnVectorBy(otherPush, Sine(-otherAngle), Cosine(-otherAngle));
    g_objects[object].GetVelocity() += change;
    g_objects[other].GetVelocity() -= otherChange;
    AddTurnSpeed(object, turn);
    AddTurnSpeed(other, -otherTurn);
    AddPitchSpeed(object, GetInverseMass(object) * collision->m_normal.z * impulse * 16.0f);
    SubtractRollSpeed(object, D3DVAL(GetInverseMass(object) * (collision->m_normal.x) * impulse * 16.0f));
    otherNormal = TurnVector(normal, -otherAngle);
    g_objects[other].m_pitchSpeed += -((GetInverseMass(other) * otherNormal.z * impulse) * 16.0f);
    g_objects[other].m_rollSpeed += GetInverseMass(other) * otherNormal.x * impulse * 16.0f;
    SetUpSpeed(object, GetInverseMass(other) * impulse * 1.5f);
    SetUpSpeed(other, GetInverseMass(other) * impulse * 1.5f);
}

// Pushes the object off the rail when it moves towards it.
// FUNCTION: SPEL 0x0047af10
void CollideWithRail(Collision* collision)
{
    int object = collision->m_object;
    Vector3 normal = collision->m_normal;
    Vector3 place = collision->m_place * 0.1f;
    Vector3 arm;
    arm.x = -place.z;
    arm.y = 0.0f;
    arm.z = place.x;
    // The parentheses give the order of the original.
    Vector3 velocity = arm * (g_objects[object].m_turnSpeed) + g_objects[object].GetVelocity();
    velocity.y = 0.0f;
    float lever = DotProduct(arm, normal);
    float impulse = DotProduct(velocity, normal);
    if (impulse > 0.0f)
        return;
    impulse = -(impulse * (GetRestitution(object) + 1.0f));
    if (GetInverseMass(object) == 0.0f && GetInverseInertia(object) == 0.0f)
        return;
    if (GetInverseMass(object) != 0.0f)
        impulse /= GetInverseMass(object);
    g_hitForce = impulse;

    Vector3 push = normal * (GetInverseMass(object) * impulse);
    float turn = GetInverseInertia(object) * impulse * lever * 0.34f;
    if (turn > 6.0f)
        turn = 6.0f;
    else if (turn < -6.0f)
        turn = -6.0f;
    g_objects[object].GetVelocity() += push;
    AddTurnSpeed(object, turn * 0.25f);
    AddPitchSpeed(object, GetInverseMass(object) * collision->m_normal.z * impulse * 16.0f);
    SubtractRollSpeed(object, GetInverseMass(object) * collision->m_normal.x * impulse * 16.0f);
    SetUpSpeed(object, GetInverseMass(object) * impulse * 1.5f);
}

// FUNCTION: SPEL 0x0047b1e0
void HandleCollision()
{
    if (g_collision.m_isHit != 1)
        return;
    if (g_collision.m_isBetweenObjects == 0)
        CollideWithRail(&g_collision);
    else if (g_collision.m_isBetweenObjects == 1)
        CollideWithObject(&g_collision);
    else
        FatalError("%s[%d] : Unknown collision type [%d]\n", SOURCE, 241, g_collision.m_isBetweenObjects);
}

// FUNCTION: SPEL 0x0047b230
void RecordCollision(Box* box, Box* other, BoxHit* hit)
{
    if (hit->m_isHit != 1)
        return;
    g_collision.m_isHit = 1;
    if (!box->m_isObject)
    {
        if (!other->m_isObject)
            FatalError("%s[%d] : Two rails cannot collide\n", SOURCE, 257);
        g_collision.m_isBetweenObjects = 0;
        g_collision.m_object = other->m_object;
        g_collision.m_other = 0;
        g_collision.m_place = hit->m_place;
        GetEdgeNormal(&g_collision.m_normal, hit->m_edge, box, box->m_angle - other->m_angle);
    }
    else if (!other->m_isObject)
    {
        g_collision.m_isBetweenObjects = 0;
        g_collision.m_object = box->m_object;
        g_collision.m_other = 0;
        g_collision.m_place = hit->m_place;
        GetEdgeNormal(&g_collision.m_normal, hit->m_edge, box, 0);
        g_collision.m_normal = -g_collision.m_normal;
    }
    else
    {
        g_collision.m_isBetweenObjects = 1;
        g_collision.m_object = other->m_object;
        g_collision.m_other = box->m_object;
        g_collision.m_place = hit->m_place;
        GetEdgeNormal(&g_collision.m_normal, hit->m_edge, box, box->m_angle - other->m_angle);
    }
}

// FUNCTION: SPEL 0x0047b3c0
void ClearCollision()
{
    g_collision.m_isHit = 0;
}

// Does nothing with the hit. The original has one function for all empty ones, 0x004b80b0, and that one has
// another name here. That it lies in this file is a guess: bbox.cpp calls it, and if it were there the compiler would
// have left the call out.
void DoNothing(Box* box, Box* other, BoxHit* hit)
{
}

// ClearCollision and IsCollision lie between obj_phys.cpp and Rd_main.cpp, so the file is a guess.
// FUNCTION: SPEL 0x0047b3d0
int IsCollision()
{
    return g_collision.m_isHit;
}

// SYNTHETIC: SPEL 0x0047b3e0
// $CRT_CPP_Initializer
