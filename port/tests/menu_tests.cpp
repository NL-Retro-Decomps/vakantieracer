// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2027 The vakantieracer contributors
// Additional attribution term under GPL section 7(b): see NOTICE.md
// Tests of the menu. They need nothing of the game: the small files in them are made here.
#include <filesystem>
#include <fstream>
#include <iterator>
#include <stdio.h>
#include <string.h>

#include "../menu/data.h"
#include "../menu/films.h"
#include "../menu/forms.h"
#include "../menu/picture.h"
#include "../menu/text.h"
#include "../platform/files.h"

namespace fs = std::filesystem;
using namespace menu;

static int g_failures = 0;

#define CHECK(condition) \
    if (!(condition)) \
    { \
        printf("%s:%d: %s\n", __FILE__, __LINE__, #condition); \
        g_failures++; \
    }

static std::string Number(unsigned int value, int size = 4)
{
    return std::string((const char*) &value, size);
}

static std::string Text(const std::string& text)
{
    return (char) text.size() + text;
}

static Bytes ToBytes(const std::string& text)
{
    return Bytes(text.begin(), text.end());
}

// Every shorter version, and every version with one other byte, has to be refused or read, without a crash. The build
// with memory checks looks at what is read.
template <class Reader> static void Damage(const std::string& file, Reader read)
{
    for (size_t size = 0; size < file.size(); size++)
        read(ToBytes(file.substr(0, size)));
    for (size_t i = 0; i < file.size(); i++)
        for (int value : {0, 1, 0x7f, 0x80, 0xff})
        {
            std::string changed = file;
            changed[i] = (char) value;
            read(ToBytes(changed));
        }
}

static void TestForms()
{
    std::string file = "TPF0" + Text("TForm1") + Text("Form1");
    file += Text("Left") + '\x02' + '\xfe';                                // a small number: -2
    file += Text("Width") + '\x03' + Number(800, 2);                       // a larger one
    file += Text("Caption") + '\x06' + Text("Hallo");                      // a text
    file += Text("Visible") + '\x09';                                      // True
    file += Text("Color") + '\x07' + Text("clWhite");                      // a name
    file += Text("Anchors") + '\x0b' + Text("akLeft") + Text("akTop") + '\0'; // a set
    file += Text("Picture.Data") + '\x0a' + Number(3) + "abc";             // data
    file += '\0';
    file += Text("TLabel") + Text("lblTitle") + Text("Top") + '\x02' + '\x07' + '\0' + '\0';
    file += '\0';
    FormObject form;
    CHECK(ReadForm(ToBytes(file), form));
    CHECK(form.m_class == "TForm1" && form.m_name == "Form1");
    CHECK(form.GetNumber("Left", 0) == -2 && form.GetNumber("Width", 0) == 800);
    CHECK(form.GetNumber("Height", 5) == 5);
    CHECK(form.GetText("Caption") == "Hallo" && form.GetText("Color") == "clWhite");
    CHECK(form.GetNumber("Visible", 0) == 1);
    CHECK(form.Find("Anchors") && form.Find("Anchors")->m_list.size() == 2);
    CHECK(form.GetData("Picture.Data") == ToBytes("abc"));
    CHECK(form.m_children.size() == 1 && form.m_children[0].GetNumber("Top", 0) == 7);

    FormObject parent = form;
    FormObject child;
    child.m_children.push_back(form.m_children[0]);
    child.m_children[0].m_values["Top"].m_number = 9;
    InheritForm(parent, child);
    CHECK(child.GetNumber("Width", 0) == 800);
    CHECK(child.m_children.size() == 1 && child.m_children[0].GetNumber("Top", 0) == 9);

    Damage(file, [](const Bytes& data) {
        FormObject damaged;
        try
        {
            ReadForm(data, damaged);
        }
        catch (const std::exception&)
        {
        }
    });
    bool isRefused = false;
    try
    {
        ReadResources(ToBytes("MZ"));
    }
    catch (const std::exception&)
    {
        isRefused = true;
    }
    CHECK(isRefused);
}

static std::string MakeBmp(int width, int height, const std::string& pixels)
{
    return "BM" + Number(54 + pixels.size()) + Number(0) + Number(54) + Number(40) + Number(width) + Number(height) +
           Number(1, 2) + Number(24, 2) + Number(0) + Number(pixels.size()) + std::string(16, '\0') + pixels;
}

static void TestPictures()
{
    // Two by two, with the lowest line first, blue before red, and two more bytes for each line.
    std::string file = MakeBmp(2, 2, std::string("\x01\x02\x03\x04\x05\x06\0\0\x11\x12\x13\x14\x15\x16\0\0", 16));
    Picture picture = ReadBmp(ToBytes(file));
    CHECK(picture.m_width == 2 && picture.m_height == 2);
    CHECK(!picture.IsEmpty() && picture.Get(0, 0) == (SOLID | 0x111213) && picture.Get(1, 1) == (SOLID | 0x040506));
    CHECK(!picture.IsEmpty() && picture.GetKey() == (SOLID | 0x010203));
    Damage(file, [](const Bytes& data) { ReadBmp(data); });

    Picture screen(4, 4);
    Canvas canvas(screen);
    canvas.DrawTransparent(picture, 3, -1, picture.GetKey()); // only its lower left pixel is on the screen
    CHECK(screen.Get(3, 0) == SOLID);
    canvas.Draw(picture, 3, -1);
    CHECK(screen.Get(3, 0) == (SOLID | 0x010203) && screen.Get(2, 0) == SOLID);
    canvas.GetPart({1, 1, 2, 2}).Fill({-5, 1, 50, 50}, 0xffffff);
    CHECK(screen.Get(1, 1) == SOLID && screen.Get(1, 2) == 0xffffffff && screen.Get(3, 2) == SOLID);
    canvas.Draw(picture, 100, 100);
    canvas.Draw(picture, -100, -100);
    canvas.Fill({2, 2, -5, 5}, 0);
    canvas.Mix(0, 0, 0xffffff, 255);
    CHECK(screen.Get(0, 0) == 0xffffffff);
}

static std::string Chunk(const std::string& name, const std::string& data)
{
    return name + Number(data.size()) + data + std::string(data.size() & 1, '\0');
}

static std::string Big(int value)
{
    return {(char) (value >> 8), (char) value};
}

static void TestFilm()
{
    // A picture of 8 by 4: a light square, and a dark one with one light pixel.
    auto part = [](char kind, const std::string& data) {
        return kind + std::string(1, '\0') + Big(data.size() + 4) + data;
    };
    std::string light("\xc8\xc8\xc8\xc8\0\0", 6), dark("\x0a\x0a\x0a\x0a\0\0", 6), spot("\xff\x0a\x0a\x0a\0\0", 6);
    std::string strip = part('\x22', light) + part('\x20', dark + spot) +
                        part('\x30', std::string("\x40\0\0\0", 4) + '\0' + std::string("\x01\0\0\0", 4));
    strip = std::string("\x10\0", 2) + Big(strip.size() + 12) + Big(0) + Big(0) + Big(4) + Big(8) + strip;
    std::string frame = std::string("\0\0", 2) + Big(strip.size() + 10) + Big(8) + Big(4) + Big(1) + strip;
    std::string format = Number(40) + Number(8) + Number(4) + Number(1, 2) + Number(24, 2) + "cvid";
    format += std::string(20, '\0');
    std::string header = Chunk("avih", Number(40000) + std::string(52, '\0'));
    header += Chunk("LIST", "strl" + Chunk("strf", format));
    // The first picture of a film can have the name for whole pictures.
    std::string file = "AVI " + Chunk("LIST", "hdrl" + header) + Chunk("LIST", "movi" + Chunk("00db", frame));
    file = Chunk("RIFF", file);
    std::unique_ptr<Film> film = OpenFilm(ToBytes(file));
    CHECK(film != NULL);
    if (film)
    {
        film->Start();
        CHECK(film->Advance());
        CHECK(!film->IsOver());
        const Picture& picture = film->GetPicture();
        CHECK(picture.m_width == 8 && picture.m_height == 4);
        CHECK(picture.Get(0, 0) == (SOLID | 0xc8c8c8) && picture.Get(3, 3) == (SOLID | 0xc8c8c8));
        CHECK(picture.Get(4, 0) == 0xffffffff && picture.Get(5, 0) == (SOLID | 0x0a0a0a));
        CHECK(picture.Get(7, 3) == (SOLID | 0x0a0a0a));
    }
    Damage(file, [](const Bytes& data) {
        if (std::unique_ptr<Film> damaged = OpenFilm(data))
        {
            damaged->Start();
            damaged->Advance();
        }
    });
    CHECK(OpenFilm(Bytes()) == NULL);
}

static std::string ReadAll(const fs::path& path)
{
    std::ifstream file(path, std::ios::binary);
    return std::string(std::istreambuf_iterator<char>(file), std::istreambuf_iterator<char>());
}

static void TestPlayers(const fs::path& folder)
{
    std::ofstream(folder / "game/savegame7.RCR") << "damaged";
    std::ofstream(folder / "game/static.ini") << "[GARAGE]\r\nRepairCost=0x1F\r\nTurbo=abc\r\n";
    CHECK(ReadNumber("static.ini", "garage", "repaircost", 1) == 31);
    CHECK(ReadNumber("static.ini", "garage", "turbo", 4) == 4);
    CHECK(SplitList("1,,a b") == std::vector<std::string>({"1", "", "a b"}));

    Settings settings = {};
    settings.m_difficulty = 2;
    settings.m_musicVolume = 0x123;
    settings.m_controls.m_kind = 1;
    Player player("Een hele lange naam", 3, settings);
    CHECK(player.m_name.size() == 18);
    CHECK(player.m_settings.m_difficulty == 0);
    player.m_settings.m_difficulty = 1;
    player.m_settings.m_waitsForScreen = true;
    player.m_results[4].m_tuneUps[3] = true;
    player.m_track = 5;
    CHECK(player.Save());
    std::string file = ReadAll(folder / "save/SaveGame3.rcr");
    CHECK(file.size() == 238);
    if (file.size() == 238)
    {
        CHECK(file[0] == 18 && file.substr(1, 5) == "Een h");
        CHECK(file[33] == 3 && file[37] == 4 && file[41] == 1);
        CHECK(file.substr(53, 4) == Number(0x123));
        CHECK(file[233] == 1 && file[234] == 5);
    }
    Player other("", 0, Settings());
    CHECK(other.Load(3));
    CHECK(other.m_name == player.m_name && other.m_settings.m_waitsForScreen && other.m_track == 5);
    CHECK(other.m_results[4].m_tuneUps[3] && !other.m_results[4].m_tuneUps[2]);
    CHECK(other.m_settings.m_resolution == 3); // from raser.ini, or else this
    WriteSetting("raser.ini", "PROGRAM", "RESOLUTION", 0);
    CHECK(other.Load(3) && other.m_settings.m_resolution == 6); // not in 256 colors

    // Damaged files are refused, and change nothing.
    std::ofstream(folder / "save/SaveGame4.rcr", std::ios::binary) << file.substr(0, 200);
    CHECK(!other.Load(4) && other.m_track == 5);
    file[37] = 77;
    std::ofstream(folder / "save/SaveGame4.rcr", std::ios::binary) << file;
    CHECK(!other.Load(4) && other.m_character == 4);

    CHECK(FindPlayers(-1) == std::vector<int>({3, 4}));
    BackUpPlayers();
    DeletePlayer(3);
    CHECK(FindPlayers(-1) == std::vector<int>({4}));
    RestorePlayers();
    CHECK(FindPlayers(4) == std::vector<int>({3}));
    // The players of the original come along the first time, and only then.
    ImportPlayers();
    CHECK(FindPlayers(-1) == std::vector<int>({3, 4, 7}));
    DeletePlayer(7);
    WriteSetting("menu.ini", "GENERAL", "CURRENTPLAYER", 3);
    ImportPlayers();
    CHECK(FindPlayers(-1) == std::vector<int>({3, 4}));
    CHECK(fs::exists(folder / "game/savegame7.RCR"));
}

static void TestText()
{
    CHECK(ToUtf8("\xe9\x80") == "\xc3\xa9\xe2\x82\xac"); // é and the euro
    CHECK(FromUtf8("\xc3\xa9\xe2\x82\xac") == "\xe9\x80");
    CHECK(FromUtf8("\xf0\x9f\x98\x80x\xc3") == "x"); // what the font doesn't have
    CHECK(!LoadFont(FONT_ARIAL, ToBytes("not a font")));
    Font font;
    CHECK(GetTextWidth(font, "abc") == 0);
    Picture picture(10, 10);
    Canvas canvas(picture);
    DrawText(canvas, font, "a b c", {0, 0, 10, 10}, TEXT_WRAP);
}

int main()
{
    fs::path folder = fs::temp_directory_path() / ("vakantieracer-menu-test-" + std::to_string(time(NULL)));
    fs::create_directories(folder / "game");
    fs::create_directories(folder / "save");
    PortSetGameFolder((folder / "game").string());
    PortSetSaveFolder((folder / "save").string());
    TestForms();
    TestPictures();
    TestFilm();
    TestPlayers(folder);
    TestText();
    fs::remove_all(folder);
    puts(g_failures ? "FAILED" : "ok");
    return g_failures != 0;
}
