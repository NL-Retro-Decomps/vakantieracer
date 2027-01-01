// The portraits. Original file: RED\Game\prog\Ovl_Portraits.cpp. The names are ours.
//
// The checks and FatalError get the path and the line of the original source, so they are written out here.
#include <iostream>

// GLOBAL: SPEL 0x00563a39
// _Ios_init

// GLOBAL: SPEL 0x00563a38
// _Wios_init

#include <stdio.h>

#include "../davisupportlib/format.h"
#include "../dxdraw/inifile.h"
#include "../dxdraw/initlib.h"
#include "../engine/math3d.h"
#include "../engine/timing.h"
#include "ai.h"
#include "gm_config.h"
#include "hud_utils.h"
#include "ovl_portraits.h"
#include "overlay.h"
#include "plr_car.h"
#include "plr_main.h"
#include "settings.h"

#define SOURCE "D:\\Work\\RED\\Game\\prog\\Ovl_Portraits.cpp"

// GLOBAL: SPEL 0x004e0cb4
static const float MOVE_TIME = 0.6f;
// GLOBAL: SPEL 0x004e0cb8
static const float MOVE_DEPTH = 0.03f;
// GLOBAL: SPEL 0x004e0cbc
static const float WINNER_FINISH_TIME = 1.2f;
// GLOBAL: SPEL 0x004e0cc0
static const float FINISH_TIME = 0.6f;
// GLOBAL: SPEL 0x004e0cc4
static const float FINISH_INTERVAL = 0.2f;
// GLOBAL: SPEL 0x004e0cc8
static const float FINISH_X = -0.4f;
// GLOBAL: SPEL 0x004e0ccc
static const float FINISH_STRING_X = 0.1f;
// GLOBAL: SPEL 0x004e0cd0
static const float FINISH_DEPTH = 0.4f;
// GLOBAL: SPEL 0x004e0cd4
static const char* const PLACE_ARROW_NAME = "OVL_PLACE_ARROW";
// GLOBAL: SPEL 0x004e0cd8
static const char* const PORTRAITS_SECTION = "Portraits";
// GLOBAL: SPEL 0x004e0cdc
static const char* const OUTLINE_NAME = "OVL_PLAYER_OUTLINE";
// GLOBAL: SPEL 0x004e0ce4
static const char* const ELEMENT_NAME = "OVL_PORTRAIT_MGR";
// GLOBAL: SPEL 0x004e0ce8
static const float OUTLINE_FADE_TIME = 0.6f;
// GLOBAL: SPEL 0x004e0cec
static const int OUTLINE_DARK = 0xff808080;
static const int OUTLINE_LIGHT = 0xffffffff;

// A place without a portrait.
// GLOBAL: SPEL 0x00563a40
static Vector3 g_noPosition = Vector3(10000.0f, 10000.0f, 10000.0f);

// FUNCTION: SPEL 0x0046c830
CPortrait::CPortrait(CHudManager* manager)
{
    m_manager = manager;
    m_state = PORTRAIT_RACES;
    m_element = NULL;
    m_firstPosition = Vector3(-1.0f, -1.0f, -1.0f);
    m_time = 0.0f;
    m_finishString = NULL;
}

// FUNCTION: SPEL 0x0046c880
void CPortrait::Init(const std::string& name, int place)
{
    m_element = m_manager->FindElement(name);
    CheckPointer(m_element, FormatString("Element %s not found", name.c_str()), std::string(SOURCE), 86);
    m_position = m_firstPosition = m_element->GetPosition();
    m_place = place;
}

// FUNCTION: SPEL 0x0046ca00
void CPortrait::Exit()
{
}

// FUNCTION: SPEL 0x0046ca10
void CPortrait::SetVisible(bool isVisible)
{
    if (m_element)
        m_element->SetVisible(isVisible);
}

// FUNCTION: SPEL 0x0046ca30
void CPortrait::SetPosition(Vector3 position)
{
    if (!m_element)
        FatalError("%s (%d) Element not initted yet!", SOURCE, 110);
    m_position = position;
    m_element->SetPosition(m_position);
}

// FUNCTION: SPEL 0x0046ca80
void CPortrait::StartMove(int place, Vector3 target)
{
    m_state = PORTRAIT_MOVES;
    m_newPlace = place;
    m_start = m_position;
    m_target = target;
    m_depthAngle = 0.0f;
    m_moveAngle = 0.0f;
    m_time = 0.0f;
}

