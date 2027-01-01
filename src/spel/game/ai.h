// What the computer's cars remember. The names are ours; docs/reference/ai.md and traffic.md
// describe the fields.
#ifndef AI_H
#define AI_H

#include "../engine/vector.h"

const int OPPONENT_COUNT = 6;
const int AI_RECORD_COUNT = 30; // the opponents, then 24 police cars
const int ACTIVE_COP_COUNT = 20;
const int TRAFFIC_COUNT = 50;
const int DAMAGE_REGION_COUNT = 8;

struct TacticStep
{
    TacticStep();

    int m_code; // -1 after the last step
    int m_value;
};

struct AiState
{
    int m_object;
    int m_state;
    int m_step;
    float m_stepTime;
    TacticStep* m_tactic;
    int m_paceMode; // 1 or 2 when it has to gain or to lose places
    int m_targetPositions[10]; // for each tenth of the race
    int m_target;
    int m_lapCount;
    int m_unk0x48;
    int m_path;
    int m_lanePreference; // 1 for the right, 2 for the left, 0 for none
    int m_damage;
    float m_timer;
    float m_stateTime;
    float m_unstuckTime;
    float m_hitSlideTime; // how long the car still slides to a stop sideways, in seconds
    float m_timeSinceChase;
    int m_character; // bits: 1 novice, 2 normal, 4 skilled, 8 irritating, 0x10 aggressive, 0x20 pushing
};

// Where a car is on its way.
struct AiWay
{
    void ResetWay(int record); // 0x0040df20

    int m_waypoint; // that it drives to
    int m_chunk;
    int m_previousChunk;
    int m_lapTrigger; // the last one of the triggers 14 and 15
    float m_maxSpeed; // from the last speed trigger
};

// How a car drives.
struct AiCar
{
    void ResetCar(); // 0x00401080

    int m_car; // its record in g_aiCarData
    float m_steer; // from -100 to 100
    float m_throttle; // up to 100
    float m_brake; // up to 100
    int m_isHandbrakeOn; // 1 while the step HANDBRAKE turns the car, and for a finished racer; the name is likely
    int m_gear;
    float m_slideTime; // how long it slides, up to 1 second
    float m_slideTurn; // how far it has turned in that time
    float m_slideStart; // its direction when it started to slide
    int m_unk0xa8;
    int m_isStopped; // it has braked until it stood still
    float m_throttleRate; // how fast the throttle opens
    float m_skill;
    float m_unk0xb8;
};

struct AiDriver : AiWay, AiCar
{
};

// The first 6 are the opponents. How the parts divide the members is a guess; the functions that reset
// them need it.
struct AiRecord : AiState, AiDriver
{
    void Reset(int state); // 0x00406000
};

// How an opponent is doing in the race.
struct Racer
{
    float GetDamageValue(int region) { return m_damageValues[region]; }

    int m_car;
    int m_time; // when it finished, in milliseconds
    int m_position; // 0 is the first
    int m_object;
    int m_isFinished;
    int m_unk0x14;
    float m_damageValues[DAMAGE_REGION_COUNT];
    int m_damageMeshes[DAMAGE_REGION_COUNT];
};

// When the condition gives the value, a record goes from one state to another.
struct AiRule
{
    AiRule();

    int m_from;
    int m_to;
    int m_value;
    int (*m_condition)(int record);
};

struct TrafficRecord
{
    TrafficRecord();
    ~TrafficRecord();

    int m_object;
    int m_state;
    int m_stateBeforeHit;
    int m_chunk;
    int m_flags; // of its type
    int m_point; // of the path that it follows
    int m_path;
    int m_side; // 1 on the lanes against the chunks, -1 on a path
    float m_timer;
    float m_wantedSpeed;
    float m_steer; // from -100 to 100
    char m_unk0x2c[0x34 - 0x2c];
};

extern AiRecord g_aiRecords[AI_RECORD_COUNT];      // 0x005141c0
extern TrafficRecord g_trafficCars[TRAFFIC_COUNT]; // 0x005158c0
extern Racer g_racers[OPPONENT_COUNT];             // 0x004f3e10
extern int g_opponentCount;                        // 0x005166c8
extern int g_playerPosition;                       // 0x0054d03c
extern int g_pastPlaces[OPPONENT_COUNT + 1][20];   // 0x005168ac: in each 5% of the race, -1 for not yet known
extern float g_stopSpeed;                          // 0x00515860
extern float g_chaseTimeEasy;                      // 0x00515864
extern float g_chaseTimeHard;                      // 0x00515868
extern int g_giveUpDistance;                       // 0x0051586c
extern int g_copsPerPlayerEasy;                    // 0x00515870
extern int g_copsPerPlayerHard;                    // 0x00515874
extern int g_copsPerRacer;                         // 0x00515878
extern float g_maxSpeeds[4];                       // 0x0051587c
extern float g_catchUpClose[2];                    // 0x0051588c
extern float g_catchUpFar[2];                      // 0x00515894
extern float g_catchUpCloseChunk[2];               // 0x0051589c
extern float g_catchUpFarChunk;                    // 0x005158a4
extern float g_catchUpSpeed;                       // 0x005158a8
extern float g_slowDownFactor;                     // 0x005158ac
extern float g_speedUpFactor;                      // 0x005158b0
extern bool g_isFrozenByKey;                       // 0x00516adc

void DriveAiCar(int record);                         // 0x00401c50
int GetBearing(int object, Vector3 position);        // 0x00401e20
void InitCops();                                     // 0x00403710
int UpdateCop(int object);                           // 0x00403370
int AddWaitingCop(int object, int path);             // 0x00406600
int GetChunkDifference(int a, int b);                // 0x00404280
void FreeAiRecord(int record);                       // 0x004066b0
int FindAiRecord(int object);                        // 0x00406720
int IsPathInUse(int path);                           // 0x00406750
int HandleRacer(int object);                         // 0x0040f9e0
int GetNextWaypoint(int waypoint, int* laneModifier); // 0x00408b60
int IsMovedForward(int from, int to);                // 0x00408e30
int FindTraffic(int object);                         // 0x0040b990
int GetWaypointDirection(int object, int waypoint);  // 0x0040f500
int DropOnGround(int object);                        // 0x0041c9b0
void SetSiren(int object, int on);                   // 0x00414db0
Vector3 GetSubObjectPosition(int object, int index); // 0x00419680
int IsOnOwnSide(int object);                         // 0x00419750

void SetFreezeWanted(bool isFreezeWanted);
bool AreRacersFrozen();

#endif
