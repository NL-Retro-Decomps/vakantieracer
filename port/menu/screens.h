// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2027 The vakantieracer contributors
// Additional attribution term under GPL section 7(b): see NOTICE.md
#ifndef MENU_SCREENS_H
#define MENU_SCREENS_H

#include "screen.h"

namespace menu
{

// All screens, by the names of the original.

class IntroScreen : public Screen
{
public:
    IntroScreen();
    void TakeKey(int key, bool isShift) override;
    void TickScreen() override;

private:
    FilmView* m_film;
    bool m_isOver = false;
};

class MainScreen : public Screen
{
public:
    MainScreen();
    void Show() override;
};

class DifficultyScreen : public Screen
{
public:
    DifficultyScreen();
    void Show() override;

private:
    static constexpr const char* BUTTONS[3] = {"btnEasy", "btnMedium", "btnDifficult"};
};

class CharacterScreen : public Screen
{
public:
    CharacterScreen();
    void Show() override;

private:
    void Choose(int index);
};

class TrackScreen : public Screen
{
public:
    TrackScreen();
    void Show() override;

private:
    int m_picture = 3;

    void Choose(int index);
    void ShowNextPicture();
};

class QuickRaceScreen : public Screen
{
public:
    QuickRaceScreen();
    void Show() override;
    void Entered() override;

private:
    int m_character = 0; // EXTRA_CAR for that one

    void ChooseTrack(int index);
    void ChooseCharacter(int index);
};

class GarageScreen : public Screen
{
public:
    GarageScreen();
    void Show() override;

private:
    // The first four are the tune-ups, by their numbers in static.ini.
    enum
    {
        REPAIR = TUNE_UP_COUNT,
        TURBO,
        CHOICE_COUNT,
        NOTHING = CHOICE_COUNT
    };
    static constexpr const char* BUTTONS[CHOICE_COUNT] = {"btnTUMotor", "btnTUTires", "btnTUABS",
                                                          "btnTUGears", "btnRepair",  "btnOil"};
    int m_choice = NOTHING;

    int GetPrice() const;
    void Buy();
    void ShowState();
    void ShowChoice();
    void PlayWelcome();
};

class PlayerScreen : public Screen
{
public:
    PlayerScreen();
    void Show() override;

private:
    static constexpr int BUTTON_COUNT = 4; // for the other players
    std::vector<int> m_players;
    int m_oldPlayer = 0;

    void Load(int number);
    void Choose(int button);
    void ShowPlayers();
};

class OptionsScreen : public Screen
{
public:
    OptionsScreen();
    void Show() override;
    void Hide() override;

private:
    static constexpr int KIND_COUNT = 4;
    static constexpr const char* KINDS[KIND_COUNT] = {"Keyboard", "Joypad", "Joystick", "Wheel"};
    Settings m_settings;

    bool HasOtherResolution() const;
    void ShowVideo();
    void ShowSettings();
    void ReadControls();
};

class ResultsScreen : public Screen
{
public:
    ResultsScreen();
    void Show() override;
    void Entered() override;
};

class HostScreen : public Screen
{
public:
    HostScreen();
    void Show() override;
};

class TrackWinnerScreen : public Screen
{
public:
    TrackWinnerScreen();
    void Show() override;
};

class TrackIntroScreen : public Screen
{
public:
    TrackIntroScreen();
    void Show() override;
};

class WinRaceScreen : public Screen
{
public:
    WinRaceScreen();
    void Show() override;
};

class WheelScreen : public Screen
{
public:
    WheelScreen();
    void Show() override;

private:
    enum State
    {
        WAITING,
        TURNING,
        STOPPED
    };

    State m_state = WAITING;
    int m_light = 0;
    double m_slowDown = 1;
    Timer* m_timer;
    std::vector<Image*> m_lights;

    void SetState(State state);
    void SetLight(int index);
    void Turn();
    void GivePrize();
    void ShowTexts();
    void PlayLoud(const std::string& name);
};

} // namespace menu

#endif
