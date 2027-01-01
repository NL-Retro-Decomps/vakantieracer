// The paths. Original file: RED\Game\prog\pth_main.cpp. The names are ours.
//
// FatalError gets the path and the line of the original source, so they are written out here.
#include <stdio.h>
#include <string> // the original has its start-up function here (0x0044da60)
#include <windows.h>

#include "../dxdraw/initlib.h"
#include "../engine/timing.h"
#include "paths.h"
#include "plr_car.h"
#include "settings.h"

#define SOURCE "D:\\Work\\RED\\Game\\prog\\pth_main.cpp"

const int ACTIVE_PATH_COUNT = 20;
const int PATH_TYPE_COUNT = 13;

struct ActivePath
{
    int m_isActive;
    PathState m_state;
};

struct PathType
{
    void (*m_init)(int path);
    int (*m_start)(int path);
    int (*m_update)(PathState* state); // not 0 at the end of the path
    void (*m_end)(PathState* state);
    void (*m_free)(int path);
};

int UpdateNothing(PathState* state);

void InitCopPath(int path);                 // 0x0044c4b0
void FreeCopPath(int path);                 // 0x0044c620
int StartCopPath(int path);                 // 0x0044c640
int UpdateCameraPath(PathState* state);     // 0x0044c390
void EndCameraPath(PathState* state);       // 0x0044c140
void InitHelicopterPath(int path);          // 0x0044c780
void FreeHelicopterPath(int path);          // 0x0044c960
int StartHelicopterPath(int path);          // 0x0044c9c0
void EndHelicopterPath(PathState* state);   // 0x0044ca40
int UpdateHelicopterPath(PathState* state); // 0x0044ca90
void InitPlanePath(int path);               // 0x0044da90
void FreePlanePath(int path);               // 0x0044db60
int StartPlanePath(int path);               // 0x0044db80
void EndPlanePath(PathState* state);        // 0x0044dc00
int UpdatePlanePath(PathState* state);      // 0x0044dc50
void InitRondPath(int path);                // 0x0044de10
void FreeRondPath(int path);                // 0x0044ded0
int StartRondPath(int path);                // 0x0044def0
void EndRondPath(PathState* state);         // 0x0044df70
int UpdateRondPath(PathState* state);       // 0x0044dfa0
void InitTrainPath(int path);               // 0x0044e150
void FreeTrainPath(int path);               // 0x0044e220
int StartTrainPath(int path);               // 0x0044e240
void EndTrainPath(PathState* state);        // 0x0044e2c0
int UpdateTrainPath(PathState* state);      // 0x0044e310
void InitTrafficPath(int path);             // 0x0044e550
void FreeTrafficPath(int path);             // 0x0044e730
int StartTrafficPath(int path);             // 0x0044e750
void EndTrafficPath(PathState* state);      // 0x0044e7d0
int UpdateTrafficPath(PathState* state);    // 0x0044e820
void InitJoinPath(int path);                // 0x0044ec30
void FreeJoinPath(int path);                // 0x0044ee80
int StartJoinPath(int path);                // 0x0044eea0
int StartOppositeJoinPath(int path);        // 0x0044efb0

// GLOBAL: SPEL 0x00501238
PathType g_pathTypes[PATH_TYPE_COUNT] = {
    {0, 0, UpdateNothing, 0, 0},
    {0, StartCameraPath, UpdateCameraPath, EndCameraPath, 0},
    {InitCopPath, StartCopPath, 0, 0, FreeCopPath},
    {InitRondPath, StartRondPath, UpdateRondPath, EndRondPath, FreeRondPath},
    {InitTrainPath, StartTrainPath, UpdateTrainPath, EndTrainPath, FreeTrainPath},
    {InitHelicopterPath, StartHelicopterPath, UpdateHelicopterPath, EndHelicopterPath, FreeHelicopterPath},
    {InitTrafficPath, StartTrafficPath, UpdateTrafficPath, EndTrafficPath, FreeTrafficPath},
    {InitPlanePath, StartPlanePath, UpdatePlanePath, EndPlanePath, FreePlanePath},
    {InitCopPath, StartCopPath, 0, 0, FreeCopPath},
    {InitJoinPath, StartJoinPath, 0, 0, FreeJoinPath},
    {InitJoinPath, StartOppositeJoinPath, 0, 0, FreeJoinPath},
    {0, 0, 0, 0, 0},
    {0, 0, 0, 0, 0},
};

