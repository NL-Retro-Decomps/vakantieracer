// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2027 The vakantieracer contributors
// Additional attribution term under GPL section 7(b): see NOTICE.md
#ifndef PORT_DINPUT_H
#define PORT_DINPUT_H

// The part of DirectInput 5 that the game uses, like ddraw.h.

#include <windows.h>

#define DI_OK 0
#define DIERR_INPUTLOST ((HRESULT) 0x8007001eu)

#define DIDEVTYPE_MOUSE 2
#define DIDEVTYPE_KEYBOARD 3
#define DIDEVTYPE_JOYSTICK 4
#define DIDEVTYPEJOYSTICK_GAMEPAD 4
#define DIEDFL_ATTACHEDONLY 0x1
#define DIENUM_STOP 0
#define DIENUM_CONTINUE 1
#define DIPH_DEVICE 0
#define DIPH_BYOFFSET 1
#define DIPROPAXISMODE_REL 1
#define DISCL_NONEXCLUSIVE 0x2
#define DISCL_FOREGROUND 0x4
#define GET_DIDEVICE_TYPE(type) ((BYTE) (type))
#define GET_DIDEVICE_SUBTYPE(type) ((BYTE) ((type) >> 8))

struct DIDEVCAPS
{
    DWORD dwSize;
    DWORD dwFlags;
    DWORD dwDevType;
    DWORD dwAxes;
    DWORD dwButtons;
    DWORD dwPOVs;
    DWORD dwFFSamplePeriod;
    DWORD dwFFMinTimeResolution;
    DWORD dwFirmwareRevision;
    DWORD dwHardwareRevision;
    DWORD dwFFDriverVersion;
};

struct DIDEVICEINSTANCE
{
    DWORD dwSize;
    GUID guidInstance;
    GUID guidProduct;
    DWORD dwDevType;
    char tszInstanceName[260];
    char tszProductName[260];
    GUID guidFFDriver;
    WORD wUsagePage;
    WORD wUsage;
};

struct DIJOYSTATE
{
    LONG lX;
    LONG lY;
    LONG lZ;
    LONG lRx;
    LONG lRy;
    LONG lRz;
    LONG rglSlider[2];
    DWORD rgdwPOV[4];
    BYTE rgbButtons[32];
};
#define DIJOFS_X offsetof(DIJOYSTATE, lX)
#define DIJOFS_Y offsetof(DIJOYSTATE, lY)

struct DIMOUSESTATE
{
    LONG lX;
    LONG lY;
    LONG lZ;
    BYTE rgbButtons[4];
};

struct DIPROPHEADER
{
    DWORD dwSize;
    DWORD dwHeaderSize;
    DWORD dwObj;
    DWORD dwHow;
};

struct DIPROPDWORD
{
    DIPROPHEADER diph;
    DWORD dwData;
};

struct DIPROPRANGE
{
    DIPROPHEADER diph;
    LONG lMin;
    LONG lMax;
};

// The properties have numbers for names.
#define DIPROP_AXISMODE (*(const GUID*) 2)
#define DIPROP_RANGE (*(const GUID*) 4)

// What kind of state a device gives.
struct DIDATAFORMAT
{
    DWORD dwDataSize;
};
extern const DIDATAFORMAT c_dfDIJoystick;
extern const DIDATAFORMAT c_dfDIKeyboard;
extern const DIDATAFORMAT c_dfDIMouse;

struct IDirectInputDevice : IUnknown
{
    virtual HRESULT Acquire() = 0;
    virtual HRESULT GetCapabilities(DIDEVCAPS* caps) = 0;
    virtual HRESULT GetDeviceState(DWORD size, LPVOID state) = 0;
    virtual HRESULT GetProperty(const GUID& property, DIPROPHEADER* value) = 0;
    virtual HRESULT SetCooperativeLevel(HWND window, DWORD flags) = 0;
    virtual HRESULT SetDataFormat(const DIDATAFORMAT* format) = 0;
    virtual HRESULT SetProperty(const GUID& property, const DIPROPHEADER* value) = 0;
    virtual HRESULT Unacquire() = 0;
};
typedef IDirectInputDevice* LPDIRECTINPUTDEVICE;

struct IDirectInputDevice2 : IDirectInputDevice
{
    virtual HRESULT Poll() = 0;
};
typedef IDirectInputDevice2* LPDIRECTINPUTDEVICE2;

typedef BOOL(CALLBACK* LPDIENUMDEVICESCALLBACK)(const DIDEVICEINSTANCE* instance, LPVOID context);

