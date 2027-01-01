// An object on the road: a car, a police car or a piece of scenery. The names are ours.
#ifndef OBJECT_H
#define OBJECT_H

#include <string>

#include "../t_array.h"
#include "object3d.h"
#include "timing.h"
#include "vector.h"

class ScriptFunction;
struct MotionState;

const int SUB_OBJECT_COUNT = 10;

struct Object
{
    // How the three functions divide the members is a guess. The code of the constructor needs them.
    Object() : m_name("")
    {
        Clear();
        ClearBody();
        ClearSubObjects();
        m_damageFrame = -1;
        m_originalMesh = -1;
        m_damagedMesh = -1;
        m_trailer = -1;
        m_parent = -1;
    }

    void Clear()
    {
        m_hasBody = 0;
        m_usesBothSides = 0;
        m_frameScript = 0;
        m_type = -1;
        m_ai = -1;
        m_state = 0;
        m_sample = 0;
        m_frameHandler = 0;
        m_isVisible = 1;
        m_collisionHandler = 0;
        m_isOn = 1;
        m_handler = 0;
        m_getForce = 0;
        m_isOpposite = 0;
        m_fadeOutTime = 0.0f;
        m_isOnTrack = 0;
        m_isAlwaysHandled = 0;
        m_waypoint = 0;
        m_shadowType = -1;
        m_color = -1;
    }

    void ClearBody()
    {
        m_inverseMass = 0.0f;
        m_inverseInertia = 0.0f;
        m_restitution = 1.0f;
        m_sideSpeed = 0.0f;
        m_upSpeed = 0.0f;
        m_speed = 0.0f;
        m_pitchSpeed = 0.0f;
        m_turnSpeed = 0.0f;
        m_rollSpeed = 0.0f;
        ClearForces();
    }

    void ClearForces()
    {
        m_forceX = 0.0f;
        m_forceY = 0.0f;
        m_forceZ = 0.0f;
        m_torque = 0.0f;
    }

    void ClearSubObjects()
    {
        m_subObjectCount = 0;
        for (int i = 0; i < SUB_OBJECT_COUNT; i++)
            m_subObjects[i] = 0;
    }

    const std::string& GetName();
    void SetName(const std::string& name);
    void Create(int index, Vector3 position, Vector3 angle, int mesh, int texture, int (*handler)(int),
                int (*collisionHandler)(int), int state, int sample);
    void CreateFromList(int index, Vector3 position, Vector3 angle, int list, int item, int (*handler)(int),
                        int (*collisionHandler)(int), int state, int sample);
    void SetColor(unsigned int color);
    void SetVertexColor(unsigned int color);
    void UpdateColor();
    void SetDamageMesh(int region, int level);
    unsigned int GetVertexColor();
    void SetSubObjectColor(unsigned int color);
    int GetSubObject(int index);
    int FindSubObject(int index);
    void SetSubObject(int index, int type);
    int GetDamageLevelCount();
    int GetMesh();
    void Draw();
    void AddForce(Vector3 force, Vector3 at);
    void Integrate(float time, float part, int isHit, int slides, Vector3* slideVelocity);
    void IntegrateRk4(int object, float time, float part, int isHit, int slides, Vector3* slideVelocity);

    Vector3& GetVelocity() { return *(Vector3*)&m_sideSpeed; }
    Vector3& GetTurnSpeed() { return *(Vector3*)&m_pitchSpeed; }

    // Take a part of a speed away, in proportion to the time of the frame.
    void SlowDown(float factor)
    {
        float time = g_timing.GetElapsed();
        m_speed -= time * m_speed * factor;
    }

    void SlowSideways(float factor)
    {
        float time = g_timing.GetElapsed();
        m_sideSpeed -= time * m_sideSpeed * factor;
    }

    void SlowTurn(float factor)
    {
        float time = g_timing.GetElapsed();
        m_turnSpeed -= time * m_turnSpeed * factor;
    }

    void TurnUp(float acceleration)
    {
        float time = g_timing.GetElapsed();
        m_pitchSpeed += time * acceleration;
    }

    std::string m_name;
    ScriptFunction* m_frameScript;
    int m_hasBody;
    int m_flags; // bits
    int m_usesBothSides;
    int m_type;
    int m_ai; // in g_aiStates
    int m_state; // what the handler of its kind is doing with it
    int m_sample;
    int m_chunk;
    int m_previousChunk;
    int m_waypoint;
    int m_shadowType; // the object type of its shadow, or -1
    int m_trailer; // of a car: its trailer, or -1; a loose part can be in it too, so the name is likely
    int m_parent; // of a trailer: the car in front, or -1
    unsigned int m_color;
    int m_isOpposite; // 1 on the lanes against the chunks
    int m_isVisible; // of a bonus: whether it is active
    union
    {
        float m_fadeOutTime; // of a bonus
        float m_gravity;     // of an object that was hit
    };
    int m_isOn; // 1 while it moves
    int m_isOnTrack;
    int m_isHit;
    int m_isAlwaysHandled;
    int (*m_frameHandler)(int object);
    int (*m_handler)(int object);
    int (*m_collisionHandler)(int object); // called when it starts to hit something
    void (*m_getForce)(MotionState* state, int object);
    int m_subObjects[SUB_OBJECT_COUNT];
    int m_subObjectCount;
    union
    {
        float m_inverseMass;
        float m_respawnTime; // of a bonus
    };
    union
    {
        float m_inverseInertia;
        float m_pickupTime; // of a bonus
    };
    union
    {
        float m_restitution;
        float m_effectDuration; // of a bonus
    };
    float m_sideSpeed;
    float m_upSpeed;
    float m_speed;
    float m_pitchSpeed;
    float m_turnSpeed;
    float m_rollSpeed;
    float m_forceX;
    float m_forceY;
    float m_forceZ;
    union
    {
        float m_torque;
        float m_hasEffect; // of a bonus: 1 until its effect ends
    };
    int m_damageFrame;
    int m_originalMesh; // its mesh when that can be damaged, or -1
    int m_damagedMesh; // a copy of that mesh
};

int DoObjectsTouch(int object, int other); // 0x0047cc30

void AllocateObjects(int count);

// Gives an object its mass and bounce.
void SetObjectBody(int index, Vector3 velocity, float turnSpeed, float mass, float restitution, float width,
                   float length);

extern T_ARRAY<Object> g_objectArray; // 0x00563d80

// An operator of the array instead of this does not give the code of the original.
#define g_objects g_objectArray.m_items

#endif
