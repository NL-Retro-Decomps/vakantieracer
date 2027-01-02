// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2027 The vakantieracer contributors
// Additional attribution term under GPL section 7(b): see NOTICE.md
#ifndef MENU_DATA_H
#define MENU_DATA_H

#include <string>
#include <vector>

namespace menu
{

// What the menu knows: about the characters and tracks (static.ini), about the players (SaveGame0.rcr and so on), and
// what it tells the race and hears from it (menu.ini, game.ini and raser.ini). The files stay as the original has them,
// so a player can go on with saved games of the original.

const int CHARACTER_COUNT = 5;
const int TUNE_UP_COUNT = 4;
const int EXTRA_CAR = 5; // the car of the one who won everything

std::string ReadSetting(const std::string& file, const std::string& section, const std::string& key,
                        const std::string& normal);
// Also numbers such as 0x000E2862.
int ReadNumber(const std::string& file, const std::string& section, const std::string& key, int normal);
void WriteSetting(const std::string& file, const std::string& section, const std::string& key,
                  const std::string& value);
void WriteSetting(const std::string& file, const std::string& section, const std::string& key, int value);

// The parts between the commas.
std::vector<std::string> SplitList(const std::string& text);

struct Controls
{
    int m_up, m_down, m_left, m_right;
    int m_turbo, m_handbrake, m_horn; // EXTRA1, EXTRA2 and EXTRA3
    int m_kind;                       // 1: keyboard, 2: gamepad, 3: joystick, 4: wheel
    int m_joystickSense, m_wheelSense;
};

struct Settings
{
    int m_difficulty; // 0 to 2
    int m_resolution; // as raser.ini has it
    int m_effectsVolume, m_musicVolume, m_voicesVolume;
    bool m_hasEffects, m_hasMusic, m_hasVoices, m_showsStartInfo;
    bool m_hasAlpha, m_isSmooth, m_waitsForScreen;
    int m_gamma, m_driver, m_renderFocus;
    Controls m_controls;
};

struct Character
{
    std::string m_name;
    int m_indexInGame;
    std::string m_picture, m_carPicture, m_resultPicture, m_winPicture, m_qualifyPicture, m_losePicture, m_quickPicture,
        m_wheelPicture, m_film;
    std::string m_winText, m_winRaceText, m_story;
    std::string m_introWave, m_outroWave, m_chosenWave, m_prizeWave, m_nothingWave;
    int m_speed, m_brakes, m_acceleration, m_handling;
};

struct Track
{
    std::string m_name, m_story, m_kind, m_winText, m_qualifyText, m_loseText, m_introWave;
    int m_lapCount;
    int m_indexInGame;
    int m_qualifyPlaces[3]; // the last place, from 0, that goes on; by difficulty
};

struct TuneUp
{
    std::string m_name, m_text;
    int m_price;
};

struct WheelPrize
{
    bool m_isTuneUp;
    int m_value; // which tune-up, or how many points; -1 is a full turbo
    std::string m_picture;
};

// TStatic
struct Static
{
    int m_repairCost, m_turboCost, m_criticalDamage, m_lowPoints;
    std::vector<Track> m_tracks;
    std::vector<WheelPrize> m_prizes;
    std::vector<std::string> m_waves; // what the man in the garage says
    Character m_characters[CHARACTER_COUNT];
    TuneUp m_tuneUps[TUNE_UP_COUNT];
    Settings m_settings; // of a new player

    void Load();
    int FindCharacter(int indexInGame) const;
};

// How a player does with one character.
struct CharacterResult
{
    int m_nextTrack, m_points;
    bool m_hasWon;
    int m_damage, m_turbo;
    bool m_tuneUps[TUNE_UP_COUNT];
};

// The size of the picture in raser.ini, by the numbers of the game.
int ReadResolution();

// TSaveGame: a player.
struct Player
{
    std::string m_name;
    int m_number; // of the file
    int m_character;
    Settings m_settings;
    int m_quickCharacter, m_quickTrack;
    bool m_hasExtraCar;
    CharacterResult m_results[CHARACTER_COUNT];
    int m_track;

    Player(const std::string& name, int number, const Settings& settings);

    CharacterResult& GetResult() { return m_results[m_character]; }
    bool HasWonAll() const;

    // The resolution comes from raser.ini, as in the original. False when the file isn't there or is damaged.
    bool Load(int number);
    bool Save() const;
    // What the race reads. kind: 1 for a quick race, 2 for the vacation race, 0 for none.
    void WriteSettings(const Static& all, int kind) const;
};

struct HighScore
{
    int m_time;
    std::string m_name;
};

// TMenuIni, with the texts of the unit MenuStrings
struct MenuSettings
{
    int m_player;
    int m_previousRace; // what was driven before this: 1 for a quick race, 2 for the vacation race, 0 for none
    std::string m_intro;
    std::vector<std::string> m_pictures; // the dots
    std::vector<HighScore> m_scores;
    std::string m_strings[41];
    std::string m_places[8]; // 1e, 2e and so on

    void Load(bool isFirst, int trackCount);
    void Save(int race) const;
};

struct RankResult
{
    int m_character;
    int m_time;
};

// TGameIni: how the race went.
struct RaceOutcome
{
    bool m_isFinished = false;
    int m_damage = 0, m_money = 0, m_turbo = 0, m_time = 0;
    std::vector<int> m_laps;
    std::vector<RankResult> m_others;

    void Load(const Static& all);
};

// Keys that the player can choose, by their number in Windows.
struct KeyName
{
    int m_code;
    std::string m_name;
};
std::vector<KeyName> ReadKeyNames();
std::string FindKeyName(const std::vector<KeyName>& keys, int code);

// The numbers of the players that there are, except one.
std::vector<int> FindPlayers(int except);
void DeletePlayer(int number);

// The player list can go back to how it was.
void BackUpPlayers();
void RestorePlayers();

// The first time: takes over the saved games from the player's own copy of the game.
void ImportPlayers();

} // namespace menu

#endif
