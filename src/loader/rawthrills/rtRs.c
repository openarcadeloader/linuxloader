// Real Steel (Play Mechanix, 2012, g3 engine): the punch button.
//
// The game stops its power meter where it was when the button went down, from
// the time given with the input event (its RIO board stamps it). The JAMMA
// board's start switch posts the same event with no time, which stops the
// meter anywhere: the button is posted here instead, with the game's clock.
//
// The tickets: the RIO board counts its two dispensers (outputs 0x21 and 0x22)
// down and reports what is left. With no board the winnings would stay owed.

#include <SDL3/SDL_gamepad.h>

#include "rawthrills.h"
#include "../common/desktopInput.h"
#include "../config/config.h"
#include "../hardware/lindbergh/jvs.h"
#include "../log/log.h"

#define EVENT_PUNCH 0x26
#define EVENT_PUNCH_RELEASE 0x27

static int (*postEvent)(int event, const void *data, uint32_t time);
static uint32_t (*gameClock)(void);

// One ticket out of a dispenser each TICKET_MS.
#define DISPENSERS 2
#define TICKET_MS 150
static int (*ticketEvent)(int dispenser, int type, int left, uint32_t time);
static volatile int *ticketsLeft;

static void updateTickets(void)
{
    static uint32_t last[DISPENSERS];
    uint32_t now = rtNowMs();

    if (!ticketEvent || !ticketsLeft)
        return;
    for (int i = 0; i < DISPENSERS; i++)
    {
        if (ticketsLeft[i] <= 0)
            last[i] = now;
        else if (now - last[i] >= TICKET_MS)
        {
            last[i] = now;
            ticketEvent(0x21 + i, 1, ticketsLeft[i] - 1, now);
        }
    }
}

// [Emulation] FREEPLAY over the operator menu's own free play adjustment
// (its value, off by default). Not set: the operator menu's.
static void updateFreeplay(void)
{
    if (getConfig()->freeplay != -1)
        *(volatile int *)0x086b2568 = getConfig()->freeplay != 0;
}

// The game window's own keys: those held, and a press since the last frame
// (one released before it still counts).
static unsigned int keysHeld;
static int keyPressed;

int rtRsDesktopKey(int key, int special, int held)
{
    static const char keys[] = {' ', '\r', 'z', 'Z', 'x', 'X'};

    if (special)
        return 0;
    for (unsigned int i = 0; i < sizeof(keys); i++)
    {
        // Both cases of a letter are one key.
        unsigned int bit = 1u << (i < 2 ? i : i / 2 + 1);
        if (key != keys[i])
            continue;
        if (held && !(keysHeld & bit))
            keyPressed = 1;
        keysHeld = held ? keysHeld | bit : keysHeld & ~bit;
        return 1;
    }
    return 0;
}

void rtRsIoFrame(JVSIO *io)
{
    static unsigned int lastPresses[2];
    static int down;
    int pressed = keyPressed, held = keysHeld != 0;

    updateFreeplay();
    updateTickets();
    if (!postEvent || !gameClock)
        return;
    keyPressed = 0;
    held |= (io->state.inputSwitch[PLAYER_1] & (BUTTON_START | BUTTON_1)) != 0;
    held |= desktopGamepadButton(SDL_GAMEPAD_BUTTON_SOUTH) || desktopGamepadButton(SDL_GAMEPAD_BUTTON_START);
    pressed |= rtSwitchTaps(io, PLAYER_1, BUTTON_START, &lastPresses[0]) > 0;
    pressed |= rtSwitchTaps(io, PLAYER_1, BUTTON_1, &lastPresses[1]) > 0;
    // The gamepad's coin and operator buttons (see rsSwitches).
    rtJammaDesktopSwitch(PLAYER_2, BUTTON_6, desktopGamepadButton(SDL_GAMEPAD_BUTTON_BACK));

    if (!down && (held || pressed))
    {
        down = 1;
        postEvent(EVENT_PUNCH, NULL, gameClock());
    }
    else if (down && !held)
    {
        down = 0;
        postEvent(EVENT_PUNCH_RELEASE, NULL, gameClock());
    }
}

void rtRsInstall(const RtGame *game)
{
    (void)game;
    *(void **)&postEvent = rtSymbol("PostInputEvent");
    *(void **)&gameClock = rtSymbol("GameClock");
    *(void **)&ticketEvent = rtSymbol("RIO_TicketEvent");
    ticketsLeft = rtSymbol("RIO_TicketsLeft");
    if (!postEvent || !gameClock || !ticketEvent || !ticketsLeft)
        log_error("Real Steel: punch button or tickets not installed");
    desktopGamepadEnable();
}
