// The messages of Windows. Original file: C:\libraries\dxdraw\Msg.cpp. The functions lie
// between Filepath.cpp and the first one that is known to be in Msg.cpp. The names are ours.
#include <stdlib.h>
#include <windows.h>

#include "forms.h"
#include "initlib.h"
#include "mouse.h"

#define SOURCE "C:\\libraries\\dxdraw\\Msg.cpp"

extern HWND g_window; // 0x0058b46c

// GLOBAL: SPEL 0x0059090c
void (*g_onQuit)() = 0;

// GLOBAL: SPEL 0x00590910
int g_activation = 0;

// GLOBAL: SPEL 0x00590914
int g_isMinimized = 0;

// 0 while the window is not in front.
// GLOBAL: SPEL 0x00590918
int g_isActive = 0;

// The high half of wParam of WM_ACTIVATEAPP. Nothing reads it.
// GLOBAL: SPEL 0x0059091c
int g_activationHighWord = 0;

// GLOBAL: SPEL 0x00590920
int g_ignoreQuit = 0;

// What the program can do itself with a message. Nothing in the game sets one of these.
typedef void (*MessageHandler)(HWND window, UINT message, WPARAM wParam, LPARAM lParam);

// GLOBAL: SPEL 0x00590924
MessageHandler g_onCommand = 0;

// GLOBAL: SPEL 0x00590928
MessageHandler g_onChar = 0;

// GLOBAL: SPEL 0x0059092c
MessageHandler g_onSysChar = 0;

// GLOBAL: SPEL 0x00590930
MessageHandler g_onSysKeyDown = 0;

// GLOBAL: SPEL 0x00590934
MessageHandler g_onMouseMove = 0;

// GLOBAL: SPEL 0x00590938
MessageHandler g_onLeftButtonDown = 0;

// GLOBAL: SPEL 0x0059093c
MessageHandler g_onLeftButtonUp = 0;

// GLOBAL: SPEL 0x00590940
MessageHandler g_onRightButtonDown = 0;

// GLOBAL: SPEL 0x00590944
MessageHandler g_onRightButtonUp = 0;

// GLOBAL: SPEL 0x00590948
MessageHandler g_onKillFocus = 0;

// GLOBAL: SPEL 0x0059094c
MessageHandler g_onSetFocus = 0;

// GLOBAL: SPEL 0x00590950
MessageHandler g_onSetCursor = 0;

// GLOBAL: SPEL 0x00590954
MessageHandler g_onPaint = 0;

// GLOBAL: SPEL 0x00590958
MessageHandler g_onKeyDown = 0;

// GLOBAL: SPEL 0x0059095c
MessageHandler g_onInitMenu = 0;

// GLOBAL: SPEL 0x00590960
MessageHandler g_onMenuSelect = 0;

// GLOBAL: SPEL 0x00590964
MessageHandler g_onDrawItem = 0;

// GLOBAL: SPEL 0x00590968
MessageHandler g_onMeasureItem = 0;

// GLOBAL: SPEL 0x0059096c
MessageHandler g_onPaletteChanged = 0;

// GLOBAL: SPEL 0x00590970
MessageHandler g_onQueryNewPalette = 0;

// GLOBAL: SPEL 0x00590974
MessageHandler g_onColorButton = 0;

// GLOBAL: SPEL 0x00590978
MessageHandler g_onColorDialog = 0;

// GLOBAL: SPEL 0x0059097c
MessageHandler g_onColorEdit = 0;

// GLOBAL: SPEL 0x00590980
MessageHandler g_onColorListBox = 0;

// GLOBAL: SPEL 0x00590984
MessageHandler g_onColorMessageBox = 0;

// GLOBAL: SPEL 0x00590988
MessageHandler g_onColorScrollBar = 0;

// GLOBAL: SPEL 0x0059098c
MessageHandler g_onColorStatic = 0;

int RunTimer(int id);                                                             // 0x0049bce0
void HandleDeviceChange(HWND window, UINT message, WPARAM wParam, LPARAM lParam); // 0x0049c570

