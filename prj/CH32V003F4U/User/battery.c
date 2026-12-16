#include "battery.h"
#include "adc.h"
#include "tick.h"
#include "thermal.h"
#include "app_config.h"
#include "board.h"

static bool s_measuring = false;
static bool s_has_value = false;
static bool s_request = false;
static bool s_done = false;
static uint16_t s_mv = 0u;
static bat_level_t s_level = BAT_LEVEL_MID;
static uint32_t s_settle_start = 0u;
static uint32_t s_period_start = 0u;

static void measure_start(void)
{
    GPIO_WriteBit(BAT_CTRL_PORT, BAT_CTRL_PIN, Bit_SET);
    s_settle_start = tick_ms();
    s_measuring = true;
    s_request = false;
}

void battery_init(void)
{
    GPIO_WriteBit(BAT_CTRL_PORT, BAT_CTRL_PIN, Bit_RESET);
    s_period_start = tick_ms();
}

void battery_request(void)
{
    s_request = true;
}

void battery_force_off(void)
{
    GPIO_WriteBit(BAT_CTRL_PORT, BAT_CTRL_PIN, Bit_RESET);
    s_measuring = false;
}

void battery_task(void)
{
    uint32_t now = tick_ms();

    if (s_measuring) {
        uint16_t adc;
        uint32_t mv;
        uint32_t ratio_num;
        uint32_t ratio_den;

        if ((uint32_t)(now - s_settle_start) < BAT_SETTLE_MS) {
            return;
        }

        adc = adc_read_avg(ADC_CH_BAT, BAT_SAMPLE_N);
        GPIO_WriteBit(BAT_CTRL_PORT, BAT_CTRL_PIN, Bit_RESET);

        /* Reduce divider ratio to avoid 32-bit overflow */
        ratio_num = (BAT_DIV_TOP_OHM + BAT_DIV_BOT_OHM) / 1000u;
        ratio_den = BAT_DIV_BOT_OHM / 1000u;
        mv = (uint32_t)adc * VDD_MV * ratio_num / (ratio_den * ADC_FULL);
        s_mv = (uint16_t)mv;

        if (s_mv < BAT_LOW_MV) {
            s_level = BAT_LEVEL_LOW;
        } else if (s_mv >= BAT_HIGH_MV) {
            s_level = BAT_LEVEL_HIGH;
        } else {
            s_level = BAT_LEVEL_MID;
        }

        s_has_value = true;
        s_done = true;
        s_measuring = false;
        s_period_start = now;
        LOG("BAT raw=%u %umV LV %d\r\n", (unsigned)adc, (unsigned)s_mv, (int)s_level);
        return;
    }

    if (s_request) {
        measure_start();
        return;
    }

    if ((uint32_t)(now - s_period_start) >= BAT_SAMPLE_MS) {
        /* Postpone while heating to avoid load sag, but not forever */
        if (!thermal_heater_on() ||
            (uint32_t)(now - s_period_start) >= (BAT_SAMPLE_MS + BAT_POSTPONE_MS)) {
            measure_start();
        }
    }
}

bool battery_has_value(void)
{
    return s_has_value;
}

bool battery_take_done(void)
{
    bool done = s_done;
    s_done = false;
    return done;
}

uint16_t battery_mv(void)
{
    return s_mv;
}

bat_level_t battery_level(void)
{
    return s_level;
}
