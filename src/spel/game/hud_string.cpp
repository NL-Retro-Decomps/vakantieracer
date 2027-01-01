// What every text of the HUD has. Original file: RED\Game\prog\Hud_String.cpp. The names are ours.
#include "hud_manager.h"
#include "hud_string.h"
#include "hud_utils.h"

#define SOURCE "D:\\Work\\RED\\Game\\prog\\Hud_String.cpp"

// FUNCTION: SPEL 0x00469370
CHudString::~CHudString()
{
}

// FUNCTION: SPEL 0x00469400
CHudString::CHudString(const std::string& name, int length, CHudFont* font, int alignment)
    : CHudComposite(name), m_font(font), m_alignment(alignment), m_size(1.0f), m_length(length)
{
    if (m_length <= 0)
        HUD_THROW(34, "Empty string " + name);
}

// FUNCTION: SPEL 0x00469860
const std::string& CHudString::GetText() const
{
    return m_text;
}

// FUNCTION: SPEL 0x00469870
CHudFont* CHudString::GetFont() const
{
    return m_font;
}

// FUNCTION: SPEL 0x00469880
int CHudString::GetAlignment() const
{
    return m_alignment;
}

// FUNCTION: SPEL 0x004698b0
CHudList<CHudElement*>& CHudString::GetCharacters()
{
    return m_characters;
}

// One element per character, named after the text and its place.
// FUNCTION: SPEL 0x004696e0
void CHudString::CreateCharacters(CHudManager* manager)
{
    for (int i = 0; i < m_length; i++)
    {
        std::string name = m_name + IntToString(i);
        CHudElement* character = manager->AddElement(this, name);
        character->SetVisible(true);
        m_characters.Add(character);
    }
}

// FUNCTION: SPEL 0x00469800
void CHudString::Draw(const HudTransform& parent)
{
    if (IsVisible())
    {
        int count = m_characters.GetCount();
        for (int i = 0; i < count; i++)
            m_characters[i]->SetColor(GetColor());
        CHudComposite::Draw(parent);
    }
}

// FUNCTION: SPEL 0x00469890
void CHudString::SetAlignment(int alignment)
{
    if (m_alignment != alignment)
    {
        m_alignment = alignment;
        Layout();
    }
}

// FUNCTION: SPEL 0x004698c0
void CHudString::Refresh()
{
    Layout();
}

// FUNCTION: SPEL 0x004698d0
void CHudString::SetWidth(float width)
{
    m_size = width * 2.0f / m_length;
}

// Unlike CHudComposite, the text width is relative to the screen.
// FUNCTION: SPEL 0x004698f0
void CHudString::SetTransform(const HudTransform& parent)
{
    m_transform.m_width = m_width * parent.m_screenWidth;
    m_transform.m_screenWidth = parent.m_screenWidth;
    m_transform.m_height = m_height * parent.m_height;
    m_transform.m_position.x = GetPosition().x * parent.m_width + parent.m_position.x;
    m_transform.m_position.y = GetPosition().y * parent.m_height + parent.m_position.y;
    m_transform.m_position.z = GetPosition().z + parent.m_position.z;
    m_transform.m_scale = parent.m_scale * GetScale();
    m_transform.m_rotation = parent.m_rotation + GetRotation();
}

// FUNCTION: SPEL 0x004699d0
void CHudString::SetScale(const Vector3& scale)
{
    CHudComposite::SetWidth(scale.x);
    CHudComposite::SetScale(scale);
}

// SYNTHETIC: SPEL 0x004699f0
// $CRT_CPP_Initializer

// TEMPLATE: SPEL 0x00469a20
// ??1?$CHudList@PAVCHudElement@@@@QAE@XZ
