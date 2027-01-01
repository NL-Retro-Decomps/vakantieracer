// The characters of the HUD. Original file: RED\Game\prog\Hud_Font.cpp.
#include "hud_font.h"

#include "hud_utils.h"

#define SOURCE "D:\\Work\\RED\\Game\\prog\\Hud_Font.cpp"

// FUNCTION: SPEL 0x00460820
CHudFont::CHudFont(const std::string& name) : m_distance(0.0f), m_maxWidth(0.0f), m_name(name)
{
    for (int i = 0; i < HUD_CHARACTER_COUNT; i++)
    {
        m_characters[i].m_animation = -1;
        m_characters[i].m_width = 0.0f;
    }
}

// FUNCTION: SPEL 0x00460970
int CHudFont::GetAnimation(char character) const
{
    CheckRange(character, 0, HUD_CHARACTER_COUNT - 1, SOURCE, 39);
    return m_characters[character].m_animation;
}

// FUNCTION: SPEL 0x00460a60
float CHudFont::GetWidth(char character) const
{
    CheckRange(character, 0, HUD_CHARACTER_COUNT - 1, SOURCE, 54);
    return m_characters[character].m_width;
}

// FUNCTION: SPEL 0x00460b50
float CHudFont::GetMaxWidth() const
{
    return m_maxWidth;
}

// FUNCTION: SPEL 0x00460b60
float CHudFont::GetDistance() const
{
    return m_distance;
}

// FUNCTION: SPEL 0x00460b70
void CHudFont::SetCharacter(char character, int animation, float width)
{
    if (width < 0.0f)
    {
        std::string message = "Negative value " + FloatToString(width) + " for character ";
        message += character;
        HUD_THROW(103, message);
    }

    if (width < m_characters[character].m_width)
        RecalculateMaxWidth();
    else
        m_maxWidth = m_maxWidth > width ? m_maxWidth : width;
    m_characters[character].m_animation = animation;
    m_characters[character].m_width = width;
}

// FUNCTION: SPEL 0x00460e70
void CHudFont::SetDistance(float distance)
{
    m_distance = distance;
}

// Does nothing, and nothing calls it. It may have been a member of CHudFont.
// FUNCTION: SPEL 0x00460e80
void Unk0x00460e80()
{
}

// Small letters that the font does not have look like the capitals.
// FUNCTION: SPEL 0x00460e90
void CHudFont::CopyCapitals()
{
    for (int i = 'a'; i <= 'z'; i++)
    {
        if (m_characters[i].m_animation == -1)
            m_characters[i] = m_characters[i - 'a' + 'A'];
    }
}

// Only __max matches: written out, the comparison is compiled differently (docs/COMPILER.md).
// FUNCTION: SPEL 0x00460ec0
void CHudFont::RecalculateMaxWidth()
{
    m_maxWidth = 0.0f;
    for (int i = 0; i < HUD_CHARACTER_COUNT; i++)
        m_maxWidth = __max(m_maxWidth, m_characters[i].m_width);
}

// SYNTHETIC: SPEL 0x00460f00
// $CRT_CPP_Initializer
