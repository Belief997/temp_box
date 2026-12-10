#ifndef TICK_H
#define TICK_H

#include <stdint.h>
#include <stdbool.h>

void tick_init(void);
uint32_t tick_ms(void);
bool tick_elapsed(uint32_t *last, uint32_t period);

#endif /* TICK_H */
