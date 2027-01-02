// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2027 The vakantieracer contributors
// Additional attribution term under GPL section 7(b): see NOTICE.md
#include "popups.h"

#include "help.h"

namespace menu
{

void ShowStartInfo(std::function<void()> next)
{
    Settings& settings = g_menu.m_player->m_settings;
    if (!settings.m_showsStartInfo || settings.m_controls.m_kind != 1)
    {
        next();
        return;
    }
    auto form = std::make_unique<Popup>("TFRMSTARTINFO", "POP_STRT");
    Popup& popup = *form;
    std::vector<KeyName> keys = ReadKeyNames();
    const Controls& controls = settings.m_controls;
    const std::pair<const char*, int> labels[] = {
        {"lblSetGas", controls.m_up},          {"lblSetBrake", controls.m_down},
        {"lblSetLeft", controls.m_left},       {"lblSetRight", controls.m_right},
        {"lblSetTurbo", controls.m_turbo},     {"lblSetParkingBrake", controls.m_handbrake},
        {"lblSetHorn", controls.m_horn},
    };
    for (const auto& label : labels)
        popup.Get<Label>(label.first).SetText(FindKeyName(keys, label.second));
    Button& check = popup.Get<Button>("chkStartInfo");
    popup.OnClick("btnOk", [&settings, &check, &popup]() {
        settings.m_showsStartInfo = check.m_isChecked;
        popup.m_result = RESULT_OK;
    });
    popup.Get<Button>("btnOk").Focus();
    g_menu.ShowPopup(std::move(form), [next](int result) {
        if (result == RESULT_OK)
            next();
    });
}

class KeyPopup : public Popup
{
public:
    explicit KeyPopup(Controls& controls)
        : Popup("TFRMKEYSETTINGS", "pop_keys"), m_controls(controls), m_edit(Get<Edit>("txtKey")),
          m_keys(ReadKeyNames())
    {
        for (const Place& place : GetPlaces())
        {
            Button& button = Get<Button>(place.m_button);
            button.m_onClick = [this, &button]() { Wait(&button); };
        }
        m_edit.m_onExit = [this]() { Wait(NULL); };
        OnClick("btnDefaults", [this]() {
            m_controls = g_menu.m_static.m_settings.m_controls;
            ShowKeys();
        });
        OnClick("btnOk", [this]() { Accept(); });
        ShowKeys();
        Get<Button>("btnOk").Focus();
    }

    void TakeKey(int key, bool isShift) override
    {
        if (!m_button)
        {
            Popup::TakeKey(key, isShift);
            return;
        }
        std::string name = FindKeyName(m_keys, key);
        // A few keys are missing in the list: the race needs them for something else.
        if (!name.empty())
        {
            m_button->m_tag = key;
            m_button->m_caption = name;
        }
        Wait(NULL);
    }

private:
    struct Place
    {
        const char* m_button;
        int Controls::*m_key;
    };

    static const std::vector<Place>& GetPlaces()
    {
        static const std::vector<Place> places = {
            {"btnGas", &Controls::m_up},         {"btnBreak", &Controls::m_down},
            {"btnLeft", &Controls::m_left},      {"btnRight", &Controls::m_right},
            {"btnTurbo", &Controls::m_turbo},    {"btnParkingBrake", &Controls::m_handbrake},
            {"btnHorn", &Controls::m_horn},
        };
        return places;
    }

    void ShowKeys()
    {
        for (const Place& place : GetPlaces())
        {
            Button& button = Get<Button>(place.m_button);
            button.m_tag = m_controls.*place.m_key;
            button.m_caption = FindKeyName(m_keys, button.m_tag);
        }
    }

    // Waits for the key for this button, or stops waiting.
    void Wait(Button* button)
    {
        if (m_button == button)
            return;
        Button* old = m_button;
        m_button = button;
        if (button)
        {
            m_edit.m_left = button->m_left + (button->m_width - m_edit.m_width) / 2;
            m_edit.m_top = button->m_top + (button->m_height - m_edit.m_height) / 2;
            m_edit.SetText("");
            m_edit.m_isVisible = true;
            m_edit.Focus();
            button->m_isEnabled = false;
            return;
        }
        m_edit.m_isVisible = false;
        old->m_isEnabled = true;
        if (GetFocus() == &m_edit)
            old->Focus();
    }

    void Accept()
    {
        const std::vector<Place>& places = GetPlaces();
        for (const Place& place : places)
            m_controls.*place.m_key = Get<Button>(place.m_button).m_tag;
        for (size_t i = 0; i < places.size(); i++)
            for (size_t j = i + 1; j < places.size(); j++)
                if (m_controls.*places[i].m_key == m_controls.*places[j].m_key)
                {
                    std::string name = FindKeyName(m_keys, m_controls.*places[i].m_key);
                    g_menu.ShowDialog(FormatText(g_menu.m_settings.m_strings[6], name), "", false);
                    return;
                }
        m_result = RESULT_OK;
    }

