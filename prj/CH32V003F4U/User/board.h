#ifndef BOARD_H
#define BOARD_H

#include "ch32v00x.h"
#include <stdbool.h>

/* LED, high active */
#define LED_B_PORT          GPIOC
#define LED_B_PIN           GPIO_Pin_1
#define LED_R_PORT          GPIOC
#define LED_R_PIN           GPIO_Pin_2
#define LED_G_PORT          GPIOC
#define LED_G_PIN           GPIO_Pin_3

/* Heater switch, high active */
#define HEATER_PORT         GPIOC
#define HEATER_PIN          GPIO_Pin_6

/* Battery divider enable, high active */
#define BAT_CTRL_PORT       GPIOC
#define BAT_CTRL_PIN        GPIO_Pin_5

/* Key input, low when pressed */
#define KEY_PORT            GPIOD
#define KEY_PIN             GPIO_Pin_4

void board_init(void);
void board_outputs_off(void);
void board_debug_off(void);
bool board_key_pressed(void);

#endif /* BOARD_H */
