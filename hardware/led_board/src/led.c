#include "led.h"
#include "stm32f4xx_gpio.h"
#include "main.h"

static GPIO_InitTypeDef gpio;
static bool s_led_is_on = false;

void led_board_init(void)
{
    s_led_is_on = false;
    RCC_AHB1PeriphClockCmd(LED_RCC_CLK, ENABLE);
    GPIO_SetBits(LED_PORT, LED_PIN); 
    gpio.GPIO_Pin = LED_PIN;
    gpio.GPIO_Mode = GPIO_Mode_OUT;
    gpio.GPIO_OType = GPIO_OType_PP;
    gpio.GPIO_PuPd = GPIO_PuPd_NOPULL;
    gpio.GPIO_Speed = GPIO_Low_Speed;
    GPIO_Init(LED_PORT, &gpio);
}

void led_on(void)
{
    GPIO_ResetBits(LED_PORT, LED_PIN); 
    s_led_is_on = true;
}

void led_off(void)
{
    GPIO_SetBits(LED_PORT, LED_PIN);   
    s_led_is_on = false;
}

bool led_is_on(void)
{
    return s_led_is_on;
}