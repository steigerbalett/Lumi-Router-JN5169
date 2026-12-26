/**
 * @file  app_heartbeat.h
 * @brief Regular sign of life to the coordinator
 */

#ifndef APP_HEARTBEAT_H
#define APP_HEARTBEAT_H

#include <jendefs.h>

#define HEARTBEAT_NO_ANSWER_YET 0xFFU

PUBLIC void APP_vHeartbeatInit(void);
PUBLIC void APP_cbTimerHeartbeat(void *pvParam);
PUBLIC void APP_vHeartbeatAnswered(void);
PUBLIC uint8 APP_u8GetMissedHeartbeats(void);

#endif /* APP_HEARTBEAT_H */
