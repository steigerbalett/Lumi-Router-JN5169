/**
 * @file  app_frame_counter.h
 * @brief Keeps the outgoing network frame counter over a factory reset
 */

#ifndef APP_FRAME_COUNTER_H
#define APP_FRAME_COUNTER_H

#include <jendefs.h>

PUBLIC void APP_vFrameCounterInit(void);
PUBLIC void APP_vFrameCounterGuard(void);
PUBLIC void APP_vFrameCounterSave(void);
PUBLIC const char *APP_pcGetFrameCounter(void);

#endif /* APP_FRAME_COUNTER_H */
