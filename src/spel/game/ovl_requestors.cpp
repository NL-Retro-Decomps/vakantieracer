// The messages over the race. Original file: RED\Game\prog\Ovl_Requestors.cpp. The names are ours.
#include <iostream>

// GLOBAL: SPEL 0x00563a4d
// _Ios_init

// GLOBAL: SPEL 0x00563a4c
// _Wios_init

#include "../engine/timing.h"
#include "ai.h"
#include "events.h"
#include "hud_manager.h"
#include "hud_utils.h"
#include "lan_main.h"
#include "overlay.h"
#include "ovl_requestors.h"
#include "plr_car.h"
#include "settings.h"

#define SOURCE "D:\\Work\\RED\\Game\\prog\\Ovl_Requestors.cpp"

// GLOBAL: SPEL 0x004e0d1c
const char* const COverlayRequestors::BODY = "OVL_REQUESTOR_BODY";
// GLOBAL: SPEL 0x004e0d20
const char* const COverlayRequestors::FROZEN_FRAME = "OVL_FROZEN_FRAME";
// GLOBAL: SPEL 0x004e0d24
const char* const COverlayRequestors::TURNAROUND_FRAME = "OVL_TURNAROUND_FRAME";
// GLOBAL: SPEL 0x004e0d28
const char* const COverlayRequestors::NAME = "OVL_REQUESTORS";
// GLOBAL: SPEL 0x004e0d2c
const char* const COverlayRequestors::PAUSE_HEADER = "STRING_PAUZE_HEADER";
// GLOBAL: SPEL 0x004e0d30
const char* const COverlayRequestors::PAUSE_TEXT = "STRING_PAUZE_TEXT";
// GLOBAL: SPEL 0x004e0d34
const char* const COverlayRequestors::QUIT_HEADER = "STRING_QUIT_HEADER";
// GLOBAL: SPEL 0x004e0d38
const char* const COverlayRequestors::QUIT_TEXT = "STRING_QUIT_TEXT";
// GLOBAL: SPEL 0x004e0d3c
const char* const COverlayRequestors::GAME_TEXT = "STRING_GAME_TEXT";
// GLOBAL: SPEL 0x004e0d40
const char* const COverlayRequestors::RACE_OVER = "STRING_RACE_OVER";
// GLOBAL: SPEL 0x004e0d44
const char* const COverlayRequestors::TOTAL_LOSS = "STRING_TOTAL_LOSS";
// GLOBAL: SPEL 0x004e0d48
const char* const COverlayRequestors::ARRESTED = "STRING_ARRESTED";
// How long a game text stays, in seconds.
// GLOBAL: SPEL 0x004e0d4c
static const float GAME_TEXT_TIME = 2.75f;

inline HudColor SetAlpha(int color, int alpha)
{
    return HudColor((color & 0xffffff) | (alpha << 24));
}

// FUNCTION: SPEL 0x0046ead0
COverlayRequestors::COverlayRequestors(CHudManager* manager) : COverlayElement(manager, NAME)
{
    m_fadeTime = 1.0f;
    m_fadeState = FADE_NONE;
    m_gameTextStart = 0.0f;
    m_message = -1;
}

// FUNCTION: SPEL 0x0046ebc0
void COverlayRequestors::Init()
{
    m_body = m_manager->FindElement(BODY);
    m_frozenFrame = m_manager->FindElement(FROZEN_FRAME);
    m_turnaroundFrame = m_manager->FindElement(TURNAROUND_FRAME);
    m_pauseHeader = m_manager->FindString(PAUSE_HEADER);
    m_pauseText = m_manager->FindString(PAUSE_TEXT);
    m_quitHeader = m_manager->FindString(QUIT_HEADER);
    m_quitText = m_manager->FindString(QUIT_TEXT);
    m_gameText = m_manager->FindString(GAME_TEXT);
    m_raceOver = m_manager->FindString(RACE_OVER);
    m_totalLoss = m_manager->FindString(TOTAL_LOSS);
    m_arrested = m_manager->FindString(ARRESTED);
    CheckElements();
}

// The frame that shows while the opponents are frozen. It goes to half opaque, and away when they drive on.
// FUNCTION: SPEL 0x0046f090
void COverlayRequestors::FadeIn()
{
    float progress = (g_timing.GetUnk0x08() - m_fadeStart) / m_fadeTime;
    if (progress < 0.0f)
        progress = 0.0f;
    else if (progress > 1.0f)
        progress = 1.0f;
    m_frozenFrame->SetColor(SetAlpha(m_frozenFrame->GetColor().m_value, (int)(progress * 128.0f)));
    m_frozenFrame->SetVisible(true);
    if (!AreRacersFrozen())
    {
        m_fadeStart = g_timing.GetUnk0x08();
        m_fadeState = FADE_OUT;
    }
}

// FUNCTION: SPEL 0x0046f140
void COverlayRequestors::FadeOut()
{
    float progress = (g_timing.GetUnk0x08() - m_fadeStart) / m_fadeTime;
    if (progress < 0.0f)
        progress = 0.0f;
    else if (progress > 1.0f)
        progress = 1.0f;
    m_frozenFrame->SetColor(SetAlpha(m_frozenFrame->GetColor().m_value, 128 - (int)(progress * 128.0f)));
    m_frozenFrame->SetVisible(true);
    if (progress >= 1.0f)
        m_fadeState = FADE_NONE;
}

