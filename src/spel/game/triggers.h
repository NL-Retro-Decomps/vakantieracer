// The triggers in the road: what happens when the player's car passes them. The names are ours.
#ifndef TRIGGERS_H
#define TRIGGERS_H

const int MAX_LAP_TIMES = 999;
const int MAX_TIME_CHECKS = 10;

extern int g_lastTimeCheckCount;                // 0x004feee0
extern int g_lapTimes[MAX_LAP_TIMES];           // 0x0054d348
extern int g_timeChecks[MAX_TIME_CHECKS];       // 0x0054e314
extern int g_recordTimeChecks[MAX_TIME_CHECKS]; // 0x0054e33c
extern int g_lapTimeDifference;                 // 0x0054e3e4
extern int g_isCheckpointPassed; // 0x0054e3ec
extern int g_timeCheckCount;                    // 0x0054e3e8
extern int g_timeLeft;                          // 0x0054e3f0

void TriggerFinish(int object);      // 0x004405f0
void TriggerFinishValid(int object); // 0x004406c0
void StartFogChange();
void TriggerFog(int object);         // 0x00440790
void TriggerFogEnd(int object);      // 0x004407e0
void TriggerNothing(int object);     // 0x00441240
void TriggerSpeedCamera(int object); // 0x00441250
void TriggerLimit50(int object);     // 0x004412b0
void TriggerLimit70(int object);     // 0x004412c0
void TriggerLimit100(int object);    // 0x004412d0
void TriggerLimit120(int object);    // 0x004412e0
void TriggerUnk7(int object);        // 0x004412f0
void TriggerPlace48(int object);     // 0x00441320
void TriggerPlace49(int object);     // 0x00441330
void TriggerPlace50(int object);     // 0x00441340
void TriggerPlace51(int object);     // 0x00441350
void TriggerPlace52(int object);     // 0x00441360
void TriggerPlace53(int object);     // 0x00441370
void TriggerPlace54(int object);     // 0x00441380
void TriggerPlace55(int object);     // 0x00441390
void TriggerPlace56(int object);     // 0x004413a0
void TriggerPlace57(int object);     // 0x004413b0
void TriggerStart(int object);       // 0x00441470
void TriggerRepair(int object);      // 0x00441540
void TriggerCheckpoint(int object);  // 0x004416d0
void TriggerZeroChunk(int object);   // 0x004417e0

#endif