struct IDirectInput : IUnknown
{
    virtual HRESULT CreateDevice(const GUID& guid, IDirectInputDevice** device, IUnknown* outer) = 0;
    virtual HRESULT EnumDevices(DWORD type, LPDIENUMDEVICESCALLBACK callback, LPVOID context, DWORD flags) = 0;
};
typedef IDirectInput* LPDIRECTINPUT;

extern const GUID IID_IDirectInputDevice2A;
#define IID_IDirectInputDevice2 IID_IDirectInputDevice2A

HRESULT DirectInputCreate(HINSTANCE instance, DWORD version, IDirectInput** directInput, IUnknown* outer);

// The keys, by their place on the keyboard.
#define DIK_ESCAPE 0x01
#define DIK_1 0x02
#define DIK_2 0x03
#define DIK_3 0x04
#define DIK_4 0x05
#define DIK_5 0x06
#define DIK_6 0x07
#define DIK_7 0x08
#define DIK_8 0x09
#define DIK_9 0x0a
#define DIK_0 0x0b
#define DIK_MINUS 0x0c
#define DIK_EQUALS 0x0d
#define DIK_BACK 0x0e
#define DIK_TAB 0x0f
#define DIK_Q 0x10
#define DIK_W 0x11
#define DIK_E 0x12
#define DIK_R 0x13
#define DIK_T 0x14
#define DIK_Y 0x15
#define DIK_U 0x16
#define DIK_I 0x17
#define DIK_O 0x18
#define DIK_P 0x19
#define DIK_LBRACKET 0x1a
#define DIK_RBRACKET 0x1b
#define DIK_RETURN 0x1c
#define DIK_LCONTROL 0x1d
#define DIK_A 0x1e
#define DIK_S 0x1f
#define DIK_D 0x20
#define DIK_F 0x21
#define DIK_G 0x22
#define DIK_H 0x23
#define DIK_J 0x24
#define DIK_K 0x25
#define DIK_L 0x26
#define DIK_SEMICOLON 0x27
#define DIK_APOSTROPHE 0x28
#define DIK_GRAVE 0x29
#define DIK_LSHIFT 0x2a
#define DIK_BACKSLASH 0x2b
#define DIK_Z 0x2c
#define DIK_X 0x2d
#define DIK_C 0x2e
#define DIK_V 0x2f
#define DIK_B 0x30
#define DIK_N 0x31
#define DIK_M 0x32
#define DIK_COMMA 0x33
#define DIK_PERIOD 0x34
#define DIK_SLASH 0x35
#define DIK_RSHIFT 0x36
#define DIK_MULTIPLY 0x37
#define DIK_LMENU 0x38
#define DIK_SPACE 0x39
#define DIK_CAPITAL 0x3a
#define DIK_F1 0x3b
#define DIK_F2 0x3c
#define DIK_F3 0x3d
#define DIK_F4 0x3e
#define DIK_F5 0x3f
#define DIK_F6 0x40
#define DIK_F7 0x41
#define DIK_F8 0x42
#define DIK_F9 0x43
#define DIK_F10 0x44
#define DIK_NUMLOCK 0x45
#define DIK_SCROLL 0x46
#define DIK_NUMPAD7 0x47
#define DIK_NUMPAD8 0x48
#define DIK_NUMPAD9 0x49
#define DIK_SUBTRACT 0x4a
#define DIK_NUMPAD4 0x4b
#define DIK_NUMPAD5 0x4c
#define DIK_NUMPAD6 0x4d
#define DIK_ADD 0x4e
#define DIK_NUMPAD1 0x4f
#define DIK_NUMPAD2 0x50
#define DIK_NUMPAD3 0x51
#define DIK_NUMPAD0 0x52
#define DIK_DECIMAL 0x53
#define DIK_F11 0x57
#define DIK_F12 0x58
#define DIK_F13 0x64
#define DIK_F14 0x65
#define DIK_F15 0x66
#define DIK_NUMPADENTER 0x9c
#define DIK_RCONTROL 0x9d
#define DIK_DIVIDE 0xb5
#define DIK_SYSRQ 0xb7
#define DIK_RMENU 0xb8
#define DIK_HOME 0xc7
#define DIK_UP 0xc8
#define DIK_PRIOR 0xc9
#define DIK_LEFT 0xcb
#define DIK_RIGHT 0xcd
#define DIK_END 0xcf
#define DIK_DOWN 0xd0
#define DIK_NEXT 0xd1
#define DIK_INSERT 0xd2
#define DIK_DELETE 0xd3
#define DIK_LWIN 0xdb
#define DIK_RWIN 0xdc
#define DIK_APPS 0xdd

#endif