// FUNCTION: SPEL 0x0046cad0
void CPortrait::StartFinish(int place, CHudString* finishString)
{
    Vector3 target(FINISH_X, 0.5f - 1.5f / (g_opponentCount + 1) * place, 0.0f);
    m_state = PORTRAIT_FINISHES;
    m_target = target;
    m_start = m_position;
    m_newPlace = place;
    m_depthAngle = 0.0f;
    m_moveAngle = 0.0f;
    m_finishString = finishString;
    m_stringStart = target;
    m_stringStart.x = 1.0f;
    m_stringTarget = target;
    m_stringTarget.x = FINISH_STRING_X;
    m_finishString->SetPosition(m_stringStart);
    if (place == 0)
        m_time = 0.0f;
    else
        m_time = -WINNER_FINISH_TIME - place * FINISH_INTERVAL;
    SetColor(HudColor(0xffffffff));
}

// FUNCTION: SPEL 0x0046cbe0
void CPortrait::SetPlace(int place, Vector3 position)
{
    if (place != m_place)
        StartMove(place, position);
}

// FUNCTION: SPEL 0x0046cc10
void CPortrait::Move()
{
    if (!m_element)
        FatalError("%s (%d) Element not initted yet!", SOURCE, 183);
    Vector3 distance = m_target - m_start;
    m_moveAngle += g_sineScale * 0.25f / (MOVE_TIME / g_timing.GetElapsed());
    m_depthAngle += g_sineScale * 0.5f / (MOVE_TIME / g_timing.GetElapsed());
    distance = distance * Sine(m_moveAngle);
    if (m_newPlace < m_place)
        distance.z = -(Sine(m_depthAngle) * MOVE_DEPTH);
    else
        distance.z = Sine(m_depthAngle) * MOVE_DEPTH;
    m_position = distance + m_start;
    m_element->SetPosition(m_position);
    m_time += g_timing.GetElapsed();
    if (m_time >= MOVE_TIME)
    {
        m_place = m_newPlace;
        m_depthAngle = 0.0f;
        m_moveAngle = 0.0f;
        m_state = PORTRAIT_RACES;
        m_time = 0.0f;
        m_position = m_target;
        m_element->SetPosition(m_position);
    }
}

// The vectors are written out at some places because the code of the strings depends on how many inline
// functions the whole function calls. The brackets around the depth count as well.
// FUNCTION: SPEL 0x0046cdc0
void CPortrait::Finish()
{
    Vector3 rotation;
    Vector3 scale;
    if (!m_element)
        FatalError("%s (%d) Element not initted yet!", SOURCE, 230);
    float duration;
    if (m_newPlace == 0)
        duration = WINNER_FINISH_TIME;
    else
        duration = FINISH_TIME;
    m_time += g_timing.GetElapsed();
    if (m_time < 0.0f)
        return;
    if (m_time >= duration)
    {
        m_element->SetPosition(m_target);
        m_element->SetRotation(Vector3(0.0f, 0.0f, 0.0f));
        return;
    }
    float steps = duration / g_timing.GetElapsed();
    Vector3 distance(m_target.x - m_start.x, m_target.y - m_start.y, m_target.z - m_start.z);
    m_moveAngle += g_sineScale * 0.25f / steps;
    m_depthAngle += g_sineScale * 0.5f / steps;
    float sine = Sine(m_moveAngle);
    distance = distance * sine;
    distance.z = (Sine(m_depthAngle) * FINISH_DEPTH);
    m_position = Vector3(distance.x + m_start.x, distance.y + m_start.y, distance.z + m_start.z);
    m_element->SetPosition(m_position);
    if (m_newPlace == 0)
    {
        rotation = m_element->GetRotation();
        rotation.z += g_sineScale * 2.0f / steps;
        m_element->SetRotation(rotation);
        scale.y = scale.x = Sine(m_moveAngle) * 0.3f + 1.0f;
        scale.z = 1.0f;
        m_element->SetScale(scale);
    }
    CheckPointer(m_finishString, std::string("m_FinStrElement not initialised"), std::string(SOURCE), 283);
    Vector3 stringDistance(m_stringTarget.x - m_stringStart.x, m_stringTarget.y - m_stringStart.y,
                           m_stringTarget.z - m_stringStart.z);
    stringDistance = stringDistance * Sine(m_moveAngle);
    stringDistance.z = 0.0f;
    Vector3 position = stringDistance + m_stringStart;
    m_finishString->SetVisible(true);
    m_finishString->SetPosition(position);
}

// FUNCTION: SPEL 0x0046d1e0
void CPortrait::Update(int place, Vector3 position)
{
    switch (m_state)
    {
        case PORTRAIT_RACES:
            SetPlace(place, position);
            break;
        case PORTRAIT_MOVES:
            Move();
            break;
        case PORTRAIT_FINISHES:
            Finish();
            break;
        default:
            FatalError("%s (%d) Illegal state for portrait!", SOURCE, 312);
            break;
    }
}

