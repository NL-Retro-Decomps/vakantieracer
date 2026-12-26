// VRacer.exe, the launcher: runs the menu, then the race, then the menu again.
// The original file was C:\work\M25\Motor\main.cpp (a string in the program). Its function and
// variable names are not known; the ones here are ours.
#include <windows.h>
#include <direct.h>
#include <errno.h>
#include <process.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// The exit code in Menu.ini that asks for a race.
#define MENU_START_RACE 40

// Zeroing them explicitly is what puts them in memory in this order, as in the original.
// GLOBAL: VRACER 0x00407ab0
HWND g_hWnd = NULL;
// GLOBAL: VRACER 0x00407ab4
HINSTANCE g_hInstance = NULL;
// GLOBAL: VRACER 0x00407ab8
char g_unused[856] = {0}; // nothing in the program uses it; what it held is not known
// GLOBAL: VRACER 0x00407e10
char g_iniPath[300] = {0};
// GLOBAL: VRACER 0x00407f3c
int g_iniPathSet = 0;
// GLOBAL: VRACER 0x00407f40
char g_noArgument[4] = {0}; // always empty; its declared size is not known (1 to 4)

LRESULT CALLBACK WndProc(HWND hWnd, UINT message, WPARAM wParam, LPARAM lParam);

// FUNCTION: VRACER 0x00401000
int ReadIniInt(const char *section, const char *key)
{
    return GetPrivateProfileInt(section, key, 0, g_iniPath);
}

// FUNCTION: VRACER 0x00401020
void SetIniPath(const char *fileName)
{
    _getcwd(g_iniPath, 280);
    if (g_iniPath[strlen(g_iniPath) - 1] != '\\')
        strcat(g_iniPath, "\\");
    strcat(g_iniPath, fileName);
    g_iniPathSet = 1;
}

// FUNCTION: VRACER 0x004010c0
int ReadMenuExitCode()
{
    char text[64];

    SetIniPath("Menu.ini");
    int code = ReadIniInt("General", "ExitCode");
    if (code == 0)
    {
        // A bug of the original: `text` is missing as the first argument, so this writes over the
        // format string, and the message box shows whatever was on the stack.
        sprintf("%s (%d) No value specified for menu exit!\nFilename:%s, header:%s, field:%s",
                "C:\\work\\M25\\Motor\\main.cpp", 103, "Menu.ini", "General", "ExitCode");
        MessageBox(NULL, text, "MOTOR", MB_OK);
    }
    return code;
}

// FUNCTION: VRACER 0x00401130
int RunProgram(const char *program, const char *argument)
{
    const char *argv[20];

    memset(argv, 0, sizeof(argv));
    argv[0] = program;
    argv[1] = argument;
    if (_spawnv(_P_WAIT, program, argv) == -1)
    {
        switch (errno)
        {
        case E2BIG:
            MessageBox(NULL, "Argument list exceeds 1024 bytes", "MOTOR", MB_OK);
            break;
        case EINVAL:
            MessageBox(NULL, "mode argument is invalid", "MOTOR", MB_OK);
            break;
        case ENOENT:
            MessageBox(NULL, "File or path is not found", "MOTOR", MB_OK);
            break;
        case ENOEXEC:
            MessageBox(NULL, "Specified file is not executable or has invalid executable-file format", "MOTOR", MB_OK);
            break;
        case ENOMEM:
            MessageBox(NULL, "Not enough memory is available to execute new process", "MOTOR", MB_OK);
            break;
        }
    }
    return ReadMenuExitCode();
}

// FUNCTION: VRACER 0x00401250
int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance, LPSTR lpCmdLine, int nCmdShow)
{
    WNDCLASSEX wc;
    MSG msg;
    char argument[100];
    BOOL closing = FALSE;

    g_hInstance = hInstance;
    if (!hPrevInstance)
    {
        wc.cbSize = sizeof(wc);
        wc.lpszClassName = "MOTOR";
        wc.hInstance = hInstance;
        wc.lpfnWndProc = WndProc;
        wc.hCursor = LoadCursor(NULL, IDC_ARROW);
        wc.hIcon = LoadIcon(hInstance, IDI_APPLICATION);
        wc.hIconSm = LoadIcon(hInstance, IDI_APPLICATION);
        wc.lpszMenuName = NULL;
        wc.hbrBackground = (HBRUSH)GetStockObject(BLACK_BRUSH);
        wc.style = 0;
        wc.cbClsExtra = 0;
        wc.cbWndExtra = 0;
        if (!RegisterClassEx(&wc))
        {
            MessageBox(NULL, "WinMain(): RegisterClass() failed", "Err! -7 CCWINMAP", MB_ICONEXCLAMATION);
            return 0;
        }
    }
    else
        return 0;

    g_hWnd = CreateWindowEx(WS_EX_APPWINDOW, "MOTOR", g_noArgument, WS_POPUP, 0, 0,
                            GetSystemMetrics(SM_CXSCREEN), GetSystemMetrics(SM_CYSCREEN),
                            NULL, NULL, hInstance, NULL);
    if (!g_hWnd)
        return 0;
    ShowWindow(g_hWnd, nCmdShow);

    strncpy(argument, "/FirstTime", 99);
    while (TRUE)
    {
        if (PeekMessage(&msg, NULL, 0, 0, PM_REMOVE))
        {
            if (msg.message == WM_QUIT)
                break;
            TranslateMessage(&msg);
            DispatchMessage(&msg);
        }
        else if (!closing)
        {
            if (RunProgram("menu.exe", argument) != MENU_START_RACE)
            {
                strcpy(argument, g_noArgument);
                SendMessage(g_hWnd, WM_CLOSE, 0, 0);
                closing = TRUE;
            }
            else
            {
                RunProgram("spel.dat", g_noArgument);
                strncpy(argument, "/Default", 99);
            }
        }
    }
    return msg.wParam;
}

// FUNCTION: VRACER 0x00401440
LRESULT CALLBACK WndProc(HWND hWnd, UINT message, WPARAM wParam, LPARAM lParam)
{
    PAINTSTRUCT ps;

    switch (message)
    {
    case WM_CREATE:
        break;
    case WM_DESTROY:
        PostQuitMessage(0);
        break;
    case WM_PAINT:
        BeginPaint(hWnd, &ps);
        EndPaint(hWnd, &ps);
        break;
    case WM_CLOSE:
        DestroyWindow(hWnd);
        break;
    case WM_MOUSEMOVE:
        SetCursor(NULL);
        break;
    default:
        return DefWindowProc(hWnd, message, wParam, lParam);
    }
    return 0;
}