// Returns 1 when the program has to stop.
// FUNCTION: SPEL 0x0049ad80
int HandleMessages2()
{
    MSG msg;
    while (PeekMessage(&msg, 0, 0, 0, PM_REMOVE))
    {
        if (msg.message == WM_QUIT)
        {
            if (!g_ignoreQuit)
                return 1;
            g_onQuit();
        }
        TranslateMessage(&msg);
        DispatchMessage(&msg);
    }
    return 0;
}

// The same code as the function above.
// FUNCTION: SPEL 0x0049ae00
int HandleMessages()
{
    MSG msg;
    while (PeekMessage(&msg, 0, 0, 0, PM_REMOVE))
    {
        if (msg.message == WM_QUIT)
        {
            if (!g_ignoreQuit)
                return 1;
            g_onQuit();
        }
        TranslateMessage(&msg);
        DispatchMessage(&msg);
    }
    return 0;
}

// Handles one message, or the mouse when there is none.
// FUNCTION: SPEL 0x0049ae80
int HandleMessageOrMouse()
{
    MSG msg;
    if (PeekMessage(&msg, 0, 0, 0, PM_REMOVE))
    {
        if (msg.message == WM_QUIT)
            exit(0);
        TranslateMessage(&msg);
        DispatchMessage(&msg);
        return 0;
    }
    handle_mouse();
    return 0;
}

