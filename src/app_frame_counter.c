/**
 * @file  app_frame_counter.c
 * @brief Keeps the outgoing network frame counter over a factory reset
 * @details Every secured frame carries a counter. The other devices remember the
 * highest value they have seen from an address and drop frames that do not exceed
 * it, as a protection against replayed frames. The address of this router never
 * changes, so its counter must never start again either: after a pairing with a
 * counter of 0 the devices that still know the old value would ignore the router
 * until it has counted up to it, which takes hours or days. Zigbee 3.0 asks for
 * the same (Base Device Behaviour, reset to factory defaults).
 *
 * The stack stores its counter together with the network and loses it with it.
 * So this file keeps a record of its own that survives both ways to forget the
 * network, the leave request and the serial command. It is always ahead of the
 * counter: a start goes on from the stored value and never repeats one.
 */

#include <jendefs.h>

/* Application */
#include "PDM_IDs.h"
#include "app_frame_counter.h"
#include "app_pdm.h"

/* SDK JN-SW-4170 */
#include "dbg.h"
#include "zps_apl_af.h"
#include "zps_apl_zdo.h"
#include "zps_nwk_nib.h"

#ifndef TRACE_FRAME_COUNTER
#define TRACE_FRAME_COUNTER FALSE
#endif

#define APP_FRAME_COUNTER_MAGIC 0x4C524601UL /* LR + F (FrameCounter) + revision 1 */

/* The record is written again after half of this, every start skips at most this. */
#define FRAME_COUNTER_BLOCK 8192UL

/* Without a record the EEPROM was erased from outside or comes from a version that
 * has lost the counter at every pairing. Nobody knows how far it had been, so skip
 * more than such a router sends in months. 32 bits leave room for 4095 of these. */
#define FRAME_COUNTER_SKIP 0x00100000UL

typedef struct {
    APP_PDM_tsHeader sHeader;
    uint32 u32Reserved;
} APP_tsFrameCounterRecord;

PRIVATE uint32 *APP_pu32GetStackCounter(void);

PRIVATE uint32 u32Highest;  /* the counter must not fall below */
PRIVATE uint32 u32Reserved; /* as stored, no frame has carried this value yet */

/**
 * @brief Restores the counter. Call after the stack has loaded its own records.
 */
PUBLIC void APP_vFrameCounterInit(void)
{
    APP_tsFrameCounterRecord sRecord;

    u32Highest = *APP_pu32GetStackCounter();

    if (!APP_PDM_bReadRecord(PDM_ID_APP_FRAME_COUNTER, &sRecord, sizeof(sRecord), APP_FRAME_COUNTER_MAGIC)) {
        u32Highest += FRAME_COUNTER_SKIP;
    }
    else if (u32Highest < sRecord.u32Reserved) {
        u32Highest = sRecord.u32Reserved;
    }

    APP_vFrameCounterSave();
    APP_vFrameCounterGuard();
}

/**
 * @brief Takes care that the counter never falls and that the record stays ahead.
 * @details Called in the main loop, so it does not matter at which point of joining
 * or leaving the stack starts its counter again.
 */
PUBLIC void APP_vFrameCounterGuard(void)
{
    uint32 *pu32Counter = APP_pu32GetStackCounter();

    if (*pu32Counter < u32Highest) {
        DBG_vPrintf(TRACE_FRAME_COUNTER, "FC: %lu raised to %lu\n", *pu32Counter, u32Highest);
        *pu32Counter = u32Highest;
    }
    else {
        u32Highest = *pu32Counter;
    }

    if ((u32Highest + (FRAME_COUNTER_BLOCK / 2U)) > u32Reserved) {
        APP_vFrameCounterSave();
    }
}

/**
 * @brief Writes the record. Call when all records have been deleted.
 */
PUBLIC void APP_vFrameCounterSave(void)
{
    APP_tsFrameCounterRecord sRecord;

    u32Reserved = u32Highest + FRAME_COUNTER_BLOCK;
    sRecord.u32Reserved = u32Reserved;
    DBG_vPrintf(TRACE_FRAME_COUNTER, "FC: %lu, store %lu\n", u32Highest, u32Reserved);
    APP_PDM_bSaveRecord(PDM_ID_APP_FRAME_COUNTER, &sRecord, sizeof(sRecord), APP_FRAME_COUNTER_MAGIC);
}

/**
 * @brief Describes the counter as text for the serial command.
 */
PUBLIC const char *APP_pcGetFrameCounter(void)
{
    static char acCounter[] = "Counter: 0000000000";
    uint32 u32Rest;
    uint8 i;

    APP_vFrameCounterGuard();
    u32Rest = u32Highest;
    for (i = sizeof(acCounter) - 2U; i >= 9U; i--) {
        acCounter[i] = (char)('0' + (u32Rest % 10U));
        u32Rest /= 10U;
    }
    return acCounter;
}

/**
 * @brief Returns the place where the stack keeps its outgoing frame counter.
 */
PRIVATE uint32 *APP_pu32GetStackCounter(void)
{
    return &ZPS_psNwkNibGetHandle(ZPS_pvAplZdoGetNwkHandle())->sTbl.u32OutFC;
}
