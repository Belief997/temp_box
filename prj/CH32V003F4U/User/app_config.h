#ifndef APP_CONFIG_H
#define APP_CONFIG_H

#include <stdint.h>
#include <stdio.h>

/* Temperature control */
#define TEMP_WARM_LOW_C         (22)
#define TEMP_WARM_HIGH_C        (28)
#define TEMP_BOOST_LOW_C        (26)
#define TEMP_BOOST_HIGH_C       (30)
#define TEMP_SAFETY_MAX_C       (45)
#define TEMP_SAMPLE_MS          (1000u)
#define TEMP_FILTER_N           (8u)
#define HEATER_SETTLE_MS        (50u)
#define BOOST_HOLD_MS           (180000u)

/* Session duration */
#define DUR_P1_MS               (0u)
#define DUR_P2_MS               (480000u)
#define DUR_P3_MS               (900000u)

/* Debug time scale, e.g. 60 makes timers 60x faster */
#ifndef TIME_SCALE
#define TIME_SCALE              (1u)
#endif

/* Key */
#define KEY_SCAN_MS             (10u)
#define KEY_DEBOUNCE_MS         (30u)
#define KEY_LONG_MS             (1500u)
#define KEY_DOUBLE_MS           (350u)
#define KEY_CLICK_CONFIRM_MS    (800u)
#define POWER_WINDOW_MS         (2500u)
#define KEY_RELEASE_WAIT_MS     (5000u)

/* Battery */
#define BAT_SAMPLE_MS           (10000u)
#define BAT_SETTLE_MS           (1000u)
#define BAT_SAMPLE_N            (16u)
#define BAT_DIV_TOP_OHM         (100000u)
#define BAT_DIV_BOT_OHM         (47000u)
#define BAT_LOW_MV              (6600u)
#define BAT_HIGH_MV             (7600u)
#define BAT_POSTPONE_MS         (2000u)

/* LED */
#define LED_SLOW_PERIOD_MS      (3000u)
#define LED_SLOW_ON_MS          (1500u)
#define LED_FAST_PERIOD_MS      (200u)
#define LED_FAST_ON_MS          (100u)
#define BAT_FLASH_ON_MS         (80u)
#define BAT_FLASH_OFF_MS        (80u)
#define BAT_FLASH_TIMES         (3u)
#define LED_BOOT_MIN_MS         (500u)
#define LED_FLASH_MS            (200u)

/* ADC calibration, CH32V003 ADC is 10 bit */
#define VDD_MV                  (3300u)
#define ADC_FULL                (1023u)
/* 0: NTC to GND with 10k pull-up, 1: inverted divider */
#define NTC_ADC_INVERT          (0)

/* Knob thresholds in mV */
#define KNOB_P1_MAX_MV          (500u)
#define KNOB_P2_MIN_MV          (1200u)
#define KNOB_P2_MAX_MV          (2100u)
#define KNOB_P3_MIN_MV          (2800u)
#define KNOB_HYST_MV            (100u)

/* Log switch */
#ifndef LOG_EN
#define LOG_EN                  (1)
#endif

/* 0: normal firmware, 1: factory board test */
#ifndef FACTORY_TEST
#define FACTORY_TEST            (0)
#endif

/* 0: off, 1: debug bring-up mode (heater off, LED on) */
#ifndef DEBUG_MODE
#define DEBUG_MODE              (0)
#endif

#if LOG_EN
#define LOG(...)                printf(__VA_ARGS__)
#else
#define LOG(...)                do { } while (0)
#endif

#endif /* APP_CONFIG_H */