// FUNCTION: SPEL 0x0049aed0
LRESULT CALLBACK HandleWindowMessage(HWND window, UINT message, WPARAM wParam, LPARAM lParam)
{
    switch (message)
    {
    case WM_ACTIVATE:
        g_activation = LOWORD(wParam);
        g_isMinimized = HIWORD(wParam);
        return 0;
    case WM_ACTIVATEAPP:
        g_isActive = LOWORD(wParam);
        g_activationHighWord = HIWORD(wParam);
        return 0;
    case WM_PAINT:
        if (g_onPaint)
        {
            g_onPaint(window, message, wParam, lParam);
        }
        else
        {
            RECT area;
            if (GetUpdateRect(window, &area, FALSE))
            {
                PAINTSTRUCT paint;
                BeginPaint(window, &paint);
                EndPaint(window, &paint);
            }
        }
        return 0;
    case WM_SETCURSOR:
        if (g_mouseIsReady && IsMouseVisible())
        {
            switch (get_mouse_type())
            {
            case MOUSE_ANIMATION:
                SetCursor(0);
                break;
            }
        }
        else
        {
            SetCursor(0);
        }
        if (g_onSetCursor)
        {
            g_onSetCursor(window, message, wParam, lParam);
            return 0;
        }
        return 1;
    case WM_ERASEBKGND:
        return 1;
    case WM_KILLFOCUS:
        if (g_onKillFocus)
        {
            g_onKillFocus(window, message, wParam, lParam);
            return 0;
        }
        break;
    case WM_SETFOCUS:
        if (g_onSetFocus)
        {
            g_onSetFocus(window, message, wParam, lParam);
            return 0;
        }
        break;
    case WM_DESTROY:
        Log(" %s(%d) : DESTROY MESSAGE\n", SOURCE, 406);
        PostQuitMessage(0);
        break;
    case WM_QUIT:
        Log(" %s(%d) : QUIT MESSAGE\n", SOURCE, 410);
        break;
    case WM_MEASUREITEM:
        if (g_onMeasureItem)
        {
            g_onMeasureItem(window, message, wParam, lParam);
            return 0;
        }
        break;
    case WM_DRAWITEM:
        if (g_onDrawItem)
        {
            g_onDrawItem(window, message, wParam, lParam);
            return 0;
        }
        if (((DRAWITEMSTRUCT*)lParam)->hwndItem != g_window)
            return dispatch_form_message(((DRAWITEMSTRUCT*)lParam)->hwndItem, message, wParam, lParam);
        break;
    case WM_COMMAND:
        if (g_onCommand)
        {
            g_onCommand(window, message, wParam, lParam);
            return 0;
        }
        break;
    case WM_CHAR:
        if (g_onChar)
        {
            g_onChar(window, message, wParam, lParam);
            return 0;
        }
        break;
    case WM_SYSCHAR:
        if (g_onSysChar)
        {
            g_onSysChar(window, message, wParam, lParam);
            return 0;
        }
        break;
    case WM_SYSKEYDOWN:
        if (g_onSysKeyDown)
        {
            g_onSysKeyDown(window, message, wParam, lParam);
            return 0;
        }
        break;
    case WM_MOUSEMOVE:
        if (g_onMouseMove)
        {
            g_onMouseMove(window, message, wParam, lParam);
            return 0;
        }
        break;
    case WM_LBUTTONDOWN:
        if (g_onLeftButtonDown)
        {
            g_onLeftButtonDown(window, message, wParam, lParam);
            return 0;
        }
        break;
    case WM_LBUTTONUP:
        if (g_onLeftButtonUp)
        {
            g_onLeftButtonUp(window, message, wParam, lParam);
            return 0;
        }
        break;
    case WM_RBUTTONDOWN:
        if (g_onRightButtonDown)
        {
            g_onRightButtonDown(window, message, wParam, lParam);
            return 0;
        }
        break;
    case WM_RBUTTONUP:
        if (g_onRightButtonUp)
        {
            g_onRightButtonUp(window, message, wParam, lParam);
            return 0;
        }
        break;
    case WM_TIMER:
        RunTimer(wParam);
        break;
    case WM_KEYDOWN:
        if (g_onKeyDown)
        {
            g_onKeyDown(window, message, wParam, lParam);
            return 0;
        }
        break;
    case WM_INITMENU:
        if (g_onInitMenu)
        {
            g_onInitMenu(window, message, wParam, lParam);
            return 0;
        }
        break;
    case WM_MENUSELECT:
        if (g_onMenuSelect)
        {
            g_onMenuSelect(window, message, wParam, lParam);
            return 0;
        }
        break;
    case WM_PALETTECHANGED:
        if (g_onPaletteChanged)
        {
            g_onPaletteChanged(window, message, wParam, lParam);
            return 0;
        }
        break;
    case WM_QUERYNEWPALETTE:
        if (g_onQueryNewPalette)
        {
            g_onQueryNewPalette(window, message, wParam, lParam);
            return 0;
        }
        break;
    case WM_CTLCOLORBTN:
        if (g_onColorButton)
        {
            g_onColorButton(window, message, wParam, lParam);
            return 0;
        }
        break;
    case WM_CTLCOLORDLG:
        if (g_onColorDialog)
        {
            g_onColorDialog(window, message, wParam, lParam);
            return 0;
        }
        break;
    case WM_CTLCOLOREDIT:
        if (g_onColorEdit)
        {
            g_onColorEdit(window, message, wParam, lParam);
            return 0;
        }
        break;
    case WM_CTLCOLORLISTBOX:
        if (g_onColorListBox)
        {
            g_onColorListBox(window, message, wParam, lParam);
            return 0;
        }
        break;
    case WM_CTLCOLORMSGBOX:
        if (g_onColorMessageBox)
        {
            g_onColorMessageBox(window, message, wParam, lParam);
            return 0;
        }
        break;
    case WM_CTLCOLORSCROLLBAR:
        if (g_onColorScrollBar)
        {
            g_onColorScrollBar(window, message, wParam, lParam);
            return 0;
        }
        break;
    case WM_CTLCOLORSTATIC:
        if (g_onColorStatic)
        {
            g_onColorStatic(window, message, wParam, lParam);
            return 0;
        }
        break;
    case WM_DEVICECHANGE:
        HandleDeviceChange(window, message, wParam, lParam);
        break;
    }
    return DefWindowProc(window, message, wParam, lParam);
}
