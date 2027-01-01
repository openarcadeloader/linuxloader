// Ghostbusters Arcade: enable its IR backend without its gun calibration, handle an absent shader backup
// listed in the shipping integrity manifest, and give its memory pools room
// for the test menu's saves.

#include <errno.h>
#include <limits.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>

#include "rawthrills.h"
#include "../log/log.h"

static int (*inputInitOrig)(int flags);
static int (*checkFileOrig)(const char *path, void *buffer, int length);

static int inputInit(int flags)
{
    // This build requests 0x482 even though its default gun map needs IR.
    return inputInitOrig(flags | 4);
}

// The developers' mouse option, asked by the boot's gun calibration and by
// the guns' connection test (always connected here): yes. The calibration is
// for the cabinet's ball shooters. Without a saved one for both guns it takes
// the screen at each start (openarcadeloader issue #168), and a saved one
// keeps the aim within 0.1..0.9 of the screen, turned around when its bounds
// are backwards. The loader's guns point where they aim already: their slots
// answer 0..1 (Y up, see rtIo.c's irGunAim), whatever the saves hold.
#define GB_GUN_SLOT 0x181
static int (*ioSetInputRange)(int id, float low, float high);

static int noMountedGuns(void)
{
    for (int axis = 0; axis < 4; axis++)
        ioSetInputRange(GB_GUN_SLOT + axis, 0.f, 1.f);
    return 1;
}

// The "NUMBER OF PLAYERS" page (data/programs/nump_sel): its auto2Ppicker
// sets this trigger as soon as the other side can pay, which free play always
// can: a player alone got a two player game, player 2's crosshair on the
// screen (openarcadeloader issue #168). In free play the page waits for the
// player's choice instead. With coins the game's rule stays.
static int (*setTriggerOrig)(int scope, const char *name);
static int (*adjGetValue)(const char *group, const char *name);

static int setTrigger(int scope, const char *name)
{
    if (name && !strcmp(name, "AUTOPICK_2P") && adjGetValue("playerCost", "freeplay"))
        return 0;
    return setTriggerOrig(scope, name);
}

static int checkFile(const char *path, void *buffer, int length)
{
    static const char backup[] = "/pm/g6/ghostb/data/prod/shaders/shader7_sk/vert.gls.bak";
    char local[PATH_MAX];

    // Only the checksum-only request for this unused, missing backup is
    // exempt. A present backup and every runtime asset are still checked.
    if (path && !buffer && !strcmp(path, backup))
    {
        int n = snprintf(local, sizeof(local), "%s/%s", rtGameDir(), backup + 4);
        if (n > 0 && n < (int)sizeof(local) && access(local, F_OK) != 0 && errno == ENOENT)
            return 0;
    }
    return checkFileOrig(path, buffer, length);
}

// The engine's memory pools (MMS_Init, 0x80d0420, from 0x807f219): block
// counts per class at 0x8a75060, for the sizes at 0x8a75020 (32 bytes to
// 512 KB). They never grow, and a class that is full hands the request up
// the ladder: the boot already fills the 32, 64 and 512 byte classes, and
// the test menu's save (its audit XML trees, recenthistory's 7000 nodes)
// then takes a 512 KB block per small object until that class is empty too
// and MMS_Alloc retries forever ("could not find requested 1 blocks in pool
// 524288"): the game hangs on save. The five small classes get 4 times their
// blocks (about 74 MB more): nothing overflows at boot or on save any more.
// Not much further: a class holds at most 63 sub pools of 8192 blocks, which
// the 64 byte class (81920 blocks) passes at 7 times.
#define GB_POOL_COUNTS 0x08a75060u
#define GB_SMALL_CLASSES 5

static void growSmallPools(void)
{
    volatile uint32_t *counts = (volatile uint32_t *)(uintptr_t)GB_POOL_COUNTS;
    for (int i = 0; i < GB_SMALL_CLASSES; i++)
        counts[i] *= 4;
}

void rtGbInstall(const RtGame *game)
{
    (void)game;
    growSmallPools();
    inputInitOrig = rtTrampoline("InputInit", 6);
    if (!inputInitOrig || rtDetour("InputInit", inputInit) != 0)
        log_error("Ghostbusters: IR input backend could not be enabled");
    *(void **)&ioSetInputRange = rtSymbol("io_set_input_range");
    if (!ioSetInputRange || rtDetour("NoMountedGuns", noMountedGuns) != 0)
        log_error("Ghostbusters: the cabinet's gun calibration could not be left out");
    *(void **)&adjGetValue = rtSymbol("AdjGetValue");
    // push ebp; mov esp,ebp; push edi; push esi; push ebx.
    setTriggerOrig = rtTrampoline("SetTrigger", 6);
    if (!adjGetValue || !setTriggerOrig || rtDetour("SetTrigger", setTrigger) != 0)
        log_error("Ghostbusters: free play's choice of 1 or 2 players could not be kept");
    // push ebp; mov esp,ebp; sub $0x1d8,esp (9 whole bytes).
    checkFileOrig = rtTrampoline("CheckFileIntegrity", 9);
    if (!checkFileOrig || rtDetour("CheckFileIntegrity", checkFile) != 0)
        log_error("Ghostbusters: missing shader backup exception could not be installed");
}
