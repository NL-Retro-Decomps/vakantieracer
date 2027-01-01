// Particles that an emitter throws out. Original file: RED\Game\prog\prt_main.cpp. The functions before
// 0x0044baa0 lie between Par_Trash.cpp and it, so for these the file is a guess. The names are ours.
//
// FatalError gets the path and the line of the original source, so they are written out here.
#include <math.h>
#include <stdlib.h>
#include <string.h>
#include <string> // the original has its start-up function here (0x0044bdb0)

#include "../dxdraw/initlib.h"
#include "../engine/d3dev.h"
#include "../engine/math3d.h"
#include "prt_main.h"

#define SOURCE "D:\\Work\\RED\\Game\\prog\\prt_main.cpp"

const int MAX_VERTICES = 8000;

// The particles that are not in use. Nothing fills it.
// GLOBAL: SPEL 0x0055af04
EmitterParticle* g_freeParticles;

// From -1 to 1.
// FUNCTION: SPEL 0x0044b5c0
float GetRandomPart()
{
    return (rand() - 0x3fff) / 16383.0f;
}

// FUNCTION: SPEL 0x0044b5e0
void GetDirection(float pitch, float yaw, Vector3* direction)
{
    direction->x = -sin(yaw) * cos(pitch);
    direction->y = sin(pitch);
    direction->z = cos(pitch) * cos(yaw);
}

// FUNCTION: SPEL 0x0044b610
int InitParticlePool()
{
    return 1;
}

int DrawEmitter(Emitter* emitter);

// FUNCTION: SPEL 0x0044b620
int InitEmitter(Emitter* emitter)
{
    emitter->m_id = 0;
    strcpy(emitter->m_name, "Emitter");
    emitter->m_position.x = 0.0f;
    emitter->m_position.y = 0.0f;
    emitter->m_position.z = 0.0f;
    emitter->m_matrix = g_identityMatrix;
    emitter->m_yaw = 0.0f;
    emitter->m_yawRange = 6.2831855f;
    emitter->m_pitch = 1.5707964f;
    emitter->m_pitchRange = 0.69813168f;
    emitter->m_speed = 0.5f;
    emitter->m_speedRange = 0.05f;
    emitter->m_maxParticles = 500;
    emitter->m_particleCount = 0;
    emitter->m_newParticles = 15;
    emitter->m_newParticlesRange = 5;
    emitter->m_life = 80;
    emitter->m_lifeRange = 15;
    emitter->m_startColor.m_red = 1.0f;
    emitter->m_startColor.m_green = 1.0f;
    emitter->m_startColor.m_blue = 1.0f;
    emitter->m_startColorRange.m_red = 0.0f;
    emitter->m_startColorRange.m_green = 0.0f;
    emitter->m_startColorRange.m_blue = 0.0f;
    emitter->m_endColor.m_red = 1.0f;
    emitter->m_endColor.m_green = 1.0f;
    emitter->m_endColor.m_blue = 1.0f;
    emitter->m_endColorRange.m_red = 0.0f;
    emitter->m_endColorRange.m_green = 0.0f;
    emitter->m_endColorRange.m_blue = 0.0f;
    emitter->m_acceleration.x = 0.0f;
    emitter->m_acceleration.y = -0.007f;
    emitter->m_acceleration.z = 0.0f;
    emitter->m_draw = DrawEmitter;
    emitter->m_update = 0;
    emitter->m_isOn = 0;
    return 1;
}

// FUNCTION: SPEL 0x0044b750
int CreateEmitter(Emitter* emitter)
{
    InitEmitter(emitter);
    emitter->m_particles = 0;
    return 1;
}

// FUNCTION: SPEL 0x0044b770
int AddParticle(Emitter* emitter)
{
    EmitterParticle* particle;
    EmitterColor start, end;
    float yaw, pitch, speed;
    if (emitter != 0 && g_freeParticles != 0 && emitter->m_particleCount < emitter->m_maxParticles)
    {
        particle = g_freeParticles;
        g_freeParticles = g_freeParticles->m_next;
        if (emitter->m_particles != 0)
            emitter->m_particles->m_previous = particle;
        particle->m_next = emitter->m_particles;
        particle->m_previous = 0;
        emitter->m_particles = particle;

        particle->m_position.x = 0.0f;
        particle->m_position.y = 0.0f;
        particle->m_position.z = 0.0f;
        particle->m_lastPosition.x = 0.0f;
        particle->m_lastPosition.y = 0.0f;
        particle->m_lastPosition.z = 0.0f;

        // The brackets are needed for the match.
        yaw = emitter->m_yaw + (emitter->m_yawRange * GetRandomPart());
        pitch = emitter->m_pitch + (emitter->m_pitchRange * GetRandomPart());
        GetDirection(pitch, yaw, &particle->m_speed);
        speed = emitter->m_speed + (emitter->m_speedRange * GetRandomPart());
        particle->m_speed.x *= speed;
        particle->m_speed.y *= speed;
        particle->m_speed.z *= speed;

        start.m_red = emitter->m_startColor.m_red + (emitter->m_startColorRange.m_red * GetRandomPart());
        start.m_green = emitter->m_startColor.m_green + (emitter->m_startColorRange.m_green * GetRandomPart());
        start.m_blue = emitter->m_startColor.m_blue + (emitter->m_startColorRange.m_blue * GetRandomPart());
        end.m_red = emitter->m_endColor.m_red + (emitter->m_endColorRange.m_red * GetRandomPart());
        end.m_green = emitter->m_endColor.m_green + (emitter->m_endColorRange.m_green * GetRandomPart());
        end.m_blue = emitter->m_endColor.m_blue + (emitter->m_endColorRange.m_blue * GetRandomPart());
        particle->m_color.m_red = start.m_red;
        particle->m_color.m_green = start.m_green;
        particle->m_color.m_blue = start.m_blue;

        particle->m_life = emitter->m_life + (int)(emitter->m_lifeRange * GetRandomPart());
        particle->m_colorChange.m_red = (end.m_red - start.m_red) / particle->m_life;
        particle->m_colorChange.m_green = (end.m_green - start.m_green) / particle->m_life;
        particle->m_colorChange.m_blue = (end.m_blue - start.m_blue) / particle->m_life;
        emitter->m_particleCount++;
        return 1;
    }
    return 0;
}

