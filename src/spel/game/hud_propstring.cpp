// A text of the HUD in which every character takes its own width. Original file:
// RED\Game\prog\Hud_PropString.cpp. The names are ours.
#include "hud_propstring.h"
#include "hud_utils.h"

#define SOURCE "D:\\Work\\RED\\Game\\prog\\Hud_PropString.cpp"

// The constructor (0x00468920) is in hud_manager.cpp for now.

// FUNCTION: SPEL 0x00468950
void CHudPropString::SetText(const std::string& text)
{
    if (m_text != text)
    {
        m_text = text;
        Layout();
    }
}

// FUNCTION: SPEL 0x00468b00
void CHudPropString::Layout()
{
    const std::string text = m_text.substr(0, m_length);
    float maxWidth = GetFont()->GetMaxWidth();
    if (maxWidth <= 0.0)
        HUD_THROW(66, "Font " + GetFont()->GetName() + " initialized incorrectly: All character widths <= 0.0");

    float scale = m_size / maxWidth;
    int alignment = GetAlignment();
    switch (alignment)
    {
    case 0:
        LayoutLeft(text, scale);
        break;
    case 1:
        LayoutCenter(text, scale);
        break;
    case 2:
        LayoutRight(text, scale);
        break;
    default:
        HUD_THROW(82, "Invalid alignment in string " + GetName());
    }

    int firstUnused = text.length();
    for (int i = firstUnused; i < m_length; i++)
    {
        CHudElement* character = GetCharacters()[i];
        character->SetObject(-1);
    }
}

// FUNCTION: SPEL 0x00469020
void CHudPropString::LayoutLeft(const std::string& text, float scale)
{
    float x = 0.0f;
    for (int i = 0; i < text.length(); i++)
    {
        CHudElement* character = GetCharacters()[i];
        character->SetObject(GetFont()->GetAnimation(text[i]));
        float width = GetFont()->GetWidth(text[i]) * scale;
        character->SetPosition(Vector3(x + width * 0.5f, 0.0f, 0.0f));
        x += width + GetFont()->GetDistance() * scale;
    }
}

// FUNCTION: SPEL 0x00469110
void CHudPropString::LayoutCenter(const std::string& text, float scale)
{
    // The spacing uses the capacity of the field, even for a shorter text.
    float total = GetFont()->GetDistance() * (m_length - 1) * scale;
    int i;
    for (i = text.length() - 1; i >= 0; i--)
        total += GetFont()->GetWidth(text[i]) * scale;

    float x = -0.5f * total;
    for (i = 0; i < text.length(); i++)
    {
        CHudElement* character = GetCharacters()[i];
        character->SetObject(GetFont()->GetAnimation(text[i]));
        float width = GetFont()->GetWidth(text[i]) * scale;
        character->SetPosition(Vector3(x + width * 0.5f, 0.0f, 0.0f));
        x += width + GetFont()->GetDistance() * scale;
    }
}

// FUNCTION: SPEL 0x00469260
void CHudPropString::LayoutRight(const std::string& text, float scale)
{
    float x = 0.0f;
    for (int i = text.length() - 1; i >= 0; i--)
    {
        CHudElement* character = GetCharacters()[i];
        character->SetObject(GetFont()->GetAnimation(text[i]));
        float width = GetFont()->GetWidth(text[i]) * scale;
        character->SetPosition(Vector3(x - width * 0.5f, 0.0f, 0.0f));
        x -= width + GetFont()->GetDistance() * scale;
    }
}

// SYNTHETIC: SPEL 0x00469340
// $CRT_CPP_Initializer
