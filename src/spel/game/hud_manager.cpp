// The manager of the head-up display's overlay strings. Original file: RED\Game\prog\Hud_Manager.cpp.
// The names of the functions are ours.
//
// An exception gets the path and the line of the original source, so they are written out here.
#include "hud_manager.h"
#include "../engine/d3dutils.h"
#include "../engine/math3d.h"
#include "hud_propstring.h"
#include "hud_utils.h"

#include <string.h>

#define SOURCE "D:\\Work\\RED\\Game\\prog\\Hud_Manager.cpp"

// Init reads these from memory, so they are variables, not numbers in the code: VC6 folds a product of two
// numbers, so PI * 0.5 is the only one it computes at run time. The names are likely: a size of 4:3.
// GLOBAL: SPEL 0x004e0ba8
extern const float g_hudHeight = 0.75f;

// GLOBAL: SPEL 0x004e0bac
extern const float g_hudWidth = 1.0f;

// FUNCTION: SPEL 0x00466340
CHudManager::CHudManager() : m_root(NULL), m_isColored(false), m_isAlphaBlendOn(true)
{
    m_isTextureFilterOn = true;
}

// The manager owns the root and the fonts; the strings belong to the composites.
// FUNCTION: SPEL 0x004663f0
CHudManager::~CHudManager()
{
    delete m_root;
    m_root = NULL;

    int count = m_fonts.GetCount();
    for (int i = 0; i < count; i++) {
        delete m_fonts[i];
        m_fonts[i] = NULL;
    }
}

// FUNCTION: SPEL 0x00466530
void CHudManager::Init()
{
    m_transform.m_position = Vector3(0.0f, 0.0f, 0.0f);
    m_transform.m_scale = Vector3(1.0f, 1.0f, 1.0f);
    m_transform.m_rotation = Vector3(0.0f, 0.0f, 0.0f);
    m_transform.m_width = g_hudWidth;
    m_transform.m_screenWidth = g_hudWidth;
    m_transform.m_height = g_hudHeight;

    m_root = new CHudComposite(std::string("Screen"));
    CheckPointer(m_root, std::string("Unable to create overlay top"), std::string(SOURCE), 80);

    m_projection = GetProjectionMatrix(0.99f, 10000.0f, PI * 0.5f);
}

// Creates an element with an animation and adds it to a composite.
// FUNCTION: SPEL 0x004667d0
CHudElement* CHudManager::AddElement(CHudComposite* parent, const std::string& animation, const std::string& name)
{
    CHudElement* element = AddElement(parent, name);
    element->SetAnimation(animation);
    return element;
}

// FUNCTION: SPEL 0x00466800
CHudElement* CHudManager::AddElement(CHudComposite* parent, const std::string& name)
{
    CHudElement* element = new CHudElement(name);
    if (element == NULL) {
        HUD_THROW(126, "Unable to create CHudElement " + name);
    }

    AddToComposite(parent, element);
    return element;
}

// FUNCTION: SPEL 0x00466a80
CHudComposite* CHudManager::AddComposite(CHudComposite* parent, const std::string& name)
{
    CHudComposite* composite = new CHudComposite(name);
    if (composite == NULL) {
        HUD_THROW(149, "Unable to create CHudComposite " + name);
    }

    AddToComposite(parent, composite);
    return composite;
}

// A name may be used only once in the whole overlay.
// FUNCTION: SPEL 0x00466d00
void CHudManager::AddToComposite(CHudComposite* composite, CHudObject* object)
{
    if (Find(object->GetName())) {
        HUD_THROW(172, "Component name already exists: " + object->GetName());
    }

    object->SetColor(composite->GetColor());
    composite->Add(object);
}

// FUNCTION: SPEL 0x00466f60
bool CHudManager::Contains(const std::string& name)
{
    CheckPointer(m_root, std::string("Invalid element m_Top in overlay"), std::string(SOURCE), 191);
    if (m_root->Find(name)) {
        return true;
    }
    return false;
}

// FUNCTION: SPEL 0x004670d0
const CHudObject* CHudManager::Find(const std::string& name) const
{
    CheckPointer(m_root, std::string("Invalid element m_Top in overlay"), std::string(SOURCE), 212);
    return m_root->Find(name);
}

