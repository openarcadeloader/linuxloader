// The IGS games' X display unlocked, and the screen's size (see igs.c):
// apart, Xlib's internal header and MinHook's both define BOOL and INT32.

#ifdef _WIN32
// Windows: the X display is the loader's (no lock to undo), the screen
// SDL's primary display.
#include <SDL3/SDL.h>

#include "igs.h"
#include "../graphics/x11Bridge.h"

void igsUnlockDisplay(void *display)
{
    (void)display;
}

int igsScreenSize(int *width, int *height)
{
    const SDL_DisplayMode *mode = SDL_GetDesktopDisplayMode(SDL_GetPrimaryDisplay());

    if (!mode)
        return 0;
    *width = mode->w;
    *height = mode->h;
    return *width > 0 && *height > 0;
}
#else
#include <stdio.h>
#include <X11/Xlibint.h>

#include "../common/xScreenSize.h"
#include "igs.h"
#include "../graphics/x11Bridge.h"

void igsUnlockDisplay(void *display)
{
    Display *dpy = display;

    dpy->lock_fns = NULL;
    dpy->lock = NULL;
}

int igsScreenSize(int *width, int *height)
{
    return xScreenSize(width, height);
}
#endif

// The Ogre games' window as the game sees it: the cabinet's monitor's size
// when the window manager made it larger (Batocera's openbox makes every
// window full screen). Ogre would follow the window, and Scaleform's menus
// keep their layout of the cabinet's size: the game draws at that size, in
// the window's bottom left, which igs.c stretches to the window at each swap.
// A window smaller than that (a small screen) cannot hold the frame: the game
// still sees the cabinet's size, and draws offscreen (igsWindowFramebuffer).
static int frameWidth, frameHeight, windowWidth, windowHeight, frameFullScreen;

// The loader's own window of a size smaller than the frame's (not one of the
// small ones Ogre makes to look at the driver).
static int smallWindow(int width, int height)
{
#ifdef _WIN32
    return width > 0 && height > 0; // (always the loader's window)
#else
    static int screenWidth, screenHeight;

    if (!frameFullScreen)
        return 0;
    if (!screenWidth && !igsScreenSize(&screenWidth, &screenHeight))
        return 0;
    return width == screenWidth && height == screenHeight;
#endif
}

static void windowAttributes(unsigned long window, void *attributes)
{
    XWindowAttributes *attr = attributes;

    if (window != attr->root &&
        ((attr->width >= frameWidth && attr->height >= frameHeight) || smallWindow(attr->width, attr->height)))
    {
        windowWidth = attr->width;
        windowHeight = attr->height;
        attr->width = frameWidth;
        attr->height = frameHeight;
    }
}

#ifndef _WIN32
// Full screen: the game's window made the screen's size from the start, not
// left to the window manager. Speed Rider's Ogre 1.4 makes a full screen
// window no window manager sees (override redirect) and switches the screen
// to 848x480, which the loader refuses (XRRSetScreenConfig): its window
// stayed 848x480 in the screen's top left corner.
static int createWindow(int *x, int *y, unsigned int *width, unsigned int *height)
{
    int screenWidth, screenHeight;

    if ((int)*width != frameWidth || (int)*height != frameHeight || !igsScreenSize(&screenWidth, &screenHeight))
        return 0;
    printf("IGS: %ux%u window asked, full screen at %dx%d\n", *width, *height, screenWidth, screenHeight);
    *x = *y = 0;
    *width = (unsigned int)screenWidth;
    *height = (unsigned int)screenHeight;
    return 1;
}
#endif

void igsWindowAttributesInstall(int width, int height, int fullScreen)
{
    frameWidth = width;
    frameHeight = height;
    frameFullScreen = fullScreen;
    x11WindowAttributesFilter = windowAttributes;
#ifndef _WIN32
    if (fullScreen)
        x11CreateWindowFilter = createWindow;
#endif
}

int igsWindowSize(int *width, int *height)
{
    if (windowWidth == frameWidth && windowHeight == frameHeight)
        return 0;
    *width = windowWidth;
    *height = windowHeight;
    return windowWidth > 0;
}

int igsWindowSmaller(void)
{
    return windowWidth > 0 && (windowWidth < frameWidth || windowHeight < frameHeight);
}
