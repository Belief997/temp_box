#include "app.h"
#include "battery.h"
#include "knob.h"
#include "led.h"
#include "thermal.h"
#include "power.h"
#include "tick.h"
#include "app_config.h"

typedef enum {
    APP_MODE_WARM = 0,
    APP_MODE_BOOST
} app_mode_t;

static app_mode_t s_mode = APP_MODE_WARM;
static bool s_session_active = false;
static uint32_t s_duration_ms = 0u;
static bool s_timer_started = false;
static uint32_t s_timer_elapsed = 0u;
static bool s_hold_active = false;
static uint32_t s_hold_elapsed = 0u;
static bool s_boot_led = false;
static uint32_t s_boot_start = 0u;
static uint32_t s_last_tick = 0u;
static uint32_t s_log_last = 0u;
static bool s_click_valid = false;
static uint32_t s_click_ms = 0u;
static bool s_battery_show_pending = false;

static uint32_t scale_time(uint32_t ms)
{
#if (TIME_SCALE > 1u)
    return ms / TIME_SCALE;
#else
    return ms;
#endif
}

static uint32_t knob_duration_ms(void)
{
    switch (knob_read()) {
    case KNOB_P1:
        return scale_time(DUR_P1_MS);
    case KNOB_P3:
        return scale_time(DUR_P3_MS);
    case KNOB_P2:
    default:
        return scale_time(DUR_P2_MS);
    }
}

static void session_start(void)
{
    s_mode = APP_MODE_WARM;
    s_session_active = true;
    s_duration_ms = knob_duration_ms();
    s_timer_started = false;
    s_timer_elapsed = 0u;
    thermal_set_mode(TEMP_MODE_WARM);
    LOG("SESSION %ums\r\n", (unsigned)s_duration_ms);
}

void app_init(void)
{
    key_suppress_until_release();
    s_last_tick = tick_ms();
    s_boot_start = tick_ms();
    s_log_last = tick_ms();
    s_boot_led = true;
    s_click_valid = false;
    s_battery_show_pending = false;
    s_hold_active = false;
    s_hold_elapsed = 0u;

    led_set_mode(LED_MODE_BOOT, LED_COLOR_WHITE);
    battery_request();
    session_start();
}

static void boost_retrigger(void)
{
    if (thermal_temp_c() >= TEMP_BOOST_HIGH_C) {
        s_hold_active = true;
        s_hold_elapsed = 0u;
    } else {
        s_hold_active = false;
        s_hold_elapsed = 0u;
    }
    thermal_set_mode(TEMP_MODE_BOOST);
}

void app_on_key(key_event_t ev)
{
    uint32_t now = tick_ms();

    if (ev == KEY_LONG) {
        if (s_click_valid && (uint32_t)(now - s_click_ms) <= POWER_WINDOW_MS) {
            LOG("KEY OFF\r\n");
            power_shutdown();
        }
        s_click_valid = false;

        if (s_mode == APP_MODE_WARM) {
            s_mode = APP_MODE_BOOST;
            s_hold_active = false;
            s_hold_elapsed = 0u;
            thermal_set_mode(TEMP_MODE_BOOST);
            LOG("BOOST START\r\n");
            led_flash_once(LED_COLOR_RED);
        } else {
            boost_retrigger();
            LOG("BOOST RETRIGGER\r\n");
            led_flash_once(LED_COLOR_RED);
        }
        return;
    }

    if (ev == KEY_CLICK) {
        s_click_valid = true;
        s_click_ms = now;
        if (s_mode == APP_MODE_WARM) {
            session_start();
            LOG("SESSION RESET\r\n");
            led_flash_once(LED_COLOR_ORANGE);
        } else {
            boost_retrigger();
            LOG("BOOST RETRIGGER CLICK\r\n");
            led_flash_once(LED_COLOR_RED);
        }
        return;
    }

    if (ev == KEY_DOUBLE) {
        s_click_valid = false;
        if (battery_has_value()) {
            led_flash_battery(battery_level());
            LOG("BAT SHOW %umV\r\n", (unsigned)battery_mv());
        } else {
            s_battery_show_pending = true;
            battery_request();
            LOG("BAT MEASURE\r\n");
        }
    }
}