    Controls& m_controls;
    Edit& m_edit;
    std::vector<KeyName> m_keys;
    Button* m_button = NULL; // the one that waits
};

void AskKeys(Controls& controls)
{
    g_menu.ShowPopup(std::make_unique<KeyPopup>(controls));
}

void AskSense(Controls& controls)
{
    bool isJoystick = controls.m_kind == 3;
    int& sense = isJoystick ? controls.m_joystickSense : controls.m_wheelSense;
    auto form = std::make_unique<Popup>(isJoystick ? "TFRMJOYSTICKSETTINGS" : "TFRMWHEELSETTINGS",
                                        isJoystick ? "pop_joys" : "pop_whee");
    Popup& popup = *form;
    Slider& slider = popup.Get<Slider>("sldrSensitivity");
    slider.SetPosition(sense);
    popup.Get<Button>("btnOk").Focus();
    g_menu.ShowPopup(std::move(form), [&sense, &slider](int result) {
        if (result == RESULT_OK)
            sense = slider.GetPosition();
    });
}

struct Mode
{
    int m_number; // in raser.ini
    const char* m_name;
};

static const Mode g_modes[] = {
    {6, "320 x 200"}, {3, "640 x 480"}, {4, "800 x 600"}, {7, "1024 x 768"}, {8, "1280 x 1024"}, {9, "1600 x 1200"},
};

class DisplayPopup : public Form
{
public:
    explicit DisplayPopup(const Settings& settings)
        : Form(g_menu.GetForm("TFRMDISPLAYSETTINGS")), m_resolution(settings.m_resolution),
          m_drivers(Get<ComboBox>("cboDriver")), m_resolutions(Get<ComboBox>("cboResolution"))
    {
        Get<Panel>("pnlGeneral").m_caption = g_menu.m_settings.m_strings[22];
        Get<Panel>("pnlProblems").m_caption = g_menu.m_settings.m_strings[23];
        GetBox("btnHelpStd").m_isEnabled = HasHelp();
        OnClick("btnHelpStd", [this]() {
            const int GENERAL = 24, PROBLEMS = 11;
            ShowHelp(Get<Pages>("PageControl").GetPage() == 0 ? GENERAL : PROBLEMS);
        });
        // After "standaard" and "automatisch" come the video cards. The port has one, and there all sizes can be
        // chosen.
        m_drivers.m_items.push_back("SDL");
        m_drivers.SetChoice(settings.m_driver + 1);
        m_drivers.m_onChange = [this]() { ShowModes(); };
        ShowModes();

        GetBox("btnBilinearFiltering").m_isChecked = settings.m_isSmooth;
        GetBox("btnAlphaBlending").m_isChecked = settings.m_hasAlpha;
        GetBox("btnRenderToVideoMemory").m_isChecked = settings.m_renderFocus == 0;
        GetBox("btnWaitVbl").m_isChecked = settings.m_waitsForScreen;
        GetBox(settings.m_gamma == 1 ? "btnBrightnessDark" : "btnBrightnessLight").m_isChecked = true;
        for (const char* name : {"BilinearFiltering", "AlphaBlending", "RenderToVideoMemory", "WaitVbl",
                                 "BrightnessLight", "BrightnessDark"})
        {
            PlainButton& button = GetBox(std::string("btn") + name);
            OnClick(std::string("lbl") + name, [&button]() {
                if (button.m_isEnabled)
                    button.Click();
            });
        }
        OnClick("btnCancel1", [this]() { m_result = RESULT_CANCEL; });
        GetBox("btnOk1").Focus();
    }

    void Store(Settings& settings)
    {
        settings.m_isSmooth = GetBox("btnBilinearFiltering").m_isChecked;
        settings.m_hasAlpha = GetBox("btnAlphaBlending").m_isChecked;
        settings.m_renderFocus = GetBox("btnRenderToVideoMemory").m_isChecked ? 0 : 1;
        settings.m_waitsForScreen = GetBox("btnWaitVbl").m_isChecked;
        settings.m_gamma = GetBox("btnBrightnessDark").m_isChecked ? 1 : 0;
        settings.m_driver = m_drivers.GetChoice() - 1;
        if (m_resolutions.GetChoice() >= 0)
            settings.m_resolution = m_modes[m_resolutions.GetChoice()];
    }

private:
    PlainButton& GetBox(const std::string& name) { return Get<PlainButton>(name); }

    void ShowModes()
    {
        bool isChosen = m_drivers.GetChoice() > 1;
        std::vector<std::string> names;
        m_modes.clear();
        for (const Mode& mode : g_modes)
            if (isChosen || mode.m_number == 3)
            {
                m_modes.push_back(mode.m_number);
                names.push_back(mode.m_name);
            }
        m_resolutions.SetItems(names);
        for (size_t i = 0; i < m_modes.size(); i++)
            if (!isChosen || m_modes[i] == m_resolution)
                m_resolutions.SetChoice(i);
        m_resolutions.m_isEnabled = isChosen;
    }

    int m_resolution; // in raser.ini
    ComboBox& m_drivers;
    ComboBox& m_resolutions;
    std::vector<int> m_modes;
};

void AskDisplay(Settings& settings, std::function<void()> next)
{
    auto form = std::make_unique<DisplayPopup>(settings);
    DisplayPopup& popup = *form;
    g_menu.ShowPopup(std::move(form), [&settings, &popup, next](int result) {
        if (result != RESULT_OK)
            return;
        popup.Store(settings);
        next();
    });
}

} // namespace menu
