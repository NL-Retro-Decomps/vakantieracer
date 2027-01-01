// Fills the HUD with what an INI file says. Original file: RED\Game\prog\Hud_IniFiller.cpp.
#include "hud_inifiller.h"

#include "../dxdraw/inifile.h"
#include "../dxdraw/initlib.h"
#include "../engine/animsys.h"
#include "../engine/math3d.h"
#include "../engine/mesh.h"
#include "../engine/object3d.h"
#include "../engine/texture.h"
#include "settings.h"
#include "hud_utils.h"

#define SOURCE "D:\\Work\\RED\\Game\\prog\\Hud_IniFiller.cpp"

// The original has a text "" in these places. They get names because reccmp cannot compare an empty text.
// GLOBAL: SPEL 0x00563988
static char s_noVisible[] = "";
// GLOBAL: SPEL 0x0056398c
static char s_noAlignment[] = "";
// GLOBAL: SPEL 0x00563990
static char s_noWidth[] = "";
// GLOBAL: SPEL 0x00563994
static char s_defaultAlignment[] = "";

// What the INI file can have.
// GLOBAL: SPEL 0x004e0a38
static const char* const SEPARATOR = ";";
// GLOBAL: SPEL 0x004e0a48
static const char* const SECTION_COMPOSITES = "Composites";
// GLOBAL: SPEL 0x004e0a4c
static const char* const SECTION_ELEMENTS = "Elements";
// GLOBAL: SPEL 0x004e0a50
static const char* const SECTION_FONTS = "Fonts";
// GLOBAL: SPEL 0x004e0a54
static const char* const SECTION_STRINGS = "Strings";
// GLOBAL: SPEL 0x004e0a58
static const char* const KEY_PARENT = "Parent";
// GLOBAL: SPEL 0x004e0a5c
static const char* const KEY_ANIMATION = "Anim";
// GLOBAL: SPEL 0x004e0a60
static const char* const KEY_POSITION = "Position";
// GLOBAL: SPEL 0x004e0a64
static const char* const KEY_SCALE = "Scale";
// GLOBAL: SPEL 0x004e0a68
static const char* const KEY_ROTATION = "Rotation";
// GLOBAL: SPEL 0x004e0a6c
static const char* const KEY_WIDTH = "Width";
// GLOBAL: SPEL 0x004e0a70
static const char* const KEY_HEIGHT = "Height";
// GLOBAL: SPEL 0x004e0a74
static const char* const KEY_VISIBLE = "Visible";
// GLOBAL: SPEL 0x004e0a78
static const char* const KEY_COLOR = "RGBA";
// GLOBAL: SPEL 0x004e0a7c
static const char* const KEY_COUNT = "Count";
// GLOBAL: SPEL 0x004e0a80
static const float DEGREES = 360.0f;
// GLOBAL: SPEL 0x004e0a84
static const float ANGLES = 4096.0f;
// GLOBAL: SPEL 0x004e0a88
static const char* const KEY_DISTANCE = "DISTANCE";
// GLOBAL: SPEL 0x004e0a8c
static const char* const KEY_LENGTH = "Length";
// GLOBAL: SPEL 0x004e0a90
static const char* const KEY_FONT = "Font";
// GLOBAL: SPEL 0x004e0a94
static const char* const KEY_TEXT = "Text";
// GLOBAL: SPEL 0x004e0a98
static const char* const KEY_ALIGNMENT = "Alignment";
// GLOBAL: SPEL 0x004e0a9c
static const char* const KEY_TYPE = "Type";
// GLOBAL: SPEL 0x004e0aa0
static const char* const KEY_MAX_CHARACTER_WIDTH = "MaxCharWidth";
// GLOBAL: SPEL 0x004e0aa4
static const char* const ALIGNMENT_LEFT = "LEFT";
// GLOBAL: SPEL 0x004e0aa8
static const char* const ALIGNMENT_CENTER = "CENTER";
// GLOBAL: SPEL 0x004e0aac
static const char* const ALIGNMENT_RIGHT = "RIGHT";
// GLOBAL: SPEL 0x004e0ab0
static const char* const TYPE_FIXED = "Fixed";
// GLOBAL: SPEL 0x004e0ab4
static const char* const TYPE_PROPORTIONAL = "Proportional";