// FUNCTION: SPEL 0x0046d240
void CPortrait::SetColor(const HudColor& color)
{
    if (!m_element)
        FatalError("%s (%d) Element not initted yet!", SOURCE, 321);
    m_element->SetColor(color);
}

// FUNCTION: SPEL 0x0046d280
COverlayPortraits::COverlayPortraits(CHudManager* manager) : COverlayElement(manager, ELEMENT_NAME)
{
    m_positionCount = 0;
    m_player = NULL;
    m_outline = NULL;
    m_isOutlineGettingLighter = true;
    m_outlineTime = 0.0f;
    m_positions = NULL;
    m_state = OVERLAY_WAIT_SCREEN;
}

// Does not match yet (98.3%): the original calls insert() of the vector with two arguments. Ours does that when
// CHudList::Insert gives back the new item, as Container::Add does (tested). Init needs the stub.
// FUNCTION: SPEL 0x0046d3e0
void COverlayPortraits::AddPlaceArrow()
{
    CHudObject* arrow = m_manager->Find(PLACE_ARROW_NAME);
    CheckPointer(arrow, FormatString("Element %s not found", PLACE_ARROW_NAME), std::string(SOURCE), 352);
    m_objects.Insert(arrow);
}

// FUNCTION: SPEL 0x0046d5a0
std::string COverlayPortraits::GetElementName(int car)
{
    g_configFiles.Register("GAME.INI", "Game Settings");
    set_ini_filename(g_configFiles.Find("Game Settings")->c_str());
    char key[16];
    wsprintf(key, "%d", car);
    char name[64];
    read_ini_string_setting(PORTRAITS_SECTION, key, name, 63);
    if (strlen(name) == 0)
        FatalError("%s (%d) Element name for car %d not found in ini %s, header %s", SOURCE, 373, car, "GAME.INI",
                   PORTRAITS_SECTION);
    return name;
}

// FUNCTION: SPEL 0x0046d710
void COverlayPortraits::CreatePositions()
{
    m_positionCount = g_opponentCount + 1;
    m_positions = new Vector3[m_positionCount];
    if (!m_positions)
        FatalError("%s (%d) Not enough memory for original position table!", SOURCE, 388);
    for (int i = 0; i < m_positionCount; i++)
        m_positions[i] = g_noPosition;
}

// FUNCTION: SPEL 0x0046d7a0
void COverlayPortraits::DeletePositions()
{
    if (m_positions)
        delete[] m_positions;
}

// FUNCTION: SPEL 0x0046d7b0
void COverlayPortraits::SetPosition(int place, Vector3 position)
{
    if (place < 0 || place >= m_positionCount)
        FatalError("%s (%d) Illegal index in OrigPosTable!a_PosIndex:%d, Size:%d", SOURCE, 426, place,
                   m_positionCount);
    m_positions[place] = position;
}

// FUNCTION: SPEL 0x0046d800
Vector3 COverlayPortraits::GetPosition(int place)
{
    if (place < 0 || place >= m_positionCount)
        FatalError("%s (%d) Illegal index in OrigPosTable!a_Position:%d, Size:%d", SOURCE, 437, place,
                   m_positionCount);
    if (m_positions[place] == g_noPosition)
        FatalError("%s (%d) Trying to get a position from the m_OrigPosTable that is not valid!Pos: %d, Size: %d",
                   SOURCE, 444, place, m_positionCount);
    return m_positions[place];
}

// FUNCTION: SPEL 0x0046d8b0
void COverlayPortraits::PlacePortraits()
{
    m_player->SetPosition(GetPosition(g_playerPosition));
    for (int i = 0; i < g_opponentCount; i++)
        m_opponents[i]->SetPosition(GetPosition(g_racers[i].m_position));
}

