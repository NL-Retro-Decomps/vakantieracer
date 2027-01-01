// The parts of the HUD: a tree of composites with elements in them. The names are ours. The program
// calls the two kinds Composite and Element in its messages.
#ifndef HUD_OBJECT_H
#define HUD_OBJECT_H

#include <string>
#include <vector>

#include "../engine/vector.h"

class CHudComposite;
class CHudElement;

// The sizes of these classes are odd, so they are packed.
#pragma pack(push, 1)

// Where the parent of an object is.
struct HudTransform
{
    Vector3 m_position;
    float m_screenWidth;
    float m_width;
    float m_height;
    Vector3 m_scale;
    Vector3 m_rotation;
};

struct HudColor
{
    HudColor(int value) : m_value(value) {}

    int m_value;
};

// A list that makes its vector itself.
// VTABLE: SPEL 0x004e0930
// class CHudList<CHudObject *>
template <class T>
class CHudList
{
public:
    CHudList() { m_items = new std::vector<T>; }
    ~CHudList()
    {
        // Without this test VC6 swaps esi and edi in CHudString::~CHudString.
        if (m_items)
            delete m_items;
        m_items = 0;
    }

    virtual int GetCount() const { return m_items->size(); }
    virtual void Clear() { m_items->clear(); }
    virtual T* GetLast() const { return &(*m_items)[GetCount() - 1]; }
    virtual T* GetFirst() const { return m_items->begin(); }

    void Add(T item) { m_items->push_back(item); }
    T& Insert(const T& item)
    {
        m_items->push_back(item);
        return m_items->back();
    }
    T& operator[](int index) const { return (*m_items)[index]; }

private:
    std::vector<T>* m_items;
};

// VTABLE: SPEL 0x004e08cc
class CHudObject
{
public:
    CHudObject(const std::string& name, bool isVisible); // 0x0045e1d0

    virtual void Draw(const HudTransform& parent) = 0;
    virtual ~CHudObject() {}
    virtual CHudObject* Find(const std::string& name);             // 0x0045e460
    virtual const CHudObject* Find(const std::string& name) const; // 0x0045e420
    virtual CHudElement* AsElement();                              // 0x0045e4b0
    virtual const CHudElement* AsElement() const;                  // 0x0045e4c0
    virtual CHudComposite* AsComposite();                          // 0x0045e4d0
    virtual const CHudComposite* AsComposite() const;              // 0x0045e4e0
    virtual void SetScale(const Vector3& scale);                   // 0x0045e3c0
    virtual void SetColor(const HudColor& color);                  // 0x0045e510
    virtual void Print() const = 0;

    bool IsVisible() const;                             // 0x0045e350
    const std::string& GetName() const;                 // 0x0045e360
    const Vector3& GetPosition() const;                 // 0x0045e370
    const Vector3& GetScale() const;                    // 0x0045e380
    const Vector3& GetRotation() const;                 // 0x0045e390
    void SetPosition(const Vector3& position);          // 0x0045e3a0
    void SetRotation(const Vector3& rotation);          // 0x0045e3e0
    void SetVisible(bool isVisible);                    // 0x0045e400
    void SetOnDraw(void (*onDraw)(CHudObject* object)); // 0x0045e410
    void DrawObject(const HudTransform& parent);        // 0x0045e4f0
    const HudColor& GetColor() const;                   // 0x0045e530

protected:
    Vector3 m_position;
    Vector3 m_scale;
    Vector3 m_rotation;
    HudColor m_color;
    bool m_isVisible;
    void (*m_onDraw)(CHudObject* object);
    std::string m_name;
};

// SYNTHETIC: SPEL 0x0045fbe0
// ??_GCHudObject@@UAEPAXI@Z

// SYNTHETIC: SPEL 0x0045fc00
// ??1CHudObject@@UAE@XZ

// VTABLE: SPEL 0x004e08f8
class CHudComposite : public CHudObject
{
public:
    CHudComposite(const std::string& name); // 0x0045e580
    ~CHudComposite();                       // 0x0045e610

    void Draw(const HudTransform& parent);
    CHudObject* Find(const std::string& name);
    const CHudObject* Find(const std::string& name) const;
    CHudComposite* AsComposite();
    const CHudComposite* AsComposite() const;
    void SetColor(const HudColor& color);
    void Print() const;
    virtual void SetTransform(const HudTransform& parent);
    virtual void SetWidth(float width);
    virtual void SetHeight(float height);

    void Add(CHudObject* object);
    float GetWidth() const;
    float GetHeight() const;

protected:
    HudTransform m_transform;
    CHudList<CHudObject*> m_children;
    float m_width;
    float m_height;
};

// SYNTHETIC: SPEL 0x0045edf0
// ??_ECHudComposite@@UAEPAXI@Z

// One object of the engine.
// VTABLE: SPEL 0x004e0948
class CHudElement : public CHudObject
{
public:
    CHudElement(const std::string& name); // 0x0045f180

    void Draw(const HudTransform& parent);
    CHudElement* AsElement();
    const CHudElement* AsElement() const;
    void SetScale(const Vector3& scale);
    void SetColor(const HudColor& color);
    void Print() const;

    void SetObject(int object);
    void SetAnimation(const std::string& name);
    void SetAnimation(int animation);

protected:
    friend class COverlayWaitScreen;

    int m_object; // -1 without one
};

#pragma pack(pop)

void SetHudColored(bool isColored); // 0x0045e540
extern bool g_isHudColored;

#endif
