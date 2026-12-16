#ifndef THERMAL_H
#define THERMAL_H

#include <stdbool.h>
#include <stdint.h>

typedef enum {
    TEMP_MODE_OFF = 0,
    TEMP_MODE_WARM,
    TEMP_MODE_BOOST
} temp_mode_t;

typedef enum {
    TEMP_ZONE_BELOW = 0,
    TEMP_ZONE_IN,
    TEMP_ZONE_ABOVE
} temp_zone_t;

void thermal_init(void);
void thermal_set_mode(temp_mode_t mode);
void thermal_task(void);

bool thermal_heater_on(void);
bool thermal_has_sample(void);
bool thermal_fault(void);
int16_t thermal_temp_c(void);
int8_t thermal_target_low(void);
int8_t thermal_target_high(void);
temp_zone_t thermal_zone(void);
bool thermal_take_upper_event(void);

#endif /* THERMAL_H */