// GLOBAL: SPEL 0x004e0ab8
static const HudCharacterName g_characterNames[] = {
    {"A", 'A'},       {"B", 'B'},       {"C", 'C'},       {"D", 'D'},   {"E", 'E'},      {"F", 'F'},
    {"G", 'G'},       {"H", 'H'},       {"I", 'I'},       {"J", 'J'},   {"K", 'K'},      {"L", 'L'},
    {"M", 'M'},       {"N", 'N'},       {"O", 'O'},       {"P", 'P'},   {"Q", 'Q'},      {"R", 'R'},
    {"S", 'S'},       {"T", 'T'},       {"U", 'U'},       {"V", 'V'},   {"W", 'W'},      {"X", 'X'},
    {"Y", 'Y'},       {"Z", 'Z'},       {"0", '0'},       {"1", '1'},   {"2", '2'},      {"3", '3'},
    {"4", '4'},       {"5", '5'},       {"6", '6'},       {"7", '7'},   {"8", '8'},      {"9", '9'},
    {"SPACE", ' '},   {"DOT", '.'},     {"PLUS", '+'},    {"MINUS", '-'}, {"PRODUCT", '*'}, {"DIV", ':'},
    {"EQUALS", '='},  {"EXCLAMATION", '!'}, {"QUESTION", '?'},
};

// GLOBAL: SPEL 0x00503f3c
static int g_characterNameCount = sizeof(g_characterNames) / sizeof(g_characterNames[0]);

// GLOBAL: SPEL 0x00563984
static float g_anglesPerDegree = ANGLES / DEGREES;

static int GetStringType(const std::string& text);
static int GetTextAlignment(const std::string& text);
static int GetHorizontalAlignment(const std::string& text);
static int GetVerticalAlignment(const std::string& text);

// FUNCTION: SPEL 0x00461030
CHudIniFiller::CHudIniFiller(CHudManager* manager, const std::string& fileName)
    : CHudFiller(manager), m_fileName(fileName), m_screenWidth(640.0f), m_screenHeight(480.0f)
{
}

// FUNCTION: SPEL 0x00461190
void CHudIniFiller::Fill()
{
    set_ini_filename(m_fileName.c_str());
    try {
        FillComposites();
        FillElements();
        FillFonts();
        FillStrings();
    } catch (CHudException& exception) {
        FatalError(exception.GetText().c_str());
    } catch (...) {
        FatalError("Unknown error filling overlay (%s %d)", SOURCE, 182);
    }
}

// FUNCTION: SPEL 0x00461240
void CHudIniFiller::FillComposites()
{
    int count = read_ini_value_setting(SECTION_COMPOSITES, KEY_COUNT);
    for (int i = 0; i < count; i++)
    {
        std::string name = ReadIniString(SECTION_COMPOSITES, IntToString(i));
        if (!name.empty())
        {
            CHudComposite* parent = FindParent(name);
            CHudComposite* composite = m_manager->AddComposite(parent, name);
            FillCompositePosition(composite);
            FillObject(composite);
        }
        else
            HUD_THROW(207, "Overlay heading " + IntToString(i) + " not found");
    }
}

// FUNCTION: SPEL 0x004615c0
void CHudIniFiller::FillElements()
{
    int count = read_ini_value_setting(SECTION_ELEMENTS, KEY_COUNT);
    for (int i = 0; i < count; i++)
    {
        std::string name = ReadIniString(SECTION_ELEMENTS, IntToString(i));
        if (name.size() != 0)
        {
            CHudComposite* parent = FindParent(name);
            CHudElement* element = AddElement(name, parent);
            FillElementPosition(element);
            FillObject(element);
        }
        else
            HUD_THROW(238, "Overlay heading " + IntToString(i) + " not found");
    }
}

// FUNCTION: SPEL 0x00461940
CHudComposite* CHudIniFiller::FindParent(const std::string& name)
{
    std::string parentName = ReadIniString(name, KEY_PARENT);
    if (parentName.empty())
        HUD_THROW(263, std::string("No parent in ini-file for component ") + name);
    CHudComposite* parent = m_manager->FindComposite(parentName);
    CheckPointer(parent, "Parent composite " + parentName + " not found in overlay", SOURCE, 266);
    return parent;
}

