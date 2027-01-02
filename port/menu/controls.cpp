// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2027 The vakantieracer contributors
// Additional attribution term under GPL section 7(b): see NOTICE.md
#include "controls.h"

#include <algorithm>
#include <stdexcept>
#include <string.h>

#include "menu.h"

namespace menu
{

// The look of Windows itself, for the popup with display settings.
static const Color FACE = 0xc8d0d4;
static const Color SHADOW = 0x808080;
static const Color WHITE = 0xffffff;
static const Color BLACK = 0;
static const Color SELECTED = 0x800000;

Color ReadColor(const FormValue* value, Color normal)
{
    static const std::map<std::string, Color> names = {
        {"clBlack", BLACK},         {"clWhite", WHITE},        {"clSilver", 0xc0c0c0}, {"clYellow", 0x00ffff},
        {"clMaroon", 0x000080},     {"clFuchsia", 0xff00ff},   {"clBtnFace", FACE},    {"clWindow", WHITE},
        {"clWindowText", BLACK},
    };
    if (!value)
        return normal;
    auto found = names.find(value->m_text);
    return found != names.end() ? found->second : value->m_text.empty() ? value->m_number & 0xffffff : normal;
}

// A picture of Delphi's TPicture: the name of its class and its size come before the file.
static Picture ReadPicture(const Bytes& data, bool hasClass)
{
    size_t start = 4;
    if (hasClass && !data.empty())
        start += 1 + data[0];
    return data.size() > start ? ReadBmp(Bytes(data.begin() + start, data.end())) : Picture();
}

static bool IsDefault(const FormObject& object, const char* name, bool normal)
{
    return object.GetNumber(name, normal) != 0;
}

Control::Control(Form& form, Control* parent, const FormObject& object)
    : m_form(form), m_parent(parent), m_name(object.m_name), m_left(object.GetNumber("Left", 0)),
      m_top(object.GetNumber("Top", 0)), m_width(object.GetNumber("Width", 0)), m_height(object.GetNumber("Height", 0)),
      m_isVisible(IsDefault(object, "Visible", true)), m_isEnabled(IsDefault(object, "Enabled", true)),
      m_tag(object.GetNumber("Tag", 0)), m_tabOrder(object.GetNumber("TabOrder", 1000)),
      m_isTabStop(IsDefault(object, "TabStop", true)), m_caption(object.GetText("Caption"))
{
}

bool Control::CanFocus() const
{
    for (const Control* control = this; control; control = control->m_parent)
        if (!control->m_isVisible || !control->m_isEnabled)
            return false;
    return m_isWindow;
}

void Control::Focus()
{
    if (CanFocus())
        m_form.SetFocus(this);
}

bool Control::HasFocus() const
{
    return m_form.GetFocus() == this;
}

void Control::SetFont(FontFace face, int points, Color color)
{
    m_font.m_face = face;
    m_font.m_size = (points * 96 + 36) / 72;
    m_font.m_color = color;
}

void Control::Release(bool isInside)
{
    if (isInside && m_onClick)
        m_onClick();
}

Label::Label(Form& form, Control* parent, const FormObject& object)
    : Control(form, parent, object), m_isSized(IsDefault(object, "AutoSize", true)),
      m_isWrapped(IsDefault(object, "WordWrap", false)), m_flags(TEXT_LEFT), m_layout(object.GetText("Layout"))
{
    std::string side = object.GetText("Alignment");
    m_flags = side == "taCenter" ? TEXT_CENTER : side == "taRightJustify" ? TEXT_RIGHT : TEXT_LEFT;
    if (m_isWrapped)
        m_flags |= TEXT_WRAP;
}

void Label::Resize()
{
    if (!m_isSized)
        return;
    int width = m_isWrapped ? m_width : GetTextWidth(m_font, m_caption);
    if (m_flags & TEXT_RIGHT)
        m_left += m_width - width;
    m_width = width;
    m_height = m_isWrapped ? GetWrappedHeight(m_font, m_caption, m_width) : GetLineHeight(m_font);
}

void Label::SetText(const std::string& text)
{
    m_caption = text;
    Resize();
}

void Label::Paint(Canvas& canvas)
{
    Area area = {0, 0, m_width, m_height};
    int height = m_isWrapped ? GetWrappedHeight(m_font, m_caption, m_width) : GetLineHeight(m_font);
    if (m_layout == "tlCenter")
        area.m_top = (m_height - height) / 2;
    else if (m_layout == "tlBottom")
        area.m_top = m_height - height;
    area.m_height = std::max(height, m_height);
    DrawText(canvas, m_font, m_caption, area, m_flags);
}

Image::Image(Form& form, Control* parent, const FormObject& object)
    : Control(form, parent, object), m_picture(ReadPicture(object.GetData("Picture.Data"), true)),
      m_isTransparent(IsDefault(object, "Transparent", false)), m_isLinked(object.m_class == "TDaviImage"),
      m_isStretched(IsDefault(object, "Stretch", false)),
      m_isCentered(IsDefault(object, "Center", false)),
      m_isSized(IsDefault(object, "AutoSize", false) || IsDefault(object, "Autosize", false))
{
    if (const FormValue* dib = object.Find("LinkedDIB.DIB"))
        m_picture = ReadBmp(dib->m_data);
    if (object.GetText("Align") == "alClient")
    {
        m_left = m_top = 0;
        m_width = form.m_width;
        m_height = form.m_height;
    }
    SetPicture(m_picture);
}

void Image::SetPicture(const Picture& picture)
{
    m_picture = picture;
    if (m_isSized && !picture.IsEmpty())
    {
        m_width = picture.m_width;
        m_height = picture.m_height;
    }
}

void Image::Paint(Canvas& canvas)
{
    int left = m_isCentered ? (m_width - m_picture.m_width) / 2 : 0;
    int top = m_isCentered ? (m_height - m_picture.m_height) / 2 : 0;
    if (m_isStretched)
        canvas.Stretch(m_picture, {0, 0, m_width, m_height}, false);
    else if (m_isTransparent)
        canvas.DrawTransparent(m_picture, left, top, m_key == -1 ? m_picture.GetKey() : m_key);
    else
        canvas.Draw(m_picture, left, top);
}

Bulb::Bulb(Form& form, const Picture& frames, int left, int top, int frame)
    : Control(form, NULL, FormObject()), m_frame(frame)
{
    m_left = left;
    m_top = top;
    m_width = m_height = 10;
    int width = frames.m_width / 2;
    for (int i = 0; i < 2; i++)
        m_frames[i] = frames.Cut({i * width, 0, width, frames.m_height});
}

void Bulb::Paint(Canvas& canvas)
{
    canvas.Draw(m_frames[m_frame], 0, 0);
}

void Bulb::Tick(long long now)
{
    if (now < m_next)
        return;
    if (m_next)
        m_frame = !m_frame;
    m_next = now + 200;
}

ButtonLook::ButtonLook(Form& form, Control* parent, const FormObject& object)
    : Control(form, parent, object), m_hasSound(object.Find("OnButtonStateChange") != NULL)
{
    static const char* const links[STATE_COUNT] = {"UpLink.DIB", "DownLink.DIB", "FocusedLink.DIB", "HoveredLink.DIB",
                                                   "DisabledLink.DIB"};
    // The functions of the original that say where the caption goes differ in this number only.
    static const std::map<std::string, int> captions = {
        {"defFriendlyMatchGetCaptionRect", 32}, {"defBtnGetCaptionRect", 38},       {"defQRBtnGetCaptionRect", 145},
        {"defVRBtnGetCaptionRect", 205},        {"defEasyBtnGetCaptionRect", 100},  {"def0GetCaptionRect", 85},
        {"defRepairBtnGetCaptionRect", 36},     {"defTurboBtnGetCaptionRect", 36},  {"defMotor1BtnGetCaptionRect", 44},
    };
    for (int i = 0; i < STATE_COUNT; i++)
    {
        m_pictures[i] = ReadBmp(object.GetData(links[i]));
        m_hasCaption[i] = !m_pictures[i].IsEmpty();
        if (m_pictures[i].IsEmpty())
            m_pictures[i] = m_pictures[UP];
    }
    m_shape = ReadBmp(object.GetData("RegionLink.DIB"));
    auto found = captions.find(object.GetText("OnGetCaptionRect"));
    m_captionTop = found == captions.end() ? -1 : found->second;
    m_isVisible = false;
}

// Looks are in the form itself, or in the one with what all forms share.
static ButtonLook* FindLook(Form& form, const std::string& name)
{
    size_t point = name.find('.');
    if (point != std::string::npos)
        return dynamic_cast<ButtonLook*>(g_menu.GetShared().Find(name.substr(point + 1)));
    return dynamic_cast<ButtonLook*>(form.Find(name));
}

Button::Button(Form& form, Control* parent, const FormObject& object, Kind kind)
    : Control(form, parent, object), m_isChecked(IsDefault(object, "Checked", false)),
      m_isDefault(IsDefault(object, "Default", false)), m_isCancel(IsDefault(object, "Cancel", false)),
      m_result(object.GetNumber("ModalResult", 0)), m_kind(kind), m_isWrapped(IsDefault(object, "WordWrap", false)),
      m_lookName(object.GetText("Definition"))
{
    m_isWindow = true;
}

void Button::Ready()
{
    SetLook(FindLook(m_form, m_lookName));
}

void Button::SetLook(ButtonLook* look)
{
    m_look = look;
    if (look)
    {
        m_width = look->m_width;
        m_height = look->m_height;
    }
}

void Button::Paint(Canvas& canvas)
{
    if (!m_look)
        return;
    // A button that the Enter key works for looks as if it has the focus.
    Control* focus = m_form.GetFocus();
    bool isActive = HasFocus() || (m_kind == PLAIN && m_isDefault && !dynamic_cast<Button*>(focus));
    ButtonLook::State state = ButtonLook::UP;
    if (!m_isEnabled)
        state = ButtonLook::DISABLED;
    else if (m_isChecked || (m_isPressed && m_isInside))
        state = ButtonLook::DOWN;
    else if (m_isInside)
        state = ButtonLook::HOVERED;
    else if (isActive)
        state = ButtonLook::FOCUSED;
    // The sound comes with the picture, also for a box that is checked when its screen appears: the same happens in the
    // original.
    if (state != m_state && state == ButtonLook::DOWN && m_look->m_hasSound)
        g_menu.PlayShared("wavBtnDown", g_menu.m_player ? g_menu.m_player->m_settings.m_effectsVolume : DEFAULT_VOLUME);
    m_state = state;
    const Picture& picture = m_look->m_pictures[state];
    if (m_look->m_shape.IsEmpty())
        canvas.Draw(picture, 0, 0);
    else
        canvas.DrawMasked(picture, m_look->m_shape);
    Area area = {0, 0, picture.m_width, picture.m_height};
    if (m_look->m_captionTop >= 0)
        area = {10, m_look->m_captionTop, m_width - 20, m_height - 5 - m_look->m_captionTop};
    // The place for the caption is as large as the picture for this state, so without one there is no caption either.
    else if (!m_look->m_hasCaption[state])
        return;
    Font font = m_font;
    if (m_kind == PLAIN && !m_isEnabled)
        font.m_color = m_disabledColor;
    DrawText(canvas, font, m_caption, area, TEXT_CENTER | TEXT_MIDDLE | (m_isWrapped ? TEXT_WRAP : 0));
}

bool Button::Has(int x, int y) const
{
    return !m_look || m_look->m_shape.IsEmpty() ||
           (x < m_look->m_shape.m_width && y < m_look->m_shape.m_height && m_look->m_shape.Get(x, y) != SOLID);
}

void Button::Move(int x, int y)
{
    m_isInside = Area({0, 0, m_width, m_height}).Has(x, y) && Has(x, y);
}

void Button::Release(bool isInside)
{
    m_isPressed = false;
    if (isInside)
        Click();
}

bool Button::TakeKey(int key)
{
    if (key != KEY_SPACE && key != KEY_ENTER)
        return false;
    Click();
    return true;
}

void Button::Click()
{
    if (m_kind == CHECK)
        m_isChecked = !m_isChecked;
    else if (m_kind == RADIO)
        SetChecked(true);
    if (m_result)
        m_form.m_result = m_result;
    if (m_onClick)
        m_onClick();
}

void Button::SetChecked(bool isChecked)
{
    m_isChecked = isChecked;
    if (!isChecked || m_kind != RADIO)
        return;
    m_form.ForSiblings(*this, [this](Control& other) {
        if (Button* button = dynamic_cast<Button*>(&other))
            if (button->m_kind == RADIO)
                button->m_isChecked = false;
    });
}

Slider::Slider(Form& form, Control* parent, const FormObject& object)
    : Control(form, parent, object), m_back(ReadPicture(object.GetData("BackImage.Data"), false)),
      m_lookName(object.GetText("Definition")), m_minimum(object.GetNumber("Min", 0)),
      m_maximum(object.GetNumber("Max", 0)), m_position(object.GetNumber("Position", 0)),
      m_step(object.GetNumber("LargeStep", 5)), m_marginX(object.GetNumber("MarginHorz", 5)),
      m_marginY(object.GetNumber("MarginVert", 5))
{
    m_isWindow = true;
}

void Slider::Ready()
{
    m_look = FindLook(m_form, m_lookName);
    PlaceNeedle();
}

void Slider::PlaceNeedle()
{
    int room = m_width - (m_look ? m_look->m_width : 0) - m_marginX * 2;
    m_needle = m_marginX;
    if (m_maximum != m_minimum)
        m_needle += room * (m_position - m_minimum) / (m_maximum - m_minimum);
}

void Slider::SetPosition(int position)
{
    if (position == m_position)
        return;
    m_position = std::max(m_minimum, std::min(m_maximum, position));
    PlaceNeedle();
    if (m_onChange)
        m_onChange();
}

void Slider::Paint(Canvas& canvas)
{
    canvas.Draw(m_back, 0, 0);
    if (m_look)
        canvas.Draw(m_look->m_pictures[ButtonLook::UP], m_needle, m_marginY);
}

void Slider::Press(int x, int y)
{
    m_mouseX = x;
    if (m_look && Area({m_needle, m_marginY, m_look->m_width, m_look->m_height}).Has(x, y))
    {
        m_grip = x - m_needle;
        return;
    }
    StepToMouse();
    m_next = 0;
}

void Slider::StepToMouse()
{
    int middle = m_marginX + (m_width - m_marginX * 2) * (m_position - m_minimum) / std::max(1, m_maximum - m_minimum);
    SetPosition(m_position + (middle > m_mouseX ? -m_step : m_step));
}

void Slider::Move(int x, int)
{
    m_mouseX = x;
    if (m_grip < 0 || !m_look)
        return;
    int room = m_width - m_look->m_width - m_marginX * 2;
    int needle = std::max(m_marginX, std::min(m_marginX + room, x - m_grip));
    if (needle == m_needle || room <= 0)
        return;
    m_needle = needle;
    m_position = (needle - m_marginX) * (m_maximum - m_minimum) / room + m_minimum;
    if (m_onChange)
        m_onChange();
}

void Slider::Release(bool)
{
    m_grip = -1;
    m_next = -1;
}

void Slider::Tick(long long now)
{
    if (m_next < 0 || now < m_next)
        return;
    if (!m_next)
    {
        m_next = now + 250;
        return;
    }
    m_next = now + 50;
    if (m_look && m_mouseX >= m_needle && m_mouseX < m_needle + m_look->m_width)
        m_next = -1;
    else
        StepToMouse();
}

bool Slider::TakeKey(int key)
{
    switch (key)
    {
    case KEY_LEFT:
    case KEY_DOWN:
        SetPosition(m_position - 1);
        return true;
    case KEY_RIGHT:
    case KEY_UP:
        SetPosition(m_position + 1);
        return true;
    case KEY_PAGE_UP:
        SetPosition(m_position + m_step);
        return true;
    case KEY_PAGE_DOWN:
        SetPosition(m_position - m_step);
        return true;
    case KEY_HOME:
        SetPosition(m_maximum);
        return true;
    case KEY_END:
        SetPosition(m_minimum);
        return true;
    }
    return false;
}

Grid::Grid(Form& form, Control* parent, const FormObject& object)
    : Control(form, parent, object), m_columnCount(object.GetNumber("ColCount", 5)),
      m_rowCount(object.GetNumber("RowCount", 5)), m_rowHeight(std::max(1, object.GetNumber("RowHeight", 24))),
      m_hasLines(IsDefault(object, "ShowGridLines", true)), m_hasBorder(IsDefault(object, "ShowBorder", true))
{
    m_columnCount = std::min(m_columnCount, 10);
    std::fill(m_columnWidths, m_columnWidths + 10, 64);
}

void Grid::Paint(Canvas& canvas)
{
    const Color LINE = 0xc0c0c0;
    if (m_hasBorder)
        canvas.Frame({0, 0, m_width, m_height}, LINE);
    for (int row = 0; row < std::min(m_rowCount, m_height / m_rowHeight); row++)
    {
        Area cell = {0, row * m_rowHeight, 0, m_rowHeight};
        for (int column = 0; column < m_columnCount; column++)
        {
            cell.m_width = m_columnWidths[column];
            if (m_hasLines)
            {
                canvas.Fill({cell.m_left, cell.GetBottom(), cell.m_width, 1}, LINE);
                canvas.Fill({cell.GetRight(), cell.m_top, 1, cell.m_height}, LINE);
            }
            if (m_getText)
                DrawText(canvas, m_font, m_getText(column, row), cell, TEXT_LEFT | TEXT_MIDDLE);
            cell.m_left += cell.m_width;
        }
    }
}

Edit::Edit(Form& form, Control* parent, const FormObject& object)
    : Control(form, parent, object), m_back(ReadColor(object.Find("Color"), WHITE)),
      m_maximum(object.GetNumber("MaxLength", 0))
{
    m_caption = object.GetText("Text");
    m_isWindow = true;
}

void Edit::SetText(const std::string& text)
{
    m_caption = text;
    m_start = m_end = 0;
    if (m_onChange)
        m_onChange();
}

void Edit::SelectAll()
{
    m_start = 0;
    m_end = m_caption.size();
}

void Edit::Paint(Canvas& canvas)
{
    canvas.Fill({0, 0, m_width, m_height}, m_back);
    DrawText(canvas, m_font, m_caption, {0, 0, m_width, m_height}, TEXT_LEFT);
    if (!HasFocus())
        return;
    size_t first = std::min(m_start, m_end);
    std::string selected = m_caption.substr(first, std::max(m_start, m_end) - first);
    int left = GetTextWidth(m_font, m_caption.substr(0, first));
    int height = GetLineHeight(m_font);
    if (selected.empty())
    {
        canvas.Fill({left, 0, 1, height}, m_font.m_color);
        return;
    }
    Area area = {left, 0, GetTextWidth(m_font, selected), height};
    canvas.Fill(area, SELECTED);
    Font font = m_font;
    font.m_color = WHITE;
    DrawText(canvas, font, selected, area, TEXT_LEFT);
}

void Edit::Replace(const std::string& text)
{
    size_t first = std::min(m_start, m_end);
    size_t count = std::max(m_start, m_end) - first;
    size_t room = m_maximum ? m_maximum - std::min(m_maximum, m_caption.size() - count) : text.size();
    std::string added = text.substr(0, room);
    m_caption.replace(first, count, added);
    m_start = m_end = first + added.size();
    if (m_onChange)
        m_onChange();
}

void Edit::TakeText(const std::string& text)
{
    Replace(text);
}

bool Edit::TakeKey(int key)
{
    bool hasSelection = m_start != m_end;
    switch (key)
    {
    case KEY_BACKSPACE:
        if (!hasSelection && m_end > 0)
            m_start = m_end - 1;
        Replace("");
        return true;
    case KEY_DELETE:
        if (!hasSelection && m_end < m_caption.size())
            m_start = m_end + 1;
        Replace("");
        return true;
    case KEY_LEFT:
        m_start = m_end = hasSelection ? std::min(m_start, m_end) : m_end - (m_end > 0);
        return true;
    case KEY_RIGHT:
        m_start = m_end = hasSelection ? std::max(m_start, m_end) : m_end + (m_end < m_caption.size());
        return true;
    case KEY_HOME:
        m_start = m_end = 0;
        return true;
    case KEY_END:
        m_start = m_end = m_caption.size();
        return true;
    case KEY_SPACE:
        return true; // comes as text
    }
    return false;
}

void Edit::Press(int x, int)
{
    m_end = 0;
    while (m_end < m_caption.size() && GetTextWidth(m_font, m_caption.substr(0, m_end + 1)) <= x)
        m_end++;
    m_start = m_end;
}

void Edit::GetFocus()
{
    SelectAll();
}

void Edit::LoseFocus()
{
    if (m_onExit)
        m_onExit();
}

Panel::Panel(Form& form, Control* parent, const FormObject& object)
    : Control(form, parent, object), m_isFilled(object.m_class != "TTransparentControl"),
      m_color(ReadColor(object.Find("Color"), FACE))
{
    m_isWindow = true;
    m_isTabStop = false;
}

void Panel::Paint(Canvas& canvas)
{
    if (m_isFilled)
        canvas.Fill({0, 0, m_width, m_height}, m_color);
}

Pages::Pages(Form& form, Control* parent, const FormObject& object) : Control(form, parent, object)
{
    m_isWindow = true;
    m_font.m_size = 11;
}

void Pages::Show(int page)
{
    m_page = page;
    for (size_t i = 0; i < m_children.size(); i++)
    {
        Control& child = *m_children[i];
        child.m_isVisible = (int) i == page;
        child.m_left = 4;
        child.m_top = 24;
        child.m_width = m_width - 8;
        child.m_height = m_height - 28;
    }
}

Area Pages::GetTab(int page) const
{
    int left = 2;
    for (int i = 0; i < page; i++)
        left += GetTextWidth(m_font, m_children[i]->m_caption) + 12;
    return {left, 2, GetTextWidth(m_font, m_children[page]->m_caption) + 12, 20};
}

// A raised box, or one that is pressed in.
static void DrawBox(Canvas& canvas, const Area& area, Color color, bool isRaised)
{
    canvas.Fill(area, color);
    canvas.Fill({area.m_left, area.m_top, area.m_width, 1}, isRaised ? WHITE : SHADOW);
    canvas.Fill({area.m_left, area.m_top, 1, area.m_height}, isRaised ? WHITE : SHADOW);
    canvas.Fill({area.m_left, area.GetBottom() - 1, area.m_width, 1}, isRaised ? SHADOW : WHITE);
    canvas.Fill({area.GetRight() - 1, area.m_top, 1, area.m_height}, isRaised ? SHADOW : WHITE);
}

void Pages::Paint(Canvas& canvas)
{
    DrawBox(canvas, {0, 21, m_width, m_height - 21}, FACE, true);
    for (int i = 0; i < (int) m_children.size(); i++)
    {
        Area tab = GetTab(i);
        if (i == m_page)
        {
            tab.m_top -= 2;
            tab.m_height += 2;
        }
        DrawBox(canvas, tab, FACE, true);
        canvas.Fill({tab.m_left + 1, tab.GetBottom() - 1, tab.m_width - 2, 1}, i == m_page ? FACE : WHITE);
        DrawText(canvas, m_font, m_children[i]->m_caption, tab, TEXT_CENTER | TEXT_MIDDLE);
    }
}

void Pages::Press(int x, int y)
{
    for (int i = 0; i < (int) m_children.size(); i++)
        if (GetTab(i).Has(x, y))
            Show(i);
}

bool Pages::TakeKey(int key)
{
    if (key != KEY_LEFT && key != KEY_RIGHT)
        return false;
    Show(std::max(0, std::min((int) m_children.size() - 1, m_page + (key == KEY_LEFT ? -1 : 1))));
    return true;
}

PlainButton::PlainButton(Form& form, Control* parent, const FormObject& object, Kind kind)
    : Control(form, parent, object), m_isChecked(IsDefault(object, "Checked", false)),
      m_isCancel(IsDefault(object, "Cancel", false)), m_kind(kind), m_result(object.GetNumber("ModalResult", 0))
{
    m_isWindow = true;
}

void PlainButton::Paint(Canvas& canvas)
{
    bool isDown = m_isPressed && m_isInside;
    Color color = m_isEnabled ? m_font.m_color : SHADOW;
    if (m_kind == PUSH)
    {
        Area area = {0, 0, m_width, m_height};
        if (HasFocus())
        {
            canvas.Frame(area, BLACK);
            area = {1, 1, m_width - 2, m_height - 2};
        }
        DrawBox(canvas, area, FACE, !isDown);
        Font font = m_font;
        font.m_color = m_isEnabled ? BLACK : SHADOW; // Windows chooses it
        DrawText(canvas, font, m_caption, area, TEXT_CENTER | TEXT_MIDDLE);
        return;
    }
    const int SIZE = 13;
    int top = (m_height - SIZE) / 2;
    Color back = m_isEnabled && !isDown ? WHITE : FACE;
    if (m_kind == CHECK)
    {
        DrawBox(canvas, {0, top, SIZE, SIZE}, back, false);
        for (int i = 0; m_isChecked && i < 7; i++)
            canvas.Fill({3 + i, top + (i < 3 ? 5 + i : 9 - i), 1, 3}, color);
    }
    else
    {
        for (int y = 0; y < SIZE; y++)
            for (int x = 0; x < SIZE; x++)
            {
                int distance = (x - 6) * (x - 6) + (y - 6) * (y - 6);
                Color pixel = m_isChecked && distance <= 5 ? color : distance > 27 ? SHADOW : back;
                if (distance <= 40)
                    canvas.Fill({x, top + y, 1, 1}, pixel);
            }
    }
    if (HasFocus())
        canvas.Frame({0, top - 2, SIZE + 3, SIZE + 4}, SHADOW);
}

void PlainButton::Move(int x, int y)
{
    m_isInside = Area({0, 0, m_width, m_height}).Has(x, y);
}

void PlainButton::Release(bool isInside)
{
    m_isPressed = false;
    if (isInside)
        Click();
}

bool PlainButton::TakeKey(int key)
{
    if (key != KEY_SPACE && (key != KEY_ENTER || m_kind != PUSH))
        return false;
    Click();
    return true;
}

void PlainButton::Click()
{
    if (m_kind == CHECK)
        m_isChecked = !m_isChecked;
    else if (m_kind == RADIO)
        SetChecked(true);
    if (m_result)
        m_form.m_result = m_result;
    if (m_onClick)
        m_onClick();
}

void PlainButton::SetChecked(bool isChecked)
{
    m_isChecked = isChecked;
    if (!isChecked || m_kind != RADIO)
        return;
    m_form.ForSiblings(*this, [](Control& other) {
        if (PlainButton* button = dynamic_cast<PlainButton*>(&other))
            if (button->m_kind == RADIO)
                button->m_isChecked = false;
    });
}

ComboBox::ComboBox(Form& form, Control* parent, const FormObject& object)
    : Control(form, parent, object), m_closedHeight(m_height)
{
    if (const FormValue* items = object.Find("Items.Strings"))
        m_items = items->m_list;
    m_isWindow = true;
    m_font.m_size = 12;
}

void ComboBox::SetItems(const std::vector<std::string>& items)
{
    m_items = items;
    m_choice = -1;
}

void ComboBox::SetChoice(int choice)
{
    if (choice >= 0 && choice < (int) m_items.size())
        m_choice = choice;
}

void ComboBox::Open(bool isOpen)
{
    m_isOpen = isOpen;
    m_height = m_closedHeight * (isOpen ? m_items.size() + 1 : 1);
    // In front of the others.
    if (isOpen && m_parent)
    {
        std::vector<Control*>& others = m_parent->m_children;
        others.erase(std::find(others.begin(), others.end(), this));
        others.push_back(this);
    }
}

void ComboBox::Paint(Canvas& canvas)
{
    Font font = m_font;
    font.m_color = m_isEnabled ? BLACK : SHADOW;
    DrawBox(canvas, {0, 0, m_width, m_closedHeight}, m_isEnabled ? WHITE : FACE, false);
    if (m_choice >= 0)
    {
        Area area = {3, 3, m_width - m_closedHeight - 3, m_closedHeight - 6};
        if (HasFocus())
        {
            canvas.Fill(area, SELECTED);
            font.m_color = WHITE;
        }
        DrawText(canvas, font, m_items[m_choice], area, TEXT_LEFT | TEXT_MIDDLE);
    }
    Area button = {m_width - m_closedHeight + 1, 1, m_closedHeight - 2, m_closedHeight - 2};
    DrawBox(canvas, button, FACE, true);
    for (int i = 0; i < 4; i++)
        canvas.Fill({button.m_left + button.m_width / 2 - 3 + i, button.m_height / 2 + i, 7 - i * 2, 1}, BLACK);
    if (!m_isOpen)
        return;
    font.m_color = BLACK;
    canvas.Fill({0, m_closedHeight, m_width, m_height - m_closedHeight}, WHITE);
    for (int i = 0; i < (int) m_items.size(); i++)
    {
        Area line = {1, m_closedHeight * (i + 1), m_width - 2, m_closedHeight};
        if (i == m_choice)
            canvas.Fill(line, SELECTED);
        font.m_color = i == m_choice ? WHITE : BLACK;
        line.m_left += 3;
        DrawText(canvas, font, m_items[i], line, TEXT_LEFT | TEXT_MIDDLE);
    }
    canvas.Frame({0, m_closedHeight, m_width, m_height - m_closedHeight}, BLACK);
}

void ComboBox::Press(int, int y)
{
    int choice = y / m_closedHeight - 1;
    Open(!m_isOpen);
    if (choice < 0 || choice == m_choice)
        return;
    SetChoice(choice);
    if (m_onChange)
        m_onChange();
}

bool ComboBox::TakeKey(int key)
{
    if (key != KEY_UP && key != KEY_DOWN)
        return false;
    int old = m_choice;
    SetChoice(m_choice + (key == KEY_UP ? -1 : 1));
    if (m_choice != old && m_onChange)
        m_onChange();
    return true;
}

void ComboBox::LoseFocus()
{
    Open(false);
}

Timer::Timer(Form& form, Control* parent, const FormObject& object)
    : Control(form, parent, object), m_interval(object.GetNumber("Interval", 1000))
{
    m_isVisible = false;
}

void Timer::SetInterval(int interval)
{
    m_interval = interval;
    m_next = -1;
}

void Timer::SetEnabled(bool isEnabled)
{
    m_isEnabled = isEnabled;
    m_next = -1;
}

void Timer::Tick(long long now)
{
    if (!m_isEnabled)
        return;
    if (m_next < 0)
        m_next = now + m_interval;
    if (now < m_next)
        return;
    // Before the action: that can change it.
    m_next = now + m_interval;
    if (m_onTimer)
        m_onTimer();
}

Data::Data(Form& form, Control* parent, const FormObject& object) : Control(form, parent, object), m_object(object)
{
    m_isVisible = false;
}

static std::unique_ptr<Control> MakeControl(Form& form, Control* parent, const FormObject& object)
{
    const std::string& kind = object.m_class;
    if (kind == "TLabel")
        return std::make_unique<Label>(form, parent, object);
    if (kind == "TImage" || kind == "TDaviImage")
        return std::make_unique<Image>(form, parent, object);
    if (kind == "TDaviGraphicDef")
        return std::make_unique<ButtonLook>(form, parent, object);
    if (kind == "TDaviGraphicButton")
        return std::make_unique<Button>(form, parent, object, Button::PLAIN);
    if (kind == "TDaviGraphicCheckBox")
        return std::make_unique<Button>(form, parent, object, Button::CHECK);
    if (kind == "TDaviGraphicRadioButton")
        return std::make_unique<Button>(form, parent, object, Button::RADIO);
    if (kind == "TDaviGraphicSlider")
        return std::make_unique<Slider>(form, parent, object);
    if (kind == "TDaviGraphicGrid")
        return std::make_unique<Grid>(form, parent, object);
    if (kind == "TEdit")
        return std::make_unique<Edit>(form, parent, object);
    if (kind == "TPanel" || kind == "TTransparentControl" || kind == "TTabSheet")
        return std::make_unique<Panel>(form, parent, object);
    if (kind == "TPageControl")
        return std::make_unique<Pages>(form, parent, object);
    if (kind == "TButton")
        return std::make_unique<PlainButton>(form, parent, object, PlainButton::PUSH);
    if (kind == "TCheckBox")
        return std::make_unique<PlainButton>(form, parent, object, PlainButton::CHECK);
    if (kind == "TRadioButton")
        return std::make_unique<PlainButton>(form, parent, object, PlainButton::RADIO);
    if (kind == "TComboBox")
        return std::make_unique<ComboBox>(form, parent, object);
    if (kind == "TTimer")
        return std::make_unique<Timer>(form, parent, object);
    return std::make_unique<Data>(form, parent, object);
}

Form::Form(const FormObject& object)
    : m_class(object.m_class), m_width(object.GetNumber("ClientWidth", 800)),
      m_height(object.GetNumber("ClientHeight", 600)), m_back(ReadColor(object.Find("Color"), FACE))
{
    Load(object.m_children, NULL);
    ReadCaptions();
    for (size_t i = 0; i < m_controls.size(); i++)
        m_controls[i]->Ready();
}

void Form::Load(const std::vector<FormObject>& objects, Control* parent)
{
    for (const FormObject& object : objects)
    {
        m_controls.push_back(MakeControl(*this, parent, object));
        Control* control = m_controls.back().get();
        (parent ? parent->m_children : m_roots).push_back(control);
        Load(object.m_children, control);
    }
}

void Form::Add(std::unique_ptr<Control> control)
{
    m_roots.push_back(control.get());
    m_controls.push_back(std::move(control));
}

// TCaptionForm: the texts, the fonts and some of the places are in a file.
void Form::ReadCaptions()
{
    const std::string FILE_NAME = "MenuCaps.ini";
    for (auto& item : m_controls)
    {
        Control& control = *item;
        auto getText = [&](const char* key, const std::string& normal) {
            return ReadSetting(FILE_NAME, m_class, control.m_name + "." + key, normal);
        };
        auto getNumber = [&](const char* key, int normal) {
            return ReadNumber(FILE_NAME, m_class, control.m_name + "." + key, normal);
        };
        auto getDefault = [&](const char* key, int normal) {
            return ReadNumber(FILE_NAME, "Default", key, normal);
        };
        Button* button = dynamic_cast<Button*>(&control);
        PlainButton* plain = dynamic_cast<PlainButton*>(&control);
        bool isButton = button || (plain && !plain->IsBox());
        bool isLabel = dynamic_cast<Label*>(&control);
        bool isEdit = dynamic_cast<Edit*>(&control);
        Grid* grid = dynamic_cast<Grid*>(&control);
        bool isImage = dynamic_cast<Image*>(&control) && !dynamic_cast<Image*>(&control)->m_isLinked;
        if (!isButton && !isLabel && !isEdit && !grid && !isImage)
            continue;
        control.m_left = getNumber("Left", control.m_left);
        control.m_top = getNumber("Top", control.m_top);
        if (isImage)
            continue;
        if (isButton || isLabel)
            control.m_caption = getText("Caption", ReadSetting(FILE_NAME, "Default", "Caption", "<No Value>"));
        FontFace face = getNumber("Font", getDefault("Font", 1)) == 1 ? FONT_IMPACT : FONT_ARIAL;
        int size = getNumber("FontSize", getDefault(isButton ? "BtnFontSize" : "FontSize", 10));
        Color color = getNumber("FontColor", isEdit ? 0 : getDefault(isButton ? "BtnFontColor" : "FontColor", WHITE));
        control.SetFont(face, size, color);
        if (button)
            button->m_disabledColor = getNumber("DisabledFontColor", getDefault("DisabledFontColor", 0xc0c0c0));
        for (int i = 0; grid && i < 10; i++)
        {
            std::string key = "ColWidth" + std::to_string(i);
            grid->m_columnWidths[i] = getNumber(key.c_str(), getDefault(key.c_str(), 100));
        }
    }
}

Control* Form::Find(const std::string& name)
{
    for (auto& control : m_controls)
        if (control->m_name == name)
            return control.get();
    return NULL;
}

void Form::Fail(const std::string& name)
{
    throw std::runtime_error("Menu.exe has no " + name + " in " + m_class);
}

void Form::ForSiblings(Control& control, const std::function<void(Control&)>& action)
{
    for (Control* other : control.m_parent ? control.m_parent->m_children : m_roots)
        if (other != &control)
            action(*other);
}

void Form::PaintAll(Canvas& canvas, const std::vector<Control*>& controls)
{
    for (int isWindow = 0; isWindow < 2; isWindow++)
        for (Control* control : controls)
            if (control->m_isVisible && control->m_isWindow == (isWindow == 1))
            {
                Canvas part = canvas.GetPart(control->GetArea());
                control->Paint(part);
                PaintAll(part, control->m_children);
            }
}

void Form::Paint(Canvas& canvas)
{
    Canvas part = canvas.GetPart({m_left, m_top, m_width, m_height});
    part.Fill({0, 0, m_width, m_height}, m_back);
    PaintAll(part, m_roots);
}

void Form::Tick(long long now)
{
    for (size_t i = 0; i < m_controls.size(); i++)
        m_controls[i]->Tick(now);
}

Control* Form::FindAt(const std::vector<Control*>& controls, int x, int y)
{
    for (int isWindow = 1; isWindow >= 0; isWindow--)
        for (size_t i = controls.size(); i-- > 0;)
        {
            Control* control = controls[i];
            // What is disabled leaves the mouse to what is behind it.
            if (!control->m_isVisible || !control->m_isEnabled || control->m_isWindow != (isWindow == 1) ||
                !control->GetArea().Has(x, y))
                continue;
            int innerX = x - control->m_left, innerY = y - control->m_top;
            if (Control* inner = FindAt(control->m_children, innerX, innerY))
                return inner;
            if (control->Has(innerX, innerY))
                return control;
        }
    return NULL;
}

void Form::HoverAt(int x, int y)
{
    Control* under = FindAt(m_roots, x, y);
    if (under == m_hovered)
        return;
    if (m_hovered)
        m_hovered->Leave();
    m_hovered = under;
    if (m_hovered)
        m_hovered->Enter();
}

void Form::MoveMouse(int x, int y)
{
    x -= m_left;
    y -= m_top;
    if (m_pressed)
        m_pressed->Move(x - m_pressed->GetX(), y - m_pressed->GetY());
    else
        HoverAt(x, y);
}

void Form::PressMouse(int x, int y)
{
    x -= m_left;
    y -= m_top;
    HoverAt(x, y);
    m_pressed = m_hovered;
    if (!m_pressed)
        return;
    m_pressed->Focus();
    m_pressed->Press(x - m_pressed->GetX(), y - m_pressed->GetY());
}

void Form::ReleaseMouse(int x, int y)
{
    x -= m_left;
    y -= m_top;
    Control* pressed = m_pressed;
    m_pressed = NULL;
    if (!pressed)
        return;
    bool isInside = FindAt(m_roots, x, y) == pressed;
    HoverAt(x, y);
    pressed->Release(isInside);
}

void Form::SetFocus(Control* control)
{
    if (control == m_focus)
        return;
    Control* old = m_focus;
    m_focus = control;
    if (old)
        old->LoseFocus();
    if (m_focus == control && control)
        control->GetFocus();
}

void Form::CollectStops(const std::vector<Control*>& controls, bool onlyStops, std::vector<Control*>& stops)
{
    std::vector<Control*> sorted = controls;
    std::stable_sort(sorted.begin(), sorted.end(),
                     [](const Control* a, const Control* b) { return a->m_tabOrder < b->m_tabOrder; });
    for (Control* control : sorted)
    {
        if (control->CanFocus() && (control->m_isTabStop || (!onlyStops && control->m_children.empty())))
            stops.push_back(control);
        if (control->m_isVisible)
            CollectStops(control->m_children, onlyStops, stops);
    }
}

void Form::MoveFocus(bool isBack, bool onlyStops)
{
    std::vector<Control*> stops;
    CollectStops(m_roots, onlyStops, stops);
    if (stops.empty())
        return;
    auto found = std::find(stops.begin(), stops.end(), m_focus);
    size_t place = found - stops.begin();
    if (found == stops.end())
        place = isBack ? stops.size() - 1 : 0;
    else
        place = (place + (isBack ? stops.size() - 1 : 1)) % stops.size();
    SetFocus(stops[place]);
}

void Form::TakeKey(int key, bool isShift)
{
    if (m_focus && !m_focus->CanFocus())
        SetFocus(NULL);
    if (m_focus && m_focus->TakeKey(key))
        return;
    switch (key)
    {
    case KEY_TAB:
        MoveFocus(isShift, true);
        return;
    case KEY_LEFT:
    case KEY_UP:
    case KEY_RIGHT:
    case KEY_DOWN:
        MoveFocus(key == KEY_LEFT || key == KEY_UP, false);
        return;
    case KEY_ENTER:
    case KEY_ESCAPE:
        break;
    default:
        return;
    }
    for (size_t i = 0; i < m_controls.size(); i++)
    {
        Control* control = m_controls[i].get();
        if (!control->CanFocus())
            continue;
        Button* button = dynamic_cast<Button*>(control);
        PlainButton* plain = dynamic_cast<PlainButton*>(control);
        if (button && (key == KEY_ENTER ? button->m_isDefault : button->m_isCancel))
        {
            button->Click();
            return;
        }
        if (plain && key == KEY_ESCAPE && plain->m_isCancel)
        {
            plain->Click();
            return;
        }
    }
}

void Form::TakeText(const std::string& text)
{
    if (m_focus)
        m_focus->TakeText(text);
}

} // namespace menu
