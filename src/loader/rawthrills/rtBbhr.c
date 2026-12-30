// Big Buck Hunter Reloaded's guns never need a calibration here (rtIo.c
// answers their aim), but with none ever saved the game asks for one: its boot
// (0x80f2dc0) runs SetupWizardProc (calibration, monitor latency, colours),
// then GunCalProc (0x80f2410), at every start, and the attract mode writes
// "GUN NOT CALIBRATED!". All of them look at the word at 0x48 of the audit
// records gun0Calibration and gun1Calibration, set while they are the game's
// defaults: cleared, the defaults count as a saved calibration. The operator
// menu keeps its setup wizard and calibration.

#include <stdint.h>
#include <string.h>

#include "rawthrills.h"
#include "../log/log.h"

#define GUN_CALIBRATION_IS_DEFAULT 0x48

static unsigned char *(*auditRecordOrig)(const char *name);

static unsigned char *auditRecord(const char *name)
{
    unsigned char *record = auditRecordOrig(name);
    if (record && name && (!strcmp(name, "gun0Calibration") || !strcmp(name, "gun1Calibration")))
        *(uint32_t *)(record + GUN_CALIBRATION_IS_DEFAULT) = 0;
    return record;
}

static void installRecords(size_t prologue)
{
    *(void **)&auditRecordOrig = rtTrampoline("AuditRecord", prologue);
    if (!auditRecordOrig || rtDetour("AuditRecord", auditRecord) != 0)
        log_error("Raw Thrills: gun calibration records not answered, the setup wizard stays");
}

void rtBbhrInstall(const RtGame *game)
{
    (void)game;
    // "push %ebx; sub $0x18,%esp; mov 0x20(%esp),%ebx"
    installRecords(8);
}

// Aliens Armageddon has the same records and word: its boot (v4.00: 0x807eb95)
// asks for each gun's trigger and targets while they are the defaults.
void rtAaInstall(const RtGame *game)
{
    (void)game;
    // "push %ebp; mov %esp,%ebp; sub $0x18,%esp"
    installRecords(6);
}