void app_task(void)
{
    uint32_t now = tick_ms();
    uint32_t dt = (uint32_t)(now - s_last_tick);
    key_event_t ev;

    s_last_tick = now;
    if (dt > 500u) {
        dt = 500u;
    }

    while ((ev = key_get_event()) != KEY_NONE) {
        app_on_key(ev);
    }

    if (s_boot_led && thermal_has_sample() &&
        (uint32_t)(now - s_boot_start) >= LED_BOOT_MIN_MS) {
        s_boot_led = false;
    }

    if (battery_take_done() && s_battery_show_pending) {
        s_battery_show_pending = false;
        led_flash_battery(battery_level());
    }

    if (s_mode == APP_MODE_WARM && s_session_active &&
        s_timer_started && s_duration_ms > 0u) {
        s_timer_elapsed += dt;
        if (s_timer_elapsed >= s_duration_ms) {
            LOG("TIMER END\r\n");
            power_shutdown();
        }
    }

    if (s_mode == APP_MODE_BOOST && s_hold_active) {
        s_hold_elapsed += dt;
        if (s_hold_elapsed >= scale_time(BOOST_HOLD_MS)) {
            LOG("BOOST END %us\r\n", (unsigned)(s_hold_elapsed / 1000u));
            s_hold_active = false;
            session_start();
        }
    }

    if (thermal_take_upper_event()) {
        if (s_mode == APP_MODE_WARM && s_session_active &&
            !s_timer_started && s_duration_ms > 0u) {
            s_timer_started = true;
            s_timer_elapsed = 0u;
            LOG("TIMER START\r\n");
        } else if (s_mode == APP_MODE_BOOST && !s_hold_active) {
            s_hold_active = true;
            s_hold_elapsed = 0u;
            LOG("BOOST HOLD %us\r\n", (unsigned)(scale_time(BOOST_HOLD_MS) / 1000u));
        }
    }

    /* Boot indication has top priority, then battery/flash busy */
    if (s_boot_led) {
        if (!led_busy()) {
            led_set_mode(LED_MODE_BOOT, LED_COLOR_WHITE);
        }
    } else if (!led_busy()) {
        led_color_t zone_color;
        temp_zone_t zone = thermal_zone();

        if (zone == TEMP_ZONE_BELOW) {
            zone_color = LED_COLOR_BLUE;
        } else if (zone == TEMP_ZONE_ABOVE) {
            zone_color = LED_COLOR_RED;
        } else {
            zone_color = LED_COLOR_GREEN;
        }

        if (thermal_fault()) {
            led_set_mode(LED_MODE_IDLE, LED_COLOR_RED);
        } else if (thermal_heater_on()) {
            led_set_mode(LED_MODE_HEAT, zone_color);
        } else if (s_mode == APP_MODE_BOOST && s_hold_active) {
            led_set_mode(LED_MODE_FAST, zone_color);
        } else {
            led_set_mode(LED_MODE_IDLE, zone_color);
        }
    }

    /* 1s status log: set duration and current duration */
    if (tick_elapsed(&s_log_last, 1000u) && thermal_has_sample()) {
        uint32_t set_s;
        uint32_t cur_s = 0u;
        bool cur_valid = false;

        if (s_mode == APP_MODE_BOOST) {
            set_s = scale_time(BOOST_HOLD_MS) / 1000u;
            if (s_hold_active) {
                cur_s = s_hold_elapsed / 1000u;
                cur_valid = true;
            }
        } else {
            set_s = s_duration_ms / 1000u;
            if (s_timer_started && s_duration_ms > 0u) {
                cur_s = s_timer_elapsed / 1000u;
                cur_valid = true;
            }
        }

        if (cur_valid) {
            LOG("TEMP %dC TGT %d-%d HEAT %d SET %us CUR %us\r\n",
                (int)thermal_temp_c(), (int)thermal_target_low(),
                (int)thermal_target_high(), (int)thermal_heater_on(),
                (unsigned)set_s, (unsigned)cur_s);
        } else {
            LOG("TEMP %dC TGT %d-%d HEAT %d SET %us CUR --\r\n",
                (int)thermal_temp_c(), (int)thermal_target_low(),
                (int)thermal_target_high(), (int)thermal_heater_on(),
                (unsigned)set_s);
        }
    }
}
