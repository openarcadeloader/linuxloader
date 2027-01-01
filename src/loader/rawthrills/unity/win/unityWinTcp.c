// TCP input (input/tcpInput.h) for the games on Unity's Windows player: none
// of Unity's own input reaches the game. The player reads the window's
// messages, raw input (keyboard, mouse, joysticks), the keys' state, the
// cursor and XInput: each answers as if nothing was there nor held.
#include <windows.h>
#include <stdio.h>
#include <string.h>
#include "MinHook.h"
#include "unityWinTcp.h"
#include "../unity.h"
#include "../../../input/tcpInput.h"

static int isInput(UINT message)
{
    return (message >= WM_KEYFIRST && message <= WM_KEYLAST) || (message >= WM_MOUSEFIRST && message <= WM_MOUSELAST) ||
           message == WM_INPUT || message == WM_TOUCH || message == WM_MOUSEHOVER || message == WM_MOUSELEAVE ||
           (message >= WM_POINTERUPDATE && message <= WM_POINTERHWHEEL);
}

typedef BOOL(WINAPI *PeekFn)(MSG *, HWND, UINT, UINT, UINT);
typedef BOOL(WINAPI *GetFn)(MSG *, HWND, UINT, UINT);
static PeekFn realPeekW, realPeekA;
static GetFn realGetW, realGetA;

static BOOL peek(PeekFn real, MSG *m, HWND window, UINT first, UINT last, UINT remove)
{
    while (real(m, window, first, last, remove))
    {
        MSG dropped;
        if (!isInput(m->message))
            return TRUE;
        if (!(remove & PM_REMOVE))
            real(&dropped, m->hwnd, m->message, m->message, PM_REMOVE);
    }
    return FALSE;
}

static BOOL get(GetFn real, MSG *m, HWND window, UINT first, UINT last)
{
    BOOL r;
    while ((r = real(m, window, first, last)) > 0 && isInput(m->message))
        ;
    return r;
}

static BOOL WINAPI hookPeekW(MSG *m, HWND w, UINT a, UINT b, UINT r) { return peek(realPeekW, m, w, a, b, r); }
static BOOL WINAPI hookPeekA(MSG *m, HWND w, UINT a, UINT b, UINT r) { return peek(realPeekA, m, w, a, b, r); }
static BOOL WINAPI hookGetW(MSG *m, HWND w, UINT a, UINT b) { return get(realGetW, m, w, a, b); }
static BOOL WINAPI hookGetA(MSG *m, HWND w, UINT a, UINT b) { return get(realGetA, m, w, a, b); }

static BOOL WINAPI hookRegisterRaw(const RAWINPUTDEVICE *devices, UINT count, UINT size)
{
    (void)devices; (void)count; (void)size;
    return TRUE;
}

static UINT WINAPI hookRawList(RAWINPUTDEVICELIST *list, UINT *count, UINT size)
{
    (void)list; (void)size;
    if (count)
        *count = 0;
    return 0;
}

static SHORT WINAPI hookKeyState(int key)
{
    (void)key;
    return 0;
}

static BOOL WINAPI hookKeyboardState(BYTE *keys)
{
    memset(keys, 0, 256);
    return TRUE;
}

static BOOL WINAPI hookCursorPos(POINT *p)
{
    p->x = p->y = 0;
    return TRUE;
}

static DWORD WINAPI hookXInputState(DWORD pad, void *state)
{
    (void)pad; (void)state;
    return ERROR_DEVICE_NOT_CONNECTED;
}

static DWORD WINAPI hookXInputCapabilities(DWORD pad, DWORD flags, void *capabilities)
{
    (void)pad; (void)flags; (void)capabilities;
    return ERROR_DEVICE_NOT_CONNECTED;
}

void unityWinTcpFilter(void)
{
    static const struct { const char *name; void *hook; void **real; } calls[] = {
        {"PeekMessageW", (void *)hookPeekW, (void **)&realPeekW},
        {"PeekMessageA", (void *)hookPeekA, (void **)&realPeekA},
        {"GetMessageW", (void *)hookGetW, (void **)&realGetW},
        {"GetMessageA", (void *)hookGetA, (void **)&realGetA},
        {"RegisterRawInputDevices", (void *)hookRegisterRaw, NULL},
        {"GetRawInputDeviceList", (void *)hookRawList, NULL},
        {"GetAsyncKeyState", (void *)hookKeyState, NULL},
        {"GetKeyState", (void *)hookKeyState, NULL},
        {"GetKeyboardState", (void *)hookKeyboardState, NULL},
        {"GetCursorPos", (void *)hookCursorPos, NULL},
    };
    // (the player loads one of them by itself later: loaded already, hooked)
    static const char *const xinputs[] = {"xinput1_4.dll", "xinput1_3.dll", "xinput9_1_0.dll"};
    HMODULE user32 = GetModuleHandleA("user32.dll");

    if (!tcpInputEnabled())
        return;
    for (size_t i = 0; i < sizeof(calls) / sizeof(calls[0]); i++)
    {
        void *fn = (void *)GetProcAddress(user32, calls[i].name);
        if (!fn || MH_CreateHook(fn, calls[i].hook, calls[i].real))
            unityLog("input: %s not hooked, the real devices may reach the game\n", calls[i].name);
    }
    for (size_t i = 0; i < sizeof(xinputs) / sizeof(xinputs[0]); i++)
    {
        HMODULE dll = LoadLibraryA(xinputs[i]);
        void *state = dll ? (void *)GetProcAddress(dll, "XInputGetState") : NULL;
        void *caps = dll ? (void *)GetProcAddress(dll, "XInputGetCapabilities") : NULL;
        if (state)
            MH_CreateHook(state, (void *)hookXInputState, NULL);
        if (caps)
            MH_CreateHook(caps, (void *)hookXInputCapabilities, NULL);
    }
    unityLog("input: Unity reads no keyboard, mouse or pad\n");
}
