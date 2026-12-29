// Kung Fu Panda: Dojo Mojo (PlayMechanix g6 engine, v02.08).
//
// Its data/prod files are dongle-encrypted, as Barrel of Monkeys' (rtBom.c):
// the game folder carries them as plain files (tools/rt-kfp-data.py,
// docs/kung-fu-panda.md) and the three file openers read them so.
//
// The cabinet has six pads around the screen, three for each hand: top and
// bottom of a side, and the bottom edge's half. Light guns (and the mouse)
// play it too: a shot at a target is a hit on its pad.
#include "rtGame.h"

#include <stdint.h>

#include <SDL3/SDL_gamepad.h>

#include "rawthrills.h"
#include "../common/desktopInput.h"
#include "../hardware/lindbergh/jvs.h"
#include "../input/tcpInput.h"

#define PAD_AXIS_HELD 16000

void rtKfpInstall(const RtGame *game)
{
    (void)game;
    desktopKeyboardEnableNumberPad();
    // W, A and S.
    desktopKeyboardEnableTwoPlayers();
    rtPlainFiles("Kung Fu Panda", 0x08093f56, 0x0809401a, 0x08095a92);
    rtPmFreeplay("Kung Fu Panda");
}

// The guns. Each pad has one place on the screen where its targets, Shifu's
// dumplings and the menus' buttons come (between the two for the last ones):
// a shot presses the pad of the nearest, for a few frames.
#define GUNS 2
#define SHOT_FRAMES 3
#define SHOT_RADIUS 0.34f // of the picture's height
#define PICTURE_ASPECT (1360.f / 768.f)

static const struct
{
    uint16_t io;
    float x, y;
} places[] = {
    {KFP_IO_LEFT_TOP, .17f, .30f},    {KFP_IO_LEFT_BOTTOM, .17f, .63f},  {KFP_IO_BOTTOM_LEFT, .36f, .81f},
    {KFP_IO_BOTTOM_RIGHT, .63f, .81f}, {KFP_IO_RIGHT_BOTTOM, .82f, .63f}, {KFP_IO_RIGHT_TOP, .82f, .30f},
};
#define PLACES (sizeof(places) / sizeof(places[0]))

// Frames left of each place's press.
static int shotFrames[PLACES];

// An evdev gun's trigger is BUTTON_1, a pad of a controller without aim.
static int evdevGun(int gun)
{
    return !rtIoFromDesktop() && !tcpInputEnabled() && inputAxisMapped(gun ? "ANALOGUE_3" : "ANALOGUE_1");
}

static int triggerHeld(int gun)
{
    if (rtIoFromDesktop())
        return gun ? !!(desktopInputState()->state.inputSwitch[PLAYER_2] & BUTTON_1)
                   : !!(desktopPointerButtons() & DESKTOP_POINTER_LEFT);
    // The launcher's: BUTTON_4, which no pad has.
    if (tcpInputEnabled())
        return !!(getJVSIO()->state.inputSwitch[PLAYER_1 + gun] & BUTTON_4);
    return evdevGun(gun) && (getJVSIO()->state.inputSwitch[PLAYER_1 + gun] & BUTTON_1);
}

// Once a frame.
static void updateShots(void)
{
    static int last[GUNS];

    for (size_t i = 0; i < PLACES; i++)
        if (shotFrames[i])
            shotFrames[i]--;
    for (int gun = 0; gun < GUNS; gun++)
    {
        int held = triggerHeld(gun), pressed = held && !last[gun], nearest = -1;
        float x, y, best = SHOT_RADIUS * SHOT_RADIUS;

        last[gun] = held;
        if (!pressed || !rtGunOnScreen(gun, &x, &y))
            continue;
        for (size_t i = 0; i < PLACES; i++)
        {
            float dx = (x - places[i].x) * PICTURE_ASPECT, dy = y - places[i].y;
            float distance = dx * dx + dy * dy;
            if (distance < best)
            {
                best = distance;
                nearest = (int)i;
            }
        }
        if (nearest >= 0)
            shotFrames[nearest] = SHOT_FRAMES;
    }
}

