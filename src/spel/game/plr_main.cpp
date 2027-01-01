// What the player has: money, bonuses and the place in the race. Original file:
// RED\Game\prog\plr_main.cpp. Names are ours.
//
// FatalError gets the path and the line of the original source, so they are written out here.
#include <iostream>

// GLOBAL: SPEL 0x0054cfe9
// _Ios_init

// GLOBAL: SPEL 0x0054cfe8
// _Wios_init

#include <windows.h>

#include "../dxdraw/initlib.h"
#include "../engine/collision.h"
#include "../engine/math3d.h"
#include "../engine/object.h"
#include "../engine/object3d.h"
#include "ai.h"
#include "gm_clock.h"
#include "plr_car.h"
#include "plr_main.h"
#include "settings.h"
#include "tob_main.h"

void MakeSparks(Vector3 position, Vector3 speed); // 0x004329a0

#define SOURCE "D:\\Work\\RED\\Game\\prog\\plr_main.cpp"

const int MAX_MONEY = 999999;

// GLOBAL: SPEL 0x0054cff8
int g_playerDamage;

// GLOBAL: SPEL 0x0054d000
int g_money;

// By its use not a place, but how many speed cameras the player knocked down: EndFinish sets it, and
// the menu gets it as "radarbonus".
// GLOBAL: SPEL 0x0054d004
int g_finishPosition;

// GLOBAL: SPEL 0x0054d008
int g_timeBonus;

// GLOBAL: SPEL 0x0054d00c
int g_turboAmount;

// GLOBAL: SPEL 0x0054d010
int g_unk0x0054d010;

// Its start-up function (0x0043c020) stands between those of this file.
// GLOBAL: SPEL 0x0054d018
PlayerMotion g_playerMotion;

// GLOBAL: SPEL 0x0054d030
int g_isFinished = 0;

// The time that the race took.
// GLOBAL: SPEL 0x0054d038
int g_raceTime = 0;

// The place of the player in the race. 0 is the first.
// GLOBAL: SPEL 0x0054d03c
int g_playerPosition = 0;

// 1 with difficulty 0, the easiest: hits do half the damage of difficulty 1, and some of the AI cars are slower.
// Nothing reads it.
// GLOBAL: SPEL 0x00516e18
int g_isEasy = 0;

// The counterpart of t_ai_state::m_chunksDriven.
// GLOBAL: SPEL 0x0054d04c
int g_playerChunksDriven = 0;

// The damage of the parts of the player's car.
// GLOBAL: SPEL 0x0054d054
float g_playerDamageValues[DAMAGE_REGION_COUNT] = {0.0f};

// GLOBAL: SPEL 0x0054d074
int g_playerDamageMeshes[DAMAGE_REGION_COUNT] = {0};

// Only UpdateTurboTime uses it.
// GLOBAL: SPEL 0x0054d094
int g_turboTime = 0;

void FUN_0043c0f0();
void FUN_0043c2c0();
void ResetUnk0x0054d010();
void FUN_0043c400();
void CreateRaceTimer();

// Nothing calls it.
// FUNCTION: SPEL 0x0043c040
void CheckRange(const char* file, int line, int value, int minimum, int maximum)
{
    if (value < minimum || value > maximum)
        FatalError("%s (%d) incorrect value set\nvalue=%d, (min_value:%d, max_value:%d)!", file, line, value,
                   minimum, maximum);
}

// This one and the next few lie between plr_car.cpp and plr_main.cpp. They work like the others
// here, so the file is LIKELY.
// A value above the maximum becomes the maximum, one below the minimum becomes the minimum.
// FUNCTION: SPEL 0x0043c070
void Clamp(int* value, int minimum, int maximum)
{
    if (*value < minimum)
        *value = minimum;
    else if (*value > maximum)
        *value = maximum;
}

// Called at the start of a race.
// FUNCTION: SPEL 0x0043c090
void ResetPlayer()
{
    ResetUnk0x0054d010();
    FUN_0043c400();
    FUN_0043c2c0();
    FUN_0043c0f0();
    CreateRaceTimer();
    g_isEasy = g_difficulty == 0;
    g_playerChunksDriven = 0;
    g_objects[g_playerObject].m_previousChunk = g_objects[g_playerObject].m_chunk;
}

// FUNCTION: SPEL 0x0043c0f0
void FUN_0043c0f0()
{
}

// FUNCTION: SPEL 0x0043c100
int GetTurboAmount()
{
    return g_turboAmount;
}

// FUNCTION: SPEL 0x0043c110
void SetTurboAmount(int value)
{
    g_turboAmount = value;
    Clamp(&g_turboAmount, 0, 100);
}

// FUNCTION: SPEL 0x0043c130
void AddTurboAmount(int value)
{
    g_turboAmount += value;
    Clamp(&g_turboAmount, 0, 100);
}

// FUNCTION: SPEL 0x0043c160
void SubtractTurboAmount(int value)
{
    g_turboAmount -= value;
    Clamp(&g_turboAmount, 0, 100);
}

// FUNCTION: SPEL 0x0043c190
void UpdateTurboTime()
{
    if (g_turboLevel)
    {
        int now = GetTickCount();
        if (now - g_turboTime >= 10000)
            g_turboTime = now;
    }
}

