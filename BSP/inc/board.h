#ifndef BOARD_H
#define BOARD_H

#include "stm32f7xx_hal.h"

/* ========== 日志后端：1=RTT, 2=UART ========== */
#define LOG_BACKEND_RTT   1
#define LOG_BACKEND_UART  2
#ifndef LOG_BACKEND
#define LOG_BACKEND LOG_BACKEND_RTT
#endif

/* ========== LED ========== */
#define BOARD_LED1_PORT        GPIOB
#define BOARD_LED1_PIN         GPIO_PIN_0
#define BOARD_LED2_PORT        GPIOB
#define BOARD_LED2_PIN         GPIO_PIN_1

/* 若板子低电平点亮，把这两个宏对调 */
#define BOARD_LED_ON_STATE     GPIO_PIN_SET
#define BOARD_LED_OFF_STATE    GPIO_PIN_RESET

/* ========== KEY ========== */
#define BOARD_KEY_PORT         GPIOH
#define BOARD_KEY_PIN          GPIO_PIN_2
#define BOARD_KEY_ACTIVE_STATE GPIO_PIN_RESET
#define BOARD_KEY_DEBOUNCE_MS  20U

/* ========== UART（默认 USART1: PA9/PA10, 115200） ========== */
#define BOARD_UART_INSTANCE          USART1
#define BOARD_UART_CLK_ENABLE()      __HAL_RCC_USART1_CLK_ENABLE()
#define BOARD_UART_GPIO_PORT         GPIOA
#define BOARD_UART_GPIO_CLK_ENABLE() __HAL_RCC_GPIOA_CLK_ENABLE()
#define BOARD_UART_TX_PIN            GPIO_PIN_9
#define BOARD_UART_RX_PIN            GPIO_PIN_10
#define BOARD_UART_AF                GPIO_AF7_USART1
#define BOARD_UART_BAUDRATE          115200U

#define BOARD_GPIO_CLK_ENABLE_ALL() do { \
    __HAL_RCC_GPIOA_CLK_ENABLE();        \
    __HAL_RCC_GPIOB_CLK_ENABLE();        \
    __HAL_RCC_GPIOH_CLK_ENABLE();        \
} while (0)

#endif