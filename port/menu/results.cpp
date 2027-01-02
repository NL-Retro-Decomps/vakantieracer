// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2027 The vakantieracer contributors
// Additional attribution term under GPL section 7(b): see NOTICE.md
// The screens after a race. Each does what the form with the same name in src/menu does.
#include "screens.h"
#include "sounds.h"

namespace menu
{

static Player& GetPlayer()
{
    return *g_menu.m_player;
}

static const Track& GetTrack()
{
    return g_menu.m_static.m_tracks[GetPlayer().m_track];
}

static const Character& GetCharacter()
{
    return g_menu.m_static.m_characters[GetPlayer().m_character];
}

static const Character& GetWinner()
{
    return g_menu.m_static.m_characters[g_menu.m_ranks[0].m_character % CHARACTER_COUNT];
}

ResultsScreen::ResultsScreen() : Screen("Results")
{
    Image& focus = Get<Image>("imgFocus");
    focus.m_top = g_menu.m_place * 60 + 214;
    focus.m_isTransparent = true;
    focus.m_key = 0x7f00ff;
    bool isQuick = g_menu.m_settings.m_previousRace == RACE_QUICK;
    for (size_t i = 0; i < g_menu.m_ranks.size(); i++)
    {
        int character = g_menu.m_ranks[i].m_character;
        bool isExtra = isQuick && GetPlayer().m_hasExtraCar && (int) i == g_menu.m_place;
        LoadImage("img" + std::to_string(i), isExtra || character == EXTRA_CAR
                                                 ? "res_pre"
                                                 : g_menu.m_static.m_characters[character].m_resultPicture);
    }
    Get<Grid>("grdResults").m_getText = [](int column, int row) -> std::string {
        if (column || row >= (int) g_menu.m_ranks.size())
            return "";
        int first = g_menu.m_ranks[0].m_time;
        return row ? " + " + FormatTime(g_menu.m_ranks[row].m_time - first) : FormatTime(first);
    };
    OnClick("btnOk", [isQuick]() {
        g_menu.ShowScreen(isQuick                    ? "QuickRace"
                          : g_menu.Has(RR_WINRACE) ? "WinRace"
                          : g_menu.Has(RR_FORTUNE) ? "WheelOfFortune"
                                                   : "Host");
    });
}

void ResultsScreen::Show()
{
    Screen::Show();
    g_menu.PlayFile("applaus");
    Get<Button>("btnOk").Focus();
}

void ResultsScreen::Entered()
{
    if (!g_menu.Has(RR_BESTLAP))
        return;
    g_menu.AskName("pop_rond", "", GetPlayer().m_name, [](const std::string& name) {
        if (!name.empty())
            g_menu.m_settings.m_scores[GetPlayer().m_track].m_name = name;
    });
}

HostScreen::HostScreen() : Screen("Host")
{
    OnClick("btnOk", []() { g_menu.ShowScreen("TrackWinner"); });
}

void HostScreen::Show()
{
    Screen::Show();
    bool isGood = g_menu.Has(RR_QUALIFY);
    LoadImage("imgChar", isGood ? GetCharacter().m_qualifyPicture : GetCharacter().m_losePicture);
    LoadImage("imgPosition", "res_pos" + std::to_string(g_menu.m_place + 1));
    SetText("lblTrack", GetTrack().m_name);
    SetText("lblPoints", std::to_string(GetPlayer().GetResult().m_points));
    SetText("lblTextBlock", isGood ? GetTrack().m_qualifyText : GetTrack().m_loseText);
    g_menu.PlayFile((isGood ? "prf2tr" : "prf3tr") + std::to_string(GetPlayer().m_track));
    Get<Button>("btnOk").Focus();
}

TrackWinnerScreen::TrackWinnerScreen() : Screen("TrackWinner")
{
    OnClick("btnOk", []() { g_menu.ShowScreen(g_menu.Has(RR_QUALIFY) ? "TrackIntro" : "Track"); });
}

void TrackWinnerScreen::Show()
{
    Screen::Show();
    SetText("lblTitle", FormatText(g_menu.m_settings.m_strings[27], GetWinner().m_name));
    SetText("lblTrackName", GetTrack().m_name);
    SetText("lblTextBlock", GetWinner().m_winText);
    LoadImage("imgCharacter", GetWinner().m_winPicture);
    g_menu.PlayRandom("rac" + std::to_string(g_menu.m_ranks[0].m_character) + "f", 5);
    Get<Button>("btnOk").Focus();
}

TrackIntroScreen::TrackIntroScreen() : Screen("TrackIntro", false)
{
    OnClick("imgBackGround", []() { g_menu.ShowScreen("Track"); });
    Get<Timer>("timClose").m_onTimer = []() { g_menu.ShowScreen("Track"); };
}

void TrackIntroScreen::Show()
{
    Screen::Show();
    g_menu.PlayFile("NextTrck");
    Get<Timer>("timClose").SetEnabled(true);
}

WinRaceScreen::WinRaceScreen() : Screen("WinRace")
{
    OnClick("btnOk", []() { g_menu.ShowScreen(g_menu.Has(RR_WINALL) ? "QuickRace" : "Character"); });
}

void WinRaceScreen::Show()
{
    Screen::Show();
    SetText("lblTitle", FormatText(g_menu.m_settings.m_strings[28], GetWinner().m_name));
    SetText("lblTextBlock", GetWinner().m_winRaceText);
    g_menu.PlayFile(GetWinner().m_outroWave);
    Panel& panel = Get<Panel>("pnlMovie");
    // The film starts at the corner, in its own size.
    Add(std::make_unique<FilmView>(*this, panel.GetArea(), GetWinner().m_film, true));
    Get<Button>("btnOk").Focus();
}

static const int g_lightPlaces[][2] = {
    {333, 147}, {365, 164}, {389, 189}, {404, 220}, {409, 255}, {404, 289}, {389, 318},
    {364, 343}, {334, 359}, {299, 365}, {265, 359}, {233, 343}, {209, 321}, {193, 288},
    {187, 255}, {192, 220}, {208, 188}, {231, 164}, {262, 148}, {298, 142}};
static const int LIGHT_COUNT = 20;

WheelScreen::WheelScreen() : Screen("WheelOfFortune")
{
    const Image& off = Get<Image>("LightOff");
    for (const auto& place : g_lightPlaces)
    {
        FormObject object;
        object.m_class = "TImage";
        auto light = std::make_unique<Image>(*this, nullptr, object);
        light->m_left = place[0];
        light->m_top = place[1];
        light->m_width = off.m_width;
        light->m_height = off.m_height;
        light->m_isTransparent = true;
        light->m_picture = off.m_picture;
        m_lights.push_back(light.get());
        Add(std::move(light));
    }
    auto timer = std::make_unique<Timer>(*this, nullptr, FormObject());
    m_timer = timer.get();
    Add(std::move(timer));
    m_timer->m_onTimer = [this]() { Turn(); };

    OnClick("btnOk", []() { g_menu.ShowScreen("TrackIntro"); });
    OnClick("btnStartWheel", [this]() {
        g_menu.PlayFile("startrad", false);
        PlayLoud("wavWheelStarted");
        SetState(TURNING);
        SetLight(g_menu.Random(LIGHT_COUNT));
        m_timer->SetInterval(50);
        m_slowDown = 1.15;
    });
    OnClick("btnStopWheel", [this]() {
        Get<Button>("btnStopWheel").m_isEnabled = false;
        g_menu.PlayFile("stoprad", false);
        m_slowDown = 1.5;
    });
}

void WheelScreen::Show()
{
    Screen::Show();
    LoadImage("imgCharacter", GetCharacter().m_wheelPicture);
    ShowTexts();
    g_menu.PlayFile("prf1tr" + std::to_string(GetPlayer().m_track));
    SetState(WAITING);
    m_timer->SetInterval(250);
    Get<Button>("btnStartWheel").Focus();
}

void WheelScreen::SetState(State state)
{
    m_state = state;
    Get<Button>("btnOk").m_isEnabled = state == STOPPED;
    Get<Button>("btnStartWheel").m_isEnabled = state == WAITING;
    Get<Button>("btnStopWheel").m_isEnabled = state == TURNING;
}

// For the sounds that the original plays without a volume, one at a time.
void WheelScreen::PlayLoud(const std::string& name)
{
    Bytes wave = Get<Data>(name).m_object.GetData("MemoryWav");
    StopWave("wheel");
    if (wave.size() > 4)
        PlayWave(Bytes(wave.begin() + 4, wave.end()), "wheel", 100);
}

void WheelScreen::SetLight(int index)
{
    index %= LIGHT_COUNT;
    if (index == m_light)
        return;
    m_lights[m_light]->m_picture = Get<Image>("LightOff").m_picture;
    m_light = index;
    m_lights[m_light]->m_picture = Get<Image>("LightOn").m_picture;
    if (m_state == TURNING)
        PlayLoud("wavWheel");
}

void WheelScreen::Turn()
{
    bool isAtPrize = m_light % 2 == 0;
    if (m_state == TURNING && m_timer->GetInterval() > 1000 && isAtPrize)
    {
        SetState(STOPPED);
        m_timer->SetEnabled(false);
        GivePrize();
        return;
    }
    if (m_state == WAITING)
    {
        SetLight(g_menu.Random(LIGHT_COUNT));
        return;
    }
    if (isAtPrize)
        m_timer->SetInterval((int) (m_timer->GetInterval() * m_slowDown + 0.5));
    SetLight(m_light + 1);
}

void WheelScreen::GivePrize()
{
    const WheelPrize& prize = g_menu.m_static.m_prizes[m_light / 2];
    CharacterResult& result = GetPlayer().GetResult();
    Picture picture = ReadBmp(g_menu.ReadFile(prize.m_picture));
    if (!picture.IsEmpty())
        Get<Image>("imgPrize").SetPicture(picture);
    int waveCount = 3;
    if (prize.m_isTuneUp && prize.m_value >= 0 && prize.m_value < TUNE_UP_COUNT)
        result.m_tuneUps[prize.m_value] = true;
    else if (prize.m_value == -1)
    {
        result.m_turbo = 100;
        waveCount = 4;
    }
    else if (!prize.m_isTuneUp)
        result.m_points += prize.m_value;
    if (!prize.m_isTuneUp && !prize.m_value)
        g_menu.PlayRandom(GetCharacter().m_nothingWave, 4);
    else
        g_menu.PlayRandom(GetCharacter().m_prizeWave, waveCount);
    ShowTexts();
}

void WheelScreen::ShowTexts()
{
    SetText("lblTitle", FormatText(g_menu.m_settings.m_strings[26], GetCharacter().m_name));
    SetText("lblTextBlock", GetTrack().m_winText);
    SetText("lblTrack", GetTrack().m_name);
    SetText("lblPoints", std::to_string(GetPlayer().GetResult().m_points));
}

template <class T> static std::unique_ptr<Screen> Make()
{
    return std::make_unique<T>();
}

std::unique_ptr<Screen> MakeScreen(const std::string& name)
{
    static const std::map<std::string, std::unique_ptr<Screen> (*)()> makers = {
        {"Intro", Make<IntroScreen>},
        {"MainScreen", Make<MainScreen>},
        {"Difficulty", Make<DifficultyScreen>},
        {"Character", Make<CharacterScreen>},
        {"Track", Make<TrackScreen>},
        {"QuickRace", Make<QuickRaceScreen>},
        {"Garage", Make<GarageScreen>},
        {"Player", Make<PlayerScreen>},
        {"Options", Make<OptionsScreen>},
        {"Results", Make<ResultsScreen>},
        {"Host", Make<HostScreen>},
        {"TrackWinner", Make<TrackWinnerScreen>},
        {"TrackIntro", Make<TrackIntroScreen>},
        {"WinRace", Make<WinRaceScreen>},
        {"WheelOfFortune", Make<WheelScreen>},
    };
    return makers.at(name)();
}

} // namespace menu
