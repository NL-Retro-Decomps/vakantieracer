// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2027 The vakantieracer contributors
// Additional attribution term under GPL section 7(b): see NOTICE.md
#include "screen.h"

#include <stdio.h>
#include <string.h>

namespace menu
{

Screen::Screen(const std::string& name, bool hasBulbs) : Form([&]() {
    std::string form = "TFRM" + name;
    for (char& letter : form)
        letter = toupper((unsigned char) letter);
    return g_menu.GetForm(form);
}()), m_screenName(name)
{
    m_width = 800;
    m_height = 600;
    Image& back = Get<Image>("imgBackGround");
    back.m_width = m_width;
    back.m_height = m_height;
    // The picture has the first letters of the name.
    LoadImage("imgBackGround", name.substr(0, 8));
    if (hasBulbs)
        for (int i = 0; i < 26; i++)
            Add(std::make_unique<Bulb>(*this, Get<Image>("imgBulb").m_picture, i * 17 + 182, 96, 1 - i % 2));
    // The original has a help file for an old part of Windows. The port has none, and then this button doesn't work.
    Get<Button>("btnHelp").m_isEnabled = false;
}

void Screen::Show()
{
    g_menu.StopCurrent();
    Get<Button>("btnHelp").m_caption = g_menu.m_settings.m_strings[18];
}

void Screen::LoadImage(const std::string& image, const std::string& file)
{
    Picture picture = g_menu.LoadPicture(file);
    if (!picture.IsEmpty())
        Get<Image>(image).SetPicture(picture);
}

Popup::Popup(const std::string& name, const std::string& picture) : Form(g_menu.GetForm(name))
{
    Get<Image>("imgBackGround").SetPicture(g_menu.LoadPicture(picture));
    if (Button* help = dynamic_cast<Button*>(Find("btnHelp")))
        help->m_caption = g_menu.m_settings.m_strings[18];
}

void DrawPoints(Canvas& canvas, int x, int y, int value, int change)
{
    Picture pictures[3];
    for (size_t i = 0; i < 3 && i < g_menu.m_settings.m_pictures.size(); i++)
        pictures[i] = g_menu.LoadPicture(g_menu.m_settings.m_pictures[i]);
    int same = change < 0 ? value + change : value;
    int lost = change < 0 ? -change : 0;
    int won = change > 0 ? change : 0;
    for (int i = 0; i < same + lost + won; i++)
    {
        const Picture& picture = pictures[i < same ? 0 : i < same + lost ? 1 : 2];
        if (i < same)
            canvas.DrawTransparent(picture, x + i * 13, y, picture.GetKey());
        else
            canvas.Draw(picture, x + i * 13, y);
    }
}

std::string FormatText(const std::string& format, const std::string& text)
{
    std::string result = format;
    size_t place = result.find("%s");
    if (place != std::string::npos)
        result.replace(place, 2, text);
    return result;
}

std::string FormatTime(int time)
{
    char text[40];
    snprintf(text, sizeof(text), "%d:%02d:%02d", time / 60000, time / 1000 % 60, time / 10 % 100);
    return text;
}

FilmView::FilmView(Form& form, const Area& area, const std::string& file, bool isLooping)
    : Control(form, NULL, FormObject()), m_film(OpenFilm(g_menu.ReadFile(file))), m_isLooping(isLooping)
{
    m_isWindow = true;
    m_left = area.m_left;
    m_top = area.m_top;
    m_width = area.m_width;
    m_height = area.m_height;
    if (m_film)
        m_film->Start();
}

void FilmView::Paint(Canvas& canvas)
{
    if (m_film)
        canvas.Stretch(m_film->GetPicture(), {0, 0, m_width, m_height}, true);
}

void FilmView::Tick(long long)
{
    if (!m_film)
        return;
    m_film->Advance();
    if (!m_film->IsOver())
        return;
    if (m_isLooping)
        m_film->Start();
    else
        m_film.reset();
}

} // namespace menu
