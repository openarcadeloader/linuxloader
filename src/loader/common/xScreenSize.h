// The X screen's size (DISPLAY's default screen: a scaled screen's own
// size, not its monitor's mode), libX11 opened at run time for the programs
// that do not link it (the starter, linuxloader64). With several monitors, the
// primary one's: a window of the whole X screen's size covers them all, and
// the window manager makes it full screen on the one it covers most
// (Batocera's openbox: the marquee, openarcadeloader issue #202).
#pragma once

#include <dlfcn.h>
#include <stddef.h>

// The primary monitor's size (without a primary the one at 0,0, as Wine, else
// the first) when there are several (RandR 1.5), else 0: a single screen keeps the X screen's size.
static inline int xPrimaryMonitorSize(void *x11, void *dpy, unsigned long root, int *width, int *height)
{
    // XRRMonitorInfo
    typedef struct
    {
        unsigned long name;
        int primary, automatic, noutput, x, y, width, height, mwidth, mheight;
        unsigned long *outputs;
    } Monitor;
    void *xrandr = dlopen("libXrandr.so.2", RTLD_LAZY | RTLD_LOCAL);
    int (*queryVersion)(void *, int *, int *);
    Monitor *(*getMonitors)(void *, unsigned long, int, int *);
    int (*freeData)(void *);
    int major = 0, minor = 0, count = 0, ok = 0;

    if (!xrandr)
        return 0;
    *(void **)&queryVersion = dlsym(xrandr, "XRRQueryVersion");
    *(void **)&getMonitors = dlsym(xrandr, "XRRGetMonitors");
    *(void **)&freeData = dlsym(x11, "XFree");
    if (queryVersion && getMonitors && freeData && queryVersion(dpy, &major, &minor) &&
        (major > 1 || (major == 1 && minor >= 5)))
    {
        Monitor *monitors = getMonitors(dpy, root, 1, &count);
        if (monitors && count > 1)
        {
            int best = 0, rank = 0;
            for (int i = 0; i < count; i++)
            {
                int r = monitors[i].primary ? 2 : !monitors[i].x && !monitors[i].y;
                if (r > rank)
                {
                    best = i;
                    rank = r;
                }
            }
            if (monitors[best].width > 0 && monitors[best].height > 0)
            {
                *width = monitors[best].width;
                *height = monitors[best].height;
                ok = 1;
            }
        }
        if (monitors)
            freeData(monitors);
    }
    // Left loaded: its hook on the display runs when the display is closed.
    return ok;
}

static inline int xScreenSize(int *width, int *height)
{
    void *x11 = dlopen("libX11.so.6", RTLD_LAZY | RTLD_LOCAL);
    void *(*openDisplay)(const char *);
    int (*closeDisplay)(void *), (*defaultScreen)(void *), (*displayWidth)(void *, int), (*displayHeight)(void *, int);
    unsigned long (*rootWindow)(void *, int);
    void *dpy;
    int ok = 0;

    if (!x11)
        return 0;
    *(void **)&openDisplay = dlsym(x11, "XOpenDisplay");
    *(void **)&closeDisplay = dlsym(x11, "XCloseDisplay");
    *(void **)&defaultScreen = dlsym(x11, "XDefaultScreen");
    *(void **)&displayWidth = dlsym(x11, "XDisplayWidth");
    *(void **)&displayHeight = dlsym(x11, "XDisplayHeight");
    *(void **)&rootWindow = dlsym(x11, "XRootWindow");
    if (openDisplay && closeDisplay && defaultScreen && displayWidth && displayHeight && (dpy = openDisplay(NULL)))
    {
        int screen = defaultScreen(dpy);
        *width = displayWidth(dpy, screen);
        *height = displayHeight(dpy, screen);
        ok = *width > 0 && *height > 0;
        if (rootWindow)
            xPrimaryMonitorSize(x11, dpy, rootWindow(dpy, screen), width, height);
        closeDisplay(dpy);
    }
    dlclose(x11);
    return ok;
}
