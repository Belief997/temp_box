#ifndef APP_H
#define APP_H

#include "key.h"

void app_init(void);
void app_task(void);
void app_on_key(key_event_t ev);

#endif /* APP_H */
