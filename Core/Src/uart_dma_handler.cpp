/**
 * @file uart_dma_handler.cpp
 * @brief UART DMA Circular Buffer Handler Implementation
 * 
 * This file implements DMA-based UART reception with circular buffers
 * and IDLE interrupt handling for lossless data reception.
 */

#include "uart_dma_handler.h"
#include <string.h>

/* Global DMA Handler Array */
uart_dma_handler_t uart_dma_handlers[UART_DMA_MAX_CONTROLLERS];

/* Private function prototypes */
static uint16_t uart_dma_process_circular_buffer(uart_dma_handler_t *handler);
static void uart_dma_handle_buffer_wraparound(uart_dma_handler_t *handler, uint16_t old_pos, uint16_t new_pos);
static void uart_dma_process_linear_data(uart_dma_handler_t *handler, uint16_t start_pos, uint16_t length);

/**
 * @brief Initialize UART DMA handler
 */
bool uart_dma_handler_init(uart_dma_handler_t *handler, uint8_t controller_id,
                           UART_HandleTypeDef *huart, DMA_HandleTypeDef *hdma_rx,
                           kelly_controller_t *kelly_controller)
{
    if (!handler || !huart || !hdma_rx || !kelly_controller) {
        return false;
    }

    if (controller_id >= UART_DMA_MAX_CONTROLLERS) {
        return false;
    }

    // Initialize handler structure
    memset(handler, 0, sizeof(uart_dma_handler_t));
    
    handler->huart = huart;
    handler->hdma_rx = hdma_rx;
    handler->kelly_controller = kelly_controller;
    handler->controller_id = controller_id;
    
    // Initialize circular buffer
    handler->rx_buffer.head = 0;
    handler->rx_buffer.tail = 0;
    handler->rx_buffer.old_pos = 0;
    handler->rx_buffer.overflow = false;
    handler->rx_buffer.buffer_size = UART_DMA_BUFFER_SIZE;
    
    // Clear statistics
    memset(&handler->stats, 0, sizeof(uart_dma_stats_t));
    
    handler->initialized = true;
    handler->last_activity_time = HAL_GetTick();
    
    return true;
}

/**
 * @brief Start UART DMA reception
 */
bool uart_dma_handler_start(uart_dma_handler_t *handler)
{
    if (!handler || !handler->initialized) {
        return false;
    }

    // Reset buffer state
    uart_dma_handler_reset_buffer(handler);
    
    // Enable IDLE interrupt
    __HAL_UART_ENABLE_IT(handler->huart, UART_IT_IDLE);
    
    // Start DMA reception in circular mode
    HAL_StatusTypeDef status = HAL_UART_Receive_DMA(handler->huart, 
                                                    handler->rx_buffer.buffer, 
                                                    UART_DMA_BUFFER_SIZE);
    
    if (status != HAL_OK) {
        return false;
    }
    
    return true;
}

/**
 * @brief Stop UART DMA reception
 */
bool uart_dma_handler_stop(uart_dma_handler_t *handler)
{
    if (!handler || !handler->initialized) {
        return false;
    }

    // Disable IDLE interrupt
    __HAL_UART_DISABLE_IT(handler->huart, UART_IT_IDLE);
    
    // Stop DMA reception
    HAL_StatusTypeDef status = HAL_UART_DMAStop(handler->huart);
    
    return status == HAL_OK;
}

/**
 * @brief Process UART IDLE interrupt
 */
uint16_t uart_dma_handler_idle_callback(uart_dma_handler_t *handler)
{
    if (!handler || !handler->initialized) {
        return 0;
    }

    // Clear IDLE flag
    __HAL_UART_CLEAR_IDLEFLAG(handler->huart);
    
    // Update statistics
    handler->stats.idle_interrupts++;
    handler->last_activity_time = HAL_GetTick();
    
    // Process circular buffer
    return uart_dma_process_circular_buffer(handler);
}

/**
 * @brief Process DMA transfer complete interrupt
 */
void uart_dma_handler_dma_complete_callback(uart_dma_handler_t *handler)
{
    if (!handler || !handler->initialized) {
        return;
    }
    
    // Process circular buffer on transfer complete
    uart_dma_process_circular_buffer(handler);
}

/**
 * @brief Process DMA half transfer complete interrupt
 */
void uart_dma_handler_dma_half_complete_callback(uart_dma_handler_t *handler)
{
    if (!handler || !handler->initialized) {
        return;
    }
    
    // Process circular buffer on half transfer complete
    uart_dma_process_circular_buffer(handler);
}

/**
 * @brief Process DMA error interrupt
 */
