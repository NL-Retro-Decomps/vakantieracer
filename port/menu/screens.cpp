// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2027 The vakantieracer contributors
// Additional attribution term under GPL section 7(b): see NOTICE.md
// The screens on the way to a race. Each does what the form with the same name in src/menu does.
#include "popups.h"
#include "screens.h"
#include "sounds.h"

#include <algorithm>

namespace menu
{

static Player& GetPlayer()
{
    return *g_menu.m_player;
}

static const std::string& GetString(int number)
{
    return g_menu.m_settings.m_strings[number];
}

// Puts dots on a piece of the background.
static Picture MakeBars(Form& form, const std::string& image)
{
    Control& place = form.Get<Control>(image);
    return form.Get<Image>("imgBackGround").m_picture.Cut(place.GetArea());
}

static std::string GetPlaceName(const Track& track)
{
    return g_menu.m_settings.m_places[track.m_qualifyPlaces[GetPlayer().m_settings.m_difficulty] + 1];
}

IntroScreen::IntroScreen()
    : Screen("Intro", false)
{
    Get<Control>("imgBackGround").m_isVisible = false;
    Get<Control>("btnHelp").m_isVisible = false;
    m_back = 0;
    auto film = std::make_unique<FilmView>(*this, Area{0, 0, 800, 600}, "D:\\" + g_menu.m_settings.m_intro, false);
    m_film = film.get();
    m_film->m_onClick = [this]() { m_film->Stop(); };
    Add(std::move(film));
}

void IntroScreen::TakeKey(int, bool)
{
    m_film->Stop();
}

void IntroScreen::TickScreen()
{
    if (m_isOver || m_film->IsPlaying())
        return;
    m_isOver = true;
    g_menu.EndIntro();
}

MainScreen::MainScreen() : Screen("MainScreen")
{
    auto choose = [](RaceKind kind) {
        g_menu.m_kind = kind;
        g_menu.ShowScreen("Difficulty");
    };
    OnClick("btnVacRace", [=]() { choose(RACE_VACATION); });
    OnClick("btnQuickRace", [=]() { choose(RACE_QUICK); });
    OnClick("btnOptions", []() { g_menu.ShowScreen("Options"); });
    OnClick("btnPlayer", []() { g_menu.ShowScreen("Player"); });
    OnClick("btnExit", []() {
        g_menu.m_kind = RACE_NONE;
        g_menu.Exit();
    });
    OnClick("imgCar", []() {
        if (GetPlayer().m_name == "Frits")
            g_menu.ShowDialog("Lang leve Michel en Hester!", "Het Vakantie Racer Menu zegt:", false);
    });
}

void MainScreen::Show()
{
    Screen::Show();
    SetText("lblTitle", FormatText(GetString(9), GetPlayer().m_name));
    SetText("lblTextBlock", GetString(10));
    Get<Button>("btnVacRace").Focus();
}

DifficultyScreen::DifficultyScreen() : Screen("Difficulty")
{
    for (int i = 0; i < 3; i++)
        OnClick(BUTTONS[i], [i]() {
            GetPlayer().m_settings.m_difficulty = i;
            g_menu.ShowScreen(g_menu.m_kind == RACE_QUICK ? "QuickRace" : "Character");
        });
    OnClick("btnMain", []() { g_menu.ShowScreen("MainScreen"); });
}

void DifficultyScreen::Show()
{
    Screen::Show();
    SetText("lblTextBlock", GetString(g_menu.m_kind == RACE_VACATION ? 11 : 12));
    Get<Button>(BUTTONS[GetPlayer().m_settings.m_difficulty]).Focus();
}

CharacterScreen::CharacterScreen() : Screen("Character")
{
    OnClick("btnMain", []() { g_menu.ShowScreen("MainScreen"); });
    OnClick("btnBack", []() { g_menu.GoBack(); });
    OnClick("btnPrevChar", [this]() { Choose((GetPlayer().m_character + CHARACTER_COUNT - 1) % CHARACTER_COUNT); });
    OnClick("btnNextChar", [this]() { Choose((GetPlayer().m_character + 1) % CHARACTER_COUNT); });
    OnClick("btnOk", []() {
        g_menu.PlayRandom(g_menu.m_static.m_characters[GetPlayer().m_character].m_chosenWave, 3, false);
        g_menu.ShowScreen("Track");
    });
    Timer& timer = Get<Timer>("tmrSound");
    timer.m_onTimer = [&timer]() {
        g_menu.PlayFile(g_menu.m_static.m_characters[GetPlayer().m_character].m_introWave);
        timer.SetEnabled(false);
    };
}

void CharacterScreen::Show()
{
    Screen::Show();
    Choose(GetPlayer().m_character);
    Get<Button>("btnOk").Focus();
}

void CharacterScreen::Choose(int index)
{
    GetPlayer().m_character = index;
    const Character& character = g_menu.m_static.m_characters[index];
    const CharacterResult& result = GetPlayer().GetResult();
    g_menu.StopCurrent();
    Get<Timer>("tmrSound").SetEnabled(true);
    Picture bars = MakeBars(*this, "imgBars");
    Canvas canvas(bars);
    DrawPoints(canvas, 10, 10, character.m_speed, 0);
    DrawPoints(canvas, 10, 38, character.m_acceleration, 0);
    DrawPoints(canvas, 10, 66, character.m_handling, 0);
    DrawPoints(canvas, 10, 94, character.m_brakes, 0);
    Get<Image>("imgBars").SetPicture(bars);
    for (int i = 0; i < 6 && i < (int) g_menu.m_static.m_tracks.size(); i++)
        Get<Image>("imgSun" + std::to_string(i)).m_isVisible = result.m_nextTrack > i || result.m_hasWon;
    LoadImage("imgCharacter", character.m_picture);
    LoadImage("imgCar", character.m_carPicture);
    SetText("lblTitle", character.m_name);
    SetText("lblTextBlock", character.m_story);
}

TrackScreen::TrackScreen() : Screen("Track")
{
    OnClick("btnMain", []() { g_menu.ShowScreen("MainScreen"); });
    OnClick("btnOk", []() { g_menu.ShowScreen("Garage"); });
    OnClick("btnPrevTrack", [this]() { Choose(GetPlayer().m_track - 1); });
    OnClick("btnNextTrack", [this]() { Choose(GetPlayer().m_track + 1); });
    Get<Timer>("timCycler").m_onTimer = [this]() { ShowNextPicture(); };
    Timer& timer = Get<Timer>("tmrSound");
    timer.m_onTimer = [&timer]() {
        g_menu.PlayFile(g_menu.m_static.m_tracks[GetPlayer().m_track].m_introWave);
        timer.SetEnabled(false);
    };
}

void TrackScreen::Show()
{
    Screen::Show();
    Choose(GetPlayer().GetResult().m_nextTrack);
    Get<Button>("btnOk").Focus();
}

void TrackScreen::Choose(int index)
{
    int last = g_menu.m_static.m_tracks.size() - 1;
    index = std::max(0, std::min(last, index));
    GetPlayer().m_track = index;
    const Track& track = g_menu.m_static.m_tracks[index];
    const HighScore& score = g_menu.m_settings.m_scores[index];
    const CharacterResult& result = GetPlayer().GetResult();
    Get<Timer>("tmrSound").SetEnabled(true);
    m_picture = 3;
    ShowNextPicture();
    SetText("lblName", track.m_name);
    SetText("lblTime", FormatTime(score.m_time));
    SetText("lblRecName", score.m_name);
    SetText("lblLength", FormatText(GetString(14), GetPlaceName(track)));
    SetText("lblType", track.m_kind);
    SetText("lblTitle", track.m_name);
    SetText("lblTextBlock", FormatText(track.m_story, GetPlaceName(track)));
    Get<Button>("btnNextTrack").m_isEnabled = index < (result.m_hasWon ? last : result.m_nextTrack);
    Get<Button>("btnPrevTrack").m_isEnabled = index > 0;
}

void TrackScreen::ShowNextPicture()
{
    m_picture = (m_picture + 1) % 4;
    // The original has two places for the pictures, to change them without flashing. Here one is enough.
    LoadImage("imgTrack1", "track" + std::to_string(GetPlayer().m_track) + "_" + std::to_string(m_picture));
    Get<Image>("imgTrack1").m_isVisible = true;
    Get<Image>("imgTrack2").m_isVisible = false;
}

QuickRaceScreen::QuickRaceScreen() : Screen("QuickRace")
{
    int trackCount = g_menu.m_static.m_tracks.size();
    OnClick("btnMain", []() { g_menu.ShowScreen("MainScreen"); });
    OnClick("btnCancel", []() { g_menu.ShowScreen("Difficulty"); });
    OnClick("btnPrevTrack", [=]() { ChooseTrack((GetPlayer().m_track + trackCount - 1) % trackCount); });
    OnClick("btnNextTrack", [=]() { ChooseTrack((GetPlayer().m_track + 1) % trackCount); });
    OnClick("btnPrevChar", [this]() { ChooseCharacter((m_character + EXTRA_CAR) % (EXTRA_CAR + 1)); });
    OnClick("btnNextChar", [this]() { ChooseCharacter((m_character + 1) % (EXTRA_CAR + 1)); });
    OnClick("btnOk", [this]() {
        GetPlayer().m_quickCharacter = m_character;
        GetPlayer().m_hasExtraCar = m_character == EXTRA_CAR;
        ShowStartInfo([]() { g_menu.Exit(); });
    });
}

void QuickRaceScreen::Show()
{
    Screen::Show();
    ChooseTrack(GetPlayer().m_track);
    ChooseCharacter(GetPlayer().HasWonAll() ? EXTRA_CAR : GetPlayer().m_quickCharacter);
    Get<Button>("btnOk").Focus();
}

void QuickRaceScreen::Entered()
{
    if (!g_menu.Has(RR_WINALL))
        return;
    g_menu.ShowPopup(std::make_unique<Popup>("TFRMFERRARI2", "pop_gwin"));
}

void QuickRaceScreen::ChooseTrack(int index)
{
    GetPlayer().m_track = index;
    const Track& track = g_menu.m_static.m_tracks[index];
    const HighScore& score = g_menu.m_settings.m_scores[index];
    LoadImage("imgTrack", "qr_trc" + std::to_string(index));
    SetText("lblTrackName", track.m_name);
    SetText("lblTime", FormatTime(score.m_time));
    SetText("lblRecName", score.m_name);
    SetText("lblLength", FormatText(GetString(14), GetPlaceName(track)));
    SetText("lblType", track.m_kind);
}

void QuickRaceScreen::ChooseCharacter(int index)
{
    m_character = index;
    bool isExtra = index == EXTRA_CAR;
    bool isLocked = isExtra && !GetPlayer().HasWonAll();
    Get<Label>("lblLocked").m_isVisible = isLocked;
    Get<Button>("btnOk").m_isEnabled = !isLocked;
    const Character& character = g_menu.m_static.m_characters[isExtra ? 0 : index];
    LoadImage("imgChar", isExtra ? "qr_pre" : character.m_quickPicture);
    Picture bars = MakeBars(*this, "imgBars");
    Canvas canvas(bars);
    DrawPoints(canvas, 5, 5, isExtra ? 5 : character.m_speed, 0);
    DrawPoints(canvas, 5, 33, isExtra ? 5 : character.m_acceleration, 0);
    DrawPoints(canvas, 5, 61, isExtra ? 5 : character.m_handling, 0);
    DrawPoints(canvas, 5, 89, isExtra ? 5 : character.m_brakes, 0);
    Get<Image>("imgBars").SetPicture(bars);
}

GarageScreen::GarageScreen() : Screen("Garage")
{
    OnClick("btnMain", []() { g_menu.ShowScreen("MainScreen"); });
    OnClick("btnCancel", []() { g_menu.GoBack(); });
    OnClick("btnOk", []() { ShowStartInfo([]() { g_menu.Exit(); }); });
    for (int i = 0; i < CHOICE_COUNT; i++)
        OnClick(BUTTONS[i], [this, i]() {
            m_choice = i;
            ShowChoice();
        });
    OnClick("btnBuyTuneUp", [this]() { Buy(); });
}

void GarageScreen::Show()
{
    Screen::Show();
    ShowState();
    PlayWelcome();
    Get<Button>("btnOk").Focus();
}

int GarageScreen::GetPrice() const
{
    const Static& all = g_menu.m_static;
    return m_choice == REPAIR  ? all.m_repairCost
           : m_choice == TURBO ? all.m_turboCost
                               : all.m_tuneUps[m_choice].m_price;
}

void GarageScreen::Buy()
{
    if (m_choice == NOTHING)
        return;
    CharacterResult& result = GetPlayer().GetResult();
    bool canUse = m_choice == REPAIR ? result.m_damage > 0
                  : m_choice == TURBO ? result.m_turbo < 100
                                      : !result.m_tuneUps[m_choice];
    bool isTuneUp = m_choice < TUNE_UP_COUNT;
    if (isTuneUp && !canUse)
        return;
    if (GetPrice() > result.m_points)
    {
        g_menu.ShowDialog(GetString(5), "", false);
        return;
    }
    if (!canUse)
        return;
    result.m_points -= GetPrice();
    if (m_choice == REPAIR)
        result.m_damage = std::max(0, result.m_damage - 10);
    else if (m_choice == TURBO)
        result.m_turbo += 10;
    else
        result.m_tuneUps[m_choice] = true;
    g_menu.PlayFile("Buy", false);
    ShowState();
}

// Half goes to the even number, as in Delphi.
static int GetTenth(int value)
{
    int tenth = value / 10;
    int rest = value % 10;
    return tenth + (rest > 5 || (rest == 5 && tenth % 2));
}

void GarageScreen::ShowState()
{
    const CharacterResult& result = GetPlayer().GetResult();
    for (int i = 0; i < TUNE_UP_COUNT; i++)
        Get<Button>(BUTTONS[i]).m_isEnabled = !result.m_tuneUps[i];
    Get<Button>(BUTTONS[REPAIR]).m_isEnabled = result.m_damage > 0;
    Get<Button>(BUTTONS[TURBO]).m_isEnabled = result.m_turbo < 100;
    Picture bars = MakeBars(*this, "imgDamageOil");
    Canvas canvas(bars);
    DrawPoints(canvas, 2, 30, GetTenth(result.m_damage), -GetTenth(result.m_damage));
    DrawPoints(canvas, 2, 2, 0, GetTenth(result.m_turbo));
    Get<Image>("imgDamageOil").SetPicture(bars);
    ShowChoice();
}

void GarageScreen::ShowChoice()
{
    SetText("lblPoints", std::to_string(GetPlayer().GetResult().m_points));
    if (m_choice == NOTHING)
        return;
    bool isTuneUp = m_choice < TUNE_UP_COUNT;
    const TuneUp& tuneUp = g_menu.m_static.m_tuneUps[isTuneUp ? m_choice : 0];
    SetText("lblTitle", isTuneUp ? tuneUp.m_name : GetString(m_choice == REPAIR ? 35 : 34));
    SetText("lblTextBlock", isTuneUp ? tuneUp.m_text : GetString(m_choice == REPAIR ? 20 : 19));
    SetText("lblPrice", FormatText(GetString(13), std::to_string(GetPrice())));
}

void GarageScreen::PlayWelcome()
{
    const Static& all = g_menu.m_static;
    const CharacterResult& result = GetPlayer().GetResult();
    if (!g_menu.m_settings.m_previousRace)
        g_menu.PlayFile(all.m_waves[0]);
    else if (result.m_damage > all.m_criticalDamage)
        g_menu.PlayFile(all.m_waves[1]);
    else if (result.m_points < all.m_lowPoints)
        g_menu.PlayFile(all.m_waves[2]);
    else
        g_menu.PlayRandom(all.m_waves[g_menu.Has(RR_QUALIFY) ? 3 : 4], 4);
}

PlayerScreen::PlayerScreen() : Screen("Player")
{
    OnClick("btnOk", []() { g_menu.GoBack(); });
    OnClick("btnCancel", [this]() {
        RestorePlayers();
        Load(m_oldPlayer);
        g_menu.GoBack();
    });
    OnClick("btnDeletePlayer", [this]() {
        g_menu.ShowDialog(FormatText(GetString(4), GetPlayer().m_name), "", true, [this](int result) {
            if (result != RESULT_YES)
                return;
            DeletePlayer(GetPlayer().m_number);
            Choose(0);
        });
    });
    for (int i = 0; i < BUTTON_COUNT; i++)
        OnClick("btn" + std::to_string(i + 1), [this, i]() { Choose(i); });
}

void PlayerScreen::Show()
{
    Screen::Show();
    GetPlayer().Save();
    m_oldPlayer = GetPlayer().m_number;
    BackUpPlayers();
    ShowPlayers();
    Get<Button>("btnOk").Focus();
}

void PlayerScreen::Load(int number)
{
    Player player("", number, g_menu.m_static.m_settings);
    if (!player.Load(number))
        return;
    GetPlayer() = player;
    SetMusicVolume(player.m_settings.m_musicVolume);
}

void PlayerScreen::Choose(int button)
{
    if (button < (int) m_players.size())
    {
        Load(m_players[button]);
        ShowPlayers();
        return;
    }
    // A new player keeps the settings of this one, but not the difficulty.
    Settings settings = GetPlayer().m_settings;
    g_menu.AskNewPlayer([this, settings]() {
        int difficulty = GetPlayer().m_settings.m_difficulty;
        GetPlayer().m_settings = settings;
        GetPlayer().m_settings.m_difficulty = difficulty;
        GetPlayer().Save();
        ShowPlayers();
    });
}

void PlayerScreen::ShowPlayers()
{
    auto showPlayer = [this](int button, const std::string& look, const std::string& name) {
        Button& control = Get<Button>("btn" + std::to_string(button));
        control.SetLook(&Get<ButtonLook>(look));
        control.m_caption = name;
    };
    showPlayer(0, "def" + std::to_string(GetPlayer().m_character), GetPlayer().m_name);
    m_players = FindPlayers(GetPlayer().m_number);
    for (int i = 0; i < BUTTON_COUNT; i++)
    {
        Player player("", 0, g_menu.m_static.m_settings);
        // A damaged file leaves its button empty.
        while (i < (int) m_players.size() && !player.Load(m_players[i]))
            m_players.erase(m_players.begin() + i);
        if (i < (int) m_players.size())
            showPlayer(i + 1, "def" + std::to_string(player.m_character), player.m_name);
        else
            showPlayer(i + 1, "defEmpty", GetString(17));
    }
    Get<Button>("btnDeletePlayer").m_isEnabled = !m_players.empty();
}

OptionsScreen::OptionsScreen() : Screen("Options")
{
    const std::pair<const char*, const char*> images[] = {{"imgDisableLow", "OPT_DLOW"},
                                                          {"imgDisableHigh", "OPT_DHIG"},
                                                          {"imgVoiceOn", "OPT_STE1"},
                                                          {"imgMusicOn", "OPT_MUZ1"},
                                                          {"imgSoundOn", "OPT_SFX1"}};
    for (const auto& image : images)
        LoadImage(image.first, image.second);

    OnClick("btnCancel", []() { g_menu.ShowScreen("MainScreen"); });
    OnClick("btnOk", [this]() {
        ReadControls();
        // The difficulty stays what it is.
        m_settings.m_difficulty = GetPlayer().m_settings.m_difficulty;
        GetPlayer().m_settings = m_settings;
        g_menu.ShowScreen("MainScreen");
    });
    for (int i = 0; i < KIND_COUNT; i++)
    {
        OnClick(std::string("opt") + KINDS[i], [this, i]() {
            for (int j = 0; j < KIND_COUNT; j++)
                Get<Image>(std::string("img") + KINDS[j]).m_isVisible = i == j;
            Get<Button>("btnControls").m_isEnabled = i != 1;
        });
        OnClick(std::string("lbl") + KINDS[i], [this, i]() { Get<Button>(std::string("opt") + KINDS[i]).Click(); });
    }
    for (const char* name : {"VideoLow", "VideoMedium", "VideoHigh"})
    {
        Button& option = Get<Button>(std::string("opt") + name);
        option.m_onClick = [this]() { ShowVideo(); };
        OnClick(std::string("lbl") + name, [&option]() {
            if (option.m_isEnabled)
                option.Click();
        });
    }
    Button& card = Get<Button>("chkVideo3d");
    // Without it the original draws without a video card, in 256 colors. The port can't, so this one stays on.
    card.m_onClick = [this, &card]() {
        card.SetChecked(true);
        ShowVideo();
    };
    OnClick("lblVideo3d", [&card]() { card.Click(); });
    OnClick("lblStartInfoOn", [this]() {
        Button& check = Get<Button>("chkStartInfoOn");
        check.SetChecked(!check.m_isChecked);
    });

    Get<Slider>("sldrMusic").m_onChange = [this]() {
        int volume = Get<Slider>("sldrMusic").GetPosition();
        Get<Image>("imgMusicOn").m_isVisible = volume > 0;
        if (volume > 0)
            SetMusicVolume(volume);
    };
    for (const char* name : {"Sound", "Voice"})
    {
        Slider& slider = Get<Slider>(std::string("sldr") + name);
        Image& image = Get<Image>(std::string("img") + name + "On");
        slider.m_onChange = [this, &slider, &image]() {
            Bytes wave = Get<Data>("wavIrritatingAsHell").m_object.GetData("WavFileData"); // the name of the original
            if (wave.size() > 4)
                g_menu.PlayData(Bytes(wave.begin() + 4, wave.end()), slider.GetPosition());
            image.m_isVisible = slider.GetPosition() > 0;
        };
    }

    OnClick("btnControls", [this]() {
        ReadControls();
        if (m_settings.m_controls.m_kind == 1)
            AskKeys(m_settings.m_controls);
        else
            AskSense(m_settings.m_controls);
    });
    OnClick("btnVideoAdvanced", [this]() {
        ReadControls();
        AskDisplay(m_settings, [this]() { ShowSettings(); });
    });
}

void OptionsScreen::Show()
{
    Screen::Show();
    m_settings = GetPlayer().m_settings;
    ShowSettings();
    Get<Button>("btnOk").Focus();
}

void OptionsScreen::Hide()
{
    SetMusicVolume(GetPlayer().m_settings.m_musicVolume);
}

// 6 is low, 3 normal and 4 high. The others are from the popup, and show as high.
bool OptionsScreen::HasOtherResolution() const
{
    int resolution = m_settings.m_resolution;
    return resolution != 3 && resolution != 4 && resolution != 6;
}

void OptionsScreen::ShowVideo()
{
    bool isCard = Get<Button>("chkVideo3d").m_isChecked;
    Get<Button>("optVideoLow").m_isEnabled = !isCard;
    Get<Image>("imgDisableLow").m_isVisible = isCard;
    Get<Button>("optVideoHigh").m_isEnabled = isCard;
    Get<Image>("imgDisableHigh").m_isVisible = !isCard;
    for (const char* name : {"VideoLow", "VideoMedium", "VideoHigh"})
        Get<Image>(std::string("img") + name).m_isVisible = Get<Button>(std::string("opt") + name).m_isChecked;
    Get<Image>("imgVideo3d").m_isVisible = isCard;
}

void OptionsScreen::ShowSettings()
{
    int resolution = m_settings.m_resolution;
    Get<Button>("chkVideo3d").SetChecked(true);
    Get<Button>("optVideoLow").SetChecked(resolution == 6);
    Get<Button>("optVideoMedium").SetChecked(resolution == 3);
    Get<Button>("optVideoHigh").SetChecked(resolution == 4 || HasOtherResolution());
    ShowVideo();
    Get<Button>("chkStartInfoOn").SetChecked(m_settings.m_showsStartInfo);
    Get<Slider>("sldrMusic").SetPosition(m_settings.m_hasMusic ? m_settings.m_musicVolume : 0);
    Get<Slider>("sldrSound").SetPosition(m_settings.m_hasEffects ? m_settings.m_effectsVolume : 0);
    Get<Slider>("sldrVoice").SetPosition(m_settings.m_voicesVolume);
    int kind = std::max(1, std::min(KIND_COUNT, m_settings.m_controls.m_kind));
    Get<Button>(std::string("opt") + KINDS[kind - 1]).Click();
}

void OptionsScreen::ReadControls()
{
    auto isChecked = [this](const std::string& name) { return Get<Button>(name).m_isChecked; };
    if (isChecked("optVideoLow"))
        m_settings.m_resolution = 6;
    else if (isChecked("optVideoMedium"))
        m_settings.m_resolution = 3;
    else if (!HasOtherResolution())
        m_settings.m_resolution = 4;
    m_settings.m_showsStartInfo = isChecked("chkStartInfoOn");
    m_settings.m_musicVolume = Get<Slider>("sldrMusic").GetPosition();
    m_settings.m_hasMusic = m_settings.m_musicVolume > 0;
    m_settings.m_effectsVolume = Get<Slider>("sldrSound").GetPosition();
    m_settings.m_hasEffects = m_settings.m_effectsVolume > 0;
    m_settings.m_voicesVolume = Get<Slider>("sldrVoice").GetPosition();
    for (int i = 0; i < KIND_COUNT; i++)
        if (isChecked(std::string("opt") + KINDS[i]))
            m_settings.m_controls.m_kind = i + 1;
}

} // namespace menu
