// [Display] VSYNC (Windows): each frame shown on a refresh of the screen, without tearing.
//
// The FPS limiter spaces the frames without lining them up with the refreshes, and both clocks
// at the same rate drift against each other and drop frames. So one of them paces the game:
//   - a screen at FPS_TARGET's rate (60 Hz): the screen, the limiter off;
//   - another one (120, 144, 165 Hz): the limiter kept, each frame shown on the next refresh
//     (a frame every 2 refreshes at 120 Hz instead came unevenly on Windows).
// The frames still counted: coming faster than FPS_TARGET (vsync turned off in the graphics
// driver), the limiter paces them again, or the games would run too fast.
#ifdef _WIN32

#include <math.h>
#include <stdbool.h>
#include <stdint.h>
#include <windows.h>

#include "../config/config.h"
#include "../log/log.h"
#include "fpsLimiter.h"

#define COUNTED_FRAMES 120

HMODULE rtGlDll(void);

typedef int(WINAPI *SwapIntervalFn)(int);
typedef int(WINAPI *GetSwapIntervalFn)(void);

static HDC currentDc(void)
{
    static HDC(WINAPI *get)(void);
    if (!get && rtGlDll())
        *(FARPROC *)&get = GetProcAddress(rtGlDll(), "wglGetCurrentDC");
    return get ? get() : NULL;
}

static bool swapIntervalProcs(SwapIntervalFn *set, GetSwapIntervalFn *get)
{
    static SwapIntervalFn setProc;
    static GetSwapIntervalFn getProc;
    static bool asked;
    if (!asked)
    {
        asked = true;
        PROC(WINAPI * proc)(LPCSTR) = NULL;
        *(FARPROC *)&proc = GetProcAddress(rtGlDll(), "wglGetProcAddress");
        if (proc)
        {
            *(PROC *)&setProc = proc("wglSwapIntervalEXT");
            *(PROC *)&getProc = proc("wglGetSwapIntervalEXT");
        }
        if (!setProc || !getProc)
            log_warn("VSYNC: no swap interval in this OpenGL driver");
    }
    *set = setProc;
    *get = getProc;
    return setProc && getProc;
}

// The refresh rate of the window's monitor, read again every 5 s (0: unknown).
static int refreshRate(HDC dc)
{
    static int rate;
    static int64_t readAt;
    int64_t now = clockNow();
    if (readAt && now - readAt < 5000000)
        return rate;
    readAt = now;
    MONITORINFOEXA info;
    DEVMODEA mode;
    ZeroMemory(&info, sizeof(info));
    ZeroMemory(&mode, sizeof(mode));
    info.cbSize = sizeof(info);
    mode.dmSize = sizeof(mode);
    HMONITOR monitor = MonitorFromWindow(WindowFromDC(dc), MONITOR_DEFAULTTOPRIMARY);
    const char *name = GetMonitorInfoA(monitor, (MONITORINFO *)&info) ? info.szDevice : NULL;
    rate = EnumDisplaySettingsA(name, ENUM_CURRENT_SETTINGS, &mode) ? (int)mode.dmDisplayFrequency : 0;
    return rate;
}

// Three counts in a row more than 5% faster than the target (a window's first frames do not
// wait on Windows, and a driver queues a few ahead).
static bool tooFast(double target)
{
    static int fast;
    static int64_t since;
    static int frames;
    int64_t now = clockNow();
    if (!since)
    {
        since = now;
        return false;
    }
    if (++frames < COUNTED_FRAMES)
        return false;
    double seconds = (now - since) / 1e6;
    since = now;
    frames = 0;
    fast = seconds * 1.05 < COUNTED_FRAMES / target ? fast + 1 : 0;
    return fast >= 3;
}

// Called after each swap, its context current. True: the screen paces the game, no limiter.
bool vsyncFrame(void)
{
    static bool ignored;
    static HDC setFor;
    static int swaps, lastRate = -1;
    EmulatorConfig *config = getConfig();
    SwapIntervalFn set;
    GetSwapIntervalFn get;

    if (!config->vsync)
        return false;
    HDC dc = currentDc();
    if (!dc || !swapIntervalProcs(&set, &get))
        return false;

    int rate = refreshRate(dc);
    // (59 Hz: Windows' name for 59.94)
    bool paced = config->fpsTarget > 0 && fabs(rate / (double)config->fpsTarget - 1) <= 0.02;
    if (rate != lastRate)
    {
        lastRate = rate;
        log_info("VSYNC: %d Hz screen, FPS limiter %s", rate, paced ? "off" : "kept");
    }
    // The game's or its library's own interval replaced, looked at again every 30 swaps.
    if (dc != setFor || ++swaps >= 30)
    {
        setFor = dc;
        swaps = 0;
        if (get() != 1)
            set(1);
    }
    if (paced && !ignored && tooFast(config->fpsTarget))
    {
        ignored = true;
        log_warn("VSYNC: the frames do not wait for the screen (off in the graphics driver?), the FPS limiter paces the game");
    }
    return paced && !ignored;
}

#endif