// FUNCTION: SPEL 0x0046d940
void COverlayPortraits::AddPortraits()
{
    std::string name;
    name = GetElementName(g_playerCar);
    m_player = new CPortrait(m_manager);
    if (!m_player)
        FatalError("%s (%d) Not enough memory for player overlay portrait!"); // without the path and the line
    m_player->Init(name, g_playerPosition);
    if (g_playerCar >= g_opponentCount + 1)
        SetPosition(g_opponentCount, m_player->GetFirstPosition());
    else
        SetPosition(g_playerCar, m_player->GetFirstPosition());
    HudColor color(0xffffffff);
    m_player->SetColor(color);
    for (int i = 0; i < g_opponentCount; i++)
    {
        int car = g_racers[i].m_unk0x00;
        name = GetElementName(car);
        CPortrait* portrait = new CPortrait(m_manager);
        if (!portrait)
            FatalError("%s (%d) Not enough memory for racer overlay portrait!", SOURCE, 499);
        m_opponents.Add(portrait);
        m_opponents[i]->Init(name, g_racers[i].m_position);
        color = HudColor(0xb4ffffff);
        m_opponents[i]->SetColor(color);
        SetPosition(car, m_opponents[i]->GetFirstPosition());
    }
    PlacePortraits();
}

// FUNCTION: SPEL 0x0046dbb0
void COverlayPortraits::FindOutline()
{
    m_outline = m_manager->FindElement(OUTLINE_NAME);
    CheckPointer(m_outline, FormatString("Element %s not found", OUTLINE_NAME), SOURCE, 514);
    // The program gives the address of the number itself, so its colors may be plain numbers.
    m_outline->SetColor(reinterpret_cast<const HudColor&>(OUTLINE_DARK));
}

// FUNCTION: SPEL 0x0046dd40
void COverlayPortraits::Init()
{
    if (!g_hasOpponents)
        return;
    CreatePositions();
    AddPortraits();
    FindOutline();
    AddPlaceArrow();
    std::string name;
    for (int i = 0; i < g_opponentCount + 1; i++)
    {
        name = FormatString("STRING_FINISH_POS_%d", i + 1);
        CHudString* place = m_manager->FindString(name);
        CheckPointer(place, FormatString("Finish string %s not found in overlay.ini", name.c_str()),
                     std::string(SOURCE), 539);
        m_places.Add(place);
    }
}

// FUNCTION: SPEL 0x0046df80
void COverlayPortraits::DeletePortraits()
{
    if (m_player)
        delete m_player;
    int count = m_opponents.Count();
    for (int i = 0; i < count; i++)
    {
        if (m_opponents[i])
        {
            m_opponents[i]->Exit();
            delete m_opponents[i];
            m_opponents[i] = NULL;
        }
    }
}

// FUNCTION: SPEL 0x0046dfe0
void COverlayPortraits::Exit()
{
    DeletePositions();
    DeletePortraits();
}

// FUNCTION: SPEL 0x0046e000
int COverlayPortraits::Fade(int value, int low, int high, float steps)
{
    int minimum;
    int maximum;
    if (low < high)
    {
        minimum = low;
        maximum = high;
    }
    else
    {
        minimum = high;
        maximum = low;
    }
    int difference = high - low;
    int result;
    if (m_isOutlineGettingLighter)
        result = value + difference / steps;
    else
        result = value - difference / steps;
    if (result >= maximum)
        result = maximum;
    if (result <= minimum)
        result = minimum;
    return result;
}

// FUNCTION: SPEL 0x0046e060
void COverlayPortraits::UpdateOutline()
{
    if (!m_outline)
        FatalError("%s (%d) Outline element not initted!", SOURCE, 624);
    HudColor color = m_outline->GetColor();
    int red = RGBA_GETRED(color.m_value);
    int green = RGBA_GETGREEN(color.m_value);
    int blue = RGBA_GETBLUE(color.m_value);
    int alpha = RGBA_GETALPHA((DWORD)color.m_value);
    float steps = OUTLINE_FADE_TIME / g_timing.GetElapsed();
    m_outlineTime += g_timing.GetElapsed();
    int newRed = Fade(red, 0x80, 0xff, steps);
    int newGreen = Fade(green, 0x80, 0xff, steps);
    int newBlue = Fade(blue, 0x80, 0xff, steps);
    int newAlpha = Fade(alpha, 0xff, 0xff, steps);
    color.m_value = RGBA_MAKE(newRed, newGreen, newBlue, newAlpha);
    if (m_outlineTime >= OUTLINE_FADE_TIME)
    {
        m_outlineTime = 0.0f;
        if (m_isOutlineGettingLighter)
        {
            color.m_value = OUTLINE_LIGHT;
            m_isOutlineGettingLighter = false;
        }
        else
        {
            color.m_value = OUTLINE_DARK;
            m_isOutlineGettingLighter = true;
        }
    }
    Vector3 position = m_player->GetPosition();
    m_outline->SetPosition(position);
    m_outline->SetColor(color);
}

// FUNCTION: SPEL 0x0046e1d0
void COverlayPortraits::SetPortraitsVisible(bool isVisible)
{
    m_player->SetVisible(isVisible);
    int count = m_opponents.Count();
    for (int i = 0; i < count; i++)
        m_opponents[i]->SetVisible(isVisible);
}