void uart_dma_handler_dma_error_callback(uart_dma_handler_t *handler)
{
    if (!handler || !handler->initialized) {
        return;
    }
    
    // Update error statistics
    handler->stats.dma_errors++;
    
    // Try to restart DMA
    uart_dma_handler_stop(handler);
    uart_dma_handler_start(handler);
}

/**
 * @brief Process circular buffer data
 */
static uint16_t uart_dma_process_circular_buffer(uart_dma_handler_t *handler)
{
    if (!handler) return 0;
    
    // Get current DMA position
    uint16_t current_pos = uart_dma_get_buffer_pos(handler->hdma_rx, UART_DMA_BUFFER_SIZE);
    uint16_t old_pos = handler->rx_buffer.old_pos;
    
    if (current_pos == old_pos) {
        return 0; // No new data
    }
    
    uint16_t bytes_processed = 0;
    
    if (current_pos > old_pos) {
        // Linear case: process data from old_pos to current_pos
        uart_dma_process_linear_data(handler, old_pos, current_pos - old_pos);
        bytes_processed = current_pos - old_pos;
    } else {
        // Wraparound case: process data in two parts
        uart_dma_handle_buffer_wraparound(handler, old_pos, current_pos);
        bytes_processed = (UART_DMA_BUFFER_SIZE - old_pos) + current_pos;
    }
    
    // Update old position
    handler->rx_buffer.old_pos = current_pos;
    
    // Update statistics
    handler->stats.bytes_received += bytes_processed;
    
    return bytes_processed;
}

/**
 * @brief Handle buffer wraparound case
 */
static void uart_dma_handle_buffer_wraparound(uart_dma_handler_t *handler, uint16_t old_pos, uint16_t new_pos)
{
    if (!handler) return;
    
    // Process data from old_pos to end of buffer
    if (old_pos < UART_DMA_BUFFER_SIZE) {
        uart_dma_process_linear_data(handler, old_pos, UART_DMA_BUFFER_SIZE - old_pos);
    }
    
    // Process data from beginning of buffer to new_pos
    if (new_pos > 0) {
        uart_dma_process_linear_data(handler, 0, new_pos);
    }
}

/**
 * @brief Process linear data segment
 */
static void uart_dma_process_linear_data(uart_dma_handler_t *handler, uint16_t start_pos, uint16_t length)
{
    if (!handler || length == 0) return;
    
    // Boundary check
    if (start_pos + length > UART_DMA_BUFFER_SIZE) {
        length = UART_DMA_BUFFER_SIZE - start_pos;
    }
    
    // Process data through Kelly protocol parser
    uint16_t packets_processed = uart_dma_handler_process_data(handler, 
                                                               &handler->rx_buffer.buffer[start_pos], 
                                                               length);
    
    handler->stats.packets_processed += packets_processed;
}

/**
 * @brief Process received data through Kelly protocol parser
 */
uint16_t uart_dma_handler_process_data(uart_dma_handler_t *handler, const uint8_t *data, uint16_t length)
{
    if (!handler || !data || length == 0) {
        return 0;
    }
    
    // Process data through Kelly protocol parser
    bool packet_processed = kelly_parser_process_data(&handler->kelly_controller->parser, 
                                                      data, 
                                                      length, 
                                                      &handler->kelly_controller->telemetry);
    
    if (packet_processed) {
        // Update controller connection status
        kelly_controller_update_connection(handler->kelly_controller, HAL_GetTick());
        return 1;
    }
    
    return 0;
}

/**
 * @brief Get available data length in circular buffer
 */
uint16_t uart_dma_handler_get_available_data(uart_dma_handler_t *handler)
{
    if (!handler || !handler->initialized) {
        return 0;
    }
    
    uint16_t current_pos = uart_dma_get_buffer_pos(handler->hdma_rx, UART_DMA_BUFFER_SIZE);
    return uart_dma_calc_pos_diff(current_pos, handler->rx_buffer.old_pos, UART_DMA_BUFFER_SIZE);
}

/**
 * @brief Check for buffer overflow and handle it
 */
bool uart_dma_handler_check_overflow(uart_dma_handler_t *handler)
{
    if (!handler || !handler->initialized) {
        return false;
    }
    
    uint16_t available_data = uart_dma_handler_get_available_data(handler);
    
    if (available_data > (UART_DMA_BUFFER_SIZE * 3 / 4)) {
        handler->rx_buffer.overflow = true;
        handler->stats.buffer_overruns++;
        
        // Force process buffer to prevent data loss
        uart_dma_process_circular_buffer(handler);
        
        return true;
    }
    
    return false;
}

/**
 * @brief Reset circular buffer
 */
void uart_dma_handler_reset_buffer(uart_dma_handler_t *handler)
{
    if (!handler) return;
    
    handler->rx_buffer.head = 0;
    handler->rx_buffer.tail = 0;
    handler->rx_buffer.old_pos = 0;
    handler->rx_buffer.overflow = false;
    
    // Reset Kelly parser state
    kelly_parser_reset(&handler->kelly_controller->parser);
}

