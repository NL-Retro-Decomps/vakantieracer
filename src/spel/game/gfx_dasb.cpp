// What is drawn over the race: the times, the gauges and the messages. Original file:
// RED\Game\prog\Gfx_dasb.cpp. The ones before 0x0042c400 lie between gfx_asci.cpp and it and the
// ones after 0x0042c450 between it and gfx_flag.cpp, so for these the file is a guess. The names
// are ours; the program itself calls DrawDashboard draw_dashboard. That is the only one that the rest
// of the game calls. It uses FUN_0042aed0 and DrawPlayerChunk; the others are never reached.
//
// FatalError gets the path and the line of the original source, so they are written out here.
#include <iostream>

// GLOBAL: SPEL 0x0051a7c9
// _Ios_init

// GLOBAL: SPEL 0x0051a7c8
// _Wios_init

#include <windows.h>

#include "../davisupportlib/format.h"
#include "../dxdraw/ascii.h"
#include "../dxdraw/font.h"
#include "../dxdraw/initlib.h"
#include "../dxdraw/sprite.h"
#include "../inputlib/cinputmanager.h"
#include "ai.h"
#include "events.h"
#include "gfx_asci.h"
#include "gfx_main.h"
#include "gm_body.h"
#include "gm_clock.h"
#include "lan_main.h"
#include "plr_car.h"
#include "plr_main.h"
#include "settings.h"
#include "tob_main.h"
#include "triggers.h"
#include "vehicles.h"

#define SOURCE "D:\\Work\\RED\\Game\\prog\\Gfx_dasb.cpp"

// A time in milliseconds, for "%02d:%02d:%d".
#define SPLIT_TIME(time) (time) / 1000 / 60, (time) / 1000 % 60, (time) / 100 % 10

const int NO_RECORD = 0xfffffff;
const int CAMERA_BONUS = 2000;

// GLOBAL: SPEL 0x004f853c
int g_shownMessage = -1;

// When DrawCountdown saw that a checkpoint was passed. Nothing reads it.
// GLOBAL: SPEL 0x0051a7cc
unsigned int g_checkpointTime = 0;

// GLOBAL: SPEL 0x0051a7d0
unsigned int g_differenceTime = 0;

// GLOBAL: SPEL 0x0051a7d4
unsigned int g_messageTime = 0;

void DrawTurboGauge(int focus, int x, int y);
void DrawDamageGauge(int focus, int x, int y);
void DrawPlayerChunk(int focus);

// FUNCTION: SPEL 0x0042aed0
void FUN_0042aed0(int focus)
{
}

// FUNCTION: SPEL 0x0042aee0
void DrawCircuitResults(int focus)
{
    DrawOverlayItem(focus, 62, 0, 0, 0, 0);
    DrawOverlayItem(focus, 64, g_playerPosition, 1, 0, 0);
    DrawOverlayText(focus, 63, GET_FONT(14), 0, 0, 0, GET_TEXT(17));
    DrawOverlayText(focus, 65, GET_FONT(15), 0, 0, 0, "%02d:%02d:%d", SPLIT_TIME(g_lapTimes[0]));
    DrawOverlayText(focus, 66, GET_FONT(15), 0, 0, 0, "%02d:%02d:%d", SPLIT_TIME(g_lapTimes[1]));
    DrawOverlayText(focus, 67, GET_FONT(15), 0, 0, 0, "%02d:%02d:%d", SPLIT_TIME(g_raceTime));
    int money = GetMoney();
    int prize = GetPrizeMoney();
    int bonus = g_camerasKnockedDown * CAMERA_BONUS;
    DrawOverlayText(focus, 68, GET_FONT(15), 0, 0, 0, " %d", money);
    DrawOverlayText(focus, 69, GET_FONT(15), 0, 0, 0, "+%d", prize);
    DrawOverlayText(focus, 70, GET_FONT(15), 0, 0, 0, "+%d", bonus);
    DrawOverlayText(focus, 71, GET_FONT(15), 0, 0, 0, " %d", money + prize + bonus);
}

