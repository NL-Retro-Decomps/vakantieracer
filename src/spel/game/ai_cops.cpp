// The police cars. Original file: RED\Game\prog\ai_cops.cpp. The functions before 0x004034a0 come
// after its start-up functions, so they belong to it too.
// The names are ours. docs/reference/cops.md describes the tactics and their steps.
//
// FatalError gets the path and the line of the original source, so they are written out here.
#include <iostream>

// GLOBAL: SPEL 0x00513e79
// _Ios_init

// GLOBAL: SPEL 0x00513e78
// _Wios_init

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <string>

#include "../davisupportlib/format.h"
#include "../dxdraw/inifile.h"
#include "../dxdraw/initlib.h"
#include "../engine/animsys.h"
#include "../engine/ifc_main.h"
#include "../engine/mesh_list.h"
#include "../engine/obj_main.h"
#include "../engine/object.h"
#include "../engine/timing.h"
#include "../engine/waypoint.h"
#include "ai.h"
#include "ai_path.h"
#include "ai_radio.h"
#include "car_whl.h"
#include "events.h"
#include "gm_config.h"
#include "plr_car.h"
#include "settings.h"
#include "vehicles.h"

#define SOURCE "D:\\Work\\RED\\Game\\prog\\ai_cops.cpp"

const int COP_TYPE_COUNT = 3;
const int COP_NAME_COUNT = 20;
const int SPARE_COP_COUNT = 2;
const int TACTIC_COUNT = 30;
const int STEP_COUNT = 20; // of a tactic
const int TACTIC_CHOICE_COUNT = 10;

// The steps of a tactic, by their names in COPS.INI.
enum TacticStepCode
{
    STEP_BESIDE,
    STEP_SIGN,
    STEP_INTO,
    STEP_MEGAPHONE,
    STEP_HANDBRAKE,
    STEP_FRONT,
    STEP_ROAD_BLOCK,
    STEP_PUSHING,
    STEP_STATUS
};

// What COPS.INI calls them.
// GLOBAL: SPEL 0x004f0bac
const char* g_defaultTacticsKey = "Default";

// GLOBAL: SPEL 0x004f0bb0
const char* g_trackTacticsSection = "Track %d Tactics";

// GLOBAL: SPEL 0x004f0bb4
const char* g_copTacticsKey = "Cop%d";

// GLOBAL: SPEL 0x004f0bb8
int g_copNameCount = -1;

// The tactics that each type of police car chooses from on this track.
// GLOBAL: SPEL 0x005129c8
int g_ownTactics[COP_TYPE_COUNT][TACTIC_CHOICE_COUNT] = {0};

// GLOBAL: SPEL 0x00512a40
TacticStep g_tacticSteps[TACTIC_COUNT][STEP_COUNT];

// The mesh of each type of police car.
// GLOBAL: SPEL 0x00513d00
int g_copMeshes[COP_TYPE_COUNT] = {0};

// For a type without tactics of its own.
// GLOBAL: SPEL 0x00513d0c
int g_defaultTactics[TACTIC_CHOICE_COUNT] = {0};

// GLOBAL: SPEL 0x00513d38
std::string g_copNames[COP_NAME_COUNT];

// The police cars of the road blocks.
// GLOBAL: SPEL 0x00513e7c
int g_spareCops[SPARE_COP_COUNT] = {0};

// GLOBAL: SPEL 0x00513e84
int g_ownTacticCounts[COP_TYPE_COUNT] = {0};

// GLOBAL: SPEL 0x00513e90
int g_tacticCount = 0;

// GLOBAL: SPEL 0x00513e94
int g_defaultTacticCount = 0;

void DriveTo(int record, int path, Vector3 position);  // 0x00401c10
void HandleAIObject(int record);                       // 0x0040a450
void FindSpeeder(int object);                          // 0x0040abe0
Vector3 GetPushOffset(int record, int waypoint);       // 0x004104e0
int GetLane(int chunk, int waypoint);                  // 0x004140e0
int GetLaneTowardTarget(int record);                   // 0x00414a20
bool IsChunkOccupied(int chunk);                       // 0x00414aa0
void StopCar(int object);                              // 0x00417aa0
void SteerWhileSliding(int record);                    // 0x00418150
bool IsCopName(const char* name);                      // 0x00403ca0

inline MeshList& GetMeshList(int index)
{
    return g_meshLists[index];
}

inline int GetItemMesh(int item)
{
    return g_meshItems[item].m_mesh;
}

void ApplyRules(int record);                  // 0x004060a0
void AddRoadBlockCop(int object, int target); // 0x00406210


