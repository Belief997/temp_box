#include "factory_test.h"
#include "board.h"
#include "adc.h"
#include "knob.h"
#include "led.h"
#include "tick.h"
#include "app_config.h"

#define FT_COLOR_MS          (500u)
#define FT_LOG_MS            (1000u)
#define FT_IO_MS             (2000u)
#define FT_COLOR_PHASE_MS    (8000u)
#define FT_BAT_SETTLE_MS     (20u)

static const led_color_t s_colors[] = {
    LED_COLOR_RED, LED_COLOR_GREEN, LED_COLOR_BLUE, LED_COLOR_YELLOW
};

void factory_test_run(void)
{
    uint32_t start = tick_ms();
    uint32_t t_color = 0u;
    uint32_t t_log = 0u;
    uint32_t t_io = 0u;
    uint8_t color_idx = 0u;
    bool io_state = false;
    bool io_phase = false;

    LOG("FT START\r\n");
    led_set_mode(LED_MODE_OFF, LED_COLOR_OFF);

    while (1) {
        uint32_t now = tick_ms();

        if (!io_phase && (uint32_t)(now - start) >= FT_COLOR_PHASE_MS) {
            io_phase = true;
            t_io = now;
            led_set_mode(LED_MODE_OFF, LED_COLOR_OFF);
            GPIO_WriteBit(LED_R_PORT, LED_R_PIN, Bit_RESET);
            GPIO_WriteBit(LED_G_PORT, LED_G_PIN, Bit_RESET);
            GPIO_WriteBit(LED_B_PORT, LED_B_PIN, Bit_RESET);
            GPIO_WriteBit(HEATER_PORT, HEATER_PIN, Bit_RESET);
            GPIO_WriteBit(BAT_CTRL_PORT, BAT_CTRL_PIN, Bit_RESET);
            LOG("FT IO PHASE\r\n");
        }

        if (!io_phase) {
            if (tick_elapsed(&t_color, FT_COLOR_MS)) {
                led_set_mode(LED_MODE_HEAT, s_colors[color_idx]);
                LOG("FT LED %d\r\n", (int)color_idx);
                color_idx = (uint8_t)((color_idx + 1u) % 4u);
            }
            led_task();
        } else {
            if (tick_elapsed(&t_io, FT_IO_MS)) {
                io_state = !io_state;
                GPIO_WriteBit(LED_R_PORT, LED_R_PIN, io_state ? Bit_SET : Bit_RESET);
                GPIO_WriteBit(LED_G_PORT, LED_G_PIN, io_state ? Bit_SET : Bit_RESET);
                GPIO_WriteBit(LED_B_PORT, LED_B_PIN, io_state ? Bit_SET : Bit_RESET);
                GPIO_WriteBit(HEATER_PORT, HEATER_PIN, io_state ? Bit_SET : Bit_RESET);
                GPIO_WriteBit(BAT_CTRL_PORT, BAT_CTRL_PIN, io_state ? Bit_SET : Bit_RESET);
                LOG("FT IO %d\r\n", (int)io_state);
            }
        }

        if (tick_elapsed(&t_log, FT_LOG_MS)) {
            uint16_t adc_t = adc_read_avg(ADC_CH_TEMP, TEMP_FILTER_N);
            uint16_t adc_k = adc_read_avg(ADC_CH_KNOB, 4u);
            uint16_t adc_b;
            BitAction bat_saved = GPIO_ReadOutputDataBit(BAT_CTRL_PORT, BAT_CTRL_PIN);
            knob_pos_t pos;

            /* Battery divider needs enable and settling */
            GPIO_WriteBit(BAT_CTRL_PORT, BAT_CTRL_PIN, Bit_SET);
            {
                uint32_t w = tick_ms();
                while ((uint32_t)(tick_ms() - w) < FT_BAT_SETTLE_MS) {
                }
            }
            adc_b = adc_read_avg(ADC_CH_BAT, 4u);
            GPIO_WriteBit(BAT_CTRL_PORT, BAT_CTRL_PIN, bat_saved);

            pos = knob_read();
            LOG("FT ADC T=%u K=%u B=%u KNOB=%d KEY=%d\r\n",
                (unsigned)adc_t, (unsigned)adc_k, (unsigned)adc_b,
                (int)pos, (int)board_key_pressed());
        }
    }
}