// FUNCTION: SPEL 0x00467240
CHudObject* CHudManager::Find(const std::string& name)
{
    CheckPointer(m_root, std::string("Invalid element m_Top in overlay"), std::string(SOURCE), 234);
    return m_root->Find(name);
}

// FUNCTION: SPEL 0x004673b0
const CHudElement* CHudManager::FindElement(const std::string& name) const
{
    const CHudObject* object = Find(name);
    if (object == NULL) {
        return NULL;
    }
    return object->AsElement();
}

// FUNCTION: SPEL 0x004673d0
CHudElement* CHudManager::FindElement(const std::string& name)
{
    CHudObject* object = Find(name);
    if (object == NULL) {
        return NULL;
    }
    return object->AsElement();
}

// FUNCTION: SPEL 0x004673f0
const CHudComposite* CHudManager::FindComposite(const std::string& name) const
{
    const CHudObject* object = Find(name);
    if (object == NULL) {
        return NULL;
    }
    return object->AsComposite();
}

// FUNCTION: SPEL 0x00467410
CHudComposite* CHudManager::FindComposite(const std::string& name)
{
    CHudObject* object = Find(name);
    if (object == NULL) {
        return NULL;
    }
    return object->AsComposite();
}

// Draws the overlay. An error stops the game.
// FUNCTION: SPEL 0x00467430
void CHudManager::Draw()
{
    D3DMATRIX view;
    D3DMATRIX projection;
    int unk3;
    int unk4;
    try {
        BeginDraw(&view, &projection, &unk3, &unk4);
        CheckPointer(m_root, std::string("Uninitialized overlay"), std::string(SOURCE), 355);
        m_root->DrawObject(m_transform);
        EndDraw(&view, &projection, &unk3, &unk4);
    } catch (CHudException& exception) {
        FatalError(exception.GetText().c_str());
    } catch (...) {
        FatalError("Unknown error");
    }
}

// FUNCTION: SPEL 0x004675e0
CHudFont* CHudManager::FindFont(const std::string& name)
{
    int count = m_fonts.GetCount();
    for (int i = 0; i < count; i++) {
        CheckPointer(m_fonts[i], "Invalid font while looking for " + name, std::string(SOURCE), 385);
        if (m_fonts[i]->m_name == name) {
            return m_fonts[i];
        }
    }
    return NULL;
}

// FUNCTION: SPEL 0x004677b0
CHudFont* CHudManager::AddFont(const std::string& name)
{
    if (FindFont(name)) {
        HUD_THROW(408, "Trying to add font with duplicate name " + name);
    }

    CHudFont* font = new CHudFont(name);
    CheckPointer(font, "Unable to create new font " + name, std::string(SOURCE), 412);
    m_fonts.Insert(font);
    return font;
}

// SYNTHETIC: SPEL 0x004687a0
// $CRT_CPP_Initializer

// Creates an overlay string of a type (0 fixed, 1 proportional) and adds it to a composite.
// FUNCTION: SPEL 0x00467ad0
CHudString* CHudManager::AddString(CHudComposite* composite, const std::string& name, int length,
                                   CHudFont* font, int type)
{
    if (FindString(name)) {
        HUD_THROW(437, "Trying to add string with duplicate name " + name);
    }

    CHudString* string;
    switch (type) {
    case 0:
        string = new CHudFixedString(name, length, font, 2);
        break;
    case 1:
        string = new CHudPropString(name, length, font, 0);
        break;
    default:
        HUD_THROW(451, "Unknown string type for " + name);
    }

    if (string == NULL) {
        HUD_THROW(456, "Unable to create new overlay string " + name);
    }

    AddToComposite(composite, string);
    string->CreateCharacters(this);
    m_strings.Add(string);
    return string;
}

// FUNCTION: SPEL 0x00468180
void CHudManager::SetTextureFilter(bool isOn)
{
    m_isTextureFilterOn = isOn;
}

// FUNCTION: SPEL 0x00468190
void CHudManager::SetColored(bool isColored)
{
    m_isColored = isColored;
    SetHudColored(isColored);
}

// FUNCTION: SPEL 0x004681b0
void CHudManager::SetAlphaBlend(bool isOn)
{
    m_isAlphaBlendOn = isOn;
}

