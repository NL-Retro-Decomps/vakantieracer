// The dashboard: the speed, the damage, the turbo and the sunnies. Original file:
// RED\Game\prog\Ovl_Dashboard.cpp. The names are ours.
#include <stdlib.h>

#include "../davisupportlib/format.h"
#include "../engine/math3d.h"
#include "../engine/timing.h"
#include "hud_manager.h"
#include "hud_utils.h"
#include "overlay.h"
#include "ovl_dashboard.h"
#include "plr_car.h"
#include "plr_main.h"
#include "snd_main.h"

extern int g_money; // 0x0054d000, in plr_main.cpp

#define SOURCE "D:\\Work\\RED\\Game\\prog\\Ovl_Dashboard.cpp"

// GLOBAL: SPEL 0x004e0c40
const char* const CSunnyCounter::DIGITS[DIGIT_COUNT] = {"OVL_SPEED_SUN_DIGIT_1", "OVL_SPEED_SUN_DIGIT_2",
                                                        "OVL_SPEED_SUN_DIGIT_3", "OVL_SPEED_SUN_DIGIT_4"};

// How long a digit takes to turn, in seconds.
// GLOBAL: SPEL 0x004e0c50
static const float DIGIT_TIME = 0.25f;

// GLOBAL: SPEL 0x004e0c54
const char* const CSunnyCounter::SOUND = "SUNNIES";

// GLOBAL: SPEL 0x004e0c58
const char* const COverlayDashboard::OBJECTS[OBJECT_COUNT] = {
    "OVL_SPEED_CIJFERS", "OVL_SUNNY_ICON",       "OVL_REPAIR_ICON", "OVL_TURBO_ICON",
    "OVL_SPEED_BODY2",   "OVL_SPEED_BACKGROUND", "OVL_SPEED_BODY"};

// GLOBAL: SPEL 0x004e0c74
const char* const COverlayDashboard::DAMAGE = "OVL_SPEED_DAMAGE";
// GLOBAL: SPEL 0x004e0c78
const char* const COverlayDashboard::TURBO = "OVL_SPEED_TURBO";
// GLOBAL: SPEL 0x004e0c7c
const char* const COverlayDashboard::INDICATOR = "OVL_SPEED_INDICATOR";
// GLOBAL: SPEL 0x004e0c80
const char* const COverlayDashboard::NAME = "OVL_DASHBOARD";
// GLOBAL: SPEL 0x004e0c84
static const float MAX_SPEED = 200.0f;
// In degrees.
// GLOBAL: SPEL 0x004e0c88
static const float MAX_INDICATOR_ANGLE = 160.0f;
// GLOBAL: SPEL 0x004e0c8c
static const float MAX_DAMAGE = 100.0f;
// GLOBAL: SPEL 0x004e0c90
static const float MAX_TURBO = 100.0f;

// An angle for the sines of the engine, from a number of turns. That this is a function is a guess:
// CSunnyCounter::Init does not match without it.
inline float TurnsToAngle(float turns)
{
    return g_sineScale * turns;
}

// FUNCTION: SPEL 0x0046b4b0
CSunnyCounter::CSunnyCounter() : m_count(0), m_target(0), m_turned(0.0f)
{
}

// FUNCTION: SPEL 0x0046b500
void CSunnyCounter::Init(CHudManager* manager)
{
    for (int i = 0; i < DIGIT_COUNT; i++)
    {
        CHudElement* digit = manager->FindElement(DIGITS[i]);
        CheckPointer(digit, FormatString("Element %s not found", DIGITS[i]), SOURCE, 105);
        m_digits.Insert(digit);
    }
    m_sample = g_sndEngine.m_sources.Add(SOUND);
    m_digitAngle = TurnsToAngle(0.1f);
    SetCount(g_money);
}

// FUNCTION: SPEL 0x0046b6f0
void CSunnyCounter::SetCount(int count)
{
    m_count = count;
    Vector3 rotation(0.0f, 0.0f, 0.0f);
    char text[32];
    wsprintf(text, "%04d", count);
    for (int i = 0; i < DIGIT_COUNT; i++)
    {
        int digit;
        if (i > strlen(text) - 1)
            digit = 0;
        else
        {
            char number[10];
            number[0] = text[i];
            number[1] = 0;
            digit = atoi(number);
        }
        rotation.x = digit * m_digitAngle;
        m_digits[i]->SetRotation(rotation);
    }
}

// Turns the last digit to the next number, and the digits before it that change with it. The digits only turn
// up. That there is a direction is a guess, from the code of the comparison.
// FUNCTION: SPEL 0x0046b7a0
void CSunnyCounter::Turn()
{
    CSndSource* sound = g_sndEngine.m_sources.Get(m_sample);
    int direction = 0;
    if (m_count < m_target)
        direction = 1;
    else if (m_count > m_target)
        direction = -1;
    if (direction > 0)
    {
        float angle = m_digitAngle / (DIGIT_TIME / g_timing.GetElapsed());
        m_turned += angle;
        if (m_turned > m_digitAngle)
            angle -= m_turned - m_digitAngle;
        Vector3 rotation = m_digits[3]->GetRotation();
        rotation.x += angle;
        m_digits[3]->SetRotation(rotation);
        if ((m_count + 1) % 10 == 0 && m_count != 0)
        {
            rotation = m_digits[2]->GetRotation();
            rotation.x += angle;
            m_digits[2]->SetRotation(rotation);
        }
        if ((m_count + 1) % 100 == 0 && m_count != 0)
        {
            rotation = m_digits[1]->GetRotation();
            rotation.x += angle;
            m_digits[1]->SetRotation(rotation);
        }
        if ((m_count + 1) % 1000 == 0 && m_count != 0)
        {
            rotation = m_digits[0]->GetRotation();
            rotation.x += angle;
            m_digits[0]->SetRotation(rotation);
        }
        if (m_turned >= m_digitAngle)
        {
            m_turned = 0.0f;
            m_count++;
            sound->Play(0);
        }
    }
}