// FUNCTION: SPEL 0x00461d00
void CHudIniFiller::FillObject(CHudObject* object)
{
    FillScale(object);
    FillRotation(object);
    FillVisible(object);
    FillColor(object);
}

// FUNCTION: SPEL 0x00461d30
void CHudIniFiller::FillVisible(CHudObject* object)
{
    std::string text(ReadIniString(object->GetName(), KEY_VISIBLE));
    if (!_stricmp(text.c_str(), "true"))
        object->SetVisible(true);
    else if (!_stricmp(text.c_str(), "false"))
        object->SetVisible(false);
    else if (text != s_noVisible)
    {
        HUD_THROW(312, "Invalid Visible value for " + object->GetName() + " (" + text + ")");
    }
}

// FUNCTION: SPEL 0x00462090
CHudElement* CHudIniFiller::AddElement(const std::string& name, CHudComposite* parent)
{
    std::string animation = ReadIniString(name, KEY_ANIMATION);
    if (animation.size() > 0)
        return m_manager->AddElement(parent, animation, name);
    return m_manager->AddElement(parent, name);
}

// Positions are pixels of a screen of 640 by 480; the engine wants them in its own units.
// FUNCTION: SPEL 0x004621a0
void CHudIniFiller::FillElementPosition(CHudElement* element)
{
    Vector3 position(0.0f, 0.0f, 0.0f);
    if (!ReadVector(element->GetName(), KEY_POSITION, &position))
        return;
    float angle = PI * 0.5f;
    float size = tan(angle * 0.5f) * 0.99f;
    float pixelWidth = size * 0.003125f;
    position.x = pixelWidth * position.x - 1.0f;
    float pixelHeight = size * 0.00416666667f;
    position.y = (1.0f - pixelHeight * position.y) * (1.33333333f / ((float)g_screenWidth / g_screenHeight));
    position.z = position.z * size * 0.003125f;
    element->SetPosition(position);
}

// FUNCTION: SPEL 0x00462330
void CHudIniFiller::FillCompositePosition(CHudComposite* composite)
{
    Vector3 position(0.0f, 0.0f, 0.0f);
    FillSize(composite);
    if (!ReadVector(composite->GetName(), KEY_POSITION, &position))
        return;

    int horizontal;
    int vertical;
    vertical = horizontal = 0; // as two initialisations, a declaration in a header can swap their registers
    std::string alignment = ReadIniString(composite->GetName(), KEY_ALIGNMENT);
    if (get_ini_arguments_online(alignment.c_str(), "&") == 2)
    {
        std::string horizontalName = GetIniArgument(0);
        horizontal = GetHorizontalAlignment(horizontalName);
        std::string verticalName = GetIniArgument(1);
        vertical = GetVerticalAlignment(verticalName);
    }

    position.x = position.x / m_screenWidth * 2.0f - 1.0f;
    switch (horizontal)
    {
    case 0:
        position.x += composite->GetWidth();
        break;
    case 1:
        break;
    case 2:
        position.x -= composite->GetWidth();
        break;
    default:
        HUD_THROW(444, "Unreachable code reached");
    }

    position.y = 1.0f - position.y / m_screenHeight * 2.0f;
    switch (vertical)
    {
    case 0:
        position.y -= composite->GetHeight();
        break;
    case 1:
        break;
    case 2:
        position.y += composite->GetHeight();
        break;
    default:
        HUD_THROW(463, "Unreachable code reached");
    }

    position.z = position.z / m_screenWidth;
    composite->SetPosition(position);
}

