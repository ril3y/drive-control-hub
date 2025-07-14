/**
 * @file uart_dma_handler.h
 * @brief UART DMA Circular Buffer Handler
 * 
 * This file provides DMA-based UART reception with circular buffers
 * and IDLE interrupt handling for lossless data reception from
 * Kelly motor controllers.
 */

#ifndef UART_DMA_HANDLER_H
#define UART_DMA_HANDLER_H

#ifdef __cplusplus
extern "C" {
#endif

#include <stdint.h>
#include <stdbool.h>
#include "stm32f1xx_hal.h"
#include "kelly_protocol.h"

/* DMA Buffer Configuration */
#define UART_DMA_BUFFER_SIZE            256
#define UART_DMA_MAX_CONTROLLERS        2

/* UART Controller IDs */
#define UART_CONTROLLER_1               0
#define UART_CONTROLLER_2               1

/* UART DMA Statistics */
typedef struct {
    uint32_t bytes_received;
    uint32_t idle_interrupts;
    uint32_t dma_errors;
    uint32_t buffer_overruns;
    uint32_t packets_processed;
} uart_dma_stats_t;

/* UART DMA Circular Buffer */
typedef struct {
    uint8_t buffer[UART_DMA_BUFFER_SIZE];
    volatile uint16_t head;                  // DMA write position
    volatile uint16_t tail;                  // Application read position
    volatile uint16_t old_pos;               // Previous DMA position
    volatile bool overflow;                  // Buffer overflow flag
    uint32_t buffer_size;                    // Buffer size constant
} uart_dma_buffer_t;

/* UART DMA Handler */
typedef struct {
    UART_HandleTypeDef *huart;              // HAL UART handle
    DMA_HandleTypeDef *hdma_rx;             // HAL DMA handle for RX
    uart_dma_buffer_t rx_buffer;            // Circular receive buffer
    kelly_controller_t *kelly_controller;   // Kelly controller instance
    uint8_t controller_id;                  // Controller ID (0 or 1)
    bool initialized;                       // Initialization flag
    uart_dma_stats_t stats;                 // Statistics
    uint32_t last_activity_time;            // Last activity timestamp
} uart_dma_handler_t;

/* Global DMA Handler Array */
extern uart_dma_handler_t uart_dma_handlers[UART_DMA_MAX_CONTROLLERS];

/* Function Prototypes */

/**
 * @brief Initialize UART DMA handler
 * @param handler Pointer to UART DMA handler structure
 * @param controller_id Controller ID (0 or 1)
 * @param huart Pointer to HAL UART handle
 * @param hdma_rx Pointer to HAL DMA RX handle
 * @param kelly_controller Pointer to Kelly controller instance
 * @return true if initialization successful, false otherwise
 */
bool uart_dma_handler_init(uart_dma_handler_t *handler, uint8_t controller_id,
                           UART_HandleTypeDef *huart, DMA_HandleTypeDef *hdma_rx,
                           kelly_controller_t *kelly_controller);

/**
 * @brief Start UART DMA reception
 * @param handler Pointer to UART DMA handler structure
 * @return true if start successful, false otherwise
 */
bool uart_dma_handler_start(uart_dma_handler_t *handler);

/**
 * @brief Stop UART DMA reception
 * @param handler Pointer to UART DMA handler structure
 * @return true if stop successful, false otherwise
 */
bool uart_dma_handler_stop(uart_dma_handler_t *handler);

/**
 * @brief Process UART IDLE interrupt
 * @param handler Pointer to UART DMA handler structure
 * @return Number of bytes processed
 */
uint16_t uart_dma_handler_idle_callback(uart_dma_handler_t *handler);

/**
 * @brief Process DMA transfer complete interrupt
 * @param handler Pointer to UART DMA handler structure
 */
void uart_dma_handler_dma_complete_callback(uart_dma_handler_t *handler);

/**
 * @brief Process DMA half transfer complete interrupt
 * @param handler Pointer to UART DMA handler structure
 */
void uart_dma_handler_dma_half_complete_callback(uart_dma_handler_t *handler);

/**
 * @brief Process DMA error interrupt
 * @param handler Pointer to UART DMA handler structure
 */
void uart_dma_handler_dma_error_callback(uart_dma_handler_t *handler);

/**
 * @brief Get available data length in circular buffer
 * @param handler Pointer to UART DMA handler structure
 * @return Number of bytes available to read
 */
uint16_t uart_dma_handler_get_available_data(uart_dma_handler_t *handler);

/**
 * @brief Read data from circular buffer
 * @param handler Pointer to UART DMA handler structure
 * @param data Pointer to destination buffer
 * @param max_length Maximum number of bytes to read
 * @return Number of bytes actually read
 */
uint16_t uart_dma_handler_read_data(uart_dma_handler_t *handler, uint8_t *data, uint16_t max_length);

/**
 * @brief Process received data through Kelly protocol parser
 * @param handler Pointer to UART DMA handler structure
 * @param data Pointer to received data
 * @param length Number of bytes received
 * @return Number of packets processed
 */
uint16_t uart_dma_handler_process_data(uart_dma_handler_t *handler, const uint8_t *data, uint16_t length);

/**
 * @brief Check for buffer overflow and handle it
 * @param handler Pointer to UART DMA handler structure
 * @return true if overflow detected and handled, false otherwise
 */
bool uart_dma_handler_check_overflow(uart_dma_handler_t *handler);

/**
 * @brief Reset circular buffer
 * @param handler Pointer to UART DMA handler structure
 */
void uart_dma_handler_reset_buffer(uart_dma_handler_t *handler);

/**
 * @brief Get UART DMA statistics
 * @param handler Pointer to UART DMA handler structure
 * @param stats Pointer to statistics structure to fill
 */
void uart_dma_handler_get_stats(uart_dma_handler_t *handler, uart_dma_stats_t *stats);

/**
 * @brief Clear UART DMA statistics
 * @param handler Pointer to UART DMA handler structure
 */
void uart_dma_handler_clear_stats(uart_dma_handler_t *handler);

/**
 * @brief Initialize all UART DMA handlers
 * @param huart1 Pointer to UART1 handle
 * @param huart2 Pointer to UART2 handle
 * @param hdma_usart1_rx Pointer to UART1 DMA RX handle
 * @param hdma_usart2_rx Pointer to UART2 DMA RX handle
 * @param kelly_controller1 Pointer to Kelly controller 1 instance
 * @param kelly_controller2 Pointer to Kelly controller 2 instance
 * @return true if all handlers initialized successfully, false otherwise
 */
bool uart_dma_handlers_init_all(UART_HandleTypeDef *huart1, UART_HandleTypeDef *huart2,
                                 DMA_HandleTypeDef *hdma_usart1_rx, DMA_HandleTypeDef *hdma_usart2_rx,
                                 kelly_controller_t *kelly_controller1, kelly_controller_t *kelly_controller2);

/**
 * @brief Start all UART DMA handlers
 * @return true if all handlers started successfully, false otherwise
 */
bool uart_dma_handlers_start_all(void);

/**
 * @brief Stop all UART DMA handlers
 * @return true if all handlers stopped successfully, false otherwise
 */
bool uart_dma_handlers_stop_all(void);

/**
 * @brief Process all UART DMA handlers
 * @return Total number of packets processed
 */
uint16_t uart_dma_handlers_process_all(void);

/**
 * @brief Get handler by controller ID
 * @param controller_id Controller ID (0 or 1)
 * @return Pointer to handler, or NULL if invalid ID
 */
uart_dma_handler_t* uart_dma_get_handler(uint8_t controller_id);

/**
 * @brief UART1 IDLE interrupt callback (to be called from interrupt handler)
 */
void uart_dma_uart1_idle_callback(void);

/**
 * @brief UART2 IDLE interrupt callback (to be called from interrupt handler)
 */
void uart_dma_uart2_idle_callback(void);

/**
 * @brief UART1 DMA callbacks (to be called from DMA interrupt handlers)
 */
void uart_dma_uart1_dma_complete_callback(void);
void uart_dma_uart1_dma_half_complete_callback(void);
void uart_dma_uart1_dma_error_callback(void);

/**
 * @brief UART2 DMA callbacks (to be called from DMA interrupt handlers)
 */
void uart_dma_uart2_dma_complete_callback(void);
void uart_dma_uart2_dma_half_complete_callback(void);
void uart_dma_uart2_dma_error_callback(void);

/* Inline helper functions */

/**
 * @brief Calculate circular buffer position difference
 * @param new_pos New position
 * @param old_pos Old position
 * @param buffer_size Buffer size
 * @return Number of bytes between positions
 */
static inline uint16_t uart_dma_calc_pos_diff(uint16_t new_pos, uint16_t old_pos, uint16_t buffer_size)
{
    if (new_pos >= old_pos) {
        return new_pos - old_pos;
    } else {
        return buffer_size - old_pos + new_pos;
    }
}

/**
 * @brief Check if buffer position is valid
 * @param pos Position to check
 * @param buffer_size Buffer size
 * @return true if position is valid, false otherwise
 */
static inline bool uart_dma_is_pos_valid(uint16_t pos, uint16_t buffer_size)
{
    return pos < buffer_size;
}

/**
 * @brief Get current DMA counter value
 * @param hdma DMA handle
 * @return Current counter value
 */
static inline uint16_t uart_dma_get_counter(DMA_HandleTypeDef *hdma)
{
    return (uint16_t)__HAL_DMA_GET_COUNTER(hdma);
}

/**
 * @brief Calculate current DMA buffer position
 * @param hdma DMA handle
 * @param buffer_size Buffer size
 * @return Current buffer position
 */
static inline uint16_t uart_dma_get_buffer_pos(DMA_HandleTypeDef *hdma, uint16_t buffer_size)
{
    return buffer_size - uart_dma_get_counter(hdma);
}

#ifdef __cplusplus
}
#endif

#endif /* UART_DMA_HANDLER_H */