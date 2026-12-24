#include "bsp_led.h"
#include "board.h"

typedef struct {
    GPIO_TypeDef *port;
    uint16_t pin;
} led_hw_t;

static const led_hw_t leds[] = {
    [BSP_LED1] = { BOARD_LED1_PORT, BOARD_LED1_PIN },
    [BSP_LED2] = { BOARD_LED2_PORT, BOARD_LED2_PIN },
};

void bsp_led_init(void)
{
    BOARD_GPIO_CLK_ENABLE_ALL();

    GPIO_InitTypeDef gpio = {0};
    gpio.Mode  = GPIO_MODE_OUTPUT_PP;
    gpio.Pull  = GPIO_NOPULL;
    gpio.Speed = GPIO_SPEED_FREQ_LOW;

    gpio.Pin = BOARD_LED1_PIN;
    HAL_GPIO_Init(BOARD_LED1_PORT, &gpio);
    gpio.Pin = BOARD_LED2_PIN;
    HAL_GPIO_Init(BOARD_LED2_PORT, &gpio);

    bsp_led_off(BSP_LED1);
    bsp_led_off(BSP_LED2);
}

void bsp_led_on(bsp_led_id_t led)
{
    if ((unsigned)led >= sizeof(leds) / sizeof(leds[0])) return;
    HAL_GPIO_WritePin(leds[led].port, leds[led].pin, BOARD_LED_ON_STATE);
}

void bsp_led_off(bsp_led_id_t led)
{
    if ((unsigned)led >= sizeof(leds) / sizeof(leds[0])) return;
    HAL_GPIO_WritePin(leds[led].port, leds[led].pin, BOARD_LED_OFF_STATE);
}

void bsp_led_toggle(bsp_led_id_t led)
{
    if ((unsigned)led >= sizeof(leds) / sizeof(leds[0])) return;
    HAL_GPIO_TogglePin(leds[led].port, leds[led].pin);
}