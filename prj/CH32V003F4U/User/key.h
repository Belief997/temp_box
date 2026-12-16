#ifndef KEY_H
#define KEY_H

#include <stdbool.h>

typedef enum {
    KEY_NONE = 0,
    KEY_CLICK,
    KEY_DOUBLE,
    KEY_LONG,
    KEY_PAIR_LONG
} key_event_t;

void key_init(void);
void key_suppress_until_release(void);
void key_task(void);
key_event_t key_get_event(void);

#endif /* KEY_H */