// The same units as FillElementPosition; without a position the text is at the top left.
// FUNCTION: SPEL 0x00462980
void CHudIniFiller::FillStringPosition(CHudString* string)
{
    FillSize(string);
    float angle = PI * 0.5f;
    float aspect = (float)g_screenWidth / g_screenHeight;
    float size = tan(angle * 0.5f) * 0.99f;
    float pixelWidth = size * 0.003125f;
    float pixelHeight = size * 0.00416666667f;
    float ratio = 1.33333333f / aspect;
    Vector3 position(-1.0f, ratio, 0.0f);
    if (!ReadVector(string->GetName(), KEY_POSITION, &position))
        return;
    // The copies are a guess: without them the two products load position first.
    float scaleX = pixelWidth;
    float scaleY = pixelHeight;
    position.x = scaleX * position.x - 1.0f;
    position.y = (1.0f - scaleY * position.y) * ratio;
    position.z = position.z * size * 0.003125f;
    string->SetPosition(position);
}

// FUNCTION: SPEL 0x00462b40
void CHudIniFiller::FillScale(CHudObject* object)
{
    Vector3 scale(1.0f, 1.0f, 1.0f);
    ReadVector(object->GetName(), KEY_SCALE, &scale);
    object->SetScale(scale);
}

// FUNCTION: SPEL 0x00462c50
void CHudIniFiller::FillSize(CHudObject* object)
{
    CHudComposite* composite = object->AsComposite();
    if (composite)
    {
        std::string text = ReadIniString(object->GetName(), KEY_WIDTH);
        if (!text.empty())
        {
            float width = ReadIniFloat(object->GetName(), KEY_WIDTH);
            composite->SetWidth(width / m_screenWidth);
        }
        text = ReadIniString(object->GetName(), KEY_HEIGHT);
        if (!text.empty())
        {
            float height = ReadIniFloat(object->GetName(), KEY_HEIGHT);
            composite->SetHeight(height / m_screenHeight);
        }
    }
}

// FUNCTION: SPEL 0x00462f50
void CHudIniFiller::FillRotation(CHudObject* object)
{
    Vector3 rotation(0.0f, 0.0f, 0.0f);
    ReadVector(object->GetName(), KEY_ROTATION, &rotation);
    rotation = rotation * g_anglesPerDegree;
    object->SetRotation(rotation);
}

// Four numbers: red, green, blue and alpha. The count has a name of its own and the text is not made with
// "=": both decide whether the compiler copies the destructor of the text into the end of the function.
// FUNCTION: SPEL 0x004630a0
void CHudIniFiller::FillColor(CHudObject* object)
{
    std::string text(ReadIniString(object->GetName(), KEY_COLOR));
    if (text.empty())
        return;
    int count = get_ini_arguments_online(text.c_str(), SEPARATOR);
    if (count != 4)
        HUD_THROW(618, "Invalid number of arguments for RGBA " + object->GetName());

    int red = get_ini_argument_value(0);
    int green = get_ini_argument_value(1);
    int blue = get_ini_argument_value(2);
    int alpha = get_ini_argument_value(3);
    object->SetColor(RGBA_MAKE(red, green, blue, alpha));
    object->AsElement(); // the result is not used
}

// FUNCTION: SPEL 0x004633f0
bool CHudIniFiller::ReadVector(const std::string& section, const std::string& key, Vector3* vector)
{
    std::string text = ReadIniString(section, key);
    if (text.empty())
        return false;
    ReadXYZ(text, &vector->x, &vector->y, &vector->z);
    return true;
}

// FUNCTION: SPEL 0x004634e0
void CHudIniFiller::ReadXYZ(const std::string& text, float* x, float* y, float* z)
{
    int count = get_ini_arguments_online(text.c_str(), SEPARATOR);
    if (count > 3 || count < 2)
        HUD_THROW(683, "Invalid no of X;Y;Z arguments (" + IntToString(count) + " for line " + text);

    try
    {
        GetIniArgumentFloat(0, x);
        GetIniArgumentFloat(1, y);
        if (count == 3)
            GetIniArgumentFloat(2, z);
    }
    catch (char* error)
    {
        std::string errorText = error;
        std::string errorPrefix = "Incorrect X;Y;Z-values in ReadXYZ: ";
        HUD_THROW(697, errorPrefix + errorText);
    }
}

// FUNCTION: SPEL 0x00463940
void CHudIniFiller::FillFonts()
{
    int count = read_ini_value_setting(SECTION_FONTS, KEY_COUNT);
    for (int i = 0; i < count; i++)
    {
        std::string name = ReadIniString(SECTION_FONTS, IntToString(i));
        if (name.empty())
            HUD_THROW(719, "Overlay heading " + IntToString(i) + " not found");
        AddFont(name);
    }
}