// The piece of road where the player was the last time that StartPaths ran.
// GLOBAL: SPEL 0x0050133c
int g_pathChunk = -1;

// GLOBAL: SPEL 0x0055af18
ActivePath g_activePaths[ACTIVE_PATH_COUNT] = {0};

// GLOBAL: SPEL 0x0055b238
Path g_paths[PATH_COUNT] = {0};

// GLOBAL: SPEL 0x00563438
int g_pathCount = 0;

// GLOBAL: SPEL 0x0056343c
int g_pathLap = 0;

// Only checks the index.
// FUNCTION: SPEL 0x0044ce20
int FindPath(int index)
{
    if (index < 0 || index >= g_pathCount)
        FatalError("%s (%d) Path does not exist! \nIndex: %d", SOURCE, 72, index);
    return index;
}

// The file is not closed. One message misses the path and the line.
// FUNCTION: SPEL 0x0044ce50
void ReadPaths()
{
    char name[32];
    wsprintf(name, "etappe%d.pth", g_stage);
    FILE* file = fopen(name, "rb");
    if (file == 0)
    {
        g_pathCount = 0;
        return;
    }

    int version;
    fread(&version, sizeof(version), 1, file);
    if (version != -1)
        FatalError("%s (%d) Incorrect version path file.\nversion: %d track: %d ", SOURCE, 107, version, g_stage);

    fread(&g_pathCount, sizeof(g_pathCount), 1, file);
    if (g_pathCount > PATH_COUNT)
        FatalError("(%s):%d Too many paths in use (%d), max is %d", SOURCE, 114, g_pathCount, PATH_COUNT);

    for (int i = 0; i < g_pathCount; i++)
    {
        fread(&g_paths[FindPath(i)].m_chunk, sizeof(int), 1, file);
        fread(&g_paths[FindPath(i)].m_lastChunk, sizeof(int), 1, file);
        fread(&g_paths[FindPath(i)].m_type, sizeof(int), 1, file);
        fread(&g_paths[FindPath(i)].m_lap, sizeof(int), 1, file);
        fread(&g_paths[FindPath(i)].m_time, sizeof(int), 1, file);
        fread(&g_paths[FindPath(i)].m_pointCount, sizeof(int), 1, file);
        if (g_paths[FindPath(i)].m_pointCount >= PATH_POINT_COUNT)
            FatalError("%s (%d) Not enough memory allocated for path points!n\t\t\t\t\t\tPath nr: %d Path type: %d, Nr "
                       "path points: %d",
                       i, g_paths[FindPath(i)].m_type, g_paths[FindPath(i)].m_pointCount);
        fread(g_paths[FindPath(i)].m_points, sizeof(PathPoint), g_paths[FindPath(i)].m_pointCount, file);
    }
}

// FUNCTION: SPEL 0x0044d0a0
void InitPaths()
{
    int i;
    ReadPaths();
    for (i = 0; i < ACTIVE_PATH_COUNT; i++)
        g_activePaths[i].m_isActive = 0;
    for (i = 0; i < g_pathCount; i++)
    {
        g_paths[FindPath(i)].m_isBusy = 0;
        g_paths[i].m_object = -1;
        if (g_pathTypes[g_paths[i].m_type].m_init)
            g_pathTypes[g_paths[i].m_type].m_init(i);
    }
}

// FUNCTION: SPEL 0x0044d120
void FreePaths()
{
    for (int i = 0; i < g_pathCount; i++)
        if (g_pathTypes[g_paths[i].m_type].m_free)
            g_pathTypes[g_paths[i].m_type].m_free(i);
}

// Gives every piece between two points the same number of steps.
// FUNCTION: SPEL 0x0044d160
void RoundSteps(PathState* state)
{
    if (state->m_isClosed)
    {
        int count = g_paths[FindPath(state->m_path)].m_pointCount;
        state->m_stepCount = state->m_stepCount / count * count;
    }
    else
    {
        int count = g_paths[FindPath(state->m_path)].m_pointCount - 1;
        state->m_stepCount = state->m_stepCount / count * count;
    }
}

float BlendPath(float* values, int step, int stepCount);
float Power(float base, int exponent);