// FUNCTION: SPEL 0x0046e210
void COverlayPortraits::SetObjectsVisible(bool isVisible)
{
    m_outline->SetVisible(isVisible);
    int count = m_objects.GetCount();
    for (int i = 0; i < count; i++)
        m_objects[i]->SetVisible(isVisible);
}

// FUNCTION: SPEL 0x0046e250
std::string COverlayPortraits::FormatTime(int time)
{
    int minutes;
    int seconds;
    int tenths;
    SplitTime(time, &minutes, &seconds, &tenths);
    char text[12];
    _snprintf(text, 11, "%02d:%02d:%d", minutes, seconds, tenths);
    text[11] = 0;
    return text;
}

// A time in milliseconds as minutes, seconds and tenths.
// FUNCTION: SPEL 0x0046e360
void COverlayPortraits::SplitTime(int time, int* minutes, int* seconds, int* tenths)
{
    int value = time / 60000;
    *minutes = value;
    time -= value * 60000;
    value = time / 1000;
    *seconds = value;
    time -= value * 1000;
    *tenths = time / 100;
}

// FUNCTION: SPEL 0x0046e3e0
void COverlayPortraits::UpdateTimes()
{
    int best = 0xfffffff;
    std::string text;
    std::string difference;
    int i;
    for (i = 0; i < g_opponentCount; i++)
    {
        if (g_racers[i].m_isFinished && g_racers[i].m_time < best)
            best = g_racers[i].m_time;
    }
    if (g_raceTime < best)
        best = g_raceTime;
    for (i = 0; i < g_opponentCount; i++)
    {
        if (g_racers[i].m_isFinished)
        {
            if (g_racers[i].m_time == best)
                text = FormatTime(g_racers[i].m_time);
            else
            {
                difference = FormatTime(g_racers[i].m_time - best);
                text = "+" + difference;
            }
        }
        else
            text = "--:--:-";
        m_places[g_racers[i].m_position]->SetText(text);
    }
    if (g_raceTime == best)
        text = FormatTime(g_raceTime);
    else
    {
        difference = FormatTime(g_raceTime - best);
        text = "+" + difference;
    }
    m_places[g_playerPosition]->SetText(text);
    int time = (int)(g_timing.GetTime() * 1000.0f) % 600;
    if (time < 300)
        m_places[g_playerPosition]->SetVisible(true);
    else
        m_places[g_playerPosition]->SetVisible(false);
}

// FUNCTION: SPEL 0x0046e770
void COverlayPortraits::StartFinish()
{
    for (int i = 0; i < g_opponentCount; i++)
        m_opponents[i]->StartFinish(g_racers[i].m_position, m_places[g_racers[i].m_position]);
    m_player->StartFinish(g_playerPosition, m_places[g_playerPosition]);
}

// FUNCTION: SPEL 0x0046e7d0
void COverlayPortraits::SetState(int state)
{
    switch (state)
    {
        case OVERLAY_WAIT_SCREEN:
            if (m_state != OVERLAY_WAIT_SCREEN)
            {
                SetPortraitsVisible(false);
                SetObjectsVisible(false);
            }
            break;
        case OVERLAY_FINISH:
            if (m_state != OVERLAY_FINISH)
            {
                SetPortraitsVisible(true);
                SetObjectsVisible(false);
                StartFinish();
            }
            UpdateTimes();
            break;
        default:
            if (m_state != state)
            {
                SetPortraitsVisible(true);
                SetObjectsVisible(true);
            }
            break;
    }
    m_state = state;
}

// FUNCTION: SPEL 0x0046e850
void COverlayPortraits::Update(int state)
{
    if (!g_hasOpponents)
        return;
    SetState(state);
    m_player->Update(g_playerPosition, GetPosition(g_playerPosition));
    UpdateOutline();
    for (int i = 0; i < g_opponentCount; i++)
        m_opponents[i]->Update(g_racers[i].m_position, GetPosition(g_racers[i].m_position));
}

// SYNTHETIC: SPEL 0x0046e940
// ??_GCOverlayPortraits@@UAEPAXI@Z

// SYNTHETIC: SPEL 0x0046e960
// ??1COverlayPortraits@@UAE@XZ

// TEMPLATE: SPEL 0x0046ea10
// ??1?$Container@PAVCPortrait@@@@QAE@XZ

// VTABLE: SPEL 0x004e0d0c
// class Container<CPortrait *>

// SYNTHETIC: SPEL 0x0046e910
// $CRT_CPP_Initializer