// Gives 0 when the particle has gone.
// FUNCTION: SPEL 0x0044b930
int UpdateParticle(EmitterParticle* particle, Emitter* emitter)
{
    if (particle != 0 && particle->m_life > 0)
    {
        particle->m_lastPosition.x = particle->m_position.x;
        particle->m_lastPosition.y = particle->m_position.y;
        particle->m_lastPosition.z = particle->m_position.z;
        particle->m_position.x += particle->m_speed.x;
        particle->m_position.y += particle->m_speed.y;
        particle->m_position.z += particle->m_speed.z;
        particle->m_speed.x += emitter->m_acceleration.x;
        particle->m_speed.y += emitter->m_acceleration.y;
        particle->m_speed.z += emitter->m_acceleration.z;
        particle->m_lastColor.m_red = particle->m_color.m_red;
        particle->m_lastColor.m_green = particle->m_color.m_green;
        particle->m_lastColor.m_blue = particle->m_color.m_blue;
        particle->m_color.m_red += particle->m_colorChange.m_red;
        particle->m_color.m_green += particle->m_colorChange.m_green;
        particle->m_color.m_blue += particle->m_colorChange.m_blue;
        particle->m_life--;
        return 1;
    }
    if (particle != 0 && particle->m_life == 0)
    {
        if (particle->m_previous != 0)
            particle->m_previous->m_next = particle->m_next;
        else
            emitter->m_particles = particle->m_next;
        if (particle->m_next != 0)
            particle->m_next->m_previous = particle->m_previous;
        particle->m_next = g_freeParticles;
        g_freeParticles = particle;
        emitter->m_particleCount--;
    }
    return 0;
}

// FUNCTION: SPEL 0x0044ba20
int UpdateEmitter(Emitter* emitter)
{
    if (emitter != 0)
    {
        EmitterParticle* particle = emitter->m_particles;
        EmitterParticle* next;
        while (particle != 0)
        {
            next = particle->m_next;
            UpdateParticle(particle, emitter);
            particle = next;
        }
        int count = emitter->m_newParticles + (int)(emitter->m_newParticlesRange * GetRandomPart());
        for (int i = 0; i < count; i++)
            AddParticle(emitter);
        return 1;
    }
    return 0;
}

// FUNCTION: SPEL 0x0044ba80
void SetEmitterMatrix(Emitter* emitter, const D3DMATRIX* matrix)
{
    if (emitter != 0)
        emitter->m_matrix = *matrix;
}

// Each particle is a line from where it was to where it is. Gives the number of vertices.
// FUNCTION: SPEL 0x0044baa0
int FillVertices(Emitter* emitter, D3DLVERTEX* vertices, int maxVertices)
{
    int count = 0;
    if (!emitter)
        FatalError("%s (%d) No emitter!", SOURCE, 385);
    EmitterParticle* particle = emitter->m_particles;
    while (particle != 0)
    {
        if (count >= maxVertices)
            FatalError("%s (%d) Incorrect index current vertex! \ncur_vertex: %d", SOURCE, 400, count);
        vertices[count].x = particle->m_position.x;
        vertices[count].y = particle->m_position.y;
        vertices[count].z = particle->m_position.z;
        vertices[count].color = (int)(particle->m_color.m_red * 255.0f) << 16 |
                                (int)(particle->m_color.m_green * 255.0f) << 8 |
                                (int)(particle->m_color.m_blue * 255.0f);
        vertices[count].specular = 0;
        count++;
        if (count >= maxVertices)
            FatalError("%s (%d) Incorrect index current vertex! \ncur_vertex: %d", SOURCE, 414, count);
        vertices[count].x = particle->m_lastPosition.x;
        vertices[count].y = particle->m_lastPosition.y;
        vertices[count].z = particle->m_lastPosition.z;
        vertices[count].color = (int)(particle->m_lastColor.m_red * 255.0f) << 16 |
                                (int)(particle->m_lastColor.m_green * 255.0f) << 8 |
                                (int)(particle->m_lastColor.m_blue * 255.0f);
        vertices[count].specular = 0;
        count++;
        particle = particle->m_next;
    }
    return count;
}

// FUNCTION: SPEL 0x0044bbe0
int DrawEmitter(Emitter* emitter)
{
    D3DLVERTEX vertices[MAX_VERTICES];
    g_materials[g_defaultMaterial]->SetTexture(0);
    g_d3dDevice.SetTexture(0);
    if (emitter)
    {
        g_d3dDevice.SetWorld(emitter->m_matrix);
        int count = FillVertices(emitter, vertices, MAX_VERTICES);
        g_d3dDevice.SetZBuffer(0);
        if (g_d3dDevice.m_device->DrawPrimitive(D3DPT_LINELIST, D3DVT_LVERTEX, vertices, count, D3DDP_WAIT) != D3D_OK)
            FatalError("%s (%d) DramPrimitive error\n", SOURCE, 472);
        g_d3dDevice.SetZBuffer(1);
        return 1;
    }
    return 0;
}

// SYNTHETIC: SPEL 0x0044bdb0
// $CRT_CPP_Initializer
