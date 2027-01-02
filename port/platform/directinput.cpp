// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2027 The vakantieracer contributors
// Additional attribution term under GPL section 7(b): see NOTICE.md
// DirectInput: the keyboard, one joystick, and a mouse that nobody touches: the race doesn't need one.
#include <dinput.h>

#include "controller.h"
#include "object.h"
#include "port.h"

const GUID IID_IDirectInputDevice2A = {0x5944e682, 0xc92e, 0x11cf, {0xbf, 0xc7, 0x44, 0x45, 0x53, 0x54, 0x00, 0x00}};
const DIDATAFORMAT c_dfDIJoystick = {sizeof(DIJOYSTATE)};
const DIDATAFORMAT c_dfDIKeyboard = {256};
const DIDATAFORMAT c_dfDIMouse = {sizeof(DIMOUSESTATE)};

struct KnownDevice
{
    GUID m_guid;
    DWORD m_type;
    DWORD m_axes;
    DWORD m_buttons;
    const char* m_name;
};

// The numbers are those of Windows for the keyboard and the mouse.
static const KnownDevice g_devices[] = {
    {{0x6f1d2b61, 0xd5a0, 0x11cf, {0xbf, 0xc7, 0x44, 0x45, 0x53, 0x54, 0x00, 0x00}}, DIDEVTYPE_KEYBOARD, 0, 128,
     "Keyboard"},
    {{0x6f1d2b60, 0xd5a0, 0x11cf, {0xbf, 0xc7, 0x44, 0x45, 0x53, 0x54, 0x00, 0x00}}, DIDEVTYPE_MOUSE, 3, 3, "Mouse"},
    // The number is ours. The game uses only the first joystick, and controller.cpp chooses which one that is.
    {{0x7d1e5c20, 0x3b0a, 0x4c55, {0x9e, 0x51, 0x56, 0x52, 0x4a, 0x4f, 0x59, 0x30}}, DIDEVTYPE_JOYSTICK, 2, 4,
     "Joystick"},
};

class InputDevice : public Object<IDirectInputDevice2>
{
public:
    explicit InputDevice(const KnownDevice& device)
        : m_device(device), m_isPad(GetPrivateProfileIntA("INPUT", "DEVICE", 1, "game.ini") == 2)
    {
    }
    HRESULT QueryInterface(const GUID& id, void** object) override
    {
        if (id != IID_IDirectInputDevice2A)
            return Object::QueryInterface(id, object);
        *object = static_cast<IDirectInputDevice2*>(this);
        AddRef();
        return DI_OK;
    }
    HRESULT Acquire() override { return DI_OK; }
    HRESULT GetCapabilities(DIDEVCAPS* caps) override
    {
        *caps = {};
        caps->dwSize = sizeof(*caps);
        caps->dwDevType = m_device.m_type;
        // With a gamepad the game steers as with the keys, step by step; with the others as far as the stick is.
        if (m_device.m_type == DIDEVTYPE_JOYSTICK && m_isPad)
            caps->dwDevType |= DIDEVTYPEJOYSTICK_GAMEPAD << 8;
        caps->dwAxes = m_device.m_axes;
        caps->dwButtons = m_device.m_buttons;
        return DI_OK;
    }
    HRESULT GetDeviceState(DWORD size, LPVOID state) override
    {
        memset(state, 0, size);
        if (m_device.m_type == DIDEVTYPE_KEYBOARD && size == 256)
            PortGetKeys((unsigned char*) state);
        if (m_device.m_type == DIDEVTYPE_JOYSTICK && size == sizeof(DIJOYSTATE))
            GetStick(*(DIJOYSTATE*) state);
        return DI_OK;
    }
    HRESULT GetProperty(const GUID&, DIPROPHEADER* value) override
    {
        // The game asks only for the range of an axis.
        if (m_device.m_type != DIDEVTYPE_JOYSTICK || value->dwSize != sizeof(DIPROPRANGE))
            return E_NOTIMPL;
        ((DIPROPRANGE*) value)->lMin = 0;
        ((DIPROPRANGE*) value)->lMax = 2 * STICK_END;
        return DI_OK;
    }
    HRESULT Poll() override { return DI_OK; }
    HRESULT SetCooperativeLevel(HWND, DWORD) override { return DI_OK; }
    HRESULT SetDataFormat(const DIDATAFORMAT*) override { return DI_OK; }
    HRESULT SetProperty(const GUID&, const DIPROPHEADER*) override { return DI_OK; }
    HRESULT Unacquire() override { return DI_OK; }

private:
    void GetStick(DIJOYSTATE& state)
    {
        StickState stick = PortReadStick(m_isPad);
        state.lX = stick.m_x + STICK_END;
        state.lY = stick.m_y + STICK_END;
        for (int i = 0; i < 4; i++)
            state.rgbButtons[i] = stick.m_buttons[i] ? 0x80 : 0;
    }

    const KnownDevice& m_device;
    bool m_isPad;
};

class DirectInput : public Object<IDirectInput>
{
public:
    HRESULT CreateDevice(const GUID& guid, IDirectInputDevice** device, IUnknown*) override
    {
        for (const KnownDevice& known : g_devices)
        {
            if (known.m_guid == guid)
            {
                *device = new InputDevice(known);
                return DI_OK;
            }
        }
        return E_FAIL;
    }
    HRESULT EnumDevices(DWORD type, LPDIENUMDEVICESCALLBACK callback, LPVOID context, DWORD) override
    {
        for (const KnownDevice& known : g_devices)
        {
            if (known.m_type != type)
                continue;
            DIDEVICEINSTANCE instance = {};
            instance.dwSize = sizeof(instance);
            instance.guidInstance = instance.guidProduct = known.m_guid;
            instance.dwDevType = known.m_type;
            strcpy(instance.tszInstanceName, known.m_name);
            strcpy(instance.tszProductName, known.m_name);
            if (callback(&instance, context) == DIENUM_STOP)
                break;
        }
        return DI_OK;
    }
};

HRESULT DirectInputCreate(HINSTANCE, DWORD, IDirectInput** directInput, IUnknown*)
{
    *directInput = new DirectInput;
    return DI_OK;
}
