// A device of DirectInput. Original files: CDirectInputDevice.cpp and .h. The names of the
// functions and members are ours.
#ifndef CDIRECTINPUTDEVICE_H
#define CDIRECTINPUTDEVICE_H

#define DIRECTINPUT_VERSION 0x0500
#include <dinput.h>
#include <windows.h>

#include "cinputdevice.h"

// VTABLE: SPEL 0x004e1500
class CDirectInputDevice : public CInputDevice
{
public:
    CDirectInputDevice();          // 0x004b89a0
    virtual ~CDirectInputDevice(); // 0x004b8a10

    virtual bool Init(HINSTANCE instance, HWND window, int number); // 0x004b8af0
    virtual void Release();                                         // 0x004b8b90

    void ClearDevice();                                   // 0x004b8a20
    void CreateDirectInput(HINSTANCE instance);           // 0x004b8a40
    void ReleaseDirectInput();                            // 0x004b8b20
    void ReleaseDevice();                                 // 0x004b8b50
    LPDIRECTINPUT GetDirectInput();                       // 0x004b8bb0
    LPDIRECTINPUTDEVICE GetDevice();                      // 0x004b8c40
    LPDIRECTINPUTDEVICE2 GetDevice2();                    // 0x004b8cd0
    void CreateDevice(const DIDEVICEINSTANCE* instance);  // 0x004b8d60
    bool FindDevice(DWORD type, DWORD flags, int number); // 0x004b8f60

    static LPDIRECTINPUT m_directInput; // one for all devices
    static int m_directInputUsers;

    LPDIRECTINPUTDEVICE m_device;
    LPDIRECTINPUTDEVICE2 m_device2;
    DIDEVCAPS m_caps;
};

#endif