// The police car that chases an object, or -1.
// FUNCTION: SPEL 0x00403320
int FindChasingCop(int target)
{
    for (int i = OPPONENT_COUNT; i < AI_RECORD_COUNT; i++)
        if (g_aiRecords[i].m_object != -1 && g_aiRecords[i].m_target == target)
            return g_aiRecords[i].m_object;
    return -1;
}

// FUNCTION: SPEL 0x00403360
TacticStep::TacticStep()
{
    m_code = -1;
    m_value = 0;
}

// Moves a police car: runs its state, or lets it roll to a stop while the racers are frozen.
// FUNCTION: SPEL 0x00403370
int UpdateCop(int object)
{
    int record = FindAiRecord(object);
    g_objects[object].m_flags |= 2;
    g_objects[object].m_handler = DropOnGround;
    if (FindAiRecord(object) == -1)
    {
        if (!g_isFrozenByKey)
        {
            FindSpeeder(object);
            StopCar(object);
            HandleCopLights(object, 0);
        }
    }
    else if (!g_isFrozenByKey)
    {
        ApplyRules(record);
        HandleAIObject(record);
        if (g_aiRecords[record].m_state != 25)
            HandleCopLights(object, 1);
        else
            HandleCopLights(object, 0);
    }
    if (g_isFrozenByKey == 1)
    {
        g_objects[object].SlowDown(5.0f);
        g_objects[object].SlowSideways(5.0f);
        g_objects[object].SlowTurn(5.0f);
    }
    return 0;
}

// FUNCTION: SPEL 0x004034a0
int GetStepCode(const char* name)
{
    if (strcmp("BESIDE", name) == 0)
        return STEP_BESIDE;
    if (strcmp("SIGN", name) == 0)
        return STEP_SIGN;
    if (strcmp("INTO", name) == 0)
        return STEP_INTO;
    if (strcmp("ROAD_BLOCK", name) == 0)
        return STEP_ROAD_BLOCK;
    if (strcmp("FRONT", name) == 0)
        return STEP_FRONT;
    if (strcmp("MEGAPHONE", name) == 0)
        return STEP_MEGAPHONE;
    if (strcmp("HANDBRAKE", name) == 0)
        return STEP_HANDBRAKE;
    if (strcmp("PUSHING", name) == 0)
        return STEP_PUSHING;
    if (strcmp("STATUS", name) == 0)
        return STEP_STATUS;
    FatalError("%s:%d Unrecognized state %s\n", SOURCE, 289, name);
    return -1;
}

// Finds the types of police cars among the traffic of the car configuration. The first string is
// not used.
// FUNCTION: SPEL 0x00403710
void InitCops()
{
    std::string unused;
    int type = 0;
    char key[4];
    char mesh[32];
    char name[32];
    char line[256];

    for (int i = 0; i < COP_TYPE_COUNT; i++)
        g_copMeshes[i] = -1;
    set_ini_filename(g_configFiles.Find("Car Configurations")->c_str());
    int count = read_ini_value_setting("TRAFFIC", "COUNT");
    for (int car = 0; car < count; car++)
    {
        set_ini_filename(g_configFiles.Find("Car Configurations")->c_str());
        sprintf(key, "%d", car);
        read_ini_string_setting("TRAFFIC", key, line, 255);
        if (get_ini_arguments_online(line, 0) != 7)
            FatalError("%s:%d Not enough parameters in %s", SOURCE, 344,
                       g_configFiles.Find("Car Configurations")->c_str());
        get_ini_argument_string(0, name, 31);
        if (IsCopName(name))
        {
            get_ini_argument_string(1, mesh, 31);
            g_copMeshes[type++] = GetItemMesh(GetMeshList(g_animSystem.Find(mesh)).m_items[0]);
            if (type > COP_TYPE_COUNT)
                FatalError("Too many cop types defined\n");
        }
    }
}

// The type of a police car, or -1.
// FUNCTION: SPEL 0x00403910
int GetCopType(int object)
{
    int mesh = g_objects[object].GetMesh();
    for (int i = 0; i < COP_TYPE_COUNT; i++)
        if (mesh == g_copMeshes[i])
            return i;
    return -1;
}

inline TacticStep* PickDefaultTactic()
{
    int choice = rand() % g_defaultTacticCount;
    return g_tacticSteps[g_defaultTactics[choice]];
}