// The place on a smooth line through the points of a path, in Hermite's way.
// FUNCTION: SPEL 0x0044d1c0
Vector3 GetPathPosition(int index, int stepCount, int step, float tension, int isClosed)
{
    Path path = g_paths[FindPath(index)];
    Vector3 position;
    if (g_paths[FindPath(index)].m_pointCount <= 0)
        FatalError("%s (%d) Path contains no points! \nIndex path: %d", SOURCE, 293, index);
    if (g_paths[FindPath(index)].m_pointCount == 1)
    {
        position = Vector3(path.m_points[0].m_x, path.m_points[0].m_y, path.m_points[0].m_z);
        return position;
    }

    int pieceCount;
    if (isClosed)
        pieceCount = g_paths[FindPath(index)].m_pointCount;
    else
        pieceCount = g_paths[FindPath(index)].m_pointCount - 1;
    int pieceSteps = stepCount / pieceCount;

    int point = step / pieceSteps;
    if (isClosed)
    {
        if (point > g_paths[FindPath(index)].m_pointCount - 1)
            point = g_paths[FindPath(index)].m_pointCount - 1;
    }
    else
    {
        if (point > g_paths[FindPath(index)].m_pointCount - 2)
            point = g_paths[FindPath(index)].m_pointCount - 2;
    }
    int pieceStep = step - point * pieceSteps;
    if (pieceStep < 0)
        pieceStep = 0;
    if (pieceStep >= pieceSteps)
        pieceSteps = pieceStep + 1;

    int previous = point - 1;
    int next = point + 1;
    int afterNext = point + 2;
    if (isClosed)
    {
        if (previous < 0)
            previous = g_paths[FindPath(index)].m_pointCount - 1;
        if (next > g_paths[FindPath(index)].m_pointCount - 1)
        {
            next = 0;
            afterNext = 1;
        }
        else if (afterNext > g_paths[FindPath(index)].m_pointCount - 1)
            afterNext = 0;
    }
    else
    {
        if (previous < 0)
            previous = 0;
        if (next > g_paths[FindPath(index)].m_pointCount - 1)
            next = g_paths[FindPath(index)].m_pointCount - 1;
        if (afterNext > g_paths[FindPath(index)].m_pointCount - 1)
            afterNext = g_paths[FindPath(index)].m_pointCount - 1;
    }

    // two values and the slopes there
    float values[4];
    values[0] = path.m_points[point].m_x;
    values[1] = path.m_points[next].m_x;
    values[2] = (path.m_points[next].m_x - path.m_points[previous].m_x) * tension;
    values[3] = (path.m_points[afterNext].m_x - path.m_points[point].m_x) * tension;
    position.x = BlendPath(values, pieceStep, pieceSteps);
    values[0] = path.m_points[point].m_y;
    values[1] = path.m_points[next].m_y;
    values[2] = (path.m_points[next].m_y - path.m_points[previous].m_y) * tension;
    values[3] = (path.m_points[afterNext].m_y - path.m_points[point].m_y) * tension;
    position.y = BlendPath(values, pieceStep, pieceSteps);
    values[0] = path.m_points[point].m_z;
    values[1] = path.m_points[next].m_z;
    values[2] = (path.m_points[next].m_z - path.m_points[previous].m_z) * tension;
    values[3] = (path.m_points[afterNext].m_z - path.m_points[point].m_z) * tension;
    position.z = BlendPath(values, pieceStep, pieceSteps);
    return position;
}

// values has the two places and then the two slopes. The brackets in slope1 matter for the order of
// the code.
// FUNCTION: SPEL 0x0044d5d0
float BlendPath(float* values, int step, int stepCount)
{
    if (step > stepCount)
        FatalError(" (%d) [%s] t(%d) bigger then number of steps(%d)", 224, SOURCE, step, stepCount);
    float t = (float)step / stepCount;
    float place0 = (2 * Power(t, 3)) - (3 * Power(t, 2)) + 1;
    float place1 = (-2 * Power(t, 3)) + (3 * Power(t, 2));
    float slope0 = Power(t, 3) - (2 * Power(t, 2)) + t;
    float slope1 = (Power(t, 3)) - (Power(t, 2));
    return values[0] * place0 + values[1] * place1 + values[2] * slope0 + values[3] * slope1;
}