// FUNCTION: SPEL 0x0042b270
void DrawRoadResults(int focus)
{
    DrawOverlayItem(focus, 72, 0, 0, 0, 0);
    DrawOverlayText(focus, 63, GET_FONT(14), 0, 0, 0, GET_TEXT(17));
    DrawOverlayItem(focus, 64, g_playerPosition, 1, 0, 0);
    DrawOverlayText(focus, 82, GET_FONT(15), 0, 0, 0, "%02d:%02d:%d", SPLIT_TIME(g_raceTime));
    int money = GetMoney();
    int prize = GetPrizeMoney();
    int bonus = g_camerasKnockedDown * CAMERA_BONUS;
    DrawOverlayText(focus, 78, GET_FONT(15), 0, 0, 0, " %d", money);
    DrawOverlayText(focus, 79, GET_FONT(15), 0, 0, 0, "+%d", prize);
    DrawOverlayText(focus, 80, GET_FONT(15), 0, 0, 0, "+%d", bonus);
    DrawOverlayText(focus, 81, GET_FONT(15), 0, 0, 0, " %d", money + prize + bonus);
}

// FUNCTION: SPEL 0x0042b4d0
void DrawResultsTitle()
{
    GetRenderfocus(); // the original does nothing with this one either
    DrawOverlayText(GetRenderfocus(), 63, GET_FONT(14), 1, 0, 0, GET_TEXT(17));
}

// The times and the place on a road from start to finish.
// FUNCTION: SPEL 0x0042b530
void DrawRoadTimes(int focus)
{
    if (g_overlayDetail <= 2)
        return;
    DrawOverlayItem(focus, 57, 0, 0, 0, 0);
    int time = GetTimer(3);
    int seconds = time / 1000;
    DrawOverlayText(focus, 38, GET_FONT(10), 0, 0, 0, GET_TEXT(33));
    DrawOverlayText(focus, 39, GET_FONT(11), 0, 0, 0, "%02d:%02d:%d", seconds / 60, seconds % 60, time / 100 % 10);
    DrawOverlayText(focus, 58, GET_FONT(10), 0, 0, 0, GET_TEXT(52));
    if (g_raceRecord == NO_RECORD)
        DrawOverlayText(focus, 59, GET_FONT(11), 0, 0, 0, "--:--:-");
    else
        DrawOverlayText(focus, 59, GET_FONT(11), 0, 0, 0, "%02d:%02d:%d", SPLIT_TIME(g_raceRecord));
    DrawOverlayText(focus, 60, GET_FONT(10), 0, 0, 0, GET_TEXT(38));
    DrawOverlayText(focus, 61, GET_FONT(11), 0, 0, 0, "%d/%d", g_playerPosition + 1,
                    g_hasOpponents ? g_opponentCount + 1 : 1);
}

// The times, the place and the lap on a circuit.
// FUNCTION: SPEL 0x0042b830
void DrawCircuitTimes(int focus)
{
    if (g_overlayDetail <= 2)
        return;
    DrawOverlayItem(focus, 51, 0, 0, 0, 0);
    int time = GetTimer(3);
    int seconds = time / 1000;
    DrawOverlayText(focus, 38, GET_FONT(10), 0, 0, 0, GET_TEXT(33));
    DrawOverlayText(focus, 39, GET_FONT(11), 0, 0, 0, "%02d:%02d:%d", seconds / 60, seconds % 60, time / 100 % 10);
    DrawOverlayText(focus, 40, GET_FONT(10), 0, 0, 0, GET_TEXT(34));
    time = GetTimer(0);
    seconds = time / 1000;
    DrawOverlayText(focus, 41, GET_FONT(13), 0, 0, 0, GET_TEXT(35));
    DrawOverlayText(focus, 42, GET_FONT(12), 0, 0, 0, "%02d:%02d:%d", seconds / 60, seconds % 60, time / 100 % 10);
    DrawOverlayText(focus, 43, GET_FONT(13), 0, 0, 0, GET_TEXT(36));
    if (g_lapRecord == NO_RECORD)
        DrawOverlayText(focus, 44, GET_FONT(12), 0, 0, 0, "--:--:-");
    else
        DrawOverlayText(focus, 44, GET_FONT(12), 0, 0, 0, "%02d:%02d:%d", SPLIT_TIME(g_lapRecord));
    DrawOverlayText(focus, 45, GET_FONT(13), 0, 0, 0, GET_TEXT(37));
    if (!g_lap)
        DrawOverlayText(focus, 46, GET_FONT(12), 0, 0, 0, "--:--:-");
    else
        DrawOverlayText(focus, 46, GET_FONT(12), 0, 0, 0, "%02d:%02d:%d", SPLIT_TIME(g_lastLapTime));
    DrawOverlayText(focus, 47, GET_FONT(10), 0, 0, 0, GET_TEXT(38));
    DrawOverlayText(focus, 48, GET_FONT(11), 0, 0, 0, "%d/%d", g_playerPosition + 1,
                    g_hasOpponents ? g_opponentCount + 1 : 1);
    int lapCount = g_lapCount;
    DrawOverlayText(focus, 49, GET_FONT(10), 0, 0, 0, GET_TEXT(39));
    if (lapCount <= 9)
        DrawOverlayText(focus, 50, GET_FONT(11), 0, 0, 0, "%d/%d", g_lap + 1, lapCount);
    else
        DrawOverlayText(focus, 50, GET_FONT(11), 0, 0, 0, "-/-");
}