// Three times out of four a tactic of its own type, if it has any.
// FUNCTION: SPEL 0x00403950
TacticStep* PickTactic(int object)
{
    int type = GetCopType(object);
    if (type == -1)
    {
        if (g_defaultTacticCount == 0)
            FatalError("%s:%d There are no default cop tactics", SOURCE, 440);
        return PickDefaultTactic();
    }
    if (g_ownTacticCounts[type] == 0)
    {
        if (g_defaultTacticCount == 0)
            FatalError("%s:%d Cop type %d has no tactics and there are no default tactics", SOURCE, 458, type);
        return PickDefaultTactic();
    }
    if (rand() % 100 >= 75 && g_defaultTacticCount != 0)
        return PickDefaultTactic();
    int tactic = g_ownTactics[type][rand() % g_ownTacticCounts[type]];
    Log("Assigning %d %d\n", type, tactic);
    // Wrong in the original: this is a step of the tactic with the number of the type.
    return &g_tacticSteps[type][tactic];
}

// The second name of COPS.INI is the type of the road blocks. The second string is not used.
// FUNCTION: SPEL 0x00403a30
void CreateSpareCops()
{
    std::string mesh;
    std::string unused;
    Vector3 position, angle;
    position.x = angle.x = 0.0f;
    position.y = angle.y = 0.0f;
    position.z = angle.z = 0.0f;

    if (g_copNameCount == -1)
        FatalError("%s (%d) Cop names not initted yet!", SOURCE, 521);
    if (g_copNameCount < 2)
        FatalError("%s (%d) Minimal %d cops need to be defined (first is default, second is roadblock cop)!", SOURCE,
                   527, 2);
    mesh = g_vehicles.Get(g_copNames[1]).m_model;
    int list = g_animSystem.Find(mesh.c_str());
    for (int i = 0; i < SPARE_COP_COUNT; i++)
    {
        g_spareCops[i] = CreateObjectFromList(position, angle, list, 0, 0, mesh_damage_collision_func, 0, 29);
        SetObjectBody(g_spareCops[i], Vector3(0.0f, 0.0f, 0.0f), 0.0f, 1300.0f, 0.2f, 4.0f, 1.0f);
        AddMovingObject(g_spareCops[i]);
        g_objects[g_spareCops[i]].m_isOn = 0;
        g_objects[g_spareCops[i]].m_handler = DropOnGround;
        AddCopLights(g_spareCops[i]);
    }
}

// Whether a car of the car configuration is a police car.
// FUNCTION: SPEL 0x00403ca0
bool IsCopName(const char* name)
{
    if (g_copNameCount == -1)
        FatalError("%s (%d) Cop names not initted yet!", SOURCE, 557);
    for (int i = 0; i < g_copNameCount; i++)
        if (g_copNames[i] == name)
            return true;
    return false;
}

// The messages show the name of a file that the original never fills in.
// FUNCTION: SPEL 0x00403d40
void ReadCopNames()
{
    char key[32];
    char file[32];
    char line[256];

    g_configFiles.Register("COPS.INI", "AI Cop Settings");
    set_ini_filename(g_configFiles.Find("AI Cop Settings")->c_str());
    g_copNameCount = read_ini_value_setting("COP NAMES", "COUNT");
    if (g_copNameCount < 0 || g_copNameCount >= COP_NAME_COUNT)
        FatalError("%s (%d) Too many entries (%d of %d) for cop names in file %s", SOURCE, 586, g_copNameCount,
                   COP_NAME_COUNT, file);
    for (int i = 0; i < g_copNameCount; i++)
    {
        sprintf(key, "%d", i);
        read_ini_string_setting("COP NAMES", key, line, 255);
        if (strlen(line) == 0)
            FatalError("%s (%d) Cannot find copName entry for cop %d in file %s", SOURCE, 596, i, file);
        g_copNames[i] = line;
    }
}

// The steps of all tactics, then the tactics that the police cars choose from on this track.
// FUNCTION: SPEL 0x00403ef0
void ReadCopTactics()
{
    std::string section;
    std::string copKey;
    char key[5];
    char name[32];
    char line[256];
    int i, j, count;

    g_configFiles.Register("COPS.INI", "AI Cop Settings");
    set_ini_filename(g_configFiles.Find("AI Cop Settings")->c_str());
    g_tacticCount = read_ini_value_setting("Cop Tactics", "COUNT");
    for (i = 0; i < g_tacticCount; i++)
    {
        sprintf(key, "%d", i);
        read_ini_string_setting("Cop Tactics", key, line, 255);
        count = get_ini_arguments_online(line, 0);
        int step = 0;
        for (j = 0; j < count; j++)
        {
            get_ini_argument_string(j, name, 31);
            g_tacticSteps[i][step].m_code = GetStepCode(name);
            j++;
            g_tacticSteps[i][step].m_value = (int)(float)get_ini_argument_value(j);
            step++;
        }
    }

    section = FormatString(g_trackTacticsSection, g_stage);
    read_ini_string_setting(section.c_str(), g_defaultTacticsKey, line, 255);
    count = get_ini_arguments_online(line, 0);
    g_defaultTacticCount = count;
    for (j = 0; j < count; j++)
        g_defaultTactics[j] = get_ini_argument_value(j);
    for (i = 0; i < g_copNameCount; i++)
    {
        copKey = FormatString(g_copTacticsKey, i);
        read_ini_string_setting(section.c_str(), copKey.c_str(), line, 255);
        count = get_ini_arguments_online(line, 0);
        g_ownTacticCounts[i] = count;
        for (j = 0; j < count; j++)
            g_ownTactics[i][j] = get_ini_argument_value(j);
    }
    CreateSpareCops();
}

