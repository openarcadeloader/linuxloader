#include "handlebarBoard.h"

#include <SDL3/SDL.h>
#include <string.h>

#include "../../config/config.h"
#include "../../redirections/filesystemShared.h"
#include "forceFeedback.h"
#include "jvs.h"

// The motor board of the handlebar of Harley-Davidson: King of the Road, on
// the first serial port; without it the game stops on "Error 7703 Serial
// Initial".  One command of 4 bytes each frame: 0x80 | command, two values of
// 7 bits, the three xored (without the 0x80).  The board answers each one:
// first with a single status byte (0x00 ready, 0x44 busy), then, once asked
// by the command 0x7a, with 4 bytes of the same form: 0x94, the motor's
// position (14 bits).
//
// At start-up the game pushes the handlebar to one end, to the other and back
// to the middle, and saves the three values of its potentiometer (the third
// analog input; the steering of the bike itself is the second one).  The
// motor is moved here to let it find two real ends, then stays in the middle.
#define HANDLE_CMD_FORCE 0x04     // 0x80: none
#define HANDLE_CMD_VIBRATION 0x05 // speed, strength
#define HANDLE_CMD_ANSWERS 0x7a   // 0x10 to 0x17: 4 bytes from now on; 0: start-up over
#define HANDLE_CMD_EFFECT 0x7b    // a jolt
#define HANDLE_CMD_INIT 0x7c
#define HANDLE_CMD_POLL 0x7d
#define HANDLE_CMD_RESET 0x7f

#define STATUS_READY 0x00
#define STATUS_BUSY 0x44

// The potentiometer, 8 bits.
#define HANDLE_MIN 0x1a
#define HANDLE_MIDDLE 0x80
#define HANDLE_MAX 0xe6
#define HANDLE_STEP 3
// The motor's position for one step of the potentiometer.
#define POSITION_SCALE 8

#define VIBRATION_MAX 64.0f
#define VIBRATION_MS 500
#define JOLT_MS 120

extern uint32_t gId;
extern int hooks[DEVICE_COUNT];

static unsigned char reply[4];
static size_t replySize, replyLeft;
static int longAnswers, started;
static int handle = HANDLE_MIDDLE, force;
static float vibration;
static Uint64 rumbleUntil;

int handlebarBoardIsFd(int fd)
{
    return fd >= 0 && fd == hooks[SERIAL0] && gId == HARLEY_DAVIDSON_SBRG && getConfig()->emulateDriveboard;
}

static void rumble(float strength, int ms)
{
    sdlFfbRumble(strength, strength, ms);
    rumbleUntil = SDL_GetTicks() + ms;
}

static void setHandle(int value)
{
    handle = value < HANDLE_MIN ? HANDLE_MIN : value > HANDLE_MAX ? HANDLE_MAX : value;
    setAnalogue(ANALOGUE_3, handle * (getJVSIO()->analogueMax + 1) / 256);
}

static void command(int cmd, int a, int b)
{
    unsigned char status = STATUS_READY;

    switch (cmd)
    {
        case HANDLE_CMD_RESET:
            longAnswers = started = force = 0;
            vibration = 0.0f;
            setHandle(HANDLE_MIDDLE);
            break;
        case HANDLE_CMD_INIT:
            status = STATUS_BUSY;
            break;
        case HANDLE_CMD_FORCE:
            force = (a << 7 | b) - 0x80;
            break;
        case HANDLE_CMD_POLL:
            if (!started && force)
                setHandle(handle + (force > 0 ? -HANDLE_STEP : HANDLE_STEP));
            break;
        case HANDLE_CMD_ANSWERS:
            if (b >= 0x10 && b < 0x18)
                longAnswers = 1;
            else if (b == 0)
            {
                started = 1;
                setHandle(HANDLE_MIDDLE);
            }
            break;
        case HANDLE_CMD_VIBRATION:
        {
            float strength = b >= VIBRATION_MAX ? 1.0f : b / VIBRATION_MAX;
            if (strength != vibration)
                rumble(strength, strength > 0.0f ? VIBRATION_MS : 1);
            vibration = strength;
            break;
        }
        case HANDLE_CMD_EFFECT:
            rumble(1.0f, JOLT_MS);
            break;
    }

    // The game sends a vibration once, for as long as it lasts.
    if (vibration > 0.0f && SDL_GetTicks() + 50 >= rumbleUntil)
        rumble(vibration, VIBRATION_MS);

    if (longAnswers)
    {
        int position = handle * POSITION_SCALE;
        reply[0] = 0x94;
        reply[1] = position >> 7 & 0x7f;
        reply[2] = position & 0x7f;
        reply[3] = (reply[0] & 0x7f) ^ reply[1] ^ reply[2];
        replySize = 4;
    }
    else
    {
        reply[0] = status;
        replySize = 1;
    }
    replyLeft = replySize;
}

ssize_t handlebarBoardRead(int fd, void *buf, size_t count)
{
    (void)fd;
    if (count > replyLeft)
        count = replyLeft;
    memcpy(buf, reply + replySize - replyLeft, count);
    replyLeft -= count;
    return count;
}

ssize_t handlebarBoardWrite(int fd, const void *buf, size_t count)
{
    const unsigned char *bytes = buf;
    (void)fd;
    if (count == 4 && (bytes[0] & 0x80))
        command(bytes[0] & 0x7f, bytes[1] & 0x7f, bytes[2] & 0x7f);
    return count;
}
