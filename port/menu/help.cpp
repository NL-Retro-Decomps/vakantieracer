// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2027 The vakantieracer contributors
// Additional attribution term under GPL section 7(b): see NOTICE.md
#include "help.h"

#include <algorithm>

#include "help_file.h"
#include "menu.h"

namespace menu
{

const int CONTENTS = -1; // instead of the number of a topic

// Something to draw on a page.
struct HelpItem
{
    int m_x, m_y;
    Font m_font;
    std::string m_text;
    const Picture* m_picture;
    int m_topic; // where a click goes, or CONTENTS
};

static const HelpFile* GetHelp()
{
    static HelpFile help;
    static bool isTried = false;
    static bool isThere = false;
    if (!isTried)
    {
        isTried = true;
        // The original looks only in its own folder, where the installer puts it.
        for (const char* name : {"VRacer.hlp", "D:\\VRacer.hlp"})
        {
            Bytes data = isThere ? Bytes() : g_menu.ReadFile(name);
            isThere = isThere || (!data.empty() && ReadHelpFile(data, help));
        }
    }
    return isThere ? &help : NULL;
}

bool HasHelp()
{
    return GetHelp() != NULL;
}

// From half points to pixels, at 96 for an inch.
static int ToPixels(int length)
{
    return length * 2 / 3;
}

// Puts the text and the pictures of a page in their places.
class HelpLayout
{
public:
    HelpLayout(const HelpFile& help, std::vector<HelpItem>& items) : m_help(help), m_items(items) {}

    // Gives the bottom.
    int Add(const HelpBlock& block, int width, int top)
    {
        int bottom = top;
        int left = 0;
        for (const HelpColumn& column : block.m_columns)
        {
            left += ToPixels(column.m_gap);
            int room = std::max(0, width - left);
            m_left = left;
            m_right = left + (column.m_width ? std::min(room, ToPixels(column.m_width)) : room);
            m_y = top;
            for (const HelpParagraph& paragraph : column.m_paragraphs)
                Add(paragraph);
            bottom = std::max(bottom, m_y);
            left = m_right;
        }
        return bottom;
    }

private:
    const HelpFile& m_help;
    std::vector<HelpItem>& m_items;
    int m_left = 0, m_right = 0; // of the column
    int m_x = 0, m_y = 0;
    int m_lineStart = 0, m_lineEnd = 0;
    std::vector<HelpItem> m_line, m_word;
    int m_wordWidth = 0;

    Font GetFont(int number) const
    {
        const HelpFont& look = m_help.m_fonts[number];
        Font font;
        font.m_size = ToPixels(look.m_size);
        font.m_color = look.m_color;
        font.m_isBold = look.m_isBold;
        return font;
    }

    static int GetWidth(const HelpItem& item)
    {
        return item.m_picture ? item.m_picture->m_width : GetTextWidth(item.m_font, item.m_text);
    }

    void AddToWord(const HelpItem& item)
    {
        m_word.push_back(item);
        m_wordWidth += GetWidth(item);
    }

    void EndWord(int font)
    {
        if (m_x + m_wordWidth > m_lineEnd && !m_line.empty())
            EndLine(font);
        for (HelpItem& item : m_word)
        {
            item.m_x = m_x;
            m_x += GetWidth(item);
            m_line.push_back(item);
        }
        m_word.clear();
        m_wordWidth = 0;
    }

    // All that is on a line stands on the same height.
    void EndLine(int font)
    {
        Font end = GetFont(font);
        int above = m_line.empty() ? GetAscent(end) : 0;
        int below = m_line.empty() ? GetLineHeight(end) - above : 0;
        for (const HelpItem& item : m_line)
        {
            int ascent = item.m_picture ? item.m_picture->m_height : GetAscent(item.m_font);
            above = std::max(above, ascent);
            below = std::max(below, GetLineHeight(item.m_font) - GetAscent(item.m_font));
        }
        for (HelpItem& item : m_line)
        {
            item.m_y = m_y + above - (item.m_picture ? item.m_picture->m_height : GetAscent(item.m_font));
            m_items.push_back(item);
        }
        m_line.clear();
        m_y += above + below;
        m_x = m_lineStart;
    }