// The case of the letters does not count.
// FUNCTION: SPEL 0x004681c0
CHudString* CHudManager::FindString(const std::string& name)
{
    int count = m_strings.Count();
    for (int i = 0; i < count; i++) {
        CheckPointer(m_strings[i], "Invalid string while looking for " + name, std::string(SOURCE), 522);
        if (_strcmpi(m_strings[i]->GetName().c_str(), name.c_str()) == 0) {
            return m_strings[i];
        }
    }
    return NULL;
}

// Sets the state of the device for the overlay, and returns the matrices it had.
// FUNCTION: SPEL 0x00468340
void CHudManager::BeginDraw(D3DMATRIX* view, D3DMATRIX* projection, int* unk3, int* unk4)
{
    DWORD filter;
    GetDevice()->GetRenderState(D3DRENDERSTATE_TEXTUREMAG, &filter);
    if (filter == D3DFILTER_LINEAR) {
        m_wasTextureFilterOn = true;
    } else {
        m_wasTextureFilterOn = false;
    }

    if (m_isTextureFilterOn) {
        g_d3dDevice.SetTextureFilter(1);
    } else {
        g_d3dDevice.SetTextureFilter(0);
    }

    if (m_isColored && m_isAlphaBlendOn) {
        GetDevice()->SetRenderState(D3DRENDERSTATE_ALPHABLENDENABLE, TRUE);
        GetDevice()->SetRenderState(D3DRENDERSTATE_SRCBLEND, D3DBLEND_SRCALPHA);
        GetDevice()->SetRenderState(D3DRENDERSTATE_DESTBLEND, D3DBLEND_INVSRCALPHA);
    }

    *view = g_d3dDevice.GetView();
    g_d3dDevice.SetView(g_identityMatrix);
    *projection = g_d3dDevice.GetProjection();
    g_d3dDevice.SetProjection(m_projection);
}

// Puts back what BeginDraw changed.
// FUNCTION: SPEL 0x00468590
void CHudManager::EndDraw(D3DMATRIX* view, D3DMATRIX* projection, int* unk3, int* unk4)
{
    g_d3dDevice.SetView(*view);
    g_d3dDevice.SetProjection(*projection);
    g_d3dDevice.SetZBuffer(1);
    if (m_isColored && m_isAlphaBlendOn) {
        GetDevice()->SetRenderState(D3DRENDERSTATE_ALPHABLENDENABLE, FALSE);
    }
    g_d3dDevice.SetTextureFilter(m_wasTextureFilterOn);
}

// FUNCTION: SPEL 0x00468780
void CHudManager::Print() const
{
    if (m_root)
        m_root->Print();
    else
        Log("Empty tree\n");
}

// These two constructors lie in other files (see below); they are here until those files are complete.

// It lies between Hud_Element.cpp and Hud_FixedString.cpp.
// FUNCTION: SPEL 0x0045fc90
CHudFixedString::CHudFixedString(const std::string& name, int length, CHudFont* font, int alignment)
    : CHudString(name, length, font, alignment)
{
}

// It lies between Hud_Manager.cpp and Hud_PropString.cpp.
// FUNCTION: SPEL 0x00468920
CHudPropString::CHudPropString(const std::string& name, int length, CHudFont* font, int alignment)
    : CHudString(name, length, font, alignment)
{
}

// It lies between CInputManager.cpp and CKeyboardDevice.cpp, so it is probably the code of a template that
// both use.
// TEMPLATE: SPEL 0x004687f0
// ??1?$CHudList@PAVCHudFont@@@@QAE@XZ

// TEMPLATE: SPEL 0x00468830
// ??1?$Container@PAVCHudString@@@@QAE@XZ

// TEMPLATE: SPEL 0x00468870
// ?GetCount@?$CHudList@PAVCHudFont@@@@UBEHXZ

// TEMPLATE: SPEL 0x00468890
// ?GetLast@?$CHudList@PAVCHudFont@@@@UBEPAPAVCHudFont@@XZ

// VTABLE: SPEL 0x004e0bb4
// class Container<CHudString *>

// VTABLE: SPEL 0x004e0bc4
// class CHudList<CHudFont *>

// TEMPLATE: SPEL 0x004b3b50
// ?Add@?$Container@PAVCHudString@@@@QAEAAPAVCHudString@@ABQAV2@@Z
