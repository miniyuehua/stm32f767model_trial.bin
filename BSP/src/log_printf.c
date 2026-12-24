#include "log_printf.h"
#include <stdarg.h>
#include <stdio.h>

#if (LOG_BACKEND == LOG_BACKEND_RTT)
#include "SEGGER_RTT.h"
#elif (LOG_BACKEND == LOG_BACKEND_UART)
static UART_HandleTypeDef huart_log;
#endif

static char log_buf[256];

void log_init(void)
{
#if (LOG_BACKEND == LOG_BACKEND_RTT)
    SEGGER_RTT_Init();
    SEGGER_RTT_printf(0, "[LOG] backend = RTT\n");

#elif (LOG_BACKEND == LOG_BACKEND_UART)
    BOARD_UART_GPIO_CLK_ENABLE();
    BOARD_UART_CLK_ENABLE();

    GPIO_InitTypeDef gpio = {0};
    gpio.Mode      = GPIO_MODE_AF_PP;
    gpio.Pull      = GPIO_NOPULL;
    gpio.Speed     = GPIO_SPEED_FREQ_VERY_HIGH;
    gpio.Alternate = BOARD_UART_AF;
    gpio.Pin       = BOARD_UART_TX_PIN | BOARD_UART_RX_PIN;
    HAL_GPIO_Init(BOARD_UART_GPIO_PORT, &gpio);

    huart_log.Instance          = BOARD_UART_INSTANCE;
    huart_log.Init.BaudRate     = BOARD_UART_BAUDRATE;
    huart_log.Init.WordLength   = UART_WORDLENGTH_8B;
    huart_log.Init.StopBits     = UART_STOPBITS_1;
    huart_log.Init.Parity       = UART_PARITY_NONE;
    huart_log.Init.Mode         = UART_MODE_TX_RX;
    huart_log.Init.HwFlowCtl    = UART_HWCONTROL_NONE;
    huart_log.Init.OverSampling = UART_OVERSAMPLING_16;
    HAL_UART_Init(&huart_log);

    log_printf("[LOG] backend = UART %lu\n", (unsigned long)BOARD_UART_BAUDRATE);
#endif
}

void log_printf(const char *fmt, ...)
{
    va_list ap;
    va_start(ap, fmt);
    int n = vsnprintf(log_buf, sizeof(log_buf), fmt, ap);
    va_end(ap);

    if (n <= 0) return;
    if ((size_t)n >= sizeof(log_buf)) n = (int)sizeof(log_buf) - 1;

#if (LOG_BACKEND == LOG_BACKEND_RTT)
    SEGGER_RTT_WriteString(0, log_buf);
#elif (LOG_BACKEND == LOG_BACKEND_UART)
    HAL_UART_Transmit(&huart_log, (uint8_t *)log_buf, (uint16_t)n, 100);
#endif
}