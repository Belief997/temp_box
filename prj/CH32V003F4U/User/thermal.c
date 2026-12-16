#include "thermal.h"
#include "adc.h"
#include "tick.h"
#include "app_config.h"
#include "board.h"
#include "ntc_table.h"

static temp_mode_t s_mode = TEMP_MODE_OFF;
static bool s_heater = false;
static bool s_valid = false;
static bool s_first = true;
static bool s_fault = false;
static bool s_upper = false;
static bool s_force_heat = false;
static uint16_t s_filt = 0u;
static int16_t s_temp = 0;
static uint32_t s_last_toggle = 0u;

static int16_t adc_to_c(uint16_t adc)
{
    uint8_t i;

    if (adc >= g_ntc_adc_table[0]) {
        return (int16_t)NTC_TABLE_MIN_C;
    }
    if (adc <= g_ntc_adc_table[NTC_TABLE_COUNT - 1]) {
        return (int16_t)NTC_TABLE_MAX_C;
    }

    for (i = 0u; i < (NTC_TABLE_COUNT - 1u); i++) {
        uint16_t hi = g_ntc_adc_table[i];
        uint16_t lo = g_ntc_adc_table[i + 1u];

        if (adc <= hi && adc > lo) {
            uint16_t mid = (uint16_t)((hi + lo) / 2u);
            return (int16_t)(NTC_TABLE_MIN_C + i + ((adc < mid) ? 1 : 0));
        }
    }
    return (int16_t)NTC_TABLE_MAX_C;
}

static void heater_set(bool on)
{
    if (on == s_heater) {
        return;
    }
    s_heater = on;
    s_last_toggle = tick_ms();
    GPIO_WriteBit(HEATER_PORT, HEATER_PIN, on ? Bit_SET : Bit_RESET);
    LOG("HEAT %s\r\n", on ? "ON" : "OFF");
}

void thermal_init(void)
{
    s_mode = TEMP_MODE_OFF;
    s_heater = false;
    s_valid = false;
    s_first = true;
    s_fault = false;
    s_upper = false;
    s_force_heat = false;
    GPIO_WriteBit(HEATER_PORT, HEATER_PIN, Bit_RESET);
}

void thermal_set_mode(temp_mode_t mode)
{
    s_mode = mode;
    s_upper = false;
    s_force_heat = (mode == TEMP_MODE_BOOST);
    if (mode == TEMP_MODE_OFF) {
        heater_set(false);
    }
}

void thermal_task(void)
{
    uint32_t now = tick_ms();
    uint16_t raw;
    int8_t low;
    int8_t high;
    bool bad;

    /* Skip sampling right after a heater switch */
    if (!s_first && (uint32_t)(now - s_last_toggle) < HEATER_SETTLE_MS) {
        return;
    }
    s_first = false;

    raw = adc_read_avg(ADC_CH_TEMP, TEMP_FILTER_N);
#if NTC_ADC_INVERT
    raw = (uint16_t)(ADC_FULL - raw);
#endif

    bad = (raw <= 5u) || (raw >= (ADC_FULL - 5u));
    if (bad != s_fault) {
        s_fault = bad;
        LOG("NTC %s\r\n", bad ? "FAULT" : "OK");
    }
    if (bad) {
        heater_set(false);
        s_upper = false;
        return;
    }

    if (!s_valid) {
        s_filt = raw;
        s_valid = true;
    } else {
        s_filt = (uint16_t)(((uint32_t)s_filt * 3u + raw) / 4u);
    }
    s_temp = adc_to_c(s_filt);

    s_upper = false;
    if (s_mode == TEMP_MODE_OFF) {
        heater_set(false);
        return;
    }

    if (s_temp >= TEMP_SAFETY_MAX_C) {
        if (s_heater) {
            heater_set(false);
            LOG("TEMP SAFETY\r\n");
        }
        return;
    }

    if (s_mode == TEMP_MODE_WARM) {
        low = TEMP_WARM_LOW_C;
        high = TEMP_WARM_HIGH_C;
    } else {
        low = TEMP_BOOST_LOW_C;
        high = TEMP_BOOST_HIGH_C;
    }

    if (s_temp >= high) {
        heater_set(false);
        s_upper = true;
    } else if (s_temp < low) {
        heater_set(true);
    } else if (s_force_heat) {
        heater_set(true);
    }
    s_force_heat = false;
}

bool thermal_heater_on(void)
{
    return s_heater;
}

bool thermal_has_sample(void)
{
    return s_valid;
}

bool thermal_fault(void)
{
    return s_fault;
}

int16_t thermal_temp_c(void)
{
    return s_temp;
}

int8_t thermal_target_low(void)
{
    if (s_mode == TEMP_MODE_WARM) {
        return TEMP_WARM_LOW_C;
    }
    if (s_mode == TEMP_MODE_BOOST) {
        return TEMP_BOOST_LOW_C;
    }
    return 0;
}

int8_t thermal_target_high(void)
{
    if (s_mode == TEMP_MODE_WARM) {
        return TEMP_WARM_HIGH_C;
    }
    if (s_mode == TEMP_MODE_BOOST) {
        return TEMP_BOOST_HIGH_C;
    }
    return 0;
}

temp_zone_t thermal_zone(void)
{
    if (s_temp < TEMP_WARM_LOW_C) {
        return TEMP_ZONE_BELOW;
    }
    if (s_temp > TEMP_WARM_HIGH_C) {
        return TEMP_ZONE_ABOVE;
    }
    return TEMP_ZONE_IN;
}

bool thermal_take_upper_event(void)
{
    bool ev = s_upper;
    s_upper = false;
    return ev;
}