    void GoToTab(const HelpParagraph& paragraph)
    {
        const int STANDARD_TAB = 48;
        int place = m_x - m_left;
        int next = (place / STANDARD_TAB + 1) * STANDARD_TAB;
        for (size_t i = paragraph.m_tabs.size(); i-- > 0;)
            if (ToPixels(paragraph.m_tabs[i]) > place)
                next = ToPixels(paragraph.m_tabs[i]);
        // Of a first line that sticks out to the left, the start of the others is a stop too.
        int start = m_lineStart - m_left;
        if (start > place)
            next = std::min(next, start);
        m_x = m_left + next;
    }

    void AddText(const HelpPiece& piece)
    {
        const std::string& text = piece.m_text;
        for (size_t start = 0; start < text.size();)
        {
            size_t end = std::min(text.find(' ', start), text.size());
            size_t next = std::min(text.find_first_not_of(' ', end), text.size());
            Font font = GetFont(piece.m_font);
            if (end > start)
                AddToWord({0, 0, font, text.substr(start, end - start), NULL, CONTENTS});
            if (next > end)
            {
                EndWord(piece.m_font);
                m_x += GetTextWidth(font, text.substr(end, next - end));
            }
            start = next;
        }
    }

    void Add(const HelpParagraph& paragraph)
    {
        m_y += ToPixels(paragraph.m_above);
        m_lineStart = m_left + ToPixels(paragraph.m_left);
        m_lineEnd = m_right - ToPixels(paragraph.m_right);
        m_x = m_lineStart + ToPixels(paragraph.m_first);
        for (const HelpPiece& piece : paragraph.m_pieces)
            switch (piece.m_kind)
            {
            case HelpPiece::TEXT:
                AddText(piece);
                break;
            case HelpPiece::TAB:
                EndWord(piece.m_font);
                GoToTab(paragraph);
                break;
            case HelpPiece::LINE_END:
                EndWord(piece.m_font);
                EndLine(piece.m_font);
                break;
            case HelpPiece::PICTURE:
                if (piece.m_picture < (int) m_help.m_pictures.size())
                    AddToWord({0, 0, GetFont(piece.m_font), "", &m_help.m_pictures[piece.m_picture], CONTENTS});
                break;
            }
        EndWord(paragraph.m_font);
        EndLine(paragraph.m_font);
        m_y += ToPixels(paragraph.m_below);
    }
};

// A page of the help, or the list of all pages. The heading stays where it is, the rest can move.
class HelpPage : public Control
{
public:
    HelpPage(Form& form, const HelpFile& help, const Area& area) : Control(form, NULL, FormObject()), m_help(help)
    {
        m_isWindow = true;
        m_left = area.m_left;
        m_top = area.m_top;
        m_width = area.m_width;
        m_height = area.m_height;
    }

    std::function<void(int topic)> m_onChoice;

    void ShowTopic(int number)
    {
        Clear();
        HelpLayout heading(m_help, m_heading);
        HelpLayout rest(m_help, m_items);
        for (const HelpBlock& block : m_help.m_topics[number].m_blocks)
            if (block.m_isHeading)
                m_headingHeight = heading.Add(block, GetPageWidth(), m_headingHeight);
            else
                m_total = rest.Add(block, GetPageWidth(), m_total);
    }

