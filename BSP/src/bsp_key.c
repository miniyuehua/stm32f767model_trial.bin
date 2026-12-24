#include "bsp_key.h"
#include "board.h"

typedef enum {
    KEY_IDLE = 0,
    KEY_DEBOUNCE,
    KEY_WAIT_RELEASE
} key_state_t;

static key_state_t state = KEY_IDLE;
static uint32_t press_tick = 0;

void bsp_key_init(void)
{
    BOARD_GPIO_CLK_ENABLE_ALL();

    GPIO_InitTypeDef gpio = {0};
    gpio.Pin  = BOARD_KEY_PIN;
    gpio.Mode = GPIO_MODE_INPUT;
    gpio.Pull = GPIO_PULLUP;
    HAL_GPIO_Init(BOARD_KEY_PORT, &gpio);

    state = KEY_IDLE;
    press_tick = 0;
}

bool bsp_key_pressed_event(void)
{
    GPIO_PinState raw = HAL_GPIO_ReadPin(BOARD_KEY_PORT, BOARD_KEY_PIN);
    uint32_t now = HAL_GetTick();

    switch (state) {
    case KEY_IDLE:
        if (raw == BOARD_KEY_ACTIVE_STATE) {
            press_tick = now;
            state = KEY_DEBOUNCE;
        }
        break;

    case KEY_DEBOUNCE:
        if (raw != BOARD_KEY_ACTIVE_STATE) {
            state = KEY_IDLE;
        } else if ((now - press_tick) >= BOARD_KEY_DEBOUNCE_MS) {
            state = KEY_WAIT_RELEASE;
            return true;
        }
        break;

    case KEY_WAIT_RELEASE:
        if (raw != BOARD_KEY_ACTIVE_STATE) {
            state = KEY_IDLE;
        }
        break;
    }
    return false;
}