// FUNCTION: SPEL 0x00463c80
void CHudIniFiller::AddFont(const std::string& name)
{
    CHudFont* font = m_manager->AddFont(name);
    font->SetDistance(ReadIniFloat(name, KEY_DISTANCE));
    for (int i = 0; i < g_characterNameCount; i++)
        AddNamedCharacter(font, g_characterNames[i]);
    AddCharacters(font);
    font->CopyCapitals();
}

// FUNCTION: SPEL 0x00463dc0
void CHudIniFiller::AddNamedCharacter(CHudFont* font, const HudCharacterName& name)
{
    std::string text = ReadIniString(font->GetName(), name.m_key);
    if (text.empty())
        return;
    AddCharacter(text, name.m_character, font);
}

// FUNCTION: SPEL 0x00463ee0
void CHudIniFiller::AddCharacters(CHudFont* font)
{
    std::string section = font->GetName() + "_ASCII";
    for (int i = 0; i < HUD_CHARACTER_COUNT; i++)
    {
        std::string text = ReadIniString(section, IntToString(i));
        if (!text.empty())
            AddCharacter(text, i, font);
    }
}

// FUNCTION: SPEL 0x00464010
void CHudIniFiller::AddCharacter(const std::string& text, char character, CHudFont* font)
{
    int count = get_ini_arguments_online(text.c_str(), SEPARATOR);
    if (count < 5)
    {
        std::string message = "Wrong number of arguments (" + IntToString(count) + ") in character ";
        message += character;
        message += "(" + IntToString((int)character) + ") in font " + font->GetName();
        HUD_THROW(816, message);
    }
    std::string texture = GetIniArgument(0) + ".PCX";
    float x = get_ini_argument_value(1);
    float y = get_ini_argument_value(2);
    float width = get_ini_argument_value(3);
    float height = get_ini_argument_value(4);
    int animation = CreateCharacter(x, y, width, height, texture);
    font->SetCharacter(character, animation, width);
}

// FUNCTION: SPEL 0x00464480
void CHudIniFiller::FillStrings()
{
    int count = read_ini_value_setting(SECTION_STRINGS, KEY_COUNT);
    for (int i = 0; i < count; i++)
    {
        std::string name = ReadIniString(SECTION_STRINGS, IntToString(i));
        if (name.empty())
            HUD_THROW(850, std::string("Overlay heading ") + IntToString(i) + " not found");
        AddString(name);
    }
}

// FUNCTION: SPEL 0x00464810
void CHudIniFiller::AddString(const std::string& name)
{
    CHudComposite* parent = FindParent(name);
    int length = read_ini_value_setting(name.c_str(), KEY_LENGTH);
    std::string typeName = ReadIniString(name, KEY_TYPE);
    int type = GetStringType(typeName);
    std::string fontName = ReadIniString(name, KEY_FONT);
    CHudFont* font = m_manager->FindFont(fontName);
    CheckPointer(font, "Unknown font " + std::string(fontName), SOURCE, 878);

    CHudString* string = m_manager->AddString(parent, name, length, font, type);
    FillStringPosition(string);
    FillObject(string);
    std::string alignment = ReadIniString(name, KEY_ALIGNMENT);
    if (alignment != s_noAlignment)
    {
        int value = GetTextAlignment(alignment);
        string->SetAlignment(value);
    }
    string->SetText(ReadIniString(name, KEY_TEXT));
    float width;
    if (ReadIniString(name, KEY_MAX_CHARACTER_WIDTH) != s_noWidth)
        width = ReadIniFloat(name, KEY_MAX_CHARACTER_WIDTH);
    else
        width = font->GetMaxWidth();
    string->SetWidth(length * width / m_screenWidth);
    string->Refresh();
}