// FUNCTION: SPEL 0x0044d6c0
float Power(float base, int exponent)
{
    float result = base;
    for (; exponent > 1; exponent--)
        result *= base;
    return result;
}

// FUNCTION: SPEL 0x0044d6e0
int UpdateNothing(PathState* state)
{
    return 1;
}

// FUNCTION: SPEL 0x0044d6f0
int UpdatePath(PathState* state)
{
    if (state->m_isRunning == 0)
        return 0;
    if (state->m_path < 0 || state->m_path >= g_pathCount)
        FatalError("%s (%d) Path does not exist! \nPath: %d, paths available: %d", SOURCE, 478, state->m_path,
                   g_pathCount);
    int type = g_paths[FindPath(state->m_path)].m_type;
    if (type < 0 || type >= PATH_TYPE_COUNT)
        FatalError("%s (%d) Unknown path type! \nPath: %d, path type: %d", SOURCE, 486, state->m_path, type);
    if (g_pathTypes[type].m_update == 0)
        FatalError("%s (%d) NULL pointer for path handling function! \nPath: %d, path type: %d", SOURCE, 493,
                   state->m_path, type);
    return g_pathTypes[type].m_update(state);
}

// FUNCTION: SPEL 0x0044d7b0
int FindFreeActivePath()
{
    for (int i = 0; i < ACTIVE_PATH_COUNT; i++)
        if (g_activePaths[i].m_isActive == 0)
            return i;
    return -1;
}

// FUNCTION: SPEL 0x0044d7d0
int AddActivePath(PathState* state)
{
    int index = FindFreeActivePath();
    if (index == -1)
        return -1;
    g_activePaths[index].m_state = *state;
    int path = g_activePaths[index].m_state.m_path;
    g_activePaths[index].m_state.m_stepCount = (int)(g_paths[path].m_time * 0.001f / g_timing.GetElapsed());
    g_activePaths[index].m_state.m_step = 0;
    if (g_paths[path].m_time == 0)
        FatalError("%s (%d) Time not set for path %d", SOURCE, 565, path);
    g_activePaths[index].m_isActive = 1;
    RoundSteps(&g_activePaths[index].m_state);
    return index;
}

// FUNCTION: SPEL 0x0044d890
void EndActivePath(int index)
{
    if (index < 0 || index >= ACTIVE_PATH_COUNT)
        FatalError("%s (%d) Illegal index active path! \nIndex: %d", SOURCE, 597, index);
    int type = g_paths[FindPath(g_activePaths[index].m_state.m_path)].m_type;
    if (type < 0 || type >= PATH_TYPE_COUNT)
        FatalError("%s (%d) Incorrect path type: %d", SOURCE, 605, type);
    if (g_pathTypes[type].m_end)
        g_pathTypes[type].m_end(&g_activePaths[index].m_state);
    g_activePaths[index].m_isActive = 0;
}

// FUNCTION: SPEL 0x0044d930
void UpdateActivePaths()
{
    for (int i = 0; i < ACTIVE_PATH_COUNT; i++)
        if (g_activePaths[i].m_isActive && UpdatePath(&g_activePaths[i].m_state))
            EndActivePath(i);
}

// Starts the paths that begin where the player is, each one once in a lap.
// FUNCTION: SPEL 0x0044d970
void StartPaths()
{
    if (g_pathChunk != g_playerChunk)
    {
        g_pathChunk = g_playerChunk;
        if (g_pathLap != g_lap)
        {
            for (int i = 0; i < g_pathCount; i++)
                g_paths[i].m_isBusy = 0;
            g_pathLap = g_lap;
        }
        for (int i = 0; i < g_pathCount; i++)
            if (g_paths[i].m_chunk != 0 && g_paths[i].m_chunk == g_playerChunk &&
                (g_paths[i].m_lap == g_lap + 1 || g_paths[i].m_lap == 0) && g_paths[i].m_isBusy == 0)
            {
                int type = g_paths[i].m_type;
                if (type < 0 || type >= PATH_TYPE_COUNT)
                    FatalError("%s (%d) Incorrect path type: %d", SOURCE, 701, type);
                if (g_pathTypes[type].m_start && g_pathTypes[type].m_start(i))
                    g_paths[i].m_isBusy++;
            }
    }
    else
        g_pathChunk = g_playerChunk;
}

// SYNTHETIC: SPEL 0x0044da60
// $CRT_CPP_Initializer
