/**
 * @file  app_heartbeat.c
 * @brief Regular sign of life to the coordinator
 * @details The node state only tells that the router has once joined a network.
 * It does not change when the router and the coordinator cannot hear each other
 * any more. Zigbee2MQTT asks a router it has not heard of for 10 minutes and
 * marks it as offline when there is no answer. So the router reports its device
 * temperature to the coordinator every 4 minutes, in addition to the configured
 * reports, and counts how often that has not been acknowledged. When the
 * coordinator has answered before and stays silent for half an hour, the router
 * restarts: that brings back lost routes and message buffers and keeps the
 * network, the bindings and the children.
 */

#include <jendefs.h>

/* Generated */
#include "pdum_gen.h"
#include "zps_gen.h"

/* Application */
#include "app_heartbeat.h"
#include "app_main.h"
#include "app_router_node.h"
#include "app_zcl_task.h"

/* SDK JN-SW-4170 */
#include "AppHardwareApi.h"
#include "DeviceTemperatureConfiguration.h"
#include "ZTimer.h"
#include "dbg.h"
#include "pdum_apl.h"
#include "zcl.h"
#include "zcl_customcommand.h"

#ifndef TRACE_HEARTBEAT
#define TRACE_HEARTBEAT FALSE
#endif

#define HEARTBEAT_FIRST_TIME ZTIMER_TIME_SEC(10)
#define HEARTBEAT_TIME       ZTIMER_TIME_SEC(240)

/* 32 minutes without an answer */
#define HEARTBEAT_MISSED_MAX 8U

#define COORDINATOR_ADDRESS  0x0000U
#define COORDINATOR_ENDPOINT 1U

PRIVATE void APP_vSendHeartbeat(void);

PRIVATE uint8 u8Missed;
PRIVATE bool_t bWaiting = FALSE;
PRIVATE bool_t bAnswered = FALSE;

/**
 * @brief Starts the heartbeat timer
 */
PUBLIC void APP_vHeartbeatInit(void)
{
    ZTIMER_eStart(u8TimerHeartbeat, HEARTBEAT_FIRST_TIME);
}

/**
 * @brief Callback for the heartbeat timer
 */
PUBLIC void APP_cbTimerHeartbeat(void *pvParam)
{
    (void)pvParam;

    if (!APP_bIsJoined()) {
        u8Missed = 0U;
        bWaiting = FALSE;
        bAnswered = FALSE;
        ZTIMER_eStart(u8TimerHeartbeat, HEARTBEAT_FIRST_TIME);
        return;
    }

    if (bWaiting && (u8Missed < HEARTBEAT_MISSED_MAX)) {
        u8Missed++;
        DBG_vPrintf(TRACE_HEARTBEAT, "Heartbeat: No answer, missed=%d\n", u8Missed);
    }

    /* Only once the coordinator has answered since the start: when it is
     * switched off, one restart is enough. */
    if (bAnswered && (u8Missed >= HEARTBEAT_MISSED_MAX)) {
        DBG_vPrintf(TRACE_HEARTBEAT, "Heartbeat: Restart\n");
        vAHI_SwReset();
    }

    bWaiting = TRUE;
    APP_vSendHeartbeat();
    ZTIMER_eStart(u8TimerHeartbeat, HEARTBEAT_TIME);
}

/**
 * @brief Notes that the coordinator has acknowledged a message of this router
 */
PUBLIC void APP_vHeartbeatAnswered(void)
{
    u8Missed = 0U;
    bWaiting = FALSE;
    bAnswered = TRUE;
}

/**
 * @brief Returns the number of heartbeats in a row without an answer, or
 * HEARTBEAT_NO_ANSWER_YET when it is too early to tell.
 */
PUBLIC uint8 APP_u8GetMissedHeartbeats(void)
{
    return (!bAnswered && (u8Missed == 0U)) ? HEARTBEAT_NO_ANSWER_YET : u8Missed;
}

/**
 * @brief Reports the device temperature to the coordinator
 */
PRIVATE void APP_vSendHeartbeat(void)
{
    tsZCL_Address sAddress = {.eAddressMode = E_ZCL_AM_SHORT,
                              .uAddress.u16DestinationAddress = COORDINATOR_ADDRESS};
    PDUM_thAPduInstance hAPduInst = PDUM_hAPduAllocateAPduInstance(apduZCL);

    if (hAPduInst == PDUM_INVALID_HANDLE) {
        /* Counts as missed at the next heartbeat. */
        DBG_vPrintf(TRACE_HEARTBEAT, "Heartbeat: No message buffer\n");
        return;
    }

    /* eZCL_ReportAttribute() cannot be used here: it refuses every attribute that
     * the table of the SDK does not mark as reportable, and the device temperature
     * is not marked. */
    uint16 u16Size = u16ZCL_WriteCommandHeader(hAPduInst,
                                               eFRAME_TYPE_COMMAND_ACTS_ACCROSS_ENTIRE_PROFILE,
                                               FALSE, /* not manufacturer specific */
                                               0U,
                                               TRUE,  /* from the server to the client */
                                               FALSE, /* the coordinator may send a default response */
                                               u8GetTransactionSequenceNumber(),
                                               E_ZCL_REPORT_ATTRIBUTES);

    u16Size += PDUM_u16APduInstanceWriteNBO(
        hAPduInst,
        u16Size,
        "hbh",
        E_CLD_DEVTEMPCFG_ATTR_ID_CURRENT_TEMPERATURE,
        E_ZCL_INT16,
        sLumiRouter.sDeviceTemperatureConfigurationServerCluster.i16CurrentTemperature);

    /* Releases the buffer when sending has failed. */
    teZCL_Status eStatus = eZCL_TransmitDataRequest(hAPduInst,
                                                    u16Size,
                                                    LUMIROUTER_APPLICATION_ENDPOINT,
                                                    COORDINATOR_ENDPOINT,
                                                    GENERAL_CLUSTER_ID_DEVICE_TEMPERATURE_CONFIGURATION,
                                                    &sAddress);
    if (eStatus != E_ZCL_SUCCESS) {
        DBG_vPrintf(TRACE_HEARTBEAT, "Heartbeat: Error status=%x\n", eStatus);
    }
}
