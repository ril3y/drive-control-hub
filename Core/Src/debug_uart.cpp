/**
 * @file debug_uart.cpp
 * @brief UART Debug Output Implementation
 */

#include "debug_uart.h"
#include <stdarg.h>
#include <stdio.h>
#include <string.h>

/* Private variables */
static UART_HandleTypeDef *debug_huart = nullptr;

bool debug_uart_init(UART_HandleTypeDef *huart) {
    if (!huart) {
        return false;
    }

    debug_huart = huart;

    // Send startup banner
    debug_uart_puts("\r\n");
    debug_uart_puts("=================================\r\n");
    debug_uart_puts("  Drive Control Hub Debug UART  \r\n");
    debug_uart_puts("  USART3 @ 115200 baud          \r\n");
    debug_uart_puts("=================================\r\n");
    debug_uart_puts("\r\n");

    return true;
}

void debug_uart_putchar(char ch) {
    if (!debug_huart) {
        return;
    }

    HAL_UART_Transmit(debug_huart, (uint8_t*)&ch, 1, HAL_MAX_DELAY);
}

void debug_uart_puts(const char *str) {
    if (!debug_huart || !str) {
        return;
    }

    while (*str) {
        debug_uart_putchar(*str++);
    }
}

void debug_uart_printf(const char *format, ...) {
    if (!debug_huart || !format) {
        return;
    }

    char buffer[256];
    va_list args;
    va_start(args, format);
    int len = vsnprintf(buffer, sizeof(buffer), format, args);
    va_end(args);

    if (len > 0) {
        if (len >= (int)sizeof(buffer)) {
            len = sizeof(buffer) - 1;
        }
        HAL_UART_Transmit(debug_huart, (uint8_t*)buffer, len, HAL_MAX_DELAY);
    }
}

void debug_uart_write(const uint8_t *data, uint16_t length) {
    if (!debug_huart || !data || length == 0) {
        return;
    }

    HAL_UART_Transmit(debug_huart, data, length, HAL_MAX_DELAY);
}
