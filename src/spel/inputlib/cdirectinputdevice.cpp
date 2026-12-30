// A device of DirectInput. Original file: InputLib\prog\CDirectInputDevice.cpp. The names of the
// functions are ours. The functions before 0x004b8a40 lie between CInputDevice.cpp and it, so for
// these the file is a guess.
#include <iostream>

// GLOBAL: SPEL 0x0059b439
// _Ios_init

// GLOBAL: SPEL 0x0059b438
// _Wios_init

#include "cdirectinputdevice.h"

// The messages have the path and the line of the original source, so they are written out here.
#define SOURCE "D:\\Work\\InputLib\\prog\\CDirectInputDevice.cpp"

// The device that the search is for.
// GLOBAL: SPEL 0x0059b43c
int g_wantedDevice;

// GLOBAL: SPEL 0x0059b440
int g_passedDevices;

// GLOBAL: SPEL 0x0059b444
LPDIRECTINPUT CDirectInputDevice::m_directInput;

// GLOBAL: SPEL 0x0059b448
int CDirectInputDevice::m_directInputUsers;

// FUNCTION: SPEL 0x004b8960
BOOL CALLBACK CheckDevice(const DIDEVICEINSTANCE* instance, void* device)
{
    if (g_passedDevices == g_wantedDevice)
    {
        ((CDirectInputDevice*)device)->CreateDevice(instance);
        return DIENUM_STOP;
    }
    g_passedDevices++;
    return DIENUM_CONTINUE;
}

// FUNCTION: SPEL 0x004b89a0
CDirectInputDevice::CDirectInputDevice()
{
    ClearDevice();
}

// SYNTHETIC: SPEL 0x004b89f0
// CDirectInputDevice::`scalar deleting destructor'

// FUNCTION: SPEL 0x004b8a10
CDirectInputDevice::~CDirectInputDevice()
{
}

// A bug of the original: each new device also forgets the DirectInput object that all devices share.
// FUNCTION: SPEL 0x004b8a20
void CDirectInputDevice::ClearDevice()
{
    m_directInput = 0;
    m_device = 0;
    m_device2 = 0;
}

// FUNCTION: SPEL 0x004b8a40
void CDirectInputDevice::CreateDirectInput(HINSTANCE instance)
{
    if (!m_directInput)
    {
        if (DirectInputCreate(instance, DIRECTINPUT_VERSION, &m_directInput, 0))
            THROW_INPUT(SOURCE, 109, "DIError : Failed to create DI-object");
    }
    m_directInputUsers++;
}

// FUNCTION: SPEL 0x004b8af0
bool CDirectInputDevice::Init(HINSTANCE instance, HWND window, int number)
{
    CreateDirectInput(instance);
    return CInputDevice::Init(instance, window, number);
}

// FUNCTION: SPEL 0x004b8b20
void CDirectInputDevice::ReleaseDirectInput()
{
    if (m_directInput && m_directInputUsers == 1)
    {
        m_directInput->Release();
        m_directInput = 0;
    }
    m_directInputUsers--;
}

// FUNCTION: SPEL 0x004b8b50
void CDirectInputDevice::ReleaseDevice()
{
    if (m_device)
    {
        m_device->Release();
        m_device = 0;
    }
    if (m_device2)
    {
        m_device2->Release();
        m_device2 = 0;
    }
}

// FUNCTION: SPEL 0x004b8b90
void CDirectInputDevice::Release()
{
    ReleaseDirectInput();
    ReleaseDevice();
}

// FUNCTION: SPEL 0x004b8bb0
LPDIRECTINPUT CDirectInputDevice::GetDirectInput()
{
    if (!m_directInput)
        THROW_INPUT(SOURCE, 213,
                    "DirectInput object not created yet!\n"
                    "Object should have been created by CDirectInputDevice::Init");
    return m_directInput;
}

// FUNCTION: SPEL 0x004b8c40
LPDIRECTINPUTDEVICE CDirectInputDevice::GetDevice()
{
    if (!m_device)
        THROW_INPUT(SOURCE, 232, "DirectInput device not created yet!");
    return m_device;
}

// FUNCTION: SPEL 0x004b8cd0
LPDIRECTINPUTDEVICE2 CDirectInputDevice::GetDevice2()
{
    if (!m_device2)
        THROW_INPUT(SOURCE, 251, "DirectInput device2 not created yet!");
    return m_device2;
}

// FUNCTION: SPEL 0x004b8d60
void CDirectInputDevice::CreateDevice(const DIDEVICEINSTANCE* instance)
{
    if (m_device)
        THROW_INPUT(SOURCE, 276, "DirectInput device already initted!");
    if (GetDirectInput()->CreateDevice(instance->guidInstance, &m_device, 0))
        THROW_INPUT(SOURCE, 282, "DInput: Could not create device!");

    m_caps.dwSize = sizeof(m_caps);
    if (GetDevice()->GetCapabilities(&m_caps))
        THROW_INPUT(SOURCE, 290, "DInput: Could not get device capabilities!");
    if (GetDevice()->QueryInterface(IID_IDirectInputDevice2, (void**)&m_device2))
        THROW_INPUT(SOURCE, 296, "DIError : Could not get IDirectInputDevice2 interface!");
}

// Creates the device with this number of the devices of a type, if there is one.
// FUNCTION: SPEL 0x004b8f60
bool CDirectInputDevice::FindDevice(DWORD type, DWORD flags, int number)
{
    g_wantedDevice = number;
    g_passedDevices = 0;
    if (GetDirectInput()->EnumDevices(type, CheckDevice, this, flags))
        THROW_INPUT(SOURCE, 329, "DIError : Failed to enumerate DI-devices");
    if (!m_device)
        return false;
    return true;
}
