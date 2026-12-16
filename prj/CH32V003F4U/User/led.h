#ifndef LED_H
#define LED_H

#include <stdbool.h>
#include "battery.h"

typedef enum {
    LED_COLOR_OFF = 0,
    LED_COLOR_RED,
    LED_COLOR_GREEN,
    LED_COLOR_BLUE,
    LED_COLOR_YELLOW
} led_color_t;

typedef enum {
    LED_MODE_OFF = 0,
    LED_MODE_BOOT,
    LED_MODE_IDLE,
    LED_MODE_HEAT,
    LED_MODE_FAST,
    LED_MODE_BAT_FLASH
} led_mode_t;

void led_init(void);
void led_set_mode(led_mode_t mode, led_color_t color);
void led_force_off(void);
void led_flash_battery(bat_level_t level);
bool led_battery_busy(void);
void led_task(void);

#endif /* LED_H */