// FUNCTION: SPEL 0x0046b970
void CSunnyCounter::SetVisible(bool isVisible)
{
    for (int i = 0; i < DIGIT_COUNT; i++)
        m_digits[i]->SetVisible(isVisible);
}

// FUNCTION: SPEL 0x0046b9a0
void CSunnyCounter::Update(int state)
{
    if (state == OVERLAY_WAIT_SCREEN || state == OVERLAY_FINISH)
        SetVisible(false);
    else
        SetVisible(true);
    m_target = g_money;
    Turn();
}

// FUNCTION: SPEL 0x0046b9d0
COverlayDashboard::COverlayDashboard(CHudManager* manager) : COverlayElement(manager, NAME)
{
    m_damage = NULL;
    m_turbo = NULL;
    m_indicator = NULL;
}

// FUNCTION: SPEL 0x0046bb00
void COverlayDashboard::FindObjects()
{
    for (int i = 0; i < OBJECT_COUNT; i++)
    {
        CHudObject* object = m_manager->Find(OBJECTS[i]);
        CheckPointer(object, FormatString("Element %s not found", OBJECTS[i]), SOURCE, 258);
        m_objects.Insert(object);
    }
}

// FUNCTION: SPEL 0x0046bcf0
void COverlayDashboard::Init()
{
    m_damage = m_manager->FindElement(DAMAGE);
    m_turbo = m_manager->FindElement(TURBO);
    m_indicator = m_manager->FindElement(INDICATOR);
    CheckPointer(m_damage, FormatString("Element %s not found", DAMAGE), SOURCE, 270);
    CheckPointer(m_turbo, FormatString("Element %s not found", TURBO), SOURCE, 271);
    CheckPointer(m_indicator, FormatString("Element %s not found", INDICATOR), SOURCE, 272);
    FindObjects();
    m_indicatorAngle = (g_sineScale / 360.0f) * MAX_INDICATOR_ANGLE;
    m_damageAngle = g_sineScale * 0.5f;
    m_turboAngle = g_sineScale * 0.5f;
    m_sunnies.Init(m_manager);
}

// FUNCTION: SPEL 0x0046c100
Vector3 COverlayDashboard::GetIndicatorRotation()
{
    float speed = g_unk0x0054cffc;
    Vector3 rotation(0.0f, 0.0f, 0.0f);
    if (speed < 0.0f)
        return rotation;
    rotation.z = speed / MAX_SPEED * m_indicatorAngle;
    if (rotation.z >= m_indicatorAngle)
        rotation.z = m_indicatorAngle;
    return rotation;
}

// FUNCTION: SPEL 0x0046c170
Vector3 COverlayDashboard::GetDamageRotation()
{
    float damage = g_unk0x0054cff8;
    Vector3 rotation(0.0f, 0.0f, 0.0f);
    if (damage < 0.0f)
        return rotation;
    rotation.z = damage / MAX_DAMAGE * m_damageAngle;
    return rotation;
}

// FUNCTION: SPEL 0x0046c1d0
Vector3 COverlayDashboard::GetTurboRotation()
{
    float turbo = g_unk0x0054d00c;
    Vector3 rotation(0.0f, 0.0f, 0.0f);
    if (turbo < 0.0f)
        return rotation;
    rotation.z = turbo / MAX_TURBO * m_turboAngle;
    return rotation;
}

// FUNCTION: SPEL 0x0046c230
void COverlayDashboard::SetVisible(bool isVisible)
{
    m_indicator->SetVisible(isVisible);
    m_damage->SetVisible(isVisible);
    m_turbo->SetVisible(isVisible);
    int count = m_objects.GetCount();
    for (int i = 0; i < count; i++)
        m_objects[i]->SetVisible(isVisible);
}

// FUNCTION: SPEL 0x0046c280
void COverlayDashboard::Update(int state)
{
    if (state == OVERLAY_WAIT_SCREEN || state == OVERLAY_FINISH)
        SetVisible(false);
    else
        SetVisible(true);
    m_indicator->SetRotation(GetIndicatorRotation());
    m_damage->SetRotation(GetDamageRotation());
    m_turbo->SetRotation(GetTurboRotation());
    m_sunnies.Update(state);
}

// SYNTHETIC: SPEL 0x0046c330
// ??_ECOverlayDashboard@@UAEPAXI@Z

// SYNTHETIC: SPEL 0x0046c350
// ??1COverlayDashboard@@UAE@XZ

// VTABLE: SPEL 0x004e09dc
// class CHudList<CHudElement *>

// SYNTHETIC: SPEL 0x0046c300
// $CRT_CPP_Initializer
