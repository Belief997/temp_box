#ifndef ADC_H
#define ADC_H

#include "ch32v00x.h"
#include <stdint.h>

typedef enum {
    ADC_CH_TEMP = ADC_Channel_0,    /* PA2 */
    ADC_CH_KNOB = ADC_Channel_1,    /* PA1 */
    ADC_CH_BAT  = ADC_Channel_2     /* PC4 */
} adc_ch_t;

void adc_init(void);
uint16_t adc_read_avg(adc_ch_t ch, uint8_t samples);

#endif /* ADC_H */