// A rectangle with a part of a texture on it; x, y, width and height are pixels of the texture.
// FUNCTION: SPEL 0x00464de0
int CHudIniFiller::CreateCharacter(float x, float y, float width, float height, const std::string& textureName)
{
    int texture = g_animSystem.FindTexture(textureName.c_str());
    if (texture == -1)
        HUD_THROW(939, "Invalid texture name " + textureName + " in ini-file");
    Texture& data = g_textures[texture];
    if (data.m_width == 0 || data.m_height == 0)
        HUD_THROW(944, "Texture " + textureName + " width / height is 0");

    float halfWidth = width * 0.5f;
    D3DLVERTEX vertices[4];
    vertices[0].x = -halfWidth;
    float halfHeight = height * 0.5f;
    vertices[0].y = halfHeight;
    vertices[0].z = 0.0f;
    vertices[0].tu = x / data.m_width;
    vertices[0].tv = y / data.m_height;
    vertices[0].specular = 0;
    vertices[0].color = 0xffffffff;
    vertices[1].x = halfWidth;
    vertices[1].y = halfHeight;
    vertices[1].z = 0.0f;
    vertices[1].tu = (x + width) / data.m_width;
    vertices[1].tv = y / data.m_height;
    vertices[1].specular = 0;
    vertices[1].color = 0xffffffff;
    vertices[2].x = halfWidth;
    vertices[2].y = -halfHeight;
    vertices[2].z = 0.0f;
    vertices[2].tu = (x + width) / data.m_width;
    vertices[2].tv = (y + height) / data.m_height;
    vertices[2].specular = 0;
    vertices[2].color = 0xffffffff;
    vertices[3].x = -halfWidth;
    vertices[3].y = -halfHeight;
    vertices[3].z = 0.0f;
    vertices[3].tu = x / data.m_width;
    vertices[3].tv = (y + height) / data.m_height;
    vertices[3].specular = 0;
    vertices[3].color = 0xffffffff;
    WORD indices[6] = {0, 1, 2, 0, 2, 3};

    int mesh = CreateMesh(vertices, 4, indices, 6);
    int type = CreateMeshType(mesh, texture, DoNothing);
    if (g_alphaBlending)
        g_objectTypes[type].m_shadeMode = 1;
    g_objectTypes[type].m_isVisible = 1;
    return type;
}

// Nothing calls these two. Positions are read in pixels of a screen of this size.
// FUNCTION: SPEL 0x00465490
void CHudIniFiller::SetScreenWidth(float width)
{
    m_screenWidth = width;
}

// FUNCTION: SPEL 0x004654a0
void CHudIniFiller::SetScreenHeight(float height)
{
    m_screenHeight = height;
}

// FUNCTION: SPEL 0x004654b0
static int GetStringType(const std::string& text)
{
    if (!_stricmp(text.c_str(), TYPE_FIXED))
        return 0;
    if (!_stricmp(text.c_str(), TYPE_PROPORTIONAL))
        return 1;
    HUD_THROW(1061, "Unknown string type " + text);
}

// FUNCTION: SPEL 0x00465730
static int GetTextAlignment(const std::string& text)
{
    if (!_stricmp(text.c_str(), ALIGNMENT_LEFT) || text == s_defaultAlignment)
        return 0;
    if (!_stricmp(text.c_str(), ALIGNMENT_CENTER))
        return 1;
    if (!_stricmp(text.c_str(), ALIGNMENT_RIGHT))
        return 2;
    HUD_THROW(1089, "Undefined alignment : " + text);
}

// FUNCTION: SPEL 0x00465a00
static int GetHorizontalAlignment(const std::string& text)
{
    if (!_stricmp(text.c_str(), "LEFT"))
        return 0;
    if (!_stricmp(text.c_str(), "CENTER"))
        return 1;
    if (!_stricmp(text.c_str(), "RIGHT"))
        return 2;
    HUD_THROW(1113, "Wrong horizontal alignment " + text);
}

// FUNCTION: SPEL 0x00465cb0
static int GetVerticalAlignment(const std::string& text)
{
    if (!_stricmp(text.c_str(), "TOP"))
        return 0;
    if (!_stricmp(text.c_str(), "CENTER"))
        return 1;
    if (!_stricmp(text.c_str(), "BOTTOM"))
        return 2;
    HUD_THROW(1134, "Wrong vertical alignment " + text);
}
