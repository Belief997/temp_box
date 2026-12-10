#include "knob.h"
#include "adc.h"
#include "app_config.h"

static knob_pos_t s_last = KNOB_P2;

void knob_init(void)
{
    s_last = KNOB_P2;
}

knob_pos_t knob_read(void)
{
    knob_pos_t pos;
    uint32_t mv;
    uint32_t p1_max = KNOB_P1_MAX_MV;
    uint32_t p2_min = KNOB_P2_MIN_MV;
    uint32_t p2_max = KNOB_P2_MAX_MV;
    uint32_t p3_min = KNOB_P3_MIN_MV;

    mv = (uint32_t)adc_read_avg(ADC_CH_KNOB, 4u) * VDD_MV / ADC_FULL;

    /* Apply hysteresis around the last valid position */
    if (s_last == KNOB_P1) {
        p1_max += KNOB_HYST_MV;
    } else if (s_last == KNOB_P2) {
        p2_min -= KNOB_HYST_MV;
        p2_max += KNOB_HYST_MV;
    } else if (s_last == KNOB_P3) {
        p3_min -= KNOB_HYST_MV;
    }

    if (mv <= p1_max) {
        pos = KNOB_P1;
    } else if (mv >= p2_min && mv <= p2_max) {
        pos = KNOB_P2;
    } else if (mv >= p3_min) {
        pos = KNOB_P3;
    } else {
        pos = KNOB_UNKNOWN;
    }

    if (pos == KNOB_UNKNOWN) {
        return s_last;
    }

    s_last = pos;
    return pos;
}
