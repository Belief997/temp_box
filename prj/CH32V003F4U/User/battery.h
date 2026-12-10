#ifndef BATTERY_H
#define BATTERY_H

#include <stdbool.h>
#include <stdint.h>

typedef enum {
    BAT_LEVEL_LOW = 0,
    BAT_LEVEL_MID,
    BAT_LEVEL_HIGH
} bat_level_t;

void battery_init(void);
void battery_task(void);
void battery_request(void);
void battery_force_off(void);

bool battery_has_value(void);
bool battery_take_done(void);
uint16_t battery_mv(void);
bat_level_t battery_level(void);

#endif /* BATTERY_H */