// The distance from chunk b to chunk a, also when the start line lies between them.
// FUNCTION: SPEL 0x00404280
int GetChunkDifference(int a, int b)
{
    int difference = a - b;
    int count = g_chunkCount;
    int half = count / 2;
    if (fabs(difference) > half)
    {
        if (a < half && b > half)
            difference = count - b + a;
        else if (a > half && b < half)
            difference = a - count - b;
    }
    return difference;
}

// Drives after the target and does not go faster than it.
// FUNCTION: SPEL 0x004042f0
void FollowTarget(int record)
{
    int path = ChoosePath(record);
    int waypoint = g_pathOptions[path].m_waypoint;
    Vector3 position = g_waypoints[waypoint].m_position;
    if (g_aiRecords[record].m_tactic[g_aiRecords[record].m_step].m_code == STEP_PUSHING)
        position += GetPushOffset(record, waypoint);
    DriveTo(record, path, position);
    if (g_objects[g_aiRecords[record].m_target].m_speed < g_objects[g_aiRecords[record].m_object].m_speed)
    {
        g_aiRecords[record].m_throttle = 0.0f;
        g_aiRecords[record].m_brake += g_timing.GetElapsed() * 400.0f;
        if (g_aiRecords[record].m_brake > 100.0f)
            g_aiRecords[record].m_brake = 100.0f;
    }
    DriveAiCar(record);
    g_aiRecords[record].m_stateTime += g_timing.GetElapsed();
}

// Drives faster than the target, the more so the further the police car is behind.
// FUNCTION: SPEL 0x00404440
void CatchUpWithTarget(int record)
{
    int object = g_aiRecords[record].m_object;
    int target = g_aiRecords[record].m_target;
    int path = ChoosePath(record);
    DriveTo(record, path, g_waypoints[g_pathOptions[path].m_waypoint].m_position);
    g_aiRecords[record].m_isHandbrakeOn = 0;
    if (g_aiRecords[record].m_tactic[g_aiRecords[record].m_step].m_code != STEP_ROAD_BLOCK &&
        g_aiRecords[record].m_tactic[g_aiRecords[record].m_step].m_code != STEP_HANDBRAKE)
    {
        int difference = GetChunkDifference(g_objects[object].m_chunk, g_objects[target].m_chunk);
        float extraSpeed = difference * -3.0f;
        extraSpeed += 5.0f;
        if (extraSpeed < 0.0f)
            extraSpeed = 0.0f;
        if (extraSpeed + g_objects[target].m_speed < g_objects[object].m_speed)
        {
            g_aiRecords[record].m_throttle = 0.0f;
            g_aiRecords[record].m_brake += g_timing.GetElapsed() * 400.0f;
            if (g_aiRecords[record].m_brake > 100.0f)
                g_aiRecords[record].m_brake = 100.0f;
        }
    }
    DriveAiCar(record);
    g_aiRecords[record].m_stateTime += g_timing.GetElapsed();
}

// Drives slower than the target.
// FUNCTION: SPEL 0x004045b0
void HoldBack(int record)
{
    int path = ChoosePath(record);
    DriveTo(record, path, g_waypoints[g_pathOptions[path].m_waypoint].m_position);
    if (g_objects[g_aiRecords[record].m_target].m_speed - 5.0f <
        g_objects[g_aiRecords[record].m_object].m_speed)
    {
        g_aiRecords[record].m_throttle = 0.0f;
        g_aiRecords[record].m_brake += g_timing.GetElapsed() * 400.0f;
        if (g_aiRecords[record].m_brake > 100.0f)
            g_aiRecords[record].m_brake = 100.0f;
    }
    DriveAiCar(record);
    g_aiRecords[record].m_stateTime += g_timing.GetElapsed();
}

