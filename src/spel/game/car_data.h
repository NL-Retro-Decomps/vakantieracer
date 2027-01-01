// The cars. docs/reference/file-formats.md and physics.md describe the fields; the names are ours.
#ifndef CAR_DATA_H
#define CAR_DATA_H

const int CAR_COUNT = 20;

// A record of carsN.dat: how the computer's cars drive.
struct AiCarData
{
    // For the player's car, with the gearbox that it has.
    float& GetAcceleration(int gear);
    float& GetMaxSpeed(int gear);

    float m_acceleration[2][6]; // without and with a better gearbox, for each gear
    float m_maxSpeed[2][6];
    float m_gearUp;   // the part of a gear's top speed at which the player shifts up
    float m_gearDown; // and down
    char m_unk0x68[0x6c - 0x68];
    float m_brakePower;
    float m_friction;
    float m_rollRate; // how fast it rolls when it steers
    float m_steerSpeed;
};

// A record of PhysN.dat: how the player's car drives. What has three values is for the three
// levels of an upgrade.
struct CarData
{
    float m_weight;
    float m_frontShare;
    float m_rearShare;
    float m_wheelRadius;
    float m_frontDistance; // from the centre of gravity to the wheels
    float m_rearDistance;
    float m_airSurface;
    float m_maxSteerAngle;
    float m_maxBrakeForce;
    float m_engineA[3];
    float m_engineB[3];
    float m_engineC[3];
    float m_gears[3][6];
    float m_maxRpm[3];
    float m_rearTyreA[3];
    float m_rearTyreB[3];
    float m_rearTyreC[3];
    float m_frontTyreA[3];
    float m_frontTyreB[3];
    float m_frontTyreC[3];
    float m_tyreFriction[3];
};

extern int g_skid;                       // 0x00516e14
extern AiCarData g_aiCarData[CAR_COUNT]; // 0x00516e28
extern CarData g_carData[CAR_COUNT];     // 0x005177e0
extern int g_isBraking; // 0x00518aa0

int CountWheelsOnGround(int object); // 0x0041c960

void SetExtraForce(float force); // for the player's car
void ClearExtraForce();
bool HasExtraForce();

#endif
