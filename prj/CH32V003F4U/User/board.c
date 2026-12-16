#include "board.h"
#include "app_config.h"

static void gpio_out_low(GPIO_TypeDef *port, uint16_t pin)
{
    GPIO_InitTypeDef gpio = {0};

    gpio.GPIO_Pin = pin;
    gpio.GPIO_Mode = GPIO_Mode_Out_PP;
    gpio.GPIO_Speed = GPIO_Speed_30MHz;
    GPIO_Init(port, &gpio);
    GPIO_WriteBit(port, pin, Bit_RESET);
}

static void gpio_unused_pulldown(GPIO_TypeDef *port, uint16_t pin)
{
    GPIO_InitTypeDef gpio = {0};

    gpio.GPIO_Pin = pin;
    gpio.GPIO_Mode = GPIO_Mode_IPD;
    gpio.GPIO_Speed = GPIO_Speed_30MHz;
    GPIO_Init(port, &gpio);
}

void board_init(void)
{
    GPIO_InitTypeDef gpio = {0};

    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOA | RCC_APB2Periph_GPIOC |
                           RCC_APB2Periph_GPIOD | RCC_APB2Periph_AFIO, ENABLE);

    /* Outputs: LED, heater, battery divider enable */
    gpio_out_low(LED_R_PORT, LED_R_PIN);
    gpio_out_low(LED_G_PORT, LED_G_PIN);
    gpio_out_low(LED_B_PORT, LED_B_PIN);
    gpio_out_low(HEATER_PORT, HEATER_PIN);
    gpio_out_low(BAT_CTRL_PORT, BAT_CTRL_PIN);

    /* Analog inputs: PA1 knob, PA2 NTC, PC4 battery */
    gpio.GPIO_Pin = GPIO_Pin_1 | GPIO_Pin_2;
    gpio.GPIO_Mode = GPIO_Mode_AIN;
    gpio.GPIO_Speed = GPIO_Speed_30MHz;
    GPIO_Init(GPIOA, &gpio);
    gpio.GPIO_Pin = GPIO_Pin_4;
    GPIO_Init(GPIOC, &gpio);

    /* Key input with external pull-up */
    gpio.GPIO_Pin = KEY_PIN;
    gpio.GPIO_Mode = GPIO_Mode_IPU;
    GPIO_Init(KEY_PORT, &gpio);

    /* Unused pins to pull-down, keep PD1 for SWD */
    gpio_unused_pulldown(GPIOC, GPIO_Pin_0 | GPIO_Pin_7);
    gpio_unused_pulldown(GPIOD, GPIO_Pin_0 | GPIO_Pin_2 | GPIO_Pin_3 |
                                GPIO_Pin_6 | GPIO_Pin_7);

    /* Key falling edge: wake source and sleep wakeup */
    GPIO_EXTILineConfig(GPIO_PortSourceGPIOD, GPIO_PinSource4);

    EXTI_InitTypeDef exti = {0};
    exti.EXTI_Line = EXTI_Line4;
    exti.EXTI_Mode = EXTI_Mode_Interrupt;
    exti.EXTI_Trigger = EXTI_Trigger_Falling;
    exti.EXTI_LineCmd = ENABLE;
    EXTI_Init(&exti);

    NVIC_InitTypeDef nvic = {0};
    nvic.NVIC_IRQChannel = EXTI7_0_IRQn;
    nvic.NVIC_IRQChannelPreemptionPriority = 0;
    nvic.NVIC_IRQChannelSubPriority = 1;
    nvic.NVIC_IRQChannelCmd = ENABLE;
    NVIC_Init(&nvic);
}

void board_outputs_off(void)
{
    /* Force all control outputs to their off level */
    GPIO_WriteBit(LED_R_PORT, LED_R_PIN, Bit_RESET);
    GPIO_WriteBit(LED_G_PORT, LED_G_PIN, Bit_RESET);
    GPIO_WriteBit(LED_B_PORT, LED_B_PIN, Bit_RESET);
    GPIO_WriteBit(HEATER_PORT, HEATER_PIN, Bit_RESET);
    GPIO_WriteBit(BAT_CTRL_PORT, BAT_CTRL_PIN, Bit_RESET);
}

void board_debug_off(void)
{
    GPIO_InitTypeDef gpio = {0};

    /* Release UART TX to high-Z pulldown so no output is driven */
    USART_Cmd(USART1, DISABLE);
    gpio.GPIO_Pin = GPIO_Pin_5;
    gpio.GPIO_Mode = GPIO_Mode_IPD;
    gpio.GPIO_Speed = GPIO_Speed_30MHz;
    GPIO_Init(GPIOD, &gpio);
}

bool board_key_pressed(void)
{
    return GPIO_ReadInputDataBit(KEY_PORT, KEY_PIN) == Bit_RESET;
}
