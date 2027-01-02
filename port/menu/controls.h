// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2027 The vakantieracer contributors
// Additional attribution term under GPL section 7(b): see NOTICE.md
#ifndef MENU_CONTROLS_H
#define MENU_CONTROLS_H

#include <functional>
#include <memory>

#include "forms.h"
#include "picture.h"
#include "text.h"

namespace menu
{

// What is on the screens of the menu. The classes stand in for those of Delphi and of the original menu; each says for
// which. The values come from the forms in Menu.exe.

// The look of Windows itself, for the popup with display settings and the help.
const Color FACE = 0xc8d0d4;
const Color SHADOW = 0x808080;
const Color SELECTED = 0x800000;

void DrawBox(Canvas& canvas, const Area& area, Color color, bool isRaised);

// Keys, with their numbers in Windows.
enum
{
    KEY_BACKSPACE = 8,
    KEY_TAB = 9,
    KEY_ENTER = 13,
    KEY_ESCAPE = 27,
    KEY_SPACE = 32,
    KEY_PAGE_UP = 33,
    KEY_PAGE_DOWN = 34,
    KEY_END = 35,
    KEY_HOME = 36,
    KEY_LEFT = 37,
    KEY_UP = 38,
    KEY_RIGHT = 39,
    KEY_DOWN = 40,
    KEY_DELETE = 46
};

// How a popup ends.
enum
{
    RESULT_NONE,
    RESULT_OK,
    RESULT_CANCEL,
    RESULT_IGNORE = 5,
    RESULT_YES,
    RESULT_NO
};

class Form;

class Control
{
public:
    Control(Form& form, Control* parent, const FormObject& object);
    virtual ~Control() {}

    Form& m_form;
    Control* m_parent;
    std::string m_name;
    int m_left, m_top, m_width, m_height;
    bool m_isVisible;
    bool m_isEnabled;
    int m_tag;
    int m_tabOrder;
    bool m_isTabStop;
    bool m_isWindow = false; // a window of its own: in front of everything that isn't, and it can have the focus
    std::string m_caption;
    Font m_font;
    std::function<void()> m_onClick;
    std::vector<Control*> m_children; // the form owns them

    Area GetArea() const { return {m_left, m_top, m_width, m_height}; }
    bool CanFocus() const;
    void Focus();
    bool HasFocus() const;
    int GetX() const { return m_left + (m_parent ? m_parent->GetX() : 0); } // in the form
    int GetY() const { return m_top + (m_parent ? m_parent->GetY() : 0); }
    void SetFont(FontFace face, int points, Color color);

    virtual void Ready() {} // when all of the form is there
    virtual void Paint(Canvas&) {}
    virtual bool Has(int, int) const { return true; } // for what is not a rectangle
    virtual void Press(int, int) {}
    virtual void Move(int, int) {}
    virtual void Release(bool isInside);
    virtual void Enter() {}
    virtual void Leave() {}
    virtual bool TakeKey(int) { return false; }
    virtual void TakeText(const std::string&) {}
    virtual void GetFocus() {}
    virtual void LoseFocus() {}
    virtual void Tick(long long) {} // the time, in thousandths of a second
};

// TLabel
class Label : public Control
{
public:
    Label(Form& form, Control* parent, const FormObject& object);
    void Ready() override { Resize(); }
    void Paint(Canvas& canvas) override;
    void SetText(const std::string& text);

private:
    bool m_isSized; // as large as its text
    bool m_isWrapped;
    int m_flags;
    std::string m_layout;

    void Resize();
};

// TImage and TDaviImage
class Image : public Control
{
public:
    Image(Form& form, Control* parent, const FormObject& object);
    void Paint(Canvas& canvas) override;
    void SetPicture(const Picture& picture);

    Picture m_picture;
    bool m_isTransparent;
    int m_key = -1; // the color that isn't drawn; -1: that at the bottom left
    bool m_isLinked; // TDaviImage

private:
    bool m_isStretched;
    bool m_isCentered;
    bool m_isSized; // as large as its picture
};

// TRacerAnimatedImage: the lights along the top of a screen.
class Bulb : public Control
{
public:
    Bulb(Form& form, const Picture& frames, int left, int top, int frame);
    void Paint(Canvas& canvas) override;
    void Tick(long long now) override;

private:
    Picture m_frames[2];
    int m_frame;
    long long m_next = 0;
};

// TDaviGraphicDef: how a kind of button looks.
class ButtonLook : public Control
{
public:
    enum State
    {
        UP,
        DOWN,
        FOCUSED,
        HOVERED,
        DISABLED,
        STATE_COUNT
    };