// The step FRONT: drives one chunk ahead of the target.
// FUNCTION: SPEL 0x004046a0
void StepFront(int record)
{
    int chunk = g_objects[g_aiRecords[record].m_object].m_chunk;
    int targetChunk = g_objects[g_aiRecords[record].m_target].m_chunk;
    if (GetChunkDifference(chunk, targetChunk) <= 0)
    {
        g_aiRecords[record].m_lanePreference = 0;
        CatchUpWithTarget(record);
    }
    else if (GetChunkDifference(chunk, targetChunk) >= 2)
    {
        g_aiRecords[record].m_lanePreference = GetLaneTowardTarget(record);
        HoldBack(record);
    }
    else
    {
        g_aiRecords[record].m_lanePreference = GetLaneTowardTarget(record);
        FollowTarget(record);
        g_aiRecords[record].m_stepTime += g_timing.GetElapsed();
    }
}

// The step BESIDE: drives next to the target.
// FUNCTION: SPEL 0x00404760
void StepBeside(int record)
{
    int object = g_aiRecords[record].m_object;
    int target = g_aiRecords[record].m_target;
    int difference = GetChunkDifference(g_objects[object].m_chunk, g_objects[target].m_chunk);
    if (fabs(difference) < 1)
    {
        int bearing = GetBearing(object, g_objectTypes[g_objects[target].m_type].m_position);
        if ((bearing > 768 && bearing < 1280) || (bearing > 2816 && bearing < 3328))
        {
            FollowTarget(record);
            g_aiRecords[record].m_lanePreference = GetLaneTowardTarget(record);
            if (g_aiRecords[record].m_lanePreference == 1)
                g_aiRecords[record].m_lanePreference = 2;
            else if (g_aiRecords[record].m_lanePreference == 2)
                g_aiRecords[record].m_lanePreference = 1;
            g_aiRecords[record].m_stepTime += g_timing.GetElapsed();
            return;
        }
    }
    if (difference > 0)
    {
        g_aiRecords[record].m_lanePreference = 0;
        HoldBack(record);
    }
    else
    {
        g_aiRecords[record].m_lanePreference = 0;
        CatchUpWithTarget(record);
    }
}

// The step SIGN.
// FUNCTION: SPEL 0x004048a0
void StepSign(int record)
{
    g_aiRecords[record].m_lanePreference = GetLaneTowardTarget(record);
    FollowTarget(record);
    g_aiRecords[record].m_stepTime += g_timing.GetElapsed();
}

// The step MEGAPHONE.
// FUNCTION: SPEL 0x004048e0
void StepMegaphone(int record)
{
    g_aiRecords[record].m_lanePreference = 0;
    FollowTarget(record);
    g_aiRecords[record].m_stepTime += (g_timing.GetElapsed()); // the brackets are needed for the match
    if (g_aiRecords[record].m_target == g_playerObject)
        g_copRadio.Say(5, g_playerObject);
}

// The step STATUS.
// FUNCTION: SPEL 0x00404940
void StepStatus(int record)
{
    g_aiRecords[record].m_lanePreference = 0;
    FollowTarget(record);
    g_aiRecords[record].m_stepTime += g_timing.GetElapsed();
}

// The step INTO: drives into the side of the target.
// FUNCTION: SPEL 0x00404980
void StepInto(int record)
{
    int object = g_aiRecords[record].m_object;
    int target = g_aiRecords[record].m_target;
    if (g_objects[object].m_chunk == g_objects[target].m_chunk)
    {
        int bearing = GetBearing(object, g_objectTypes[g_objects[target].m_type].m_position);
        if ((bearing > 512 && bearing < 1536) || (bearing > 2560 && bearing < 3584))
        {
            g_aiRecords[record].m_lanePreference = GetLaneTowardTarget(record);
            FollowTarget(record);
            g_aiRecords[record].m_stepTime += g_timing.GetElapsed();
            return;
        }
    }
    if (g_objects[object].m_chunk < g_objects[target].m_chunk)
    {
        g_aiRecords[record].m_lanePreference = 0;
        CatchUpWithTarget(record);
    }
    else
    {
        g_aiRecords[record].m_lanePreference = 0;
        HoldBack(record);
    }
}

