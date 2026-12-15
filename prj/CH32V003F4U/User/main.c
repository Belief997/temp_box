#include "debug.h"
#include "app_config.h"
#include "board.h"
#include "tick.h"
#include "adc.h"
#include "knob.h"
#include "thermal.h"
#include "battery.h"
#include "led.h"
#include "key.h"
#include "power.h"
#include "app.h"
#include "factory_test.h"
#include "debug_mode.h"

int main(void)
{
    NVIC_PriorityGroupConfig(NVIC_PriorityGroup_1);
    SystemCoreClockUpdate();
    USART_Printf_Init(115200);

    board_init();
    tick_init();
    adc_init();
    knob_init();
    thermal_init();
    battery_init();
    led_init();
    key_init();

    LOG("\r\nBOOT %uMHZ\r\n", (unsigned)(SystemCoreClock / 1000000u));
    LOG("CHIPID %08x\r\n", (unsigned)DBGMCU_GetCHIPID());

#if (DEBUG_MODE)
    debug_mode_run();
#elif (FACTORY_TEST)
    factory_test_run();
#else
    LOG("power_enter_standby\r\n");
    if (!power_boot_check()) {
        power_enter_standby();
    }

    LOG("POWER ON\r\n");
    app_init();

    uint32_t t_key = 0u;
    uint32_t t_led = 0u;
    uint32_t t_therm = tick_ms() - TEMP_SAMPLE_MS;
    uint32_t t_app = 0u;

    while (1) {
        if (tick_elapsed(&t_key, KEY_SCAN_MS)) {
            key_task();
        }
        if (tick_elapsed(&t_led, 10u)) {
            led_task();
        }
        if (tick_elapsed(&t_therm, TEMP_SAMPLE_MS)) {
            thermal_task();
        }
        battery_task();
        if (tick_elapsed(&t_app, 100u)) {
            app_task();
        }
    }
#endif
}