// FUNCTION: SPEL 0x0042be90
void DrawGauges(int focus)
{
    if (g_overlayDetail <= 1)
        return;
    int y;
    if (!g_isHighColor)
        y = g_resolution * 240;
    else
        y = 0;
    if (g_isBritish)
        DrawOverlayItem(focus, 52, 1, 0, 0, y);
    else
        DrawOverlayItem(focus, 52, 0, 0, 0, y);
    DrawOverlayText(focus, 53, GET_FONT(10), 0, 0, y, GET_TEXT(53));
    DrawOverlayText(focus, 55, GET_FONT(10), 0, 0, y, GET_TEXT(54));
    DrawOverlayText(focus, 7, GET_FONT(10), 0, 0, y, GET_TEXT(55));
    // In miles for the British.
    if (g_isBritish)
        DrawOverlayText(focus, 56, GET_FONT(0), 0, 0, y, "%03d", (int)(abs(g_playerSpeed) * 0.625f));
    else
        DrawOverlayText(focus, 56, GET_FONT(0), 0, 0, y, "%03d", abs(g_playerSpeed));
    DrawTurboGauge(focus, 0, y);
    DrawDamageGauge(focus, 0, y);
}

// FUNCTION: SPEL 0x0042c090
void DrawTimesAndGauges()
{
    int focus = GetRenderfocus();
    if (!g_stages[g_stage].m_isCity)
        DrawRoadTimes(focus);
    else
        DrawCircuitTimes(focus);
    DrawGauges(focus);
}

// The original gives FatalError fewer values than the text asks for.
// FUNCTION: SPEL 0x0042c0e0
void DrawCountdown(int focus)
{
    if (!g_hasCheckpoints)
        return;
    if (g_overlayDetail > 2)
    {
        DrawOverlayItem(focus, 73, 0, 0, 0, 0);
        DrawOverlayText(focus, 74, GET_FONT(10), 1, 0, 0, "CHECKPOINT");
        if (!g_checkpointSpeed)
            FatalError("%s[%d]: countdown speed = 0\n");
        DrawOverlayText(focus, 75, GET_FONT(11), 1, 0, 0, "%d", GetTimer(11) / g_checkpointSpeed);
    }
    if (g_isCheckpointPassed)
    {
        g_checkpointTime = GetTickCount();
        g_isCheckpointPassed = 0;
    }
}

// Blinks for two seconds.
// FUNCTION: SPEL 0x0042c1f0
void DrawLapTimeDifference(int focus)
{
    if (g_isCheckpointPassed)
    {
        g_differenceTime = GetTickCount();
        g_isCheckpointPassed = 0;
    }
    if (GetTickCount() - g_differenceTime > 2000)
        return;
    if (!(GetTickCount() / 100 & 1))
        return;
    if (g_lapTimeDifference < 0)
        DrawOverlayText(focus, 77, GET_FONT(15), 1, 0, 0, "-%02d.%d", abs(g_lapTimeDifference) / 1000 % 60,
                        abs(g_lapTimeDifference) / 100 % 10);
    else
        DrawOverlayText(focus, 77, GET_FONT(15), 1, 0, 0, "+%02d.%d", abs(g_lapTimeDifference) / 1000 % 60,
                        abs(g_lapTimeDifference) / 100 % 10);
}

// FUNCTION: SPEL 0x0042c310
void DrawTimeCheck(int focus)
{
    if (!g_stages[g_stage].m_isCity)
        DrawCountdown(focus);
    else
        DrawLapTimeDifference(focus);
}