/**
 * @brief Get UART DMA statistics
 */
void uart_dma_handler_get_stats(uart_dma_handler_t *handler, uart_dma_stats_t *stats)
{
    if (!handler || !stats) return;
    
    *stats = handler->stats;
}

/**
 * @brief Clear UART DMA statistics
 */
void uart_dma_handler_clear_stats(uart_dma_handler_t *handler)
{
    if (!handler) return;
    
    memset(&handler->stats, 0, sizeof(uart_dma_stats_t));
}

/**
 * @brief Initialize all UART DMA handlers
 */
bool uart_dma_handlers_init_all(UART_HandleTypeDef *huart1, UART_HandleTypeDef *huart2,
                                 DMA_HandleTypeDef *hdma_usart1_rx, DMA_HandleTypeDef *hdma_usart2_rx,
                                 kelly_controller_t *kelly_controller1, kelly_controller_t *kelly_controller2)
{
    bool success = true;
    
    // Initialize UART1 handler (Controller 1)
    success &= uart_dma_handler_init(&uart_dma_handlers[0], UART_CONTROLLER_1, 
                                     huart1, hdma_usart1_rx, kelly_controller1);
    
    // Initialize UART2 handler (Controller 2)
    success &= uart_dma_handler_init(&uart_dma_handlers[1], UART_CONTROLLER_2, 
                                     huart2, hdma_usart2_rx, kelly_controller2);
    
    return success;
}

/**
 * @brief Start all UART DMA handlers
 */
bool uart_dma_handlers_start_all(void)
{
    bool success = true;
    
    for (uint8_t i = 0; i < UART_DMA_MAX_CONTROLLERS; i++) {
        success &= uart_dma_handler_start(&uart_dma_handlers[i]);
    }
    
    return success;
}

/**
 * @brief Stop all UART DMA handlers
 */
bool uart_dma_handlers_stop_all(void)
{
    bool success = true;
    
    for (uint8_t i = 0; i < UART_DMA_MAX_CONTROLLERS; i++) {
        success &= uart_dma_handler_stop(&uart_dma_handlers[i]);
    }
    
    return success;
}

/**
 * @brief Process all UART DMA handlers
 */
uint16_t uart_dma_handlers_process_all(void)
{
    uint16_t total_processed = 0;
    
    for (uint8_t i = 0; i < UART_DMA_MAX_CONTROLLERS; i++) {
        total_processed += uart_dma_process_circular_buffer(&uart_dma_handlers[i]);
        uart_dma_handler_check_overflow(&uart_dma_handlers[i]);
    }
    
    return total_processed;
}

/**
 * @brief Get handler by controller ID
 */
uart_dma_handler_t* uart_dma_get_handler(uint8_t controller_id)
{
    if (controller_id >= UART_DMA_MAX_CONTROLLERS) {
        return NULL;
    }
    
    return &uart_dma_handlers[controller_id];
}

/**
 * @brief UART1 IDLE interrupt callback
 */
void uart_dma_uart1_idle_callback(void)
{
    uart_dma_handler_idle_callback(&uart_dma_handlers[UART_CONTROLLER_1]);
}

/**
 * @brief UART2 IDLE interrupt callback
 */
void uart_dma_uart2_idle_callback(void)
{
    uart_dma_handler_idle_callback(&uart_dma_handlers[UART_CONTROLLER_2]);
}

/**
 * @brief UART1 DMA callbacks
 */
void uart_dma_uart1_dma_complete_callback(void)
{
    uart_dma_handler_dma_complete_callback(&uart_dma_handlers[UART_CONTROLLER_1]);
}

void uart_dma_uart1_dma_half_complete_callback(void)
{
    uart_dma_handler_dma_half_complete_callback(&uart_dma_handlers[UART_CONTROLLER_1]);
}

void uart_dma_uart1_dma_error_callback(void)
{
    uart_dma_handler_dma_error_callback(&uart_dma_handlers[UART_CONTROLLER_1]);
}

/**
 * @brief UART2 DMA callbacks
 */
void uart_dma_uart2_dma_complete_callback(void)
{
    uart_dma_handler_dma_complete_callback(&uart_dma_handlers[UART_CONTROLLER_2]);
}

void uart_dma_uart2_dma_half_complete_callback(void)
{
    uart_dma_handler_dma_half_complete_callback(&uart_dma_handlers[UART_CONTROLLER_2]);
}

void uart_dma_uart2_dma_error_callback(void)
{
    uart_dma_handler_dma_error_callback(&uart_dma_handlers[UART_CONTROLLER_2]);
}