#include "motionBoard.h"

#include <string.h>

#include "../../config/config.h"
#include "../../redirections/filesystemShared.h"

// The motion control board of the moving Hummer cabinet (Hummer SDLX), on the
// second serial port.  The game sends it the cabinet's state every other
// frame (35 bytes or more: 0xc0, the state, the car's movements, a checksum)
// and, without an answer, stops on "Unable to conduct GAME BD - MOTION CONTROL
// BD communication connection".  At start-up it asks for the communication
// check only, and waits for the board to go on to the neutral position by
// itself, the seats centered.  The board's answer, 7 bytes:
//   0  0xc0
//   1  the state it is in, the game's own codes
//   2  bits 7-6 seat belts fastened (right, left), 5 motion stop button,
//      4 CAN error, 3 servo error, 2-0 the actuators (2 ready,
//      3 in position, 4 error)
//   3  bits 7-6 command error, 5-0 the floor sensors stepped on
//   4  its version, two digits
//   5  0
//   6  bytes 1 to 5 xored
#define REPLY_SIZE 7
#define ACTUATOR_READY 2
#define ACTUATOR_IN_POSITION 3
#define BOTH_BELTS (3 << 6)

#define STATE_COMMUNICATION_CHECK 0x01
#define STATE_NEUTRAL_POSITION 0x03
// Answers to the communication check before the neutral position (a second).
#define CHECK_ANSWERS 30

// The states with players on board: from the wait before the race to the
// "try again" screen, but the end of the game.  The belts are open in the
// others: the game asks the next players to fasten them again when it never
// saw them open.
#define STATE_PLAY_WAIT 0x22
#define STATE_GAME_END 0x25
#define STATE_TRY_AGAIN 0x2d

extern int hooks[DEVICE_COUNT];

static unsigned char reply[REPLY_SIZE];
static size_t replyLeft;
static int checkAnswers;

int motionboardIsFd(int fd)
{
    return fd >= 0 && fd == hooks[SERIAL1] && getConfig()->emulateMotionboard && getConfig()->gameGroup == GROUP_HUMMER;
}

ssize_t motionboardRead(int fd, void *buf, size_t count)
{
    (void)fd;
    if (count > replyLeft)
        count = replyLeft;
    memcpy(buf, reply + REPLY_SIZE - replyLeft, count);
    replyLeft -= count;
    return count;
}

ssize_t motionboardWrite(int fd, const void *buf, size_t count)
{
    const unsigned char *frame = buf;
    (void)fd;
    if (count < 2 || frame[0] != 0xc0)
        return count;

    unsigned char state = frame[1];
    int onBoard = state >= STATE_PLAY_WAIT && state <= STATE_TRY_AGAIN && state != STATE_GAME_END;
    // An answer half read goes first; the game's next frame gets the new state.
    if (replyLeft != 0 && replyLeft != REPLY_SIZE)
        return count;

    int actuators = ACTUATOR_IN_POSITION;
    if (state != STATE_COMMUNICATION_CHECK)
        checkAnswers = 0;
    else if (checkAnswers < CHECK_ANSWERS)
    {
        checkAnswers++;
        actuators = ACTUATOR_READY;
    }
    else
        state = STATE_NEUTRAL_POSITION;

    reply[0] = 0xc0;
    reply[1] = state;
    reply[2] = (onBoard ? BOTH_BELTS : 0) | actuators;
    reply[3] = 0;
    reply[4] = 0x10;
    reply[5] = 0;
    reply[6] = reply[1] ^ reply[2] ^ reply[3] ^ reply[4] ^ reply[5];
    replyLeft = REPLY_SIZE;
    return count;
}