// Puts the police cars of the road blocks on a chunk: one of them when it has fewer than three lanes, and
// otherwise one on the first lane and one on the third. The test in the loop looks at the first two objects
// instead of these cars.
// FUNCTION: SPEL 0x00404a90
void PlaceSpareCops(int chunk)
{
    int lane;
    int side;
    int waypoint;
    int count;
    if (FindAiRecord(g_spareCops[0]) != -1 || FindAiRecord(g_spareCops[1]) != -1)
        return;
    if (g_isBritish == 1)
    {
        count = g_chunks[chunk].m_laneCount;
        side = 0;
    }
    else
    {
        count = g_chunks[chunk].m_oppositeLaneCount;
        side = 1;
    }
    if (count < 3)
    {
        if (count == 2)
            lane = rand() % 2;
        else
            lane = 0;
        waypoint = GetLaneWaypoint(chunk, lane, side);
        g_objectTypes[g_objects[g_spareCops[0]].m_type].m_position = g_waypoints[waypoint].m_position;
        g_objects[g_spareCops[0]].m_isOn = 1;
        g_objects[g_spareCops[0]].m_chunk = chunk;
        g_objects[g_spareCops[0]].m_flags |= 1;
        g_objects[g_spareCops[0]].m_waypoint = waypoint;
        AddRoadBlockCop(g_spareCops[0], g_playerObject);
        g_copRadio.Say(4, g_playerObject);
    }
    else
    {
        waypoint = GetLaneWaypoint(chunk, 0, side);
        g_objectTypes[g_objects[g_spareCops[0]].m_type].m_position = g_waypoints[waypoint].m_position;
        g_objects[g_spareCops[0]].m_isOn = 1;
        g_objects[g_spareCops[0]].m_handler = DropOnGround;
        g_objects[g_spareCops[0]].m_chunk = chunk;
        g_objects[g_spareCops[0]].m_waypoint = waypoint;
        g_objects[g_spareCops[0]].m_flags |= 1;
        waypoint = GetLaneWaypoint(chunk, 2, side);
        g_objectTypes[g_objects[g_spareCops[1]].m_type].m_position = g_waypoints[waypoint].m_position;
        g_objects[g_spareCops[1]].m_isOn = 1;
        g_objects[g_spareCops[1]].m_chunk = chunk;
        g_objects[g_spareCops[1]].m_handler = DropOnGround;
        g_objects[g_spareCops[1]].m_waypoint = waypoint;
        g_objects[g_spareCops[1]].m_flags |= 1;
        AddRoadBlockCop(g_spareCops[0], g_playerObject);
        AddRoadBlockCop(g_spareCops[1], g_playerObject);
        g_copRadio.Say(4, g_playerObject);
    }
    for (int i = 0; i < SPARE_COP_COUNT; i++)
    {
        if (g_objects[i].m_isOn == 1)
        {
            int current = g_objects[g_spareCops[i]].m_waypoint;
            int next = g_waypoints[current].m_ahead;
            if (next == -1)
                next = g_waypoints[current].m_behind;
            if (next != -1)
            {
                int bearing = GetBearing(g_spareCops[i], g_waypoints[next].m_position);
                g_objectTypes[g_objects[g_spareCops[i]].m_type].m_angle += bearing;
                g_objectTypes[g_objects[g_spareCops[i]].m_type].m_angle += 1024.0f;
            }
        }
    }
}

// Finds an empty piece of road at least 50 chunks ahead, with two lanes or more after it.
// FUNCTION: SPEL 0x00404f20
void PlaceRoadBlock(int chunk)
{
    int next;
    chunk = WrapChunk(chunk + 50);
    while (IsChunkOccupied(chunk) || IsChunkOccupied(WrapChunk(chunk - 1)) ||
           IsChunkOccupied(next = WrapChunk(chunk + 1)) ||
           (g_isBritish == 1 ? g_chunks[next].m_laneCount : g_chunks[next].m_oppositeLaneCount) <= 1)
        chunk = WrapChunk(chunk + 1);
    PlaceSpareCops(chunk);
}

// The step ROAD_BLOCK: only for the player, and it takes no time.
// FUNCTION: SPEL 0x00404fc0
void StepRoadBlock(int record)
{
    if (g_aiRecords[record].m_target == g_playerObject)
        PlaceRoadBlock(g_objects[g_aiRecords[record].m_target].m_chunk);
    g_aiRecords[record].m_step++;
    if (g_aiRecords[record].m_tactic[g_aiRecords[record].m_step].m_code == -1)
        g_aiRecords[record].m_state = 25;
}

