// What the player has, and the time of the race. Defined in plr_main.cpp; the names are ours.
#ifndef PLR_MAIN_H
#define PLR_MAIN_H

#include "ai.h"

extern int g_playerDamage; // 0x0054cff8, 0 to 100
extern int g_turboAmount; // 0x0054d00c
extern int g_isFinished;                                // 0x0054d030
extern int g_raceTime;                                  // 0x0054d038
extern int g_playerChunksDriven;                        // 0x0054d04c
extern float g_playerDamageValues[DAMAGE_REGION_COUNT]; // 0x0054d054
extern int g_playerDamageMeshes[DAMAGE_REGION_COUNT];   // 0x0054d074

void ResetPlayer();
int GetTurboAmount();
void SetTurboAmount(int value);
void AddTurboAmount(int value);
void AddUnk0x0054d010(int value);
void SetFinishPosition(int value);
int GetFinishPosition();
void SetTimeBonus(int value);
int GetTimeBonus();
int GetMoney();
int GetPrizeMoney();
void SetMoney(int value);
void AddMoney(int value);
int GetPlayerDamage();
void SetPlayerDamage(int value);
void AddPlayerDamage(int value);
void SubtractPlayerDamage(int value);
void StartRaceTimer();
void StopRaceTimer();

#endif
