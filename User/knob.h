#ifndef KNOB_H
#define KNOB_H

#include <stdint.h>

typedef enum {
    KNOB_P1 = 0,
    KNOB_P2,
    KNOB_P3,
    KNOB_UNKNOWN
} knob_pos_t;

void knob_init(void);
knob_pos_t knob_read(void);

#endif /* KNOB_H */
