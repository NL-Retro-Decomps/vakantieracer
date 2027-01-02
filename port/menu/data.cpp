// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2027 The vakantieracer contributors
// Additional attribution term under GPL section 7(b): see NOTICE.md
#include "data.h"

#include <algorithm>
#include <ctype.h>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <math.h>
#include <stdexcept>
#include <stdlib.h>
#include <string.h>
#include <windows.h>

#include "../platform/files.h"

namespace menu
{

namespace fs = std::filesystem;

std::string ReadSetting(const std::string& file, const std::string& section, const std::string& key,
                        const std::string& normal)
{
    char text[2048]; // as in Delphi
    GetPrivateProfileStringA(section.c_str(), key.c_str(), normal.c_str(), text, sizeof(text), file.c_str());
    return text;
}

int ReadNumber(const std::string& file, const std::string& section, const std::string& key, int normal)
{
    std::string text = ReadSetting(file, section, key, "");
    char* end;
    bool isHex = text.size() > 2 && text[0] == '0' && tolower((unsigned char) text[1]) == 'x';
    long number = isHex ? (long) strtoul(text.c_str(), &end, 16) : strtol(text.c_str(), &end, 10);
    return text.empty() || *end ? normal : number;
}

void WriteSetting(const std::string& file, const std::string& section, const std::string& key, const std::string& value)
{
    WritePrivateProfileStringA(section.c_str(), key.c_str(), value.c_str(), file.c_str());
}

void WriteSetting(const std::string& file, const std::string& section, const std::string& key, int value)
{
    WriteSetting(file, section, key, std::to_string(value));
}

std::vector<std::string> SplitList(const std::string& text)
{
    std::vector<std::string> parts;
    size_t start = 0;
    for (size_t comma = text.find(','); comma != std::string::npos; comma = text.find(',', start))
    {
        parts.push_back(text.substr(start, comma - start));
        start = comma + 1;
    }
    parts.push_back(text.substr(start));
    return parts;
}

static const char STATIC_INI[] = "static.ini";
static const char MENU_INI[] = "menu.ini";
static const char GAME_INI[] = "game.ini";
static const char RASER_INI[] = "raser.ini";

static void LoadSettings(Settings& settings)
{
    auto get = [](const char* key, int normal) { return ReadNumber(STATIC_INI, "DEFAULTSETTINGS", key, normal); };
    settings.m_difficulty = std::max(0, std::min(2, get("DIFFICULTY", 1)));
    settings.m_resolution = get("RESOLUTION", 1);
    settings.m_musicVolume = get("MUSICVOLUME", 100);
    settings.m_effectsVolume = get("FXVOLUME", 100);
    settings.m_voicesVolume = get("VOICESVOLUME", 100);
    settings.m_hasMusic = get("MUSICON", 1);
    settings.m_hasEffects = get("FXON", 1);
    settings.m_hasVoices = get("VOICESON", 1);
    settings.m_showsStartInfo = get("SHOWSTARTINFO", 1);
    settings.m_hasAlpha = get("AlphaBlending", 1);
    settings.m_isSmooth = get("BiliniarFiltering", 1); // so in the file
    settings.m_waitsForScreen = get("WaitVbl", 0);
    settings.m_gamma = get("Gamma", 0);
    settings.m_renderFocus = get("RenderFocus", 0);
    settings.m_driver = get("DriverIndex", 0);
    Controls& controls = settings.m_controls;
    controls.m_up = get("UP", 1);
    controls.m_down = get("DOWN", 1);
    controls.m_left = get("LEFT", 1);
    controls.m_right = get("RIGHT", 1);
    controls.m_turbo = get("EXTRA1", 1);
    controls.m_handbrake = get("EXTRA2", 1);
    controls.m_horn = get("EXTRA3", 1);
    controls.m_kind = get("CONTROLTYPE", 1);
    controls.m_joystickSense = get("JOYSENSITIVITY", 1);
    controls.m_wheelSense = get("WHEELSENSITIVITY", 1);
}

static Character LoadCharacter(int index)
{
    std::string section = "char" + std::to_string(index);
    auto text = [&](const char* key) { return ReadSetting(STATIC_INI, section, key, ""); };
    auto number = [&](const char* key) { return ReadNumber(STATIC_INI, section, key, 0); };
    Character character;
    character.m_name = text("Name");
    character.m_indexInGame = number("IndexInGame");
    character.m_picture = text("bitmap");
    character.m_carPicture = text("carbitmap");
    character.m_resultPicture = text("ResultsBmp");
    character.m_winPicture = text("HostWinBmp");
    character.m_qualifyPicture = text("HostQualBmp");
    character.m_losePicture = text("HostLoseBmp");
    character.m_quickPicture = text("QRBmp");
    character.m_wheelPicture = text("WOFBmp");
    character.m_film = text("Video");
    character.m_winText = text("wintext");
    character.m_winRaceText = text("winracetext");
    character.m_story = text("Story");
    character.m_introWave = text("IntroWav");
    character.m_outroWave = text("OutroWav");
    character.m_chosenWave = text("ChosenWav");
    character.m_prizeWave = text("RndWinPrizeWav");
    character.m_nothingWave = text("RndWinNothingWav");
    character.m_speed = number("Speed");
    character.m_brakes = number("Brakes");
    character.m_acceleration = number("Accell");
    character.m_handling = number("Handling");
    return character;
}

static Track LoadTrack(int index)
{
    std::string section = "track" + std::to_string(index);
    auto text = [&](const char* key) { return ReadSetting(STATIC_INI, section, key, "..."); };
    Track track;
    track.m_name = text("name");
    track.m_story = text("story");
    track.m_kind = text("type");
    track.m_winText = text("wintext");
    track.m_qualifyText = text("QualifyText");
    track.m_loseText = text("losetext");
    track.m_introWave = text("IntroWav");
    track.m_lapCount = ReadNumber(STATIC_INI, section, "nrlaps", 2);
    track.m_indexInGame = ReadNumber(STATIC_INI, section, "indexingame", 0);
    std::vector<std::string> places = SplitList(text("qualifyposition"));
    places.resize(3);
    for (int i = 0; i < 3; i++)
        track.m_qualifyPlaces[i] = std::max(0, std::min(4, atoi(places[i].c_str())));
    return track;
}

void Static::Load()
{
    m_repairCost = ReadNumber(STATIC_INI, "GARAGE", "RepairCost", 15);
    m_turboCost = ReadNumber(STATIC_INI, "GARAGE", "TurboOilCost", 20);
    m_criticalDamage = ReadNumber(STATIC_INI, "GARAGE", "CriticalDamage", 70);
    m_lowPoints = ReadNumber(STATIC_INI, "GARAGE", "LowPoints", 30);
    for (int i = 0; i < ReadNumber(STATIC_INI, "WOFPRIZES", "count", 0); i++)
    {
        std::string number = std::to_string(i);
        m_prizes.push_back({ReadNumber(STATIC_INI, "WOFPRIZES", number + "istuneup", 0) != 0,
                            ReadNumber(STATIC_INI, "WOFPRIZES", number + "value", 20),
                            ReadSetting(STATIC_INI, "WOFPRIZES", number + "ImageFile", "")});
    }
    for (int i = 0; i < ReadNumber(STATIC_INI, "WAVS", "count", 0); i++)
        m_waves.push_back(ReadSetting(STATIC_INI, "WAVS", std::to_string(i), "..."));
    for (int i = 0; i < ReadNumber(STATIC_INI, "GENERAL", "trackcount", 0); i++)
        m_tracks.push_back(LoadTrack(i));
    for (int i = 0; i < CHARACTER_COUNT; i++)
        m_characters[i] = LoadCharacter(i);
    for (int i = 0; i < TUNE_UP_COUNT; i++)
    {
        std::vector<std::string> parts = SplitList(ReadSetting(STATIC_INI, "TUNEUPS", "specs" + std::to_string(i), ""));
        parts.resize(2);
        m_tuneUps[i] = {parts[0], ReadSetting(STATIC_INI, "TUNEUPS", "text" + std::to_string(i), "..."),
                        atoi(parts[1].c_str())};
    }
    LoadSettings(m_settings);
    if (m_tracks.empty() || m_waves.size() < 5 || m_prizes.size() < 10)
        throw std::runtime_error("static.ini is not there or not complete");
}

int Static::FindCharacter(int indexInGame) const
{
    for (int i = 0; i < CHARACTER_COUNT; i++)
        if (m_characters[i].m_indexInGame == indexInGame)
            return i;
    return 0;
}

Player::Player(const std::string& name, int number, const Settings& settings)
    : m_name(name.substr(0, 18)), m_number(number), m_character(4), m_settings(settings), m_quickCharacter(0),
      m_quickTrack(0), m_hasExtraCar(false), m_results(), m_track(0)
{
    // The original forgets the difficulty when it copies settings, so static.ini has no say in it.
    m_settings.m_difficulty = 0;
}

bool Player::HasWonAll() const
{
    return std::all_of(m_results, m_results + CHARACTER_COUNT, [](const CharacterResult& one) { return one.m_hasWon; });
}

static std::string GetPlayerFile(int number)
{
    return "SaveGame" + std::to_string(number) + ".rcr";
}

// Goes through all that a saved game has, in its order. Take is what happens to each: reading or writing.
template <class Taker, class Saved> static void TakePlayer(Taker& take, Saved& player)
{
    take.Name(player.m_name);
    take.Number(player.m_number);
    take.Number(player.m_character);
    auto& settings = player.m_settings;
    take.Number(settings.m_difficulty);
    take.Number(settings.m_resolution);
    take.Number(settings.m_effectsVolume);
    take.Number(settings.m_musicVolume);
    take.Number(settings.m_voicesVolume);
    take.Flag(settings.m_hasEffects);
    take.Flag(settings.m_hasMusic);
    take.Flag(settings.m_hasVoices);
    take.Flag(settings.m_showsStartInfo);
    take.Flag(settings.m_hasAlpha);
    take.Flag(settings.m_isSmooth);
    take.Flag(settings.m_waitsForScreen);
    take.Number(settings.m_gamma);
    take.Number(settings.m_driver);
    take.Number(settings.m_renderFocus);
    auto& controls = settings.m_controls;
    take.Number(controls.m_up);
    take.Number(controls.m_down);
    take.Number(controls.m_left);
    take.Number(controls.m_right);
    take.Number(controls.m_turbo);
    take.Number(controls.m_handbrake);
    take.Number(controls.m_horn);
    take.Number(controls.m_kind);
    take.Number(controls.m_joystickSense);
    take.Number(controls.m_wheelSense);
    take.Number(player.m_quickCharacter);
    take.Number(player.m_quickTrack);
    take.Flag(player.m_hasExtraCar);
    for (auto& result : player.m_results)
    {
        take.Number(result.m_nextTrack);
        take.Number(result.m_points);
        take.Flag(result.m_hasWon);
        take.Number(result.m_damage);
        take.Number(result.m_turbo);
        for (auto& has : result.m_tuneUps)
            take.Flag(has);
    }
    take.Number(player.m_track);
}

const size_t NAME_SIZE = 32;
const size_t PLAYER_SIZE = 238;

struct PlayerReader
{
    std::string m_data;
    size_t m_place = 0;

