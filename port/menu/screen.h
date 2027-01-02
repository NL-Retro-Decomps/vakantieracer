// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2027 The vakantieracer contributors
// Additional attribution term under GPL section 7(b): see NOTICE.md
#ifndef MENU_SCREEN_H
#define MENU_SCREEN_H

#include "films.h"
#include "menu.h"

namespace menu
{

// TGameMenuScreen: what all whole screens have.
class Screen : public Form
{
public:
    explicit Screen(const std::string& name, bool hasBulbs = true);
    void Show() override;
    virtual void Entered() {} // after Show, when it is on the screen: for a popup
    virtual void Hide() {}
    virtual void TickScreen() {} // all the time, when there is no popup in front of it

    std::string m_screenName;
    std::string m_previousName;

protected:
    Label& GetLabel(const std::string& name) { return Get<Label>(name); }
    void SetText(const std::string& name, const std::string& text) { GetLabel(name).SetText(text); }
    void LoadImage(const std::string& image, const std::string& file);
};

// TGameMenuPopup, and the two popups of the original without a class in common.
class Popup : public Form
{
public:
    Popup(const std::string& name, const std::string& picture);
};

// A film, in a place on a screen.
class FilmView : public Control
{
public:
    FilmView(Form& form, const Area& area, const std::string& file, bool isLooping);
    void Paint(Canvas& canvas) override;
    void Tick(long long now) override;
    bool IsPlaying() const { return m_film != NULL; }
    void Stop() { m_film.reset(); }

private:
    std::unique_ptr<Film> m_film;
    bool m_isLooping;
};

// Makes a screen by the name in the original, without "Tfrm".
std::unique_ptr<Screen> MakeScreen(const std::string& name);

// The dots that show how good something is. change: the last ones are red, or there are green ones after them.
void DrawPoints(Canvas& canvas, int x, int y, int value, int change);

std::string FormatTime(int time);

// Puts texts in the places of %s in the texts of the menu.
std::string FormatText(const std::string& format, const std::string& text);

} // namespace menu

#endif
