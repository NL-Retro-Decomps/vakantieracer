// What lets the particles start at an object. The functions lie between Par_Dirtpieces.cpp and
// Par_Leafs.cpp, so the file is a guess. The names are ours.
#include <iostream>

// GLOBAL: SPEL 0x0055ada5
// _Ios_init

// GLOBAL: SPEL 0x0055ada4
// _Wios_init

#include "../engine/math3d.h"
#include "../engine/object.h"
#include "ai.h"
#include "car_trailer.h"
#include "par_main.h"
#include "particles.h"

// FUNCTION: SPEL 0x00444620
int StartLeafs(int source, int object)
{
    return CreateParticleSystem(PARTICLES_LEAF, g_objectTypes[g_objects[source].m_type].m_matrix,
                                g_objects[object].GetVelocity(),
                                g_objectTypes[g_objects[object].m_type].GetAngles());
}

// FUNCTION: SPEL 0x004446c0
int StartMail(int source, int object)
{
    return CreateParticleSystem(PARTICLES_MAIL, g_objectTypes[g_objects[source].m_type].m_matrix,
                                g_objects[object].GetVelocity(),
                                g_objectTypes[g_objects[object].m_type].GetAngles());
}

// FUNCTION: SPEL 0x00444760
int StartSparks(int source, int object)
{
    return CreateParticleSystem(PARTICLES_SPARK, g_objectTypes[g_objects[source].m_type].m_matrix,
                                g_objects[object].GetVelocity(),
                                g_objectTypes[g_objects[object].m_type].GetAngles());
}

// FUNCTION: SPEL 0x00444800
int StartTrash(int source, int object)
{
    return CreateParticleSystem(PARTICLES_TRASH, g_objectTypes[g_objects[source].m_type].m_matrix,
                                g_objects[object].GetVelocity(),
                                g_objectTypes[g_objects[object].m_type].GetAngles());
}

// FUNCTION: SPEL 0x004448a0
int StartBirds(int source, int object)
{
    return CreateParticleSystem(PARTICLES_BIRD, g_objectTypes[g_objects[source].m_type].m_matrix,
                                g_objects[object].GetVelocity(),
                                g_objectTypes[g_objects[object].m_type].GetAngles());
}

// FUNCTION: SPEL 0x00444940
int StartPaper(int source, int object)
{
    return CreateParticleSystem(PARTICLES_PAPER, g_objectTypes[g_objects[source].m_type].m_matrix,
                                g_objects[object].GetVelocity(),
                                g_objectTypes[g_objects[object].m_type].GetAngles());
}

// At wheels 2 and 3 of the car, or at the wheels of its trailer.
// FUNCTION: SPEL 0x004449e0
int StartWheelDirt(int source, int object)
{
    Vector3 angles = g_objectTypes[g_objects[object].m_type].GetAngles();
    Vector3 velocity = g_objects[object].GetVelocity();
    D3DMATRIX matrix;
    Vector3 left;
    Vector3 right;
    int trailer = g_objects[object].m_trailer;
    bool isHitched = false;
    if (trailer != -1)
    {
        matrix = g_objectTypes[g_objects[trailer].m_type].m_matrix;
        int index = FindTrailer(trailer);
        if (index != -1 && g_trailerRecords[index].m_isHitched == true)
        {
            left = g_trailerRecords[index].GetTyrePosition(0);
            right = g_trailerRecords[index].GetTyrePosition(1);
            isHitched = true;
        }
    }
    if (!isHitched)
    {
        matrix = g_objectTypes[g_objects[source].m_type].m_matrix;
        left = GetSubObjectPosition(object, 2);
        right = GetSubObjectPosition(object, 3);
    }
    Vector3 leftPlace;
    Vector3 rightPlace;
    TransformPoint(&leftPlace, &left, &matrix);
    TransformPoint(&rightPlace, &right, &matrix);
    D3DMATRIX place = matrix;
    place._41 = leftPlace.x;
    place._42 = leftPlace.y - 1.5f;
    place._43 = leftPlace.z;
    CreateParticleSystem(PARTICLES_DIRT, place, velocity, angles);
    CreateParticleSystem(PARTICLES_DIRTPIECE, place, velocity, angles);
    place = matrix;
    place._41 = rightPlace.x;
    place._42 = rightPlace.y - 1.5f;
    place._43 = rightPlace.z;
    CreateParticleSystem(PARTICLES_DIRT, place, velocity, angles);
    CreateParticleSystem(PARTICLES_DIRTPIECE, place, velocity, angles);
    return 1;
}

// At the same places.
// FUNCTION: SPEL 0x00444d30
int StartWheelWater(int source, int object)
{
    Vector3 angles = g_objectTypes[g_objects[object].m_type].GetAngles();
    Vector3 velocity = g_objects[object].GetVelocity();
    D3DMATRIX matrix;
    Vector3 left;
    Vector3 right;
    int trailer = g_objects[object].m_trailer;
    bool isHitched = false;
    if (trailer != -1)
    {
        matrix = g_objectTypes[g_objects[trailer].m_type].m_matrix;
        int index = FindTrailer(trailer);
        if (index != -1 && g_trailerRecords[index].m_isHitched == true)
        {
            left = g_trailerRecords[index].GetTyrePosition(0);
            right = g_trailerRecords[index].GetTyrePosition(1);
            isHitched = true;
        }
    }
    if (!isHitched)
    {
        matrix = g_objectTypes[g_objects[source].m_type].m_matrix;
        left = GetSubObjectPosition(object, 2);
        right = GetSubObjectPosition(object, 3);
    }
    Vector3 leftPlace;
    Vector3 rightPlace;
    TransformPoint(&leftPlace, &left, &matrix);
    TransformPoint(&rightPlace, &right, &matrix);
    D3DMATRIX place = matrix;
    place._41 = leftPlace.x;
    place._42 = leftPlace.y - 0.1f;
    place._43 = leftPlace.z;
    CreateParticleSystem(PARTICLES_WATER, place, velocity, angles);
    CreateParticleSystem(PARTICLES_WAVE_LEFT, place, velocity, angles);
    place = matrix;
    place._41 = rightPlace.x;
    place._42 = rightPlace.y - 0.1f;
    place._43 = rightPlace.z;
    CreateParticleSystem(PARTICLES_WATER, place, velocity, angles);
    CreateParticleSystem(PARTICLES_WAVE_RIGHT, place, velocity, angles);
    return 1;
}

// FUNCTION: SPEL 0x00445080
int StartCarParts(int source, int object)
{
    return CreateParticleSystem(PARTICLES_CAR_PART, g_objectTypes[g_objects[source].m_type].m_matrix,
                                g_objects[object].GetVelocity(),
                                g_objectTypes[g_objects[object].m_type].GetAngles());
}

// SYNTHETIC: SPEL 0x00445120
// $CRT_CPP_Initializer