// FUNCTION: SPEL 0x0046f1f0
void COverlayRequestors::StartFade()
{
    m_fadeState = FADE_IN;
    m_fadeStart = g_timing.GetUnk0x08();
}

// FUNCTION: SPEL 0x0046f210
void COverlayRequestors::UpdateFrozenFrame()
{
    if (g_isHighColor && g_alphaBlending)
    {
        switch (m_fadeState)
        {
        case FADE_IN:
            FadeIn();
            break;
        case FADE_OUT:
            FadeOut();
            break;
        case FADE_NONE:
            if (AreRacersFrozen())
                StartFade();
            break;
        }
    }
}

// A new message takes the place of the last one, and then fades away.
// FUNCTION: SPEL 0x0046f260
void COverlayRequestors::UpdateGameText()
{
    if (g_message != -1)
    {
        m_gameTextStart = g_timing.GetUnk0x08();
        m_message = g_message;
        g_message = -1;
        m_gameText->SetText(GET_TEXT(m_message));
    }
    float time = g_timing.GetUnk0x08() - m_gameTextStart;
    if (time < GAME_TEXT_TIME && m_message != -1)
    {
        int color = m_gameText->GetColor().m_value;
        int alpha = 255 - (int)(time / GAME_TEXT_TIME * 255.0f);
        if (alpha < 0)
            alpha = 0;
        else if (alpha > 255)
            alpha = 255;
        m_gameText->SetColor(SetAlpha(color, alpha));
        m_gameText->SetVisible(true);
    }
    else
        m_gameText->SetVisible(false);
}

// The frame for driving the wrong way is off for the first 0.4 second of each second.
// FUNCTION: SPEL 0x0046f3f0
void COverlayRequestors::ShowState(int state)
{
    m_pauseHeader->SetVisible(false);
    m_pauseText->SetVisible(false);
    m_quitHeader->SetVisible(false);
    m_quitText->SetVisible(false);
    m_body->SetVisible(false);
    m_turnaroundFrame->SetVisible(false);
    m_frozenFrame->SetVisible(false);
    m_raceOver->SetVisible(false);
    m_totalLoss->SetVisible(false);
    m_arrested->SetVisible(false);
    switch (state)
    {
    case OVERLAY_PAUSE:
        m_pauseHeader->SetVisible(true);
        m_pauseText->SetVisible(true);
        m_body->SetVisible(true);
        break;
    case OVERLAY_QUIT:
        m_quitHeader->SetVisible(true);
        m_quitText->SetVisible(true);
        m_body->SetVisible(true);
        break;
    case OVERLAY_TOTAL_LOSS:
        m_raceOver->SetVisible(true);
        m_totalLoss->SetVisible(true);
        break;
    case OVERLAY_ARRESTED:
        m_raceOver->SetVisible(true);
        m_arrested->SetVisible(true);
        break;
    }
    UpdateFrozenFrame();
    float time = g_timing.GetUnk0x08();
    float fraction = time - (int)g_timing.GetUnk0x08();
    if (!IsOnOwnSide(g_playerObject))
    {
        if (fraction > 0.4f)
            m_turnaroundFrame->SetVisible(true);
        else
            m_turnaroundFrame->SetVisible(false);
    }
    UpdateGameText();
}

// FUNCTION: SPEL 0x0046f570
void COverlayRequestors::Update(int state)
{
    CheckElements();
    ShowState(state);
}

// FUNCTION: SPEL 0x0046f590
void COverlayRequestors::CheckElements()
{
    CheckPointer(m_body, "Requestor body not found in overlay", SOURCE, 272);
    CheckPointer(m_frozenFrame, "Frozen Frame not found in overlay", SOURCE, 273);
    CheckPointer(m_turnaroundFrame, "Turn Around Frame not found in overlay", SOURCE, 274);
    CheckPointer(m_pauseHeader, "Pauze Header string not found in overlay", SOURCE, 276);
    CheckPointer(m_pauseText, "Pauze Text string not found in overlay", SOURCE, 277);
    CheckPointer(m_quitHeader, "Quit Header string not found in overlay", SOURCE, 278);
    CheckPointer(m_quitText, "Quit Text string not found in overlay", SOURCE, 279);
    CheckPointer(m_gameText, "Game Text string not found in overlay", SOURCE, 280);
    CheckPointer(m_raceOver, "Race over Text string not found in overlay", SOURCE, 282);
    CheckPointer(m_totalLoss, "Total loss Text string not found in overlay", SOURCE, 283);
    CheckPointer(m_arrested, "Arrested Text string not found in overlay", SOURCE, 284);
}

// SYNTHETIC: SPEL 0x0046fda0
// $CRT_CPP_Initializer

// SYNTHETIC: SPEL 0x0046fdc0
// $CRT_CPP_Initializer

// The linker of the original keeps one copy of these two for this class, the statistics and the wait screen.
// SYNTHETIC: SPEL 0x0046fdd0
// ??_ECOverlayRequestors@@UAEPAXI@Z

// SYNTHETIC: SPEL 0x004709d0
// ??1COverlayRequestors@@UAE@XZ