// The money for the place in the race.
// FUNCTION: SPEL 0x0043c1c0
int GetPrizeMoney()
{
    int prizes[7] = {55000, 35000, 15000, 0};
    if (g_playerPosition < 0 || g_playerPosition >= g_opponentCount + 1)
        FatalError("%s (%d) Illegal index player position! \n Index was: %d", SOURCE, 213, g_playerPosition);
    int prize = prizes[g_playerPosition];
    if (g_stage == g_stageCount - 1)
        prize *= 4;
    if (g_playerPosition == g_opponentCount && !g_difficulty)
        prize = 5000;
    return prize;
}

// FUNCTION: SPEL 0x0043c260
void SetFinishPosition(int value)
{
    g_finishPosition = value;
    Clamp(&g_finishPosition, 0, 30);
}

// FUNCTION: SPEL 0x0043c280
int GetFinishPosition()
{
    return g_finishPosition;
}

// FUNCTION: SPEL 0x0043c290
void SetTimeBonus(int value)
{
    g_timeBonus = value;
    Clamp(&g_timeBonus, 0, MAX_MONEY);
}

// FUNCTION: SPEL 0x0043c2b0
int GetTimeBonus()
{
    return g_timeBonus;
}

// Called at the start of a race.
// FUNCTION: SPEL 0x0043c2c0
void FUN_0043c2c0()
{
}

// FUNCTION: SPEL 0x0043c2d0
int GetMoney()
{
    return g_money;
}

// FUNCTION: SPEL 0x0043c2e0
void SetMoney(int value)
{
    g_money = value;
    Clamp(&g_money, 0, MAX_MONEY);
}

// FUNCTION: SPEL 0x0043c300
void AddMoney(int value)
{
    g_money += value;
    Clamp(&g_money, 0, MAX_MONEY);
}

// FUNCTION: SPEL 0x0043c330
void SubtractMoney(int value)
{
    g_money -= value;
    Clamp(&g_money, 0, MAX_MONEY);
}

// FUNCTION: SPEL 0x0043c360
void ResetUnk0x0054d010()
{
    g_unk0x0054d010 = 100;
}

// FUNCTION: SPEL 0x0043c370
int GetUnk0x0054d010()
{
    return g_unk0x0054d010;
}

// FUNCTION: SPEL 0x0043c380
void SetUnk0x0054d010(int value)
{
    g_unk0x0054d010 = value;
    Clamp(&g_unk0x0054d010, 0, 100);
}

// FUNCTION: SPEL 0x0043c3a0
void AddUnk0x0054d010(int value)
{
    g_unk0x0054d010 += value;
    Clamp(&g_unk0x0054d010, 0, 100);
}

// FUNCTION: SPEL 0x0043c3d0
void SubtractUnk0x0054d010(int value)
{
    g_unk0x0054d010 -= value;
    Clamp(&g_unk0x0054d010, 0, 100);
}

// Called at the start of a race.
// FUNCTION: SPEL 0x0043c400
void FUN_0043c400()
{
}

// FUNCTION: SPEL 0x0043c410
int GetPlayerDamage()
{
    return g_playerDamage;
}

// FUNCTION: SPEL 0x0043c420
void SetPlayerDamage(int value)
{
    g_playerDamage = value;
    Clamp(&g_playerDamage, 0, 100);
}

// Sparks fly away from the place where the player's car was hit. Nothing calls it.
// FUNCTION: SPEL 0x0043c440
void MakeHitSparks()
{
    if (!g_collision.m_isHit)
        FatalError("%s(%d) :collision not active error\n", SOURCE, 438);

    Vector3 position = g_playerMotion.m_position;
    Vector3 place = g_collision.m_place;
    int angle = (int)g_objectTypes[g_objects[g_playerObject].m_type].m_angle;
    Vector3 turned;
    turned.x = Cosine(angle) * place.x - Sine(angle) * place.z;
    turned.y = 0.0f;
    turned.z = Sine(angle) * place.x + Cosine(angle) * place.z;
    position += turned;
    float length = Magnitude(turned);
    Vector3 speed = turned / length;
    position.y += 3.0f;
    MakeSparks(position, speed);
}

// FUNCTION: SPEL 0x0043c5b0
void AddPlayerDamage(int value)
{
    if (!g_isBonusInvulnerable && !g_gameState && !g_isInvulnerable)
    {
        g_playerDamage += value;
        Clamp(&g_playerDamage, 0, 100);
    }
}

// This one and the next three lie between plr_main.cpp and snd_main.cpp, so the file is a guess.
// FUNCTION: SPEL 0x0043c5f0
void SubtractPlayerDamage(int value)
{
    g_playerDamage -= value;
    Clamp(&g_playerDamage, 0, 100);
}

// FUNCTION: SPEL 0x0043c620
void CreateRaceTimer()
{
    CreateTimer(3, 0x0fffffff, 0);
}

// FUNCTION: SPEL 0x0043c640
void StartRaceTimer()
{
    ResetTimer(3);
}

// FUNCTION: SPEL 0x0043c650
void StopRaceTimer()
{
    g_raceTime = GetTimer(3);
    PauseTimer(3);
}

// SYNTHETIC: SPEL 0x0043c670
// $CRT_CPP_Initializer
