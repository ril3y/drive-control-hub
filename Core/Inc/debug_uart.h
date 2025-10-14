/**
 * @file debug_uart.h
 * @brief UART Debug Output (USART3)
 *
 * Simple debug output via USART3 (PB10/PB11) at 115200 baud.
 * Use for printf-style debugging when working with the hardware.
 */

#ifndef DEBUG_UART_H
#define DEBUG_UART_H

#ifdef __cplusplus
extern "C" {
#endif

#include <stdint.h>
#include <stdbool.h>
#include "stm32f1xx_hal.h"

/**
 * @brief Initialize debug UART (USART3)
 * @param huart Pointer to USART3 handle
 * @return true if successful
 */
bool debug_uart_init(UART_HandleTypeDef *huart);

/**
 * @brief Send a character via debug UART
 * @param ch Character to send
 */
void debug_uart_putchar(char ch);

/**
 * @brief Send a string via debug UART
 * @param str Null-terminated string
 */
void debug_uart_puts(const char *str);

/**
 * @brief Printf-style formatted output via debug UART
 * @param format Printf-style format string
 * @param ... Variable arguments
 */
void debug_uart_printf(const char *format, ...) __attribute__((format(printf, 1, 2)));

/**
 * @brief Send raw bytes via debug UART
 * @param data Pointer to data buffer
 * @param length Number of bytes to send
 */
void debug_uart_write(const uint8_t *data, uint16_t length);

/**
 * @brief ANSI Color Codes for Terminal Output
 */
#define ANSI_COLOR_RESET   "\033[0m"
#define ANSI_COLOR_BLACK   "\033[30m"
#define ANSI_COLOR_RED     "\033[31m"
#define ANSI_COLOR_GREEN   "\033[32m"
#define ANSI_COLOR_YELLOW  "\033[33m"
#define ANSI_COLOR_BLUE    "\033[34m"
#define ANSI_COLOR_MAGENTA "\033[35m"
#define ANSI_COLOR_CYAN    "\033[36m"
#define ANSI_COLOR_WHITE   "\033[37m"

// Bright/bold versions
#define ANSI_COLOR_BRIGHT_BLACK   "\033[90m"
#define ANSI_COLOR_BRIGHT_RED     "\033[91m"
#define ANSI_COLOR_BRIGHT_GREEN   "\033[92m"
#define ANSI_COLOR_BRIGHT_YELLOW  "\033[93m"
#define ANSI_COLOR_BRIGHT_BLUE    "\033[94m"
#define ANSI_COLOR_BRIGHT_MAGENTA "\033[95m"
#define ANSI_COLOR_BRIGHT_CYAN    "\033[96m"
#define ANSI_COLOR_BRIGHT_WHITE   "\033[97m"

/**
 * @brief Convenience macros for debug output
 */
#define DEBUG_PRINT(...)    debug_uart_printf(__VA_ARGS__)
#define DEBUG_PRINTLN(...)  do { debug_uart_printf(__VA_ARGS__); debug_uart_puts("\r\n"); } while(0)

// Colored output macros
#define DEBUG_INFO(...)     do { debug_uart_puts(ANSI_COLOR_GREEN "[INFO] " ANSI_COLOR_RESET); debug_uart_printf(__VA_ARGS__); debug_uart_puts("\r\n"); } while(0)
#define DEBUG_ERROR(...)    do { debug_uart_puts(ANSI_COLOR_RED "[ERROR] " ANSI_COLOR_RESET); debug_uart_printf(__VA_ARGS__); debug_uart_puts("\r\n"); } while(0)
#define DEBUG_WARN(...)     do { debug_uart_puts(ANSI_COLOR_YELLOW "[WARN] " ANSI_COLOR_RESET); debug_uart_printf(__VA_ARGS__); debug_uart_puts("\r\n"); } while(0)
#define DEBUG_SUCCESS(...)  do { debug_uart_puts(ANSI_COLOR_BRIGHT_GREEN "[OK] " ANSI_COLOR_RESET); debug_uart_printf(__VA_ARGS__); debug_uart_puts("\r\n"); } while(0)
#define DEBUG_CAN(...)      do { debug_uart_puts(ANSI_COLOR_CYAN "[CAN] " ANSI_COLOR_RESET); debug_uart_printf(__VA_ARGS__); debug_uart_puts("\r\n"); } while(0)
#define DEBUG_SWITCH(...)   do { debug_uart_puts(ANSI_COLOR_MAGENTA "[SWITCH] " ANSI_COLOR_RESET); debug_uart_printf(__VA_ARGS__); debug_uart_puts("\r\n"); } while(0)

#ifdef __cplusplus
}
#endif

#endif /* DEBUG_UART_H */
