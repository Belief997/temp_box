#include "led.h"
#include "board.h"
#include "tick.h"
#include "app_config.h"

static led_mode_t s_mode = LED_MODE_OFF;
static led_color_t s_color = LED_COLOR_OFF;
static uint32_t s_start = 0u;
static bool s_done = false;

static void write_color(led_color_t color)
{
    BitAction r = (color == LED_COLOR_RED || color == LED_COLOR_YELLOW ||
                   color == LED_COLOR_ORANGE || color == LED_COLOR_WHITE) ? Bit_SET : Bit_RESET;
    BitAction g = (color == LED_COLOR_GREEN || color == LED_COLOR_YELLOW ||
                   color == LED_COLOR_ORANGE || color == LED_COLOR_WHITE) ? Bit_SET : Bit_RESET;
    BitAction b = (color == LED_COLOR_BLUE || color == LED_COLOR_WHITE) ? Bit_SET : Bit_RESET;

    GPIO_WriteBit(LED_R_PORT, LED_R_PIN, r);
    GPIO_WriteBit(LED_G_PORT, LED_G_PIN, g);
    GPIO_WriteBit(LED_B_PORT, LED_B_PIN, b);
}

void led_init(void)
{
    write_color(LED_COLOR_OFF);
    s_mode = LED_MODE_OFF;
    s_color = LED_COLOR_OFF;
    s_done = false;
}

void led_set_mode(led_mode_t mode, led_color_t color)
{
    if (mode == s_mode && color == s_color && mode != LED_MODE_BAT_FLASH) {
        return;
    }
    s_mode = mode;
    s_color = color;
    s_start = tick_ms();
    s_done = false;
}

void led_force_off(void)
{
    s_mode = LED_MODE_OFF;
    s_color = LED_COLOR_OFF;
    s_done = false;
    write_color(LED_COLOR_OFF);
}

void led_flash_once(led_color_t color)
{
    s_mode = LED_MODE_ONCE;
    s_color = color;
    s_start = tick_ms();
    s_done = false;
}

void led_flash_battery(bat_level_t level)
{
    led_color_t color;

    if (level == BAT_LEVEL_LOW) {
        color = LED_COLOR_RED;
    } else if (level == BAT_LEVEL_HIGH) {
        color = LED_COLOR_GREEN;
    } else {
        color = LED_COLOR_YELLOW;
    }
    led_set_mode(LED_MODE_BAT_FLASH, color);
}

bool led_busy(void)
{
    return (s_mode == LED_MODE_BAT_FLASH || s_mode == LED_MODE_ONCE) && !s_done;
}

void led_task(void)
{
    uint32_t el = tick_ms() - s_start;
    bool on = false;

    switch (s_mode) {
    case LED_MODE_OFF:
        write_color(LED_COLOR_OFF);
        break;

    case LED_MODE_BOOT:
        write_color(LED_COLOR_WHITE);
        break;

    case LED_MODE_IDLE:
        on = (el % LED_SLOW_PERIOD_MS) < LED_SLOW_ON_MS;
        write_color(on ? s_color : LED_COLOR_OFF);
        break;

    case LED_MODE_HEAT:
        write_color(s_color);
        break;

    case LED_MODE_FAST:
        on = (el % LED_FAST_PERIOD_MS) < LED_FAST_ON_MS;
        write_color(on ? s_color : LED_COLOR_OFF);
        break;

    case LED_MODE_BAT_FLASH:
    {
        uint32_t pulse = BAT_FLASH_ON_MS + BAT_FLASH_OFF_MS;
        if (el >= (BAT_FLASH_TIMES * pulse)) {
            write_color(LED_COLOR_OFF);
            s_done = true;
        } else {
            on = (el % pulse) < BAT_FLASH_ON_MS;
            write_color(on ? s_color : LED_COLOR_OFF);
        }
        break;
    }

    case LED_MODE_ONCE:
        if (el < LED_FLASH_MS) {
            write_color(s_color);
        } else {
            write_color(LED_COLOR_OFF);
            s_done = true;
        }
        break;

    default:
        write_color(LED_COLOR_OFF);
        break;
    }
}