    ButtonLook(Form& form, Control* parent, const FormObject& object);

    Picture m_pictures[STATE_COUNT];
    bool m_hasCaption[STATE_COUNT];
    Picture m_shape; // black where there is no button; empty for a rectangle
    int m_captionTop; // -1: the caption is in the middle of the button
    bool m_hasSound;
};

// TDaviGraphicButton, TDaviGraphicCheckBox and TDaviGraphicRadioButton
class Button : public Control
{
public:
    enum Kind
    {
        PLAIN,
        CHECK,
        RADIO
    };

    Button(Form& form, Control* parent, const FormObject& object, Kind kind);
    void Ready() override;
    void Paint(Canvas& canvas) override;
    bool Has(int x, int y) const override;
    void Press(int, int) override { m_isPressed = true; }
    void Move(int x, int y) override;
    void Release(bool isInside) override;
    void Enter() override { m_isInside = true; }
    void Leave() override { m_isInside = false; }
    bool TakeKey(int key) override;

    void Click();
    void SetChecked(bool isChecked);
    void SetLook(ButtonLook* look);

    bool m_isChecked;
    bool m_isDefault;
    bool m_isCancel;
    int m_result;
    Color m_disabledColor = 0xc0c0c0;

private:
    Kind m_kind;
    bool m_isWrapped;
    std::string m_lookName;
    ButtonLook* m_look = NULL;
    ButtonLook::State m_state = ButtonLook::UP;
    bool m_isInside = false;
    bool m_isPressed = false;
};

// TDaviGraphicSlider
class Slider : public Control
{
public:
    Slider(Form& form, Control* parent, const FormObject& object);
    void Ready() override;
    void Paint(Canvas& canvas) override;
    void Press(int x, int y) override;
    void Move(int x, int y) override;
    void Release(bool isInside) override;
    bool TakeKey(int key) override;
    void Tick(long long now) override;

    int GetPosition() const { return m_position; }
    void SetPosition(int position);

    std::function<void()> m_onChange;

private:
    Picture m_back;
    std::string m_lookName;
    ButtonLook* m_look = NULL;
    int m_minimum, m_maximum, m_position, m_step, m_marginX, m_marginY;
    int m_needle = 0;
    int m_grip = -1; // where the mouse holds the needle
    int m_mouseX = 0;
    long long m_next = -1; // when a held mouse button makes the next step

    void PlaceNeedle();
    void StepToMouse();
};

// TDaviGraphicGrid: the times in the results.
class Grid : public Control
{
public:
    Grid(Form& form, Control* parent, const FormObject& object);
    void Paint(Canvas& canvas) override;

    std::function<std::string(int column, int row)> m_getText;
    int m_columnWidths[10];

private:
    int m_columnCount, m_rowCount, m_rowHeight;
    bool m_hasLines, m_hasBorder;
};

// TEdit
class Edit : public Control
{
public:
    Edit(Form& form, Control* parent, const FormObject& object);
    void Paint(Canvas& canvas) override;
    bool TakeKey(int key) override;
    void TakeText(const std::string& text) override;
    void Press(int x, int y) override;
    void GetFocus() override;
    void LoseFocus() override;

    void SetText(const std::string& text);
    void SelectAll();

    Color m_back;
    std::function<void()> m_onChange;
    std::function<void()> m_onExit;

private:
    size_t m_maximum;
    size_t m_start = 0, m_end = 0; // what is selected

    void Replace(const std::string& text);
};

// TPanel, TTransparentControl and TTabSheet: what is on it moves and hides with it.
class Panel : public Control
{
public:
    Panel(Form& form, Control* parent, const FormObject& object);
    void Paint(Canvas& canvas) override;

private:
    bool m_isFilled;
    Color m_color;
};

// TPageControl
class Pages : public Control
{
public:
    Pages(Form& form, Control* parent, const FormObject& object);
    void Ready() override { Show(0); }
    void Paint(Canvas& canvas) override;
    void Press(int x, int y) override;
    bool Has(int, int y) const override { return y < m_children[0]->m_top; }
    bool TakeKey(int key) override;
    int GetPage() const { return m_page; }

private:
    int m_page = 0;

