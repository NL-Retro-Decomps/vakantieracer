// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2027 The vakantieracer contributors
// Additional attribution term under GPL section 7(b): see NOTICE.md
#include "menu.h"

#include <SDL3/SDL.h>
#include <algorithm>
#include <fstream>
#include <iterator>
#include <stdexcept>
#include <time.h>

#include "../platform/files.h"
#include "../platform/port.h"
#include "../platform/renderer.h"
#include "help.h"
#include "screen.h"
#include "sounds.h"

namespace menu
{

// Never deleted: the sounds and the window go first.
Menu& g_menu = *new Menu;

int Menu::Random(int count)
{
    return PortRandom() % count;
}

Bytes Menu::ReadFile(const std::string& name)
{
    std::filesystem::path path = PortFindFile(name.c_str());
    if (path.empty())
        return Bytes();
    std::ifstream file(path, std::ios::binary);
    return Bytes(std::istreambuf_iterator<char>(file), std::istreambuf_iterator<char>());
}

Picture Menu::LoadPicture(const std::string& name)
{
    return ReadBmp(ReadFile(name + ".bmp"));
}

const FormObject& Menu::GetForm(const std::string& name)
{
    auto found = m_forms.find(name);
    if (found != m_forms.end())
        return found->second;
    FormObject form;
    if (!ReadForm(m_resources[name], form))
        throw std::runtime_error("Menu.exe has no form " + name);
    // What a form inherits from is not in the file, but what it takes over from there is marked only by its name.
    static const char* const popups[] = {"TFRMNOCD",          "TFRMFERRARI2",         "TFRMSTARTINFO",
                                         "TFRMKEYSETTINGS",   "TFRMWHEELSETTINGS",    "TFRMJOYSTICKSETTINGS",
                                         "TFRMDISPLAYSETTINGS"};
    static const char* const others[] = {"TDATA", "TFRMMENUDIALOG", "TFRMPLAYERNAME", "TGAMEMENUSCREEN",
                                         "TGAMEMENUPOPUP"};
    if (std::find(std::begin(popups), std::end(popups), name) != std::end(popups))
        InheritForm(GetForm("TGAMEMENUPOPUP"), form);
    else if (std::find(std::begin(others), std::end(others), name) == std::end(others))
        InheritForm(GetForm("TGAMEMENUSCREEN"), form);
    return m_forms[name] = form;
}

void Menu::PlayData(const Bytes& wave, int volume)
{
    if (volume == DEFAULT_VOLUME)
        volume = m_player ? m_player->m_settings.m_voicesVolume : 60;
    PlayWave(wave, "", volume);
}

// The sounds in Menu.exe have their size in front.
void Menu::PlayShared(const std::string& name, int volume)
{
    Bytes wave = GetShared().Get<Data>(name).m_object.GetData("WavFileData");
    if (wave.size() > 4)
        PlayData(Bytes(wave.begin() + 4, wave.end()), volume);
}

void Menu::PlayFile(const std::string& name, bool isCurrent, int volume)
{
    Bytes wave = ReadFile(name + ".wav");
    if (wave.empty())
        return;
    if (isCurrent)
    {
        StopCurrent();
        m_currentWave = name;
    }
    if (volume == DEFAULT_VOLUME)
        volume = m_player ? m_player->m_settings.m_voicesVolume : 60;
    PlayWave(wave, name, volume);
}

void Menu::PlayRandom(const std::string& name, int count, bool isCurrent, bool stopsCurrent)
{
    if (stopsCurrent)
        StopCurrent();
    PlayFile(name + std::to_string(Random(count)), isCurrent);
}

void Menu::StopCurrent()
{
    StopWave(m_currentWave);
}

void Menu::StartMusic()
{
    const Settings& settings = m_player ? m_player->m_settings : m_static.m_settings;
    PlayMusic(ReadFile("menumsc.wav"), settings.m_musicVolume);
}

Screen* Menu::Enter(const std::string& name)
{
    std::unique_ptr<Screen>& screen = m_kept[name];
    if (!screen)
        screen = MakeScreen(name);
    m_screen = screen.get();
    return m_screen;
}

void Menu::ShowScreen(const std::string& name)
{
    Screen* old = m_screen;
    Screen* next = Enter(name);
    if (old)
    {
        old->Hide();
        next->m_previousName = old->m_screenName;
        // Its button is still busy, so it goes later.
        m_released.push_back(std::move(m_kept[old->m_screenName]));
        m_kept.erase(old->m_screenName);
    }
    next->Show();
    next->Entered();
}

void Menu::GoBack()
{
    if (m_screen->m_previousName.empty())
        return;
    Screen* old = m_screen;
    Screen* next = Enter(old->m_previousName);
    old->Hide();
    next->Show();
    next->Entered();
}

void Menu::ShowPopup(std::unique_ptr<Form> form, std::function<void(int result)> next)
{
    form->m_left = (800 - form->m_width) / 2;
    form->m_top = (600 - form->m_height) / 2;
    form->m_result = RESULT_NONE;
    // The mouse is no longer on what is behind it.
    if (Form* behind = m_popups.empty() ? (Form*) m_screen : m_popups.back().m_form.get())
        behind->MoveMouse(-1, -1);
    m_popups.push_back({std::move(form), next});
    Form& shown = *m_popups.back().m_form;
    shown.Show();
    if (!shown.GetFocus())
        shown.FocusFirst();
}

// What comes next can open another one.
void Menu::ClosePopups()
{
    while (!m_popups.empty() && (m_isOver || m_popups.back().m_form->m_result))
    {
        OpenPopup popup = std::move(m_popups.back());
        m_popups.pop_back();
        if (popup.m_next)
            popup.m_next(m_isOver ? RESULT_CANCEL : popup.m_form->m_result);
    }
}

void Menu::ShowDialog(const std::string& text, const std::string& title, bool isQuestion,
                      std::function<void(int result)> next)
{
    auto form = std::make_unique<Form>(GetForm("TFRMMENUDIALOG"));
    Form& dialog = *form;
    dialog.Get<Label>("lblDialogText").SetText(text);
    dialog.Get<Label>("lblTitle").SetText(title);
    std::vector<std::string> names = {"btnOk"};
    if (isQuestion)
        names = {"btnYes", "btnNo"};
    for (const char* name : {"btnOk", "btnCancel", "btnYes", "btnNo"})
        dialog.Get<Button>(name).m_isVisible = false;
    int width = 0;
    for (const std::string& name : names)
        width += dialog.Get<Button>(name).m_width;
    int left = (dialog.m_width - width) / 2;
    for (const std::string& name : names)
    {
        Button& button = dialog.Get<Button>(name);
        button.m_isVisible = true;
        button.m_left = left;
        left += button.m_width - 1;
    }
    dialog.Get<Button>(names[0]).Focus();
    PlayShared("wavRequest");
    ShowPopup(std::move(form), [this, next](int result) {
        PlayShared("wavReqClose");
        if (next)
            next(result);
    });
}

void Menu::AskName(const std::string& picture, const std::string& question, const std::string& name,
                   std::function<void(const std::string& name)> next)
{
    auto popup = std::make_unique<Form>(GetForm("TFRMPLAYERNAME"));
    Form& form = *popup;
    Button& ok = form.Get<Button>("btnOk");
    Edit& edit = form.Get<Edit>("txtPlayerName");
    form.Get<Image>("imgBackGround").SetPicture(LoadPicture(picture));
    if (!question.empty())
        form.Get<Label>("lblEnterName").SetText(question);
    form.Get<Button>("btnCancel").m_isVisible = false;
    ConnectHelp(form);
    ok.m_left = (form.m_width - ok.m_width) / 2;
    edit.m_back = 0x00d6ff;
    edit.m_onChange = [&ok, &edit]() { ok.m_isEnabled = !edit.m_caption.empty(); };
    edit.SetText(name);
    edit.Focus();
    edit.SelectAll();
    ShowPopup(std::move(popup), [=, &edit](int) {
        if (edit.m_caption.empty() && !m_isOver)
            AskName(picture, question, "", next);
        else
            next(edit.m_caption);
    });
}

void Menu::CreatePlayer(const std::string& name)
{
    int number = 0;
    std::vector<int> players = FindPlayers(-1);
    while (std::find(players.begin(), players.end(), number) != players.end())
        number++;
    m_player = std::make_unique<Player>(name, number, m_static.m_settings);
    m_player->m_settings.m_resolution = ReadResolution();
    m_player->Save();
    m_settings.m_player = number;
}

void Menu::AskNewPlayer(std::function<void()> next)
{
    AskName("POP_SPLR", m_settings.m_strings[7], m_settings.m_strings[8], [=](const std::string& name) {
        if (m_isOver)
            return;
        CreatePlayer(name);
        next();
    });
}

// What the race wrote down: for the vacation race it also changes how the player does.
void Menu::FillResults()
{
    bool isVacation = m_kind == RACE_VACATION;
    int last = m_static.m_tracks.size() - 1;
    int track = m_player->m_track = std::min(last, m_player->m_track);
    if (!m_outcome.m_isFinished)
        return;
    CharacterResult& result = m_player->GetResult();
    if (isVacation)
    {
        std::fill(result.m_tuneUps, result.m_tuneUps + TUNE_UP_COUNT, false);
        result.m_points = m_outcome.m_money;
        result.m_turbo = m_outcome.m_turbo;
        result.m_damage = m_outcome.m_damage;
    }

    int character = isVacation ? m_player->m_character : m_player->m_quickCharacter;
    RankResult own = {character, m_outcome.m_time};
    m_ranks = m_outcome.m_others;
    m_ranks.push_back(own);
    std::stable_sort(m_ranks.begin(), m_ranks.end(),
                     [](const RankResult& a, const RankResult& b) { return a.m_time < b.m_time; });
    for (size_t i = 0; i < m_ranks.size(); i++)
        if (m_ranks[i].m_character == own.m_character && m_ranks[i].m_time == own.m_time)
            m_place = i;

    HighScore& score = m_settings.m_scores[track];
    for (size_t i = 0; i < m_outcome.m_laps.size() && (int) i < m_static.m_tracks[track].m_lapCount; i++)
        if (m_outcome.m_laps[i] < score.m_time)
        {
            m_results.insert(RR_BESTLAP);
            score.m_time = m_outcome.m_laps[i];
        }
    if (!isVacation)
        return;
    if (m_place == 0 && track == last)
    {
        m_results.insert(RR_WINRACE);
        result.m_hasWon = true;
        // Only the first time: after this the next track is the first one again.
        if (result.m_nextTrack == track && m_player->HasWonAll())
            m_results.insert(RR_WINALL);
    }
    else if (m_place == 0)
        m_results.insert(RR_FORTUNE);
    if (m_place <= m_static.m_tracks[track].m_qualifyPlaces[m_player->m_settings.m_difficulty])
    {
        m_results.insert(RR_QUALIFY);
        result.m_nextTrack = track == last ? 0 : track + 1;
    }
}

bool Menu::HasIntro() const
{
    return !PortFindFile(("D:\\" + m_settings.m_intro).c_str()).empty();
}

void Menu::AskForCd(std::function<void()> next)
{
    if (HasIntro())
    {
        next();
        return;
    }
    ShowPopup(std::make_unique<Popup>("TFRMNOCD", "pop_nocd"), [=](int result) {
        if (m_isOver)
            return;
        if (result == RESULT_NO)
            Exit();
        else if (result == RESULT_IGNORE)
            next();
        else
            AskForCd(next);
    });
}

void Menu::Start(bool isFirst)
{
    Bytes program = ReadFile("Menu.exe");
    if (program.empty())
        throw std::runtime_error("Menu.exe is not in the folder of the game");
    m_resources = ReadResources(program);
    m_shared = std::make_unique<Form>(GetForm("TDATA"));
    const char* const fonts[FONT_COUNT] = {"MenuFont1", "MenuFont2"};
    for (int i = 0; i < FONT_COUNT; i++)
    {
        Bytes font = m_shared->Get<Data>(fonts[i]).m_object.GetData("Data");
        if (font.size() < 4 || !LoadFont((FontFace) i, Bytes(font.begin() + 4, font.end())))
            throw std::runtime_error("the fonts in Menu.exe can't be read");
    }
    m_static.Load();
    m_settings.Load(isFirst, m_static.m_tracks.size());
    // Only now: this makes menu.ini, and without it the players come from the folder of the game.
    ImportPlayers();
    if (!isFirst)
        m_outcome.Load(m_static);
    AskForCd([this]() { Continue(); });
}

void Menu::Continue()
{
    auto load = [this]() {
        m_player = std::make_unique<Player>("", 0, m_static.m_settings);
        if (m_settings.m_player < 0 || !m_player->Load(m_settings.m_player))
            m_player.reset();
        return m_player != NULL;
    };
    m_kind = (RaceKind) m_settings.m_previousRace;
    if (m_kind != RACE_QUICK && m_kind != RACE_VACATION)
        m_kind = RACE_NONE;
    auto start = [this]() {
        if (HasIntro())
            ShowScreen("Intro");
        else
            EndIntro();
    };
    if (m_kind != RACE_NONE && !load())
    {
        m_kind = RACE_NONE;
        ShowDialog(m_settings.m_strings[24], "", false, [=](int) {
            if (!m_isOver)
                start();
        });
        return;
    }
    if (m_kind == RACE_NONE)
    {
        start();
        return;
    }
    StartMusic();
    FillResults();
    if (m_outcome.m_isFinished)
        ShowScreen("Results");
    else
        ShowScreen(m_kind == RACE_QUICK ? "QuickRace" : "Track");
}

void Menu::EndIntro()
{
    if (!m_player)
    {
        m_player = std::make_unique<Player>("", 0, m_static.m_settings);
        if (m_settings.m_player < 0 || !m_player->Load(m_settings.m_player))
            m_player.reset();
    }
    StartMusic();
    // The screen of the film is black and empty by now.
    if (m_player)
        ShowScreen("MainScreen");
    else
        AskNewPlayer([this]() { ShowScreen("MainScreen"); });
}

void Menu::Save()
{
    if (!m_player)
        return;
    RaceKind race = m_isClosing ? RACE_NONE : m_kind;
    m_settings.m_player = m_player->m_number;
    m_settings.Save(race);
    if (!m_player->Save())
        fprintf(stderr, "Can't save the player\n");
    m_player->WriteSettings(m_static, race);
}

// Gives the form what the player did.
void Menu::HandleInput(Form* form)
{
    PortWantText(form && dynamic_cast<Edit*>(form->GetFocus()));
    PortInput input;
    while (PortTakeInput(input))
    {
        bool isMouse = input.m_kind != PortInput::KEY && input.m_kind != PortInput::TEXT;
        if (isMouse)
        {
            m_mouseX = input.m_x;
            m_mouseY = input.m_y;
        }
        if (!form)
            continue;
        switch (input.m_kind)
        {
        case PortInput::MOUSE_MOVE:
            break;
        case PortInput::MOUSE_DOWN:
            form->PressMouse(input.m_x, input.m_y);
            break;
        case PortInput::MOUSE_UP:
            form->ReleaseMouse(input.m_x, input.m_y);
            break;
        case PortInput::MOUSE_WHEEL:
            form->TurnWheel(input.m_steps);
            break;
        case PortInput::KEY:
            form->TakeKey(input.m_key, input.m_isShift);
            break;
        case PortInput::TEXT:
            form->TakeText(FromUtf8(input.m_text));
            break;
        }
        // That can have been the end of this screen. What comes after it is for the next one.
        if (!isMouse || input.m_kind != PortInput::MOUSE_MOVE)
            return;
    }
    // Also when the mouse stands still: what is under it can change.
    if (form)
        form->MoveMouse(m_mouseX, m_mouseY);
}

void Menu::ShowCanvas(const Picture& canvas)
{
    static RenderTarget* target = PortCreateTarget(canvas.m_width, canvas.m_height);
    static std::vector<Color> shown;
    static int waiting = 0;
    // Now and then also the same picture again, for a window that changed.
    if (shown != canvas.m_pixels || ++waiting > 15)
    {
        waiting = 0;
        shown = canvas.m_pixels;
        PortWriteTarget(target, (const uint8_t*) canvas.m_pixels.data());
        PortShowTarget(target);
    }
#ifndef __EMSCRIPTEN__ // there the browser says when the next one comes
    SDL_Delay(15);
#endif
}

bool Menu::Step()
{
    if (m_isOver)
        return false;
    static Picture canvas(800, 600);
    HandleInput(m_popups.empty() ? (Form*) m_screen : m_popups.back().m_form.get());
    if (PortIsClosing())
    {
        m_isClosing = true;
        Exit();
        ClosePopups();
        return false;
    }
    long long now = PortGetMicroseconds() / 1000;
    if (m_screen)
        m_screen->Tick(now);
    if (m_screen && m_popups.empty())
        m_screen->TickScreen();
    for (size_t i = 0; i < m_popups.size(); i++)
        m_popups[i].m_form->Tick(now);
    if (m_popups.empty())
        m_released.clear();
    Canvas whole(canvas);
    if (m_screen)
        m_screen->Paint(whole);
    else
        whole.Fill({0, 0, 800, 600}, 0);
    for (OpenPopup& popup : m_popups)
        popup.m_form->Paint(whole);
    ShowCanvas(canvas);
    ClosePopups();
    return !m_isOver;
}

static bool g_hasFailed;

void RunMenu(bool isFirst, std::function<void(MenuEnd)> end)
{
    // Runs a part of the menu. False when that fails.
    static auto attempt = [](std::function<bool()> part) {
        try
        {
            return part();
        }
        catch (const std::exception& error)
        {
            PortShowError(std::string("The menu can't go on: ") + error.what());
            g_hasFailed = true;
            return false;
        }
    };
    PortSeedRandom(time(NULL));
    PortOpenWindow();
    PortRunLoop(
        [isFirst]() {
            static bool isStarted = false;
            return attempt([isFirst]() {
                if (!isStarted)
                {
                    isStarted = true;
                    g_menu.Start(isFirst);
                }
                return g_menu.Step();
            });
        },
        [end]() {
            attempt([]() {
                if (!g_hasFailed)
                    g_menu.Save();
                return true;
            });
            StopSounds();
            end(g_hasFailed                                         ? MENU_FAILED
                : g_menu.m_isClosing || g_menu.m_kind == RACE_NONE ? MENU_STOP
                                                                    : MENU_RACE);
        });
}

} // namespace menu