static int padShot(uint16_t io)
{
    for (size_t i = 0; i < PLACES; i++)
        if (places[i].io == io)
            return shotFrames[i] > 0;
    return 0;
}

// The pads from the desktop: W, A, S for the left hand's (side top, side
// bottom, bottom edge) and Up, Right, Down for the right's; on a gamepad, up,
// left, down of the d-pad and Y, B, A, L1 and R1 the side tops too. From
// evdev, as kfpIoInputs says. The gamepad's right stick is the volume
// switches, which move through the operator menu.
static int padHeld(uint16_t io, int held)
{
    static const struct
    {
        uint16_t io;
        int player, key;
        int button, other;
    } pads[] = {
        {KFP_IO_LEFT_TOP, PLAYER_2, BUTTON_UP, SDL_GAMEPAD_BUTTON_DPAD_UP, SDL_GAMEPAD_BUTTON_LEFT_SHOULDER},
        {KFP_IO_LEFT_BOTTOM, PLAYER_2, BUTTON_LEFT, SDL_GAMEPAD_BUTTON_DPAD_LEFT, -1},
        {KFP_IO_BOTTOM_LEFT, PLAYER_2, BUTTON_DOWN, SDL_GAMEPAD_BUTTON_DPAD_DOWN, -1},
        {KFP_IO_BOTTOM_RIGHT, PLAYER_1, BUTTON_DOWN, SDL_GAMEPAD_BUTTON_SOUTH, -1},
        {KFP_IO_RIGHT_BOTTOM, PLAYER_1, BUTTON_RIGHT, SDL_GAMEPAD_BUTTON_EAST, -1},
        {KFP_IO_RIGHT_TOP, PLAYER_1, BUTTON_UP, SDL_GAMEPAD_BUTTON_NORTH, SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER},
    };

    if (!rtIoFromDesktop())
    {
        // An evdev gun's trigger is not the pad.
        if (io == KFP_IO_BOTTOM_RIGHT && evdevGun(0))
            held = !!(desktopKeyboardState()->state.inputSwitch[PLAYER_1] & BUTTON_DOWN);
        // A controller through evdev: the left hand's keys too.
        for (size_t i = 0; i < 3; i++)
            if (pads[i].io == io)
                held |= !!(desktopKeyboardState()->state.inputSwitch[PLAYER_2] & pads[i].key);
        return held;
    }
    if (io == KFP_IO_VOL_UP)
        return held || desktopGamepadAxis(SDL_GAMEPAD_AXIS_RIGHTY) < -PAD_AXIS_HELD;
    if (io == KFP_IO_VOL_DOWN)
        return held || desktopGamepadAxis(SDL_GAMEPAD_AXIS_RIGHTY) > PAD_AXIS_HELD;
    for (size_t i = 0; i < sizeof(pads) / sizeof(pads[0]); i++)
    {
        if (pads[i].io != io)
            continue;
        int key = !!(desktopKeyboardState()->state.inputSwitch[pads[i].player] & pads[i].key);
        // The d-pad comes as the arrows too: a key only without it.
        if (pads[i].player == PLAYER_1 &&
            ((pads[i].key == BUTTON_UP && desktopGamepadButton(SDL_GAMEPAD_BUTTON_DPAD_UP)) ||
             (pads[i].key == BUTTON_DOWN && desktopGamepadButton(SDL_GAMEPAD_BUTTON_DPAD_DOWN))))
            key = 0;
        return key || desktopGamepadButton(pads[i].button) ||
               (pads[i].other >= 0 && desktopGamepadButton(pads[i].other));
    }
    return held;
}

int rtKfpIoSwitch(uint16_t io, int held)
{
    // The first of a frame's (kfpIoInputs).
    if (io == KFP_IO_VOL_UP)
        updateShots();
    return padHeld(io, held) || padShot(io);
}
