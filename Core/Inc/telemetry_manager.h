/**
 * @file telemetry_manager.h
 * @brief Telemetry Manager for Kelly Controller Gateway
 * 
 * This file provides the main coordination and management functionality
 * for the dual Kelly controller telemetry gateway system.
 * 
 * The telemetry manager coordinates:
 * - UART DMA handlers for receiving Kelly controller data
 * - Kelly protocol parsers for decoding telemetry
 * - CAN publisher for transmitting data frames
 * - GPIO input monitoring
 * - LED status indicators
 * - System health monitoring
 */

#ifndef TELEMETRY_MANAGER_H
#define TELEMETRY_MANAGER_H

#ifdef __cplusplus
extern "C" {
#endif

#include <stdint.h>
#include <stdbool.h>
#include "stm32f1xx_hal.h"
#include "kelly_protocol.h"
#include "uart_dma_handler.h"
#include "can_publisher.h"

/* Telemetry Manager Configuration */
#define TELEMETRY_MANAGER_MAX_CONTROLLERS   2
#define TELEMETRY_MANAGER_DEFAULT_INTERVAL  100     // 100ms default interval
#define TELEMETRY_MANAGER_GPIO_INTERVAL     10      // 10ms GPIO sampling interval
#define TELEMETRY_MANAGER_LED_BLINK_RATE    500     // 500ms LED blink rate
#define TELEMETRY_MANAGER_WATCHDOG_TIMEOUT  5000    // 5s watchdog timeout

/* System Status Flags */
typedef enum {
    TELEMETRY_STATUS_UNINIT = 0,
    TELEMETRY_STATUS_INITIALIZING,
    TELEMETRY_STATUS_RUNNING,
    TELEMETRY_STATUS_ERROR,
    TELEMETRY_STATUS_STOPPED
} telemetry_status_t;

/* LED States */
typedef enum {
    LED_STATE_OFF = 0,
    LED_STATE_ON,
    LED_STATE_BLINKING_SLOW,
    LED_STATE_BLINKING_FAST,
    LED_STATE_BLINKING_ERROR
} led_state_t;

/* LED Configuration */
typedef struct {
    GPIO_TypeDef *gpio_port;
    uint16_t gpio_pin;
    led_state_t state;
    uint32_t last_toggle_time;
    uint32_t blink_interval;
    bool current_output;
} led_config_t;

/* System Health Status */
typedef struct {
    bool controller1_connected;
    bool controller2_connected;
    bool can_bus_active;
    bool uart1_active;
    bool uart2_active;
    bool system_healthy;
    uint32_t last_health_check_time;
} system_health_t;

/* Telemetry Statistics */
typedef struct {
    uint32_t total_packets_received;
    uint32_t total_packets_invalid;
    uint32_t total_can_frames_sent;
    uint32_t total_can_frames_failed;
    uint32_t controller1_packets;
    uint32_t controller2_packets;
    uint32_t gpio_samples;
    uint32_t system_uptime_ms;
    uint32_t last_stats_update_time;
} telemetry_stats_t;

/* Telemetry Manager Instance */
typedef struct {
    // System status
    telemetry_status_t status;
    bool initialized;
    bool running;
    uint32_t startup_time;
    
    // Component instances
    kelly_controller_t kelly_controllers[TELEMETRY_MANAGER_MAX_CONTROLLERS];
    uart_dma_handler_t *uart_handlers[TELEMETRY_MANAGER_MAX_CONTROLLERS];
    can_publisher_t *can_publisher;
    
    // Hardware handles
    UART_HandleTypeDef *huart1;
    UART_HandleTypeDef *huart2;
    DMA_HandleTypeDef *hdma_usart1_rx;
    DMA_HandleTypeDef *hdma_usart2_rx;
    CAN_HandleTypeDef *hcan;
    
    // Timing configuration
    uint32_t telemetry_interval;
    uint32_t gpio_sample_interval;
    uint32_t led_update_interval;
    uint32_t health_check_interval;
    
    // Last activity timestamps
    uint32_t last_telemetry_time;
    uint32_t last_gpio_sample_time;
    uint32_t last_led_update_time;
    uint32_t last_health_check_time;
    
    // GPIO and LED management
    gpio_inputs_t gpio_inputs;
    led_config_t leds[4];  // 4 LEDs: CAN1_Y, CAN1_G, CAN2_Y, CAN2_G
    
    // System health and statistics
    system_health_t health;
    telemetry_stats_t stats;
    
    // Configuration flags
    bool auto_can_transmit;
    bool led_enabled;
    bool health_monitoring_enabled;
    
} telemetry_manager_t;

/* Global Telemetry Manager Instance */
extern telemetry_manager_t telemetry_manager;

/* Function Prototypes */

/**
 * @brief Initialize telemetry manager
 * @param manager Pointer to telemetry manager instance
 * @param huart1 Pointer to UART1 handle
 * @param huart2 Pointer to UART2 handle
 * @param hdma_usart1_rx Pointer to UART1 DMA RX handle
 * @param hdma_usart2_rx Pointer to UART2 DMA RX handle
 * @param hcan Pointer to CAN handle
 * @return true if initialization successful, false otherwise
 */
bool telemetry_manager_init(telemetry_manager_t *manager,
                           UART_HandleTypeDef *huart1, UART_HandleTypeDef *huart2,
                           DMA_HandleTypeDef *hdma_usart1_rx, DMA_HandleTypeDef *hdma_usart2_rx,
                           CAN_HandleTypeDef *hcan);

/**
 * @brief Start telemetry manager
 * @param manager Pointer to telemetry manager instance
 * @return true if start successful, false otherwise
 */
bool telemetry_manager_start(telemetry_manager_t *manager);

/**
 * @brief Stop telemetry manager
 * @param manager Pointer to telemetry manager instance
 * @return true if stop successful, false otherwise
 */
bool telemetry_manager_stop(telemetry_manager_t *manager);

/**
 * @brief Main telemetry processing loop (call from main loop)
 * @param manager Pointer to telemetry manager instance
 */
void telemetry_manager_process(telemetry_manager_t *manager);

/**
 * @brief Process telemetry data transmission
 * @param manager Pointer to telemetry manager instance
 * @return Number of CAN frames transmitted
 */
uint8_t telemetry_manager_process_telemetry(telemetry_manager_t *manager);

/**
 * @brief Process GPIO input sampling
 * @param manager Pointer to telemetry manager instance
 */
void telemetry_manager_process_gpio(telemetry_manager_t *manager);

/**
 * @brief Process LED status updates
 * @param manager Pointer to telemetry manager instance
 */
void telemetry_manager_process_leds(telemetry_manager_t *manager);

/**
 * @brief Process system health monitoring
 * @param manager Pointer to telemetry manager instance
 */
void telemetry_manager_process_health(telemetry_manager_t *manager);

/**
 * @brief Update LED state
 * @param manager Pointer to telemetry manager instance
 * @param led_index LED index (0-3)
 * @param state New LED state
 */
void telemetry_manager_set_led_state(telemetry_manager_t *manager, uint8_t led_index, led_state_t state);

/**
 * @brief Update system health status
 * @param manager Pointer to telemetry manager instance
 */
void telemetry_manager_update_health_status(telemetry_manager_t *manager);

/**
 * @brief Get combined telemetry data from both controllers
 * @param manager Pointer to telemetry manager instance
 * @param telemetry Pointer to telemetry structure to fill
 * @return true if valid data available, false otherwise
 */
bool telemetry_manager_get_combined_telemetry(telemetry_manager_t *manager, kelly_telemetry_t *telemetry);

/**
 * @brief Get telemetry statistics
 * @param manager Pointer to telemetry manager instance
 * @param stats Pointer to statistics structure to fill
 */
void telemetry_manager_get_stats(telemetry_manager_t *manager, telemetry_stats_t *stats);

/**
 * @brief Clear telemetry statistics
 * @param manager Pointer to telemetry manager instance
 */
void telemetry_manager_clear_stats(telemetry_manager_t *manager);

/**
 * @brief Set telemetry transmission interval
 * @param manager Pointer to telemetry manager instance
 * @param interval_ms New interval in milliseconds
 */
void telemetry_manager_set_interval(telemetry_manager_t *manager, uint32_t interval_ms);

/**
 * @brief Enable/disable automatic CAN transmission
 * @param manager Pointer to telemetry manager instance
 * @param enabled Enable flag
 */
void telemetry_manager_set_auto_transmit(telemetry_manager_t *manager, bool enabled);

/**
 * @brief Enable/disable LED indicators
 * @param manager Pointer to telemetry manager instance
 * @param enabled Enable flag
 */
void telemetry_manager_set_led_enabled(telemetry_manager_t *manager, bool enabled);

/**
 * @brief Enable/disable health monitoring
 * @param manager Pointer to telemetry manager instance
 * @param enabled Enable flag
 */
void telemetry_manager_set_health_monitoring(telemetry_manager_t *manager, bool enabled);

/**
 * @brief Get system status
 * @param manager Pointer to telemetry manager instance
 * @return Current system status
 */
telemetry_status_t telemetry_manager_get_status(telemetry_manager_t *manager);

/**
 * @brief Get system health information
 * @param manager Pointer to telemetry manager instance
 * @param health Pointer to health structure to fill
 */
void telemetry_manager_get_health(telemetry_manager_t *manager, system_health_t *health);

/**
 * @brief Check if controller is connected
 * @param manager Pointer to telemetry manager instance
 * @param controller_id Controller ID (0 or 1)
 * @return true if controller connected, false otherwise
 */
bool telemetry_manager_is_controller_connected(telemetry_manager_t *manager, uint8_t controller_id);

/**
 * @brief Get controller telemetry data
 * @param manager Pointer to telemetry manager instance
 * @param controller_id Controller ID (0 or 1)
 * @param telemetry Pointer to telemetry structure to fill
 * @return true if valid data available, false otherwise
 */
bool telemetry_manager_get_controller_telemetry(telemetry_manager_t *manager, uint8_t controller_id, kelly_telemetry_t *telemetry);

/**
 * @brief Force immediate telemetry transmission
 * @param manager Pointer to telemetry manager instance
 * @return Number of CAN frames transmitted
 */
uint8_t telemetry_manager_force_transmit(telemetry_manager_t *manager);

/**
 * @brief Reset telemetry manager
 * @param manager Pointer to telemetry manager instance
 */
void telemetry_manager_reset(telemetry_manager_t *manager);

/**
 * @brief Handle system error condition
 * @param manager Pointer to telemetry manager instance
 * @param error_code Error code
 */
void telemetry_manager_handle_error(telemetry_manager_t *manager, uint32_t error_code);

/**
 * @brief Initialize LED configuration
 * @param manager Pointer to telemetry manager instance
 */
void telemetry_manager_init_leds(telemetry_manager_t *manager);

/**
 * @brief Update LED output based on state
 * @param led Pointer to LED configuration
 * @param current_time Current system time
 */
void telemetry_manager_update_led_output(led_config_t *led, uint32_t current_time);

/**
 * @brief Check if time interval has elapsed
 * @param last_time Last timestamp
 * @param interval Interval in milliseconds
 * @param current_time Current system time
 * @return true if interval elapsed, false otherwise
 */
bool telemetry_manager_time_elapsed(uint32_t last_time, uint32_t interval, uint32_t current_time);

/* Inline helper functions */

/**
 * @brief Get current system time
 * @return Current system time in milliseconds
 */
static inline uint32_t telemetry_manager_get_time(void)
{
    return HAL_GetTick();
}

/**
 * @brief Calculate time difference
 * @param current_time Current time
 * @param last_time Last time
 * @return Time difference in milliseconds
 */
static inline uint32_t telemetry_manager_time_diff(uint32_t current_time, uint32_t last_time)
{
    return current_time - last_time;
}

/**
 * @brief Check if telemetry data is valid
 * @param telemetry Pointer to telemetry data
 * @return true if valid, false otherwise
 */
static inline bool telemetry_manager_is_telemetry_valid(const kelly_telemetry_t *telemetry)
{
    return telemetry && telemetry->valid;
}

/**
 * @brief Check if system is running
 * @param manager Pointer to telemetry manager instance
 * @return true if running, false otherwise
 */
static inline bool telemetry_manager_is_running(const telemetry_manager_t *manager)
{
    return manager && manager->running && manager->status == TELEMETRY_STATUS_RUNNING;
}

#ifdef __cplusplus
}
#endif

#endif /* TELEMETRY_MANAGER_H */