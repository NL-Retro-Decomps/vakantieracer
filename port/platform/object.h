// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2027 The vakantieracer contributors
// Additional attribution term under GPL section 7(b): see NOTICE.md
#ifndef PORT_OBJECT_H
#define PORT_OBJECT_H

#include <windows.h>

// A number of DirectX. On Windows SDL brings its own copy of some of them, with the same name and value.
#ifdef _WIN32
#define PORT_GUID extern const __attribute__((selectany)) GUID
#else
#define PORT_GUID const GUID
#endif

// An object of DirectX: it counts its users, and goes away with the last one.
template <class Interface>
class Object : public Interface
{
public:
    HRESULT QueryInterface(const GUID&, void** object) override
    {
        *object = NULL;
        return E_NOINTERFACE;
    }
    DWORD AddRef() override { return ++m_users; }
    DWORD Release() override
    {
        DWORD users = --m_users;
        if (!users)
            delete this;
        return users;
    }

protected:
    virtual ~Object() {}

private:
    DWORD m_users = 1;
};

// Another interface of an object, with the same users.
template <class Interface>
class SideOf : public Interface
{
public:
    explicit SideOf(IUnknown* owner) : m_owner(owner) {}
    HRESULT QueryInterface(const GUID& id, void** object) override { return m_owner->QueryInterface(id, object); }
    DWORD AddRef() override { return m_owner->AddRef(); }
    DWORD Release() override { return m_owner->Release(); }

private:
    IUnknown* m_owner;
};

#endif
