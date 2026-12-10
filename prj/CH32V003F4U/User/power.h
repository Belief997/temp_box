#ifndef POWER_H
#define POWER_H

#include <stdbool.h>

bool power_boot_check(void);
void power_shutdown(void);
void power_enter_standby(void);

#endif /* POWER_H */