// Shows a new message for two seconds, blinking.
// FUNCTION: SPEL 0x0042c350
void DrawMessage(int focus)
{
    if (g_message != -1)
    {
        g_shownMessage = g_message;
        g_messageTime = GetTickCount();
        g_message = -1;
    }
    if (GetTickCount() - g_messageTime <= 2000 && g_shownMessage != -1 && GetTickCount() / 100 & 1)
        DrawOverlayText(focus, 76, GET_FONT(10), 1, 0, 0, GET_TEXT(g_shownMessage));
}

// FUNCTION: SPEL 0x0042c400
int FindRacer(int position)
{
    if (position == g_playerPosition)
        FatalError("%s (%d) Trying to get position of racer while racer == player", SOURCE, 580);
    for (int i = 0; i < g_opponentCount; i++)
        if (g_racers[i].m_position == position)
            return i;
    return -1;
}

// The names of the ones before and behind the player.
// FUNCTION: SPEL 0x0042c450
void PrintNeighbours()
{
    std::string name;
    if (!g_hasOpponents)
        return;
    if (g_playerPosition - 1 >= 0)
    {
        int racer = FindRacer(g_playerPosition - 1);
        if (racer == -1)
        {
            PrintText(1, 0, 400, "?");
        }
        else
        {
            name = g_vehicles.Get(FormatString("Racer_%d", racer)).GetDriver();
            PrintText(1, 0, 400, "+%s", name.c_str());
        }
    }
    if (g_playerPosition + 1 < g_opponentCount + 1)
    {
        int racer = FindRacer(g_playerPosition + 1);
        if (racer == -1)
        {
            PrintText(1, 0, 420, "?");
        }
        else
        {
            name = g_vehicles.Get(FormatString("Racer_%d", racer)).GetDriver();
            PrintText(1, 0, 420, "-%s", name.c_str());
        }
    }
}

// FUNCTION: SPEL 0x0042c660
void DrawDashboard()
{
    Log("draw_dashboard()\n");
    int focus = GetRenderfocus();
    if (g_pauseMode)
        FUN_0042aed0(focus);
    if (g_tweakMode)
    {
        float value = GetInputManager()->GetCommandValue("CM_KEYB_C", "keyboard0", 0);
        if (value != 0.0f)
            DrawPlayerChunk(focus);
    }
    Log("end of draw_dashboard()\n");
}

// Blinks when the car is almost wrecked.
// FUNCTION: SPEL 0x0042c810
void DrawDamageGauge(int focus, int x, int y)
{
    int count = g_animations[g_overlayItems[!g_isPaletteMode][3].m_animation].m_frameCount;
    int damage = GetPlayerDamage();
    int frame = (int)(damage / (100.0f / (count - 1)));
    if (frame < 0)
        frame = 0;
    if (frame >= count)
        frame = count - 1;
    if (damage < 80 || !(GetTickCount() / 200 & 1))
    {
        DrawOverlayItem(focus, 3, frame, 0, x, y);
        if (!g_isPaletteMode && g_resolution == 1)
            DrawOverlayText(focus, 83, GET_FONT(16), 0, 0, 0, "%2d@", GetPlayerDamage());
    }
}

// FUNCTION: SPEL 0x0042c910
void DrawTurboGauge(int focus, int x, int y)
{
    int turbo = (int)(GetTurboAmount() * (1.0 / 1.01));
    int count = g_animations[g_overlayItems[!g_isPaletteMode][54].m_animation].m_frameCount;
    int frame = count * turbo / 100;
    if (frame < 0)
        frame = 0;
    if (frame >= count)
        frame = count - 1;
    DrawOverlayItem(focus, 54, frame, 0, x, y);
}

// FUNCTION: SPEL 0x0042c9a0
void DrawWrongSideSign(int focus)
{
    if (GetTickCount() / 300 & 1)
    {
        int x, y;
        if (!g_isHighColor)
        {
            x = -(g_screenWidth / 4) * g_resolution;
            y = g_screenHeight / 4 * g_resolution;
        }
        else
        {
            x = 0;
            y = 0;
        }
        if (!IsOnOwnSide(g_playerObject))
            DrawOverlayItem(focus, 29, 0, 1, x, y);
    }
}

// FUNCTION: SPEL 0x0042ca20
void DrawPlayerChunk(int focus)
{
    SetFont(GET_FONT(11));
    PrintInFont(focus, 0, 100, "%d", g_playerChunk);
}

// SYNTHETIC: SPEL 0x0042ca70
// $CRT_CPP_Initializer
