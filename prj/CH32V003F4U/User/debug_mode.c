#include "debug_mode.h"
#include "board.h"
#include "thermal.h"
#include "led.h"
#include "tick.h"
#include "app_config.h"

void debug_mode_run(void)
{
    uint32_t t_led = 0u;

    LOG("DBG START\r\n");

    /* Keep heater disabled in debug mode */
    thermal_set_mode(TEMP_MODE_OFF);
    GPIO_WriteBit(HEATER_PORT, HEATER_PIN, Bit_RESET);

    /* Solid blue LED indicates system is powered on */
    led_set_mode(LED_MODE_HEAT, LED_COLOR_BLUE);
    LOG("DBG ON LED=BLUE HEATER=OFF\r\n");

    while (1) {
        if (tick_elapsed(&t_led, 10u)) {
            led_task();
        }
        /* Add module debug actions here */
    }
}