// The step HANDBRAKE: turns the car across the road, two chunks ahead of the target.
// FUNCTION: SPEL 0x00405030
void StepHandbrake(int record)
{
    int object = g_aiRecords[record].m_object;
    int target = g_aiRecords[record].m_target;
    int difference = GetChunkDifference(g_objects[object].m_chunk, g_objects[target].m_chunk);
    if (difference < 2 && g_aiRecords[record].m_isHandbrakeOn == 0)
    {
        g_aiRecords[record].m_lanePreference = 0;
        CatchUpWithTarget(record);
        return;
    }
    int lane = GetLane(g_objects[object].m_chunk, g_objects[object].m_waypoint);
    int targetLane = GetLane(g_objects[target].m_chunk, g_objects[target].m_waypoint);
    if (lane != targetLane && g_aiRecords[record].m_isHandbrakeOn != 1)
    {
        if (difference == 2)
        {
            g_aiRecords[record].m_lanePreference = GetLaneTowardTarget(record);
            FollowTarget(record);
        }
        else
        {
            g_aiRecords[record].m_lanePreference = GetLaneTowardTarget(record);
            HoldBack(record);
        }
    }
    else if (difference != 2 && g_aiRecords[record].m_isHandbrakeOn != 1)
    {
        g_aiRecords[record].m_lanePreference = GetLaneTowardTarget(record);
        HoldBack(record);
    }
    else
    {
        g_aiRecords[record].m_isHandbrakeOn = 1;
        g_aiRecords[record].m_steer = 100.0f;
        SteerWhileSliding(record);
        g_aiRecords[record].m_stepTime += g_timing.GetElapsed();
    }
}

// The step PUSHING: drives next to the target and against it.
// FUNCTION: SPEL 0x00405170
void StepPushing(int record)
{
    int object = g_aiRecords[record].m_object;
    int target = g_aiRecords[record].m_target;
    int difference = GetChunkDifference(g_objects[object].m_chunk, g_objects[target].m_chunk);
    if (fabs(difference) < 2)
    {
        int bearing = GetBearing(object, g_objectTypes[g_objects[target].m_type].m_position);
        if ((bearing > 768 && bearing < 1280) || (bearing > 2816 && bearing < 3328))
        {
            FollowTarget(record);
            g_aiRecords[record].m_lanePreference = GetLaneTowardTarget(record);
            if (g_aiRecords[record].m_lanePreference == 1)
                g_aiRecords[record].m_lanePreference = 2;
            else if (g_aiRecords[record].m_lanePreference == 2)
                g_aiRecords[record].m_lanePreference = 1;
            g_aiRecords[record].m_stepTime += g_timing.GetElapsed();
            g_aiRecords[record].m_timer += g_timing.GetElapsed();
            return;
        }
    }
    if (difference > 0)
    {
        g_aiRecords[record].m_lanePreference = 0;
        HoldBack(record);
        g_aiRecords[record].m_timer = 0.0f;
    }
    else
    {
        g_aiRecords[record].m_lanePreference = 0;
        CatchUpWithTarget(record);
        g_aiRecords[record].m_timer = 0.0f;
    }
}

// The state of a police car that chases: runs the step of its tactic, and goes to the next one when
// the time is over. The last message gets the whole step, of which it prints the code.
// FUNCTION: SPEL 0x004052d0
void RunTactic(int record)
{
    if (record < 0 || record >= AI_RECORD_COUNT)
        FatalError("%s:%d Invalid entry in the FSM table %d", SOURCE, 1580, record);
    switch (g_aiRecords[record].m_tactic[g_aiRecords[record].m_step].m_code)
    {
    case STEP_FRONT:
        StepFront(record);
        break;
    case STEP_BESIDE:
        StepBeside(record);
        break;
    case STEP_SIGN:
        StepSign(record);
        break;
    case STEP_MEGAPHONE:
        StepMegaphone(record);
        break;
    case STEP_INTO:
        StepInto(record);
        break;
    case STEP_ROAD_BLOCK:
        StepRoadBlock(record);
        break;
    case STEP_HANDBRAKE:
        StepHandbrake(record);
        break;
    case STEP_PUSHING:
        StepPushing(record);
        break;
    case STEP_STATUS:
        StepStatus(record);
        break;
    default:
        FatalError("%s:%d Unknown tactic stage %d", SOURCE, 1614,
                   g_aiRecords[record].m_tactic[g_aiRecords[record].m_step]);
    }
    if (g_aiRecords[record].m_tactic[g_aiRecords[record].m_step].m_value < g_aiRecords[record].m_stepTime)
    {
        g_aiRecords[record].m_stepTime = 0.0f;
        g_aiRecords[record].m_step++;
        g_aiRecords[record].m_isHandbrakeOn = 0;
    }
}

// The state of a police car that gave up: it says so on the radio and drives on.
// FUNCTION: SPEL 0x00405410
void GiveUp(int record)
{
    g_copRadio.Say(2, 0);
    DriveAiCar(record);
}

