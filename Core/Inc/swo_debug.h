/**
 * @file swo_debug.h
 * @brief SWO (Serial Wire Output) Debug Utilities
 * 
 * This file provides debugging functions using SWO for non-intrusive
 * debug output when UART ports are occupied by application communication.
 * 
 * Hardware Requirements:
 * - ST-Link debugger connected
 * - SWO pin (PB3/TRACESWO) available for debug output
 * - STM32F103C8T6 running at 8MHz (HSI)
 */

#ifndef SWO_DEBUG_H
#define SWO_DEBUG_H

#ifdef __cplusplus
extern "C" {
#endif

#include <stdint.h>
#include <stdbool.h>

/* SWO Configuration */
#define SWO_ITM_PORT_0          0       // ITM Port 0 for debug messages
#define SWO_CPU_FREQUENCY       8000000 // 8MHz HSI
#define SWO_BAUDRATE           2000000  // 2MHz SWO output

/**
 * @brief Initialize SWO debug output
 * 
 * Sets up the ITM (Instrumentation Trace Macrocell) for SWO output.
 * Call this function early in main() to enable debug output.
 * 
 * @return true if SWO initialized successfully, false otherwise
 */
bool swo_init(void);

/**
 * @brief Send a character via SWO
 * 
 * @param ch Character to send
 * @return Character sent, or -1 if SWO not available
 */
int swo_putchar(int ch);

/**
 * @brief Send a string via SWO
 * 
 * @param str Null-terminated string to send
 * @return Number of characters sent
 */
int swo_puts(const char *str);

/**
 * @brief Printf-style formatted output via SWO
 * 
 * @param format Printf-style format string
 * @param ... Variable arguments
 * @return Number of characters sent
 */
int swo_printf(const char *format, ...);

/**
 * @brief Send raw data via SWO ITM port
 * 
 * @param port ITM port number (0-31)
 * @param data Data to send
 * @param size Size of data in bytes (1, 2, or 4)
 */
void swo_send_data(uint8_t port, uint32_t data, uint8_t size);

/**
 * @brief Debug macros for conditional compilation
 */
#ifdef DEBUG
    #define SWO_DEBUG_INIT()        swo_init()
    #define SWO_DEBUG(...)          swo_printf(__VA_ARGS__)
    #define SWO_DEBUG_STR(str)      swo_puts(str)
    #define SWO_DEBUG_CHAR(ch)      swo_putchar(ch)
    #define SWO_DEBUG_DATA(port, data, size) swo_send_data(port, data, size)
#else
    #define SWO_DEBUG_INIT()        ((void)0)
    #define SWO_DEBUG(...)          ((void)0)
    #define SWO_DEBUG_STR(str)      ((void)0)
    #define SWO_DEBUG_CHAR(ch)      ((void)0)
    #define SWO_DEBUG_DATA(port, data, size) ((void)0)
#endif

/**
 * @brief Application-specific debug macros
 */
#define SWO_LOG_CAN(msg)        SWO_DEBUG("[CAN] %s\n", msg)
#define SWO_LOG_KELLY(msg)      SWO_DEBUG("[KELLY] %s\n", msg)
#define SWO_LOG_UART(port, msg) SWO_DEBUG("[UART%d] %s\n", port, msg)
#define SWO_LOG_ERROR(msg)      SWO_DEBUG("[ERROR] %s\n", msg)
#define SWO_LOG_INFO(msg)       SWO_DEBUG("[INFO] %s\n", msg)

#ifdef __cplusplus
}
#endif

#endif /* SWO_DEBUG_H */