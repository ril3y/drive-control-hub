/**
 * @file swo_debug.cpp
 * @brief SWO (Serial Wire Output) Debug Implementation
 * 
 * Implementation of SWO debugging functions for STM32F103C8T6.
 * Provides printf-style debugging output via ITM when UART ports
 * are occupied by application communication.
 */

#include "swo_debug.h"
#include <stdarg.h>
#include <stdio.h>
#include <string.h>

extern "C" {
#include "stm32f1xx_hal.h"
}

/* ITM register definitions - use CMSIS definitions where available */
#define ITM_TCR             (*(volatile uint32_t*)(ITM_BASE + 0xE80))
#define ITM_TER             (*(volatile uint32_t*)(ITM_BASE + 0xE00))
#define ITM_PORT(n)         (*(volatile uint32_t*)(ITM_BASE + 4*n))

#define DWT_CTRL            (*(volatile uint32_t*)(DWT_BASE + 0x000))
#define DWT_CYCCNT          (*(volatile uint32_t*)(DWT_BASE + 0x004))

#define TPIU_BASE           0xE0040000UL
#define TPIU_ACPR           (*(volatile uint32_t*)(TPIU_BASE + 0x010))
#define TPIU_SPPR           (*(volatile uint32_t*)(TPIU_BASE + 0x0F0))
#define TPIU_FFCR           (*(volatile uint32_t*)(TPIU_BASE + 0x304))

/* CoreDebug register definitions */
#define CoreDebug_DEMCR     (*(volatile uint32_t*)(CoreDebug_BASE + 0x00C))

/* Bit definitions */
#define ITM_TCR_ITMENA      (1UL << 0)
#define ITM_TCR_TSENA       (1UL << 1)
#define ITM_TCR_SYNCENA     (1UL << 2)
#define ITM_TCR_SWOENA      (1UL << 4)

#define DWT_CTRL_CYCCNTENA  (1UL << 0)

#define CoreDebug_DEMCR_TRCENA (1UL << 24)

#define TPIU_SPPR_TXMODE_UART   (2UL << 0)
#define TPIU_FFCR_ENFCONT       (1UL << 1)

/* Static variables */
static bool swo_initialized = false;

/**
 * @brief Initialize SWO debug output
 */
bool swo_init(void)
{
    // Enable trace and debug blocks
    CoreDebug_DEMCR |= CoreDebug_DEMCR_TRCENA;
    
    // Enable cycle counter for timestamping
    DWT_CTRL |= DWT_CTRL_CYCCNTENA;
    
    // Configure TPIU for UART mode (SWO)
    TPIU_SPPR = TPIU_SPPR_TXMODE_UART;
    
    // Set SWO baud rate prescaler
    // TPIU_ACPR = (CPU_FREQ / SWO_FREQ) - 1
    uint32_t prescaler = (SWO_CPU_FREQUENCY / SWO_BAUDRATE) - 1;
    TPIU_ACPR = prescaler;
    
    // Configure formatter and flush control
    TPIU_FFCR = TPIU_FFCR_ENFCONT;
    
    // Enable ITM
    ITM_TCR = ITM_TCR_ITMENA | ITM_TCR_SWOENA | ITM_TCR_SYNCENA | ITM_TCR_TSENA;
    
    // Enable ITM Port 0 for debug output
    ITM_TER |= (1UL << SWO_ITM_PORT_0);
    
    swo_initialized = true;
    
    // Send initialization message
    swo_puts("\n--- SWO Debug Initialized ---\n");
    
    return true;
}

/**
 * @brief Send a character via SWO
 */
int swo_putchar(int ch)
{
    if (!swo_initialized) {
        return -1;
    }
    
    // Check if ITM Port 0 is available for writing
    if ((ITM_TCR & ITM_TCR_ITMENA) && (ITM_TER & (1UL << SWO_ITM_PORT_0))) {
        // Wait until port is ready
        while (ITM_PORT(SWO_ITM_PORT_0) == 0);
        
        // Send character
        ITM_PORT(SWO_ITM_PORT_0) = (uint8_t)ch;
        
        return ch;
    }
    
    return -1;
}

/**
 * @brief Send a string via SWO
 */
int swo_puts(const char *str)
{
    if (!str || !swo_initialized) {
        return 0;
    }
    
    int count = 0;
    while (*str) {
        if (swo_putchar(*str) >= 0) {
            count++;
        }
        str++;
    }
    
    return count;
}

/**
 * @brief Printf-style formatted output via SWO
 */
int swo_printf(const char *format, ...)
{
    if (!format || !swo_initialized) {
        return 0;
    }
    
    static char buffer[256];  // Static buffer to avoid stack issues
    va_list args;
    
    va_start(args, format);
    int length = vsnprintf(buffer, sizeof(buffer), format, args);
    va_end(args);
    
    if (length > 0) {
        // Ensure null termination
        if (length >= (int)sizeof(buffer)) {
            length = sizeof(buffer) - 1;
            buffer[length] = '\0';
        }
        
        return swo_puts(buffer);
    }
    
    return 0;
}

/**
 * @brief Send raw data via SWO ITM port
 */
void swo_send_data(uint8_t port, uint32_t data, uint8_t size)
{
    if (!swo_initialized || port > 31) {
        return;
    }
    
    // Check if ITM and the specific port are enabled
    if ((ITM_TCR & ITM_TCR_ITMENA) && (ITM_TER & (1UL << port))) {
        // Wait until port is ready
        while (ITM_PORT(port) == 0);
        
        // Send data based on size
        switch (size) {
            case 1:
                ITM_PORT(port) = (uint8_t)data;
                break;
            case 2:
                ITM_PORT(port) = (uint16_t)data;
                break;
            case 4:
            default:
                ITM_PORT(port) = data;
                break;
        }
    }
}

/* C wrapper functions for C compatibility */
extern "C" {
    bool swo_init_c(void) { return swo_init(); }
    int swo_putchar_c(int ch) { return swo_putchar(ch); }
    int swo_puts_c(const char *str) { return swo_puts(str); }
    int swo_printf_c(const char *format, ...) {
        va_list args;
        va_start(args, format);
        
        static char buffer[256];
        int length = vsnprintf(buffer, sizeof(buffer), format, args);
        va_end(args);
        
        if (length > 0) {
            if (length >= (int)sizeof(buffer)) {
                length = sizeof(buffer) - 1;
                buffer[length] = '\0';
            }
            return swo_puts(buffer);
        }
        return 0;
    }
    void swo_send_data_c(uint8_t port, uint32_t data, uint8_t size) {
        swo_send_data(port, data, size);
    }
}