// Particles that an emitter throws out, such as the rain. Defined in prt_main.cpp; the names are ours,
// except emitter and vertex, which are in messages.
#ifndef PRT_MAIN_H
#define PRT_MAIN_H

#include "../engine/vector.h"

struct EmitterColor
{
    float m_red; // 0 to 1
    float m_green;
    float m_blue;
};

struct EmitterParticle
{
    EmitterParticle* m_previous;
    EmitterParticle* m_next;
    Vector3 m_position;
    Vector3 m_lastPosition;
    Vector3 m_speed; // per update
    int m_life;      // updates
    EmitterColor m_color;
    EmitterColor m_lastColor;
    EmitterColor m_colorChange; // per update
};

// What has a range too is the value and what is added at most, up or down.
struct Emitter
{
    int m_id; // the name is a guess, like m_position; both are only set to 0
    char m_name[80];
    Vector3 m_position;
    float m_yaw;
    float m_yawRange;
    float m_pitch;
    float m_pitchRange;
    float m_speed;
    float m_speedRange;
    EmitterParticle* m_particles;
    int m_maxParticles;
    int m_particleCount;
    int m_newParticles; // per update
    int m_newParticlesRange;
    int m_life;
    int m_lifeRange;
    EmitterColor m_startColor;
    EmitterColor m_startColorRange;
    EmitterColor m_endColor;
    EmitterColor m_endColorRange;
    Vector3 m_acceleration;
    int m_isOn;
    D3DMATRIX m_matrix;
    int (*m_draw)(Emitter* emitter);
    void (*m_update)(Emitter* emitter);
};

int InitParticlePool();
int CreateEmitter(Emitter* emitter);
int UpdateEmitter(Emitter* emitter);
void SetEmitterMatrix(Emitter* emitter, const D3DMATRIX* matrix);

void InitRain(Emitter* emitter); // 0x0044bde0

#endif