// The state after an arrest or a chase: the police car leaves, not faster than 16 m/s.
// FUNCTION: SPEL 0x00405430
void DriveOff(int record)
{
    int object = g_aiRecords[record].m_object;
    g_objects[object].m_isOnTrack = 0;
    int path = ChoosePath(record);
    DriveTo(record, path, g_waypoints[g_pathOptions[path].m_waypoint].m_position);
    g_aiRecords[record].m_isHandbrakeOn = 0;
    if (g_objects[object].m_speed > 16.0f)
    {
        g_aiRecords[record].m_throttle = 0.0f;
        g_aiRecords[record].m_brake += g_timing.GetElapsed() * 200.0f;
        if (g_aiRecords[record].m_brake > 100.0f)
            g_aiRecords[record].m_brake = 100.0f;
    }
    DriveAiCar(record);
    g_aiRecords[record].m_stateTime += g_timing.GetElapsed();
}

// The last state: the police car lets go of its record.
// FUNCTION: SPEL 0x00405520
void EndChase(int record)
{
    g_objects[g_aiRecords[record].m_object].m_isOn = 0;
    if (g_aiRecords[record].m_target == g_playerObject)
    {
        g_timeSinceChase = 1.0f;
    }
    else
    {
        int racer = FindAiRecord(g_aiRecords[record].m_target);
        if (racer == -1)
            FatalError("%s:%d Target object is not a racer", SOURCE, 1746);
        g_aiRecords[racer].m_timeSinceChase = 1.0f;
    }
    FreeAiRecord(record);
}

// Whether the target almost stands still, close to the police car.
// FUNCTION: SPEL 0x004055c0
int HasCaughtTarget(int record)
{
    int object = g_aiRecords[record].m_object;
    int target = g_aiRecords[record].m_target;
    float speed = g_objects[target].m_speed;
    float sideSpeed = g_objects[target].m_sideSpeed;
    if (sideSpeed * sideSpeed + speed * speed < 50.0f)
    {
        float x = g_objectTypes[g_objects[object].m_type].m_position.x -
                  g_objectTypes[g_objects[target].m_type].m_position.x;
        float z = g_objectTypes[g_objects[object].m_type].m_position.z -
                  g_objectTypes[g_objects[target].m_type].m_position.z;
        if (z * z + x * x < 25000.0f)
            return 1;
    }
    return 0;
}

// Stands still in a road block and leaves when the player is far enough past it.
// FUNCTION: SPEL 0x00405680
void HoldRoadBlock(int record)
{
    int object = g_aiRecords[record].m_object;
    g_objects[object].SlowDown(5.0f);
    g_objects[object].SlowSideways(5.0f);
    g_objects[object].SlowTurn(5.0f);
    if (GetChunkDifference(g_objects[object].m_chunk, g_objects[g_playerObject].m_chunk) < -g_visibleChunks)
    {
        FreeAiRecord(record);
        g_objects[object].m_isOn = 0;
        g_objects[object].m_frameHandler = 0;
    }
}

// Arrests the target. All police cars that chase it stop.
// FUNCTION: SPEL 0x00405780
void Arrest(int record)
{
    int racer = -1;
    int i;
    g_aiRecords[record].m_timer = 0.0f;
    if (g_aiRecords[record].m_target == g_playerObject)
    {
        if (g_gameState == 0)
        {
            SetGameState(8);
            g_copRadio.Say(3, g_playerObject);
        }
    }
    else
    {
        for (i = 0; i < g_opponentCount; i++)
            if (g_aiRecords[i].m_object == g_aiRecords[record].m_target)
                racer = i;
        if (racer == -1)
            FatalError("An illegal racer was arrested in %s %d", SOURCE, 1894);
        g_aiRecords[racer].m_state = 7;
    }
    for (i = OPPONENT_COUNT; i < AI_RECORD_COUNT; i++)
        if (g_aiRecords[i].m_target == g_aiRecords[record].m_target)
            g_aiRecords[i].m_state = 6;
}

// Stands still next to the target that it caught.
// FUNCTION: SPEL 0x00405850
void StandStill(int record)
{
    int object = g_aiRecords[record].m_object;
    float& sideSpeed = g_objects[object].m_sideSpeed;
    sideSpeed -= g_timing.GetElapsed() * g_objects[object].m_sideSpeed * 5.0f;
    float& speed = g_objects[object].m_speed;
    speed -= g_timing.GetElapsed() * g_objects[object].m_speed * 5.0f;
    float& turnSpeed = g_objects[object].m_turnSpeed;
    turnSpeed -= g_timing.GetElapsed() * g_objects[object].m_turnSpeed * 5.0f;
}

// SYNTHETIC: SPEL 0x00405900
// $CRT_CPP_Initializer
