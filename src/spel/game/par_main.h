// The particle systems: an emitter lets particles fly for a while. Defined in Par_main.cpp. The
// names of the classes, Add, Remove, Draw, DoDraw and the functions for particle systems come from
// messages in the program. The other names are ours.
#ifndef PAR_MAIN_H
#define PAR_MAIN_H

#include "../engine/vector.h"

// VTABLE: SPEL 0x004e075c
class CParticle
{
public:
    CParticle(float lifeTime, float mass, Vector3* speed, Vector3* position); // 0x00447050
    ~CParticle();                                                             // 0x004470e0
    void Add(float lifeTime, float mass, Vector3* speed, Vector3* position);  // 0x004470f0
    void Add(CParticle* particle);                                            // 0x00447170
    CParticle* Remove();                                                      // 0x004471c0
    Vector3* GetPosition();                                                   // 0x00447210
    Vector3* GetRotation();                                                   // 0x00447220
    Vector3* GetSpeed();                                                      // 0x00447230
    float GetLifeTime();                                                      // 0x00447240
    CParticle* GetNext();                                                     // 0x00447250
    CParticle* GetPrevious();                                                 // 0x00447260
    void SetNext(CParticle* particle);                                        // 0x00447270
    void SetPrevious(CParticle* particle);                                    // 0x00447280
    void SetMeshList(int list);                                               // 0x00447290
    void SetFrame(int frame);                                                 // 0x004472a0
    virtual bool DoUpdate(float time);                                        // 0x004472b0
    bool Update(float time);                                                  // 0x004473b0
    void Reset();                                                             // 0x004473c0
    void Draw();                                                              // 0x00447480
    virtual void DoDraw();                                                    // 0x00447490

    float m_age;
    float m_lifeTime;
    Vector3 m_position;
    Vector3 m_force;
    Vector3 m_rotation;
    float m_mass;
    Vector3 m_speed;
    // Likely the color: it stands in front of m_alpha and goes from 0.5 to 1. Nothing reads it.
    float m_red;
    float m_green;
    float m_blue;
    float m_alpha; // goes down to 0 in the second half of its life
    float m_unk0x50;
    float m_unk0x54;
    float m_unk0x58;
    int m_unk0x5c;
    int m_meshList; // in g_meshLists
    int m_frame;    // the mesh of that list
    CParticle* m_next;
    CParticle* m_previous;
};

// The offsets in the program are odd, so it is packed.
#pragma pack(push, 1)
// VTABLE: SPEL 0x004e0768
class CEmitter
{
public:
    CEmitter(int count, D3DMATRIX matrix, Vector3 speed, Vector3* direction); // 0x004474d0
    CEmitter(D3DMATRIX matrix, Vector3 speed, Vector3* direction);            // 0x00447710
    ~CEmitter();                                                              // 0x004477c0
    void Add(int count, D3DMATRIX matrix, Vector3 speed);                     // 0x004477d0
    CEmitter* Remove();                                                       // 0x004478f0
    void RemoveParticles();                                                   // 0x00447a10
    CEmitter* GetNext();                                                      // 0x00447a20
    CEmitter* GetPrevious();                                                  // 0x00447a30
    bool Add(CEmitter* emitter);                                              // 0x00447a40
    virtual bool DoUpdate(float time, float ground);                          // 0x00447a90
    bool Update(float time, float ground);                                    // 0x00447d60
    void Draw(D3DMATRIX matrix);                                              // 0x00447d80
    virtual void DoDraw(D3DMATRIX matrix);                                    // 0x00447da0

    bool m_isEndless; // a particle that ends starts again, also after the time of the emitter; the name is likely
    float m_age;
    float m_lifeTime;
    D3DMATRIX m_matrix;
    Vector3 m_unk0x4d;
    Vector3 m_direction;
    float m_count;
    Vector3 m_speed;
    float m_unk0x75;
    float m_unk0x79;
    float m_unk0x7d;
    float m_unk0x81;
    float m_unk0x85;
    float m_unk0x89;
    float m_unk0x8d;
    float m_radius;
    CParticle* m_particles; // the emitters of the other files have a list of their own
    int m_texture;
    int m_unk0x9d;
    CEmitter* m_next;
    CEmitter* m_previous;
};
#pragma pack(pop)

// Named after the messages of CreateParticleSystem. The waves are at the left and the right wheel.
enum ParticleKind
{
    PARTICLES_SPARK = 1,
    PARTICLES_LEAF,
    PARTICLES_BIRD,
    PARTICLES_MAIL,
    PARTICLES_TRASH,
    PARTICLES_PAPER,
    PARTICLES_CAR_PART,
    PARTICLES_DIRT,
    PARTICLES_DIRTPIECE,
    PARTICLES_WATER,
    PARTICLES_WAVE_LEFT,
    PARTICLES_WAVE_RIGHT
};

bool CreateParticleSystem(int kind, D3DMATRIX matrix, Vector3 velocity, Vector3 angle); // 0x004462d0

#endif
