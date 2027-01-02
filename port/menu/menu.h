// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2027 The vakantieracer contributors
// Additional attribution term under GPL section 7(b): see NOTICE.md
#ifndef MENU_MENU_H
#define MENU_MENU_H

#include <functional>
#include <memory>
#include <set>

#include "controls.h"
#include "data.h"

namespace menu
{

// The menu as a whole: what the unit MenuData and the object Application do in the original.

enum RaceKind
{
    RACE_NONE,
    RACE_QUICK,
    RACE_VACATION
};

// What came of the race. The names are in the assertions of the original.
enum RaceResult
{
    RR_BESTLAP,
    RR_WINRACE,
    RR_WINALL,
    RR_FORTUNE,
    RR_QUALIFY
};

const int DEFAULT_VOLUME = -1; // that of the voices

class Screen;

struct Menu
{
    // What the files say.
    Static m_static;
    MenuSettings m_settings;
    RaceOutcome m_outcome;
    std::unique_ptr<Player> m_player;

    RaceKind m_kind = RACE_NONE; // what the player chose
    std::set<RaceResult> m_results;
    std::vector<RankResult> m_ranks;
    int m_place = 0; // of the player, from 0
    std::string m_currentWave;

    bool m_isOver = false;
    bool m_isClosing = false; // the player closed the window

    bool Has(RaceResult result) const { return m_results.count(result) > 0; }

    // The form of this name, with what it inherits.
    const FormObject& GetForm(const std::string& name);
    // The looks of buttons, the sounds and the fonts that all screens share.
    Form& GetShared() { return *m_shared; }

    // Files of the menu, in the folder of the game. Without the file the picture is empty.
    Bytes ReadFile(const std::string& name);
    Picture LoadPicture(const std::string& name);

    int Random(int count); // from 0

    void PlayFile(const std::string& name, bool isCurrent = true, int volume = DEFAULT_VOLUME);
    // One of the files name0, name1 and so on.
    void PlayRandom(const std::string& name, int count, bool isCurrent = true, bool stopsCurrent = true);
    void PlayShared(const std::string& name, int volume = DEFAULT_VOLUME);
    void PlayData(const Bytes& wave, int volume);
    void StopCurrent();

    void ShowScreen(const std::string& name);
    void GoBack();
    // These come back at once. When the player has answered, or the menu stops (RESULT_CANCEL), they call what to do
    // next. In the original they wait for the answer themselves, but a browser doesn't let a program wait.
    void ShowPopup(std::unique_ptr<Form> form, std::function<void(int result)> next = nullptr);
    void ShowDialog(const std::string& text, const std::string& title, bool isQuestion,
                    std::function<void(int result)> next = nullptr);
    void AskNewPlayer(std::function<void()> next);
    // Goes on until the text isn't empty, unless the menu stops.
    void AskName(const std::string& picture, const std::string& question, const std::string& name,
                 std::function<void(const std::string& name)> next);
    void CreatePlayer(const std::string& name);

    void Start(bool isFirst);
    // After the film, or without it.
    void EndIntro();
    void StartMusic();
    // One picture. False when the menu is over.
    bool Step();
    void Exit() { m_isOver = true; }
    void Save();

    std::map<std::string, Bytes> m_resources;
    std::map<std::string, FormObject> m_forms;
    std::unique_ptr<Form> m_shared;

    // The player went to a popup or a screen while another was busy; that one goes when nothing uses it any more.
    std::map<std::string, std::unique_ptr<Screen>> m_kept;
    std::vector<std::unique_ptr<Screen>> m_released;
    Screen* m_screen = NULL;
    struct OpenPopup
    {
        std::unique_ptr<Form> m_form;
        std::function<void(int result)> m_next;
    };
    std::vector<OpenPopup> m_popups; // the last one is in front
    int m_mouseX = -1, m_mouseY = -1;

private:
    Screen* Enter(const std::string& name);
    void Continue();
    void ClosePopups();
    void HandleInput(Form* form);
    void ShowCanvas(const Picture& canvas);
    void FillResults();
    void AskForCd(std::function<void()> next);
    bool HasIntro() const;
};

extern Menu& g_menu;

enum MenuEnd
{
    MENU_STOP,
    MENU_RACE, // the player chose a race: what it needs is in the files
    MENU_FAILED
};

// isFirst: with the film, and without the results of a race. Calls end when the menu is over.
void RunMenu(bool isFirst, std::function<void(MenuEnd)> end);

} // namespace menu

#endif
