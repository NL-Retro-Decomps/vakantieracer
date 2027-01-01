// The texts of the HUD. The names are ours, after the source files Hud_String.cpp, Hud_FixedString.cpp
// and Hud_PropString.cpp.
#ifndef HUD_STRING_H
#define HUD_STRING_H

#include "hud_font.h"
#include "hud_object.h"

class CHudManager;

#pragma pack(push, 1)

// VTABLE: SPEL 0x004e09ec
class CHudString : public CHudComposite
{
public:
    CHudString(const std::string& name, int length, CHudFont* font, int alignment); // 0x00469400
    ~CHudString();

    virtual void Layout() = 0;
    virtual void SetAlignment(int alignment);            // 0x00469890
    virtual void CreateCharacters(CHudManager* manager); // 0x004696e0
    virtual void SetText(const std::string& text) = 0;
    virtual void Refresh();                              // 0x004698c0

    const std::string& GetText() const;        // 0x00469860
    CHudFont* GetFont() const;                 // 0x00469870
    int GetAlignment() const;                  // 0x00469880
    CHudList<CHudElement*>& GetCharacters();   // 0x004698b0

    void Draw(const HudTransform& parent);         // 0x00469800
    void SetScale(const Vector3& scale);           // 0x004699d0
    void SetTransform(const HudTransform& parent); // 0x004698f0
    void SetWidth(float width);                    // 0x004698d0

protected:
    // A second CHudList type: its vtable (0x004e09dc) is not the one of CHudList<CHudObject *>, but has the
    // same functions. That the items are CHudElement is SPECULATIVE.
    CHudList<CHudElement*> m_characters;
    CHudFont* m_font;
    int m_alignment; // 0 left, 1 centre, 2 right
    float m_size;    // of one character
    int m_length;
    std::string m_text;
};

// SYNTHETIC: SPEL 0x004607b0
// ??_ECHudString@@UAEPAXI@Z

// VTABLE: SPEL 0x004e0990
class CHudFixedString : public CHudString
{
public:
    CHudFixedString(const std::string& name, int length, CHudFont* font, int alignment); // 0x0045fc90

    void Layout();
    void SetText(const std::string& text);
};

#pragma pack(pop)

#endif