    void Name(std::string& name)
    {
        name = m_data.substr(1, std::min<size_t>(18, (unsigned char) m_data[0]));
        m_place = NAME_SIZE + 1;
    }
    void Number(int& number)
    {
        memcpy(&number, &m_data[m_place], 4);
        m_place += 4;
    }
    void Flag(bool& flag) { flag = m_data[m_place++] != 0; }
};

struct PlayerWriter
{
    std::string m_data;

    void Name(const std::string& name)
    {
        m_data = (char) name.size() + name;
        m_data.resize(NAME_SIZE + 1);
    }
    void Number(int number) { m_data.append((const char*) &number, 4); }
    void Flag(bool flag) { m_data += (char) flag; }
};

static bool IsBetween(int value, int lowest, int highest)
{
    return value >= lowest && value <= highest;
}

int ReadResolution()
{
    int resolution = ReadNumber(RASER_INI, "PROGRAM", "RESOLUTION", 3);
    // The port draws no pictures of 256 colors. The same sizes with more colors are 6 and 3.
    return resolution == 0 ? 6 : resolution == 1 ? 3 : resolution;
}

bool Player::Load(int number)
{
    std::string path = PortFindFile(GetPlayerFile(number).c_str());
    std::ifstream file(path, std::ios::binary);
    PlayerReader reader;
    reader.m_data.assign(std::istreambuf_iterator<char>(file), std::istreambuf_iterator<char>());
    if (path.empty() || reader.m_data.size() < PLAYER_SIZE)
        return false;
    Player loaded = *this;
    TakePlayer(reader, loaded);
    // A damaged file would crash the original.
    const int LAST_TRACK = 99;
    bool isGood = IsBetween(loaded.m_character, 0, CHARACTER_COUNT - 1) &&
                  IsBetween(loaded.m_quickCharacter, 0, EXTRA_CAR) && IsBetween(loaded.m_track, 0, LAST_TRACK) &&
                  IsBetween(loaded.m_settings.m_difficulty, 0, 2) &&
                  IsBetween(loaded.m_settings.m_controls.m_kind, 1, 4);
    for (const CharacterResult& result : loaded.m_results)
        isGood = isGood && IsBetween(result.m_nextTrack, 0, LAST_TRACK);
    if (!isGood)
        return false;
    *this = loaded;
    m_number = number;
    m_settings.m_resolution = ReadResolution();
    return true;
}

bool Player::Save() const
{
    PlayerWriter writer;
    TakePlayer(writer, *this);
    std::ofstream file(PortPathToWrite(GetPlayerFile(m_number).c_str()), std::ios::binary);
    file << writer.m_data;
    file.close();
    return !file.fail();
}

// The race has louder and softer on another scale.
static int ConvertVolume(bool isOn, int volume)
{
    if (!isOn)
        return 0;
    int value = 100 - (int) pow(10.0, (100 - volume) / 100.0 * 2.0);
    return std::max(1, std::min(100, value));
}

void Player::WriteSettings(const Static& all, int kind) const
{
    auto write = [](const char* section, const char* key, int value) { WriteSetting(GAME_INI, section, key, value); };
    const Controls& controls = m_settings.m_controls;
    bool isStick = controls.m_kind >= 3;
    write("INPUT", "DEVICE", isStick ? 3 : controls.m_kind);
    write("INPUT", "LEFT", controls.m_left);
    write("INPUT", "RIGHT", controls.m_right);
    write("INPUT", "UP", controls.m_up);
    write("INPUT", "DOWN", controls.m_down);
    write("INPUT", "EXTRA1", controls.m_turbo);
    write("INPUT", "EXTRA2", controls.m_handbrake);
    write("INPUT", "EXTRA3", controls.m_horn);
    write("INPUT", "SENSITIVITY",
          !isStick ? 50 : controls.m_kind == 3 ? controls.m_joystickSense : controls.m_wheelSense);

    const Track& track = all.m_tracks[std::min<size_t>(m_track, all.m_tracks.size() - 1)];
    write("ETAPPE", "ETAPPE", track.m_indexInGame);
    write("OPTIONS", "NRLAPS", track.m_lapCount);
    write("LEAGUE", "LEAGUE", m_settings.m_difficulty);
    write("gfx options", "gamma", m_settings.m_gamma);
    write("gfx options", "alpha_blending", m_settings.m_hasAlpha);
    write("options", "waitvbl", m_settings.m_waitsForScreen);
    write("options", "filter", m_settings.m_isSmooth ? 2 : 0);

    static const char* const tuneUps[TUNE_UP_COUNT] = {"MOTOR", "BANDEN", "ABS", "VERSNELLINGSBAK"};
    if (kind)
    {
        bool isQuick = kind == 1;
        const CharacterResult& result = m_results[m_character];
        int character = all.m_characters[isQuick ? m_quickCharacter % CHARACTER_COUNT : m_character].m_indexInGame;
        write("PLAYER", "MONEY", isQuick ? 0 : result.m_points);
        write("PLAYER", "CAR", isQuick && m_hasExtraCar ? EXTRA_CAR : character);
        write("PLAYER", "DAMAGE", isQuick ? 0 : result.m_damage);
        write("PLAYER", "TURBO_AMOUNT", isQuick ? 100 : result.m_turbo);
        for (int i = 0; i < TUNE_UP_COUNT; i++)
            write("PLAYER", tuneUps[i], isQuick || result.m_tuneUps[i]);
        if (isQuick)
            write("PLAYER", "POSITION", 4);
    }

    auto writeRaser = [](const char* section, const char* key, int value) {
        WriteSetting(RASER_INI, section, key, value);
    };
    writeRaser("PROGRAM", "RESOLUTION", m_settings.m_resolution);
    writeRaser("SOUND", "MUSICVOLUME", ConvertVolume(m_settings.m_hasMusic, m_settings.m_musicVolume));
    writeRaser("SOUND", "SFXVOLUME", ConvertVolume(m_settings.m_hasEffects, m_settings.m_effectsVolume));
    writeRaser("SOUND", "POLICEVOLUME", ConvertVolume(m_settings.m_hasVoices, m_settings.m_voicesVolume));
    writeRaser("directx", "index", m_settings.m_driver);
    writeRaser("PROGRAM", "FOCUS", m_settings.m_renderFocus);
}

void MenuSettings::Load(bool isFirst, int trackCount)
{
    m_player = ReadNumber(MENU_INI, "GENERAL", "CURRENTPLAYER", 0);
    m_previousRace = isFirst ? 0 : ReadNumber(MENU_INI, "GENERAL", "PREVSTATE", 0);
    m_intro = ReadSetting(MENU_INI, "GENERAL", "INTROAVI", "");
    for (int i = 0; i < ReadNumber(MENU_INI, "BITMAPS", "COUNT", 0); i++)
        m_pictures.push_back(ReadSetting(MENU_INI, "BITMAPS", std::to_string(i), ""));
    for (int i = 0; i < trackCount; i++)
    {
        std::string number = std::to_string(i);
        m_scores.push_back({ReadNumber(MENU_INI, "HIGHSCORES", number, 0),
                            ReadSetting(MENU_INI, "HIGHSCORES", "name" + number, "<no name>")});
    }
    for (int i = 1; i <= 40; i++)
        m_strings[i] = ReadSetting(MENU_INI, "MenuStrings", std::to_string(i), "");
    for (int i = 1; i <= 7; i++)
        m_places[i] = ReadSetting(MENU_INI, "OrdinalNumbers", std::to_string(i), "");
    if (m_strings[7].empty())
        throw std::runtime_error("menu.ini is not there or not complete");
}

void MenuSettings::Save(int race) const
{
    WriteSetting(MENU_INI, "GENERAL", "CURRENTPLAYER", m_player);
    WriteSetting(MENU_INI, "GENERAL", "PREVSTATE", race);
    WriteSetting(MENU_INI, "GENERAL", "EXITCODE", race ? 40 : 255);
    for (size_t i = 0; i < m_scores.size(); i++)
    {
        WriteSetting(MENU_INI, "HIGHSCORES", std::to_string(i), m_scores[i].m_time);
        WriteSetting(MENU_INI, "HIGHSCORES", "name" + std::to_string(i), m_scores[i].m_name);
    }
    // Not used for anything: the original has the number of the music, but there is one.
    WriteSetting(MENU_INI, "MUSIC", "LAST", 1);
}

void RaceOutcome::Load(const Static& all)
{
    m_damage = ReadNumber(GAME_INI, "PLAYER", "DAMAGE", 0);
    m_money = ReadNumber(GAME_INI, "PLAYER", "MONEY", 0);
    m_turbo = ReadNumber(GAME_INI, "PLAYER", "TURBO_AMOUNT", 0);
    m_isFinished = ReadNumber(GAME_INI, "PLAYER", "FINISHED", 0) != 0;
    m_time = ReadNumber(GAME_INI, "PLAYER", "TRACKTIME", 0);
    for (int i = 1; i <= 5; i++)
    {
        int time = ReadNumber(GAME_INI, "PLAYER", "LAP_" + std::to_string(i) + "_TIME", -1);
        if (time != -1)
            m_laps.push_back(time);
    }
    for (int i = 0; i < 4; i++)
    {
        std::vector<std::string> parts = SplitList(ReadSetting(GAME_INI, "RACERS", std::to_string(i), ""));
        // Without the others there is nothing to show; the original stops with an error.
        if (parts.size() < 3)
            m_isFinished = false;
        else
            m_others.push_back({all.FindCharacter(atoi(parts[0].c_str())), atoi(parts[2].c_str())});
    }
}

std::vector<KeyName> ReadKeyNames()
{
    std::vector<KeyName> keys;
    for (int i = 0; i < ReadNumber(MENU_INI, "CONTROLKEYS", "count", 0); i++)
    {
        std::vector<std::string> parts = SplitList(ReadSetting(MENU_INI, "CONTROLKEYS", std::to_string(i), ""));
        if (parts.size() > 1)
            keys.push_back({atoi(parts[0].c_str()), parts[1]});
    }
    return keys;
}

std::string FindKeyName(const std::vector<KeyName>& keys, int code)
{
    for (const KeyName& key : keys)
        if (key.m_code == code)
            return key.m_name;
    return "";
}

static fs::path GetSaveFolder()
{
    return fs::path(PortPathToWrite("menu.ini")).parent_path();
}

// The saved games in the folder, by number. prefix: "" or "b", for those to go back to.
static std::vector<std::pair<int, fs::path>> FindFiles(const fs::path& folder, const std::string& prefix)
{
    std::vector<std::pair<int, fs::path>> files;
    std::error_code error;
    for (fs::directory_iterator it(folder, error), end; !error && it != end; it.increment(error))
    {
        std::string name = it->path().filename().string();
        for (char& letter : name)
            letter = tolower((unsigned char) letter);
        std::string start = prefix + "savegame";
        if (name.compare(0, start.size(), start) || it->path().extension().string().size() != 4 ||
            name.compare(name.size() - 4, 4, ".rcr"))
            continue;
        std::string number = name.substr(start.size(), name.size() - 4 - start.size());
        if (!number.empty() && number.size() < 6 && number.find_first_not_of("0123456789") == std::string::npos)
            files.push_back({atoi(number.c_str()), it->path()});
    }
    std::sort(files.begin(), files.end());
    return files;
}

std::vector<int> FindPlayers(int except)
{
    std::vector<int> players;
    for (const auto& file : FindFiles(GetSaveFolder(), ""))
        if (file.first != except)
            players.push_back(file.first);
    return players;
}

void DeletePlayer(int number)
{
    std::error_code error;
    for (const auto& file : FindFiles(GetSaveFolder(), ""))
        if (file.first == number)
            fs::remove(file.second, error);
}

static void CopyAll(const fs::path& from, const std::string& fromPrefix, const std::string& toPrefix)
{
    std::error_code error;
    for (const auto& file : FindFiles(from, fromPrefix))
        fs::copy_file(file.second, GetSaveFolder() / (toPrefix + GetPlayerFile(file.first)),
                      fs::copy_options::overwrite_existing, error);
}

static void RemoveAll(const std::string& prefix)
{
    std::error_code error;
    for (const auto& file : FindFiles(GetSaveFolder(), prefix))
        fs::remove(file.second, error);
}

void BackUpPlayers()
{
    RemoveAll("b");
    CopyAll(GetSaveFolder(), "", "b");
}

void RestorePlayers()
{
    RemoveAll("");
    CopyAll(GetSaveFolder(), "b", "");
    RemoveAll("b");
}

void ImportPlayers()
{
    std::error_code error;
    if (fs::exists(GetSaveFolder() / "menu.ini", error))
        return;
    std::string raser = PortFindFile("static.ini");
    fs::path folder = fs::path(raser).parent_path();
    CopyAll(folder, "", "");
}

} // namespace menu