    void Show(int page);
    Area GetTab(int page) const;
};

// TButton, TCheckBox and TRadioButton: those of Windows itself.
class PlainButton : public Control
{
public:
    enum Kind
    {
        PUSH,
        CHECK,
        RADIO
    };

    PlainButton(Form& form, Control* parent, const FormObject& object, Kind kind);
    void Paint(Canvas& canvas) override;
    void Press(int, int) override { m_isPressed = true; }
    void Move(int x, int y) override;
    void Release(bool isInside) override;
    bool TakeKey(int key) override;
    void Click();
    void SetChecked(bool isChecked);
    bool IsBox() const { return m_kind != PUSH; }

    bool m_isChecked;
    bool m_isCancel;

private:
    Kind m_kind;
    int m_result;
    bool m_isPressed = false;
    bool m_isInside = true;
};

// TComboBox, always as a list to choose from
class ComboBox : public Control
{
public:
    ComboBox(Form& form, Control* parent, const FormObject& object);
    void Paint(Canvas& canvas) override;
    void Press(int x, int y) override;
    bool TakeKey(int key) override;
    void LoseFocus() override;

    void SetChoice(int choice);
    int GetChoice() const { return m_choice; }
    void SetItems(const std::vector<std::string>& items);

    std::vector<std::string> m_items;
    std::function<void()> m_onChange;

private:
    int m_choice = -1;
    bool m_isOpen = false;
    int m_closedHeight;

    void Open(bool isOpen);
};

// TTimer
class Timer : public Control
{
public:
    Timer(Form& form, Control* parent, const FormObject& object);
    void Tick(long long now) override;

    // Starts counting again from now.
    void SetInterval(int interval);
    void SetEnabled(bool isEnabled);
    int GetInterval() const { return m_interval; }

    std::function<void()> m_onTimer;

private:
    int m_interval;
    long long m_next = -1;
};

// Anything else with data in it: a sound, a font.
class Data : public Control
{
public:
    Data(Form& form, Control* parent, const FormObject& object);

    FormObject m_object;
};

// A screen, or a popup in front of it.
class Form
{
public:
    explicit Form(const FormObject& object);
    virtual ~Form() {}

    Form(const Form&) = delete;
    Form& operator=(const Form&) = delete;

    template <class T> T& Get(const std::string& name)
    {
        T* found = dynamic_cast<T*>(Find(name));
        if (!found)
            Fail(name);
        return *found;
    }
    Control* Find(const std::string& name);
    void OnClick(const std::string& name, std::function<void()> action) { Get<Control>(name).m_onClick = action; }
    void Add(std::unique_ptr<Control> control);

    virtual void Paint(Canvas& canvas);
    void Tick(long long now);
    virtual void TurnWheel(int) {} // up is more than 0
    void PressMouse(int x, int y);
    void MoveMouse(int x, int y);
    void ReleaseMouse(int x, int y);
    virtual void TakeKey(int key, bool isShift);
    void TakeText(const std::string& text);
    // For the others on the same panel, or in the form itself.
    void ForSiblings(Control& control, const std::function<void(Control&)>& action);
    void SetFocus(Control* control);
    Control* GetFocus() const { return m_focus; }
    void FocusFirst() { MoveFocus(false, true); }

    virtual void Show() {} // every time it comes on the screen

    std::string m_class; // that of the original
    int m_left = 0, m_top = 0; // on the screen
    int m_width, m_height;
    int m_result = RESULT_NONE; // a popup closes when this is something else
    Color m_back;

private:
    std::vector<std::unique_ptr<Control>> m_controls;
    std::vector<Control*> m_roots; // those that aren't on another one
    Control* m_focus = NULL;
    Control* m_hovered = NULL;
    Control* m_pressed = NULL;

    void Load(const std::vector<FormObject>& objects, Control* parent);
    void ReadCaptions();
    void PaintAll(Canvas& canvas, const std::vector<Control*>& controls);
    Control* FindAt(const std::vector<Control*>& controls, int x, int y);
    void CollectStops(const std::vector<Control*>& controls, bool onlyStops, std::vector<Control*>& stops);
    void MoveFocus(bool isBack, bool onlyStops);
    void HoverAt(int x, int y);
    [[noreturn]] void Fail(const std::string& name);
};

// A color as the forms have it: a number, or a name such as clWhite.
Color ReadColor(const FormValue* value, Color normal);

} // namespace menu

#endif
