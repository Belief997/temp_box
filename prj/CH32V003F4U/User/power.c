#include "power.h"
#include "board.h"
#include "tick.h"
#include "thermal.h"
#include "led.h"
#include "battery.h"
#include "app_config.h"

static bool wait_long_press(void)
{
    uint32_t start = tick_ms();

    while (board_key_pressed()) {
        if ((uint32_t)(tick_ms() - start) >= KEY_LONG_MS) {
            return true;
        }
    }
    return false;
}

bool power_boot_check(void)
{
    uint32_t start;

    if (!board_key_pressed()) {
        return false;
    }

    LOG("PWR KEY DOWN\r\n");

    /* A single long press at wake is accepted as power on */
    if (wait_long_press()) {
        LOG("PWR LONG\r\n");
        return true;
    }

    LOG("PWR SHORT WAIT LONG\r\n");

    /* Short press done, wait for a long press inside the window */
    start = tick_ms();
    while ((uint32_t)(tick_ms() - start) < POWER_WINDOW_MS) {
        if (board_key_pressed()) {
            if (wait_long_press()) {
                LOG("PWR LONG\r\n");
                return true;
            }
            LOG("PWR SHORT AGAIN\r\n");
        } else {
            __WFI();
        }
    }
    LOG("PWR TIMEOUT\r\n");
    return false;
}

void power_enter_standby(void)
{
    thermal_set_mode(TEMP_MODE_OFF);
    led_force_off();
    battery_force_off();
    board_outputs_off();

    LOG("STANDBY\r\n");
    board_debug_off();

    RCC_APB1PeriphClockCmd(RCC_APB1Periph_PWR, ENABLE);
    EXTI_ClearITPendingBit(EXTI_Line4);
    PWR_EnterSTANDBYMode(PWR_STANDBYEntry_WFI);

    /* Standby wake resumes after WFI, reset for a clean restart */
    NVIC_SystemReset();
    while (1) {
    }
}

void power_shutdown(void)
{
    uint32_t start;

    thermal_set_mode(TEMP_MODE_OFF);
    led_force_off();
    battery_force_off();
    board_outputs_off();
    LOG("POWER OFF\r\n");

    /* Wait key release so standby is not retriggered immediately */
    start = tick_ms();
    while (board_key_pressed() &&
           (uint32_t)(tick_ms() - start) < KEY_RELEASE_WAIT_MS) {
    }

    power_enter_standby();
}
