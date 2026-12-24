#ifndef LOG_PRINTF_H
#define LOG_PRINTF_H

#include "board.h"

void log_init(void);
void log_printf(const char *fmt, ...);

#endif