    void ShowContents()
    {
        Clear();
        Font bold;
        bold.m_size = 13;
        bold.m_isBold = true;
        Font normal = bold;
        normal.m_isBold = false;
        const int MARGIN = 10;
        const int SPACE = 3;
        auto add = [&](const std::string& title, int topic) {
            bool isHeading = topic == CONTENTS;
            if (isHeading)
                m_total += SPACE * 2;
            const Font& font = isHeading ? bold : normal;
            m_items.push_back({isHeading ? MARGIN : MARGIN * 3, m_total, font, title, NULL, topic});
            m_total += GetLineHeight(font) + SPACE;
        };
        m_total = SPACE;
        std::string heading;
        for (const HelpEntry& entry : ReadHelpContents(ReadContents()))
        {
            int topic = entry.m_name.empty() ? CONTENTS : m_help.FindName(entry.m_name);
            if (entry.m_name.empty())
                heading = entry.m_title;
            if (topic == CONTENTS)
                continue;
            // A heading only when there is something below it: the last one is about another help file.
            if (!heading.empty())
                add(heading, CONTENTS);
            heading.clear();
            add(entry.m_title, topic);
        }
        if (m_items.empty())
            for (size_t i = 0; i < m_help.m_topics.size(); i++)
                add(m_help.m_topics[i].m_title, i);
        MoveChoice(1);
    }

    void Paint(Canvas& canvas) override
    {
        canvas.Fill({0, 0, m_width, m_height}, m_help.m_back);
        PaintItems(canvas.GetPart({0, m_headingHeight, GetPageWidth() + MARGIN, GetRoom()}), m_items, m_scroll);
        if (m_headingHeight)
            canvas.Fill({0, 0, m_width, m_headingHeight}, m_help.m_headingBack);
        PaintItems(canvas.GetPart({0, 0, GetPageWidth() + MARGIN, m_headingHeight}), m_heading, 0);
        if (GetLongest() == 0)
            return;
        canvas.Fill({m_width - BAR_WIDTH, m_headingHeight, BAR_WIDTH, GetRoom()}, 0xe4e8ea);
        Area grip = GetGrip();
        DrawBox(canvas, grip, FACE, true);
    }

    void Press(int x, int y) override
    {
        if (x < m_width - BAR_WIDTH || GetLongest() == 0)
        {
            m_pressed = FindLink(x, y);
            if (m_pressed >= 0)
                m_choice = m_pressed;
            return;
        }
        Area grip = GetGrip();
        if (y >= grip.m_top && y < grip.GetBottom())
            m_grip = y - grip.m_top;
        else
            Scroll(y < grip.m_top ? -GetRoom() : GetRoom());
    }

    void Move(int, int y) override
    {
        if (m_grip < 0)
            return;
        int way = GetRoom() - GetGrip().m_height;
        m_scroll = 0;
        Scroll(way > 0 ? (long long) (y - m_grip - m_headingHeight) * GetLongest() / way : 0);
    }

    void Release(bool isInside) override
    {
        int pressed = m_pressed;
        m_grip = -1;
        m_pressed = -1;
        if (pressed >= 0 && isInside)
            m_onChoice(m_items[pressed].m_topic);
    }

    bool TakeKey(int key) override
    {
        switch (key)
        {
        case KEY_UP:
        case KEY_DOWN:
            if (m_choice >= 0)
                MoveChoice(key == KEY_UP ? -1 : 1);
            else
                Scroll(key == KEY_UP ? -LINE : LINE);
            return true;
        case KEY_PAGE_UP:
            Scroll(-GetRoom());
            return true;
        case KEY_PAGE_DOWN:
        case KEY_SPACE:
            Scroll(GetRoom());
            return true;
        case KEY_HOME:
            Scroll(-m_total);
            return true;
        case KEY_END:
            Scroll(m_total);
            return true;
        case KEY_ENTER:
            if (m_choice >= 0)
                m_onChoice(m_items[m_choice].m_topic);
            return true;
        }
        return false;
    }

    void Scroll(int distance) { m_scroll = std::max(0, std::min(GetLongest(), m_scroll + distance)); }

    static const int LINE = 30;

private:
    static const int MARGIN = 4;
    static const int BAR_WIDTH = 16;

    const HelpFile& m_help;
    std::vector<HelpItem> m_heading, m_items;
    int m_headingHeight = 0;
    int m_total = 0; // the height of the rest
    int m_scroll = 0;
    int m_grip = -1; // where the mouse holds the bar
    int m_choice = -1; // in the list of pages
    int m_pressed = -1;

    int GetPageWidth() const { return m_width - BAR_WIDTH - MARGIN; }
    int GetRoom() const { return std::max(1, m_height - m_headingHeight); }
    int GetLongest() const { return std::max(0, m_total - GetRoom()); }

    void Clear()
    {
        m_heading.clear();
        m_items.clear();
        m_headingHeight = m_total = m_scroll = 0;
        m_choice = m_pressed = m_grip = -1;
    }

    static Bytes ReadContents()
    {
        Bytes data = g_menu.ReadFile("VRacer.cnt");
        return data.empty() ? g_menu.ReadFile("D:\\VRacer.cnt") : data;
    }

    Area GetGrip() const
    {
        int height = std::max(20, GetRoom() * GetRoom() / std::max(1, m_total));
        int way = GetRoom() - height;
        int top = GetLongest() ? (long long) way * m_scroll / GetLongest() : 0;
        return {m_width - BAR_WIDTH, m_headingHeight + top, BAR_WIDTH, height};
    }

    int FindLink(int, int y) const
    {
        y += m_scroll - m_headingHeight;
        for (size_t i = 0; i < m_items.size(); i++)
            if (m_items[i].m_topic != CONTENTS && y >= m_items[i].m_y &&
                y < m_items[i].m_y + GetLineHeight(m_items[i].m_font))
                return i;
        return -1;
    }

    void MoveChoice(int step)
    {
        for (int i = m_choice + step; i >= 0 && i < (int) m_items.size(); i += step)
            if (m_items[i].m_topic != CONTENTS)
            {
                m_choice = i;
                int top = m_items[i].m_y;
                m_scroll = std::min(m_scroll, std::max(0, top - LINE));
                Scroll(std::max(0, top + LINE - m_scroll - GetRoom()));
                return;
            }
    }

    void PaintItems(Canvas canvas, const std::vector<HelpItem>& items, int scroll) const
    {
        for (size_t i = 0; i < items.size(); i++)
        {
            const HelpItem& item = items[i];
            int y = item.m_y - scroll;
            int x = item.m_x + MARGIN;
            if (item.m_picture)
            {
                canvas.Draw(*item.m_picture, x, y);
                continue;
            }
            Font font = item.m_font;
            Area area = {x, y, GetTextWidth(font, item.m_text) + 2, GetLineHeight(font)};
            if (&items == &m_items && (int) i == m_choice)
            {
                canvas.Fill({x - 3, y, area.m_width + 4, area.m_height}, SELECTED);
                font.m_color = 0xffffff;
            }
            DrawText(canvas, font, item.m_text, area, TEXT_LEFT);
        }
    }
};

class HelpWindow : public Form
{
public:
    HelpWindow(const HelpFile& help, int topic) : Form(FormObject()), m_title(help.m_title)
    {
        // Where the file wants it: from 276, 0 and 747 by 1013, for a screen of 1024 by 1024.
        m_width = 584;
        m_height = 594;
        m_back = FACE;
        Area area = {3, BAR_BOTTOM, m_width - 6, m_height - BAR_BOTTOM - 3};
        auto page = std::make_unique<HelpPage>(*this, help, area);
        m_page = page.get();
        m_page->m_onChoice = [this](int next) { GoTo(next); };
        Add(std::move(page));
        AddButton("Help-onderwerpen", 3, 120, RESULT_NONE)->m_onClick = [this]() { GoTo(CONTENTS); };
        m_backButton = AddButton("Vorige", 125, 75, RESULT_NONE);
        m_backButton->m_onClick = [this]() {
            m_history.pop_back();
            ShowPage();
        };
        PlainButton* close = AddButton("Sluiten", m_width - 78, 75, RESULT_CANCEL);
        close->m_isCancel = true;
        m_history.push_back(topic);
        ShowPage();
    }

    void Show() override
    {
        m_left = 800 - m_width;
        m_top = 0;
    }

    void TurnWheel(int steps) override { m_page->Scroll(-steps * 2 * HelpPage::LINE); }

    void Paint(Canvas& canvas) override
    {
        Form::Paint(canvas);
        Canvas part = canvas.GetPart({m_left, m_top, m_width, m_height});
        part.Frame({0, 0, m_width, m_height}, SHADOW);
        part.Fill({3, 3, m_width - 6, TITLE_HEIGHT}, SELECTED);
        Font font;
        font.m_size = 13;
        font.m_isBold = true;
        font.m_color = 0xffffff;
        DrawText(part, font, m_title, {8, 3, m_width - 16, TITLE_HEIGHT}, TEXT_MIDDLE);
    }

private:
    static const int TITLE_HEIGHT = 20;
    static const int BUTTON_HEIGHT = 24;
    static const int BAR_BOTTOM = 3 + TITLE_HEIGHT + 2 + BUTTON_HEIGHT + 2;

    std::string m_title;
    HelpPage* m_page;
    PlainButton* m_backButton;
    std::vector<int> m_history; // the last one is on the screen

    PlainButton* AddButton(const std::string& caption, int left, int width, int result)
    {
        FormObject object;
        object.m_values["Caption"].m_text = caption;
        object.m_values["Left"].m_number = left;
        object.m_values["Top"].m_number = 3 + TITLE_HEIGHT + 2;
        object.m_values["Width"].m_number = width;
        object.m_values["Height"].m_number = BUTTON_HEIGHT;
        object.m_values["ModalResult"].m_number = result;
        auto button = std::make_unique<PlainButton>(*this, nullptr, object, PlainButton::PUSH);
        PlainButton* added = button.get();
        Add(std::move(button));
        return added;
    }

    void GoTo(int topic)
    {
        if (topic != m_history.back())
            m_history.push_back(topic);
        ShowPage();
    }

    void ShowPage()
    {
        m_backButton->m_isEnabled = m_history.size() > 1;
        if (m_history.back() == CONTENTS)
            m_page->ShowContents();
        else
            m_page->ShowTopic(m_history.back());
        m_page->Focus();
    }
};

void ShowHelp(int context)
{
    const HelpFile* help = GetHelp();
    if (!help)
        return;
    auto found = help->m_contexts.find(context);
    int topic = found == help->m_contexts.end() ? CONTENTS : found->second;
    g_menu.ShowPopup(std::make_unique<HelpWindow>(*help, topic));
}

void ConnectHelp(Form& form)
{
    // The numbers are in the code of the original.
    static const std::map<std::string, int> contexts = {
        {"TfrmStartInfo", 1},    {"TfrmMainScreen", 2},     {"TfrmDifficulty", 3},        {"TfrmCharacter", 4},
        {"TfrmTrack", 5},        {"TfrmQuickRace", 6},      {"TfrmHost", 9},              {"TfrmWheelOfFortune", 10},
        {"TfrmGarage", 12},      {"TfrmResults", 13},       {"TfrmWinRace", 15},          {"TfrmKeySettings", 16},
        {"TfrmWheelSettings", 17}, {"TfrmJoystickSettings", 18}, {"TfrmPlayer", 19},      {"TfrmPlayerName", 20},
        {"TfrmOptions", 23},     {"TfrmTrackWinner", 26},
    };
    Button* button = dynamic_cast<Button*>(form.Find("btnHelp"));
    auto found = contexts.find(form.m_class);
    if (!button || found == contexts.end())
        return;
    int context = found->second;
    button->m_isEnabled = HasHelp();
    button->m_onClick = [context]() {
        // The popups and the last screen before a race don't say anything.
        const int START_INFO = 1, KEYS = 16, WHEEL = 17, JOYSTICK = 18, PLAYER_NAME = 20;
        if (context != START_INFO && context != KEYS && context != WHEEL && context != JOYSTICK &&
            context != PLAYER_NAME)
            g_menu.PlayRandom("jac_hlp", 3);
        // As in the original, which has them the wrong way around: page 7 is about the vacation race and 13 about the
        // quick race.
        const int RESULTS = 13, AFTER_QUICK_RACE = 7;
        ShowHelp(context == RESULTS && g_menu.m_settings.m_previousRace == RACE_QUICK ? AFTER_QUICK_RACE : context);
    };
}

} // namespace menu
