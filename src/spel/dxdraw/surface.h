// The surfaces of DirectDraw: pictures in memory, and the screens. From Davilex's dxdraw library; the names
// are ours.
#ifndef SURFACE_H
#define SURFACE_H

#include <windows.h>

#include <ddraw.h>

enum Screen
{
    SCREEN_FRONT,
    SCREEN_BACK,
    SCREEN_BUFFER
};

extern int g_frontPitch;                   // 0x0058b3f4: in bytes, as the two below
extern int g_backPitch;                    // 0x0058b460
extern int g_bufferPitch;                  // 0x0058b470
extern IDirectDrawSurface* g_frontSurface; // 0x0058b474
extern IDirectDrawSurface* g_backSurface;  // 0x0058b478
extern int g_canLockFront;                 // 0x0058b484
extern int g_canLockBack;                  // 0x0058b488
extern int g_canLockBuffer;                // 0x0058b48c
extern int g_cannotLockFront;              // 0x0058b4a8
extern int g_isActive; // 0x00590918, in msg.cpp: 0 while the window is not in front

// After a call to LockSurface or LockScreen the pixels can be read and written, until the surface is unlocked.
void* LockSurface(IDirectDrawSurface* surface);                                                     // 0x00491c70
void* LockScreen(int screen);                                                                       // 0x00491ce0
void* LockSurface(IDirectDrawSurface* surface, int* pitch);                                         // 0x00491dc0
void UnlockScreen(int screen, void* pixels);                                                        // 0x00491e50
void UnlockSurface(IDirectDrawSurface* surface, void* pixels);                                      // 0x00491ef0
void RestoreSurface(IDirectDrawSurface* surface);                                                   // 0x00491f30
IDirectDrawSurface* CreateSurface(int width, int height);                                           // 0x00491f50
IDirectDrawSurface* CreateSurface(int width, int height, int capabilities);                         // 0x00491fd0
IDirectDrawSurface* CreateSurface(int width, int height, int capabilities, DDPIXELFORMAT* format); // 0x00492060
int CanLockScreen(int screen);                                                                      // 0x00492100
void ClearSurface(IDirectDrawSurface* surface, int color);                                          // 0x004921c0

void ShowBackScreen(); // 0x004916b0, in initlib.cpp

#endif
