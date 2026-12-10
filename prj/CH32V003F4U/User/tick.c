#include "ch32v00x.h"
#include "tick.h"

/* SysTick runs free at HCLK/8 as a millisecond time base */
static uint32_t s_ticks_per_ms = 1u;

void tick_init(void)
{
    s_ticks_per_ms = SystemCoreClock / 8000u;
    if (s_ticks_per_ms == 0u) {
        s_ticks_per_ms = 1u;
    }

    SysTick->CNT = 0u;
    SysTick->CMP = 0xFFFFFFFFu;
    SysTick->CTLR = 0x9u;
}

uint32_t tick_ms(void)
{
    return SysTick->CNT / s_ticks_per_ms;
}

bool tick_elapsed(uint32_t *last, uint32_t period)
{
    uint32_t now = tick_ms();

    if ((uint32_t)(now - *last) >= period) {
        *last = now;
        return true;
    }
    return false;
}
