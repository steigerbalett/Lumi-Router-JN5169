/**
 * @file  app_link_cost.c
 * @brief Rates the radio links to other devices
 * @details Zigbee routers pick their routes by adding up link costs, 1 for the best
 * link up to 7 for the worst, and tell their neighbours the cost of receiving them.
 * The stack rates everything from LQI 51 as 1. On JN5169 that is about -81 dBm, so a
 * link that is about to break looks as good as one in the same room, and neighbours
 * send their messages through this router although better ways exist. Each of these
 * messages can get lost on its next hop.
 *
 * So only strong links cost 1 here. From LQI 50 down the values are those of the
 * stack: its limits for joining (3), for routes (4) and for the packet filter (5)
 * stay where they are, and no link that could be used before is lost.
 */

#include <jendefs.h>

/* Application */
#include "app_link_cost.h"

/* SDK JN-SW-4170 */
#include "zps_nwk_nib.h"

/* Documented by NXP (JN-UG-3113, 5.10.3) and part of the library, but missing in the
 * headers of this SDK. */
extern PUBLIC void ZPS_vNwkLinkCostCallbackRegister(void *pvFn);

PRIVATE uint8 APP_u8LinkCost(uint8 u8Lqi);

/**
 * @brief Registers the rating. Call before ZPS_eAplAfInit().
 */
PUBLIC void APP_vLinkCostInit(void)
{
    ZPS_vNwkLinkCostCallbackRegister((void *)APP_u8LinkCost);
}

/**
 * @brief Turns the signal strength of a neighbour into a link cost.
 * @details JN5169: power in dBm = (7 * LQI - 1970) / 20, approximately.
 */
PRIVATE uint8 APP_u8LinkCost(uint8 u8Lqi)
{
    if (u8Lqi >= 90U) { /* -67 dBm */
        return 1U;
    }
    if (u8Lqi >= 70U) { /* -74 dBm */
        return 2U;
    }
    if (u8Lqi >= 41U) { /* -84 dBm */
        return 3U;
    }
    if (u8Lqi >= 39U) {
        return 4U;
    }
    if (u8Lqi >= 36U) {
        return 5U;
    }
    if (u8Lqi >= 25U) {
        return 6U;
    }
    return 7U;
}
