#include "key.h"
#include "board.h"
#include "tick.h"
#include "app_config.h"

static uint8_t s_raw = 0u;
static uint8_t s_stable = 0u;
static bool s_pressed = false;
static bool s_in_press = false;
static bool s_long_sent = false;
static bool s_pending_click = false;
static bool s_click_valid = false;
static uint32_t s_press_ms = 0u;
static uint32_t s_last_click_ms = 0u;
static key_event_t s_event = KEY_NONE;

static uint8_t debounce_scans(void)
{
    uint8_t scans = (uint8_t)(KEY_DEBOUNCE_MS / KEY_SCAN_MS);

    return scans ? scans : 1u;
}

void key_init(void)
{
    bool pressed = board_key_pressed();

    /* Ignore a key already held at init until it is released */
    s_raw = pressed ? 1u : 0u;
    s_stable = debounce_scans();
    s_pressed = pressed;
    s_in_press = pressed;
    s_long_sent = pressed;
    s_pending_click = false;
    s_click_valid = false;
    s_event = KEY_NONE;
}

void key_suppress_until_release(void)
{
    bool pressed = board_key_pressed();

    /* Ignore current press until release (e.g. after power-on hold) */
    s_raw = pressed ? 1u : 0u;
    s_stable = debounce_scans();
    s_pressed = pressed;
    s_in_press = pressed;
    s_long_sent = pressed;
    s_pending_click = false;
    s_click_valid = false;
    s_event = KEY_NONE;
}

void key_task(void)
{
    uint32_t now = tick_ms();
    uint8_t raw = board_key_pressed() ? 1u : 0u;

    if (raw == s_raw) {
        if (s_stable < debounce_scans()) {
            s_stable++;
        }
    } else {
        s_raw = raw;
        s_stable = 0u;
    }

    if (s_stable >= debounce_scans() && s_pressed != (raw != 0u)) {
        s_pressed = (raw != 0u);
        if (s_pressed) {
            s_in_press = true;
            s_press_ms = now;
            s_long_sent = false;
        } else {
            s_in_press = false;
            if (!s_long_sent) {
                if (s_pending_click &&
                    (uint32_t)(now - s_last_click_ms) <= KEY_DOUBLE_MS) {
                    s_pending_click = false;
                    s_click_valid = false;
                    s_event = KEY_DOUBLE;
                } else if (s_pending_click) {
                    /* Emit delayed click, queue this release as new click */
                    s_event = KEY_CLICK;
                    s_last_click_ms = now;
                    s_click_valid = true;
                } else {
                    s_pending_click = true;
                    s_last_click_ms = now;
                    s_click_valid = true;
                }
            }
        }
    }

    if (s_in_press && !s_long_sent &&
        (uint32_t)(now - s_press_ms) >= KEY_LONG_MS) {
        s_long_sent = true;
        if (s_click_valid &&
            (uint32_t)(now - s_last_click_ms) <= POWER_WINDOW_MS) {
            s_event = KEY_PAIR_LONG;
        } else {
            s_event = KEY_LONG;
        }
        s_pending_click = false;
        s_click_valid = false;
    }

    if (s_pending_click && !s_in_press &&
        (uint32_t)(now - s_last_click_ms) > KEY_CLICK_CONFIRM_MS) {
        s_pending_click = false;
        s_event = KEY_CLICK;
    }
}

key_event_t key_get_event(void)
{
    key_event_t ev = s_event;

    s_event = KEY_NONE;
    return ev;
}
