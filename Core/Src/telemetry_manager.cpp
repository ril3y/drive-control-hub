/**
 * @file telemetry_manager.cpp
 * @brief Telemetry Manager Implementation
 * 
 * This file implements the main coordination and management functionality
 * for the dual Kelly controller telemetry gateway system.
 */

#include "telemetry_manager.h"
#include "main.h"
#include <string.h>

/* Global Telemetry Manager Instance */
telemetry_manager_t telemetry_manager;

/* Private function prototypes */
static void telemetry_manager_init_default_config(telemetry_manager_t *manager);
static bool telemetry_manager_init_components(telemetry_manager_t *manager);
static void telemetry_manager_update_statistics(telemetry_manager_t *manager);
static bool telemetry_manager_should_process_telemetry(telemetry_manager_t *manager, uint32_t current_time);
static bool telemetry_manager_should_process_gpio(telemetry_manager_t *manager, uint32_t current_time);
static bool telemetry_manager_should_process_leds(telemetry_manager_t *manager, uint32_t current_time);
static bool telemetry_manager_should_process_health(telemetry_manager_t *manager, uint32_t current_time);

/**
 * @brief Initialize telemetry manager
 */
bool telemetry_manager_init(telemetry_manager_t *manager,
                           UART_HandleTypeDef *huart1, UART_HandleTypeDef *huart2,
                           DMA_HandleTypeDef *hdma_usart1_rx, DMA_HandleTypeDef *hdma_usart2_rx,
                           CAN_HandleTypeDef *hcan)
{
    if (!manager || !huart1 || !huart2 || !hdma_usart1_rx || !hdma_usart2_rx || !hcan) {
        return false;
    }

    // Initialize manager structure
    memset(manager, 0, sizeof(telemetry_manager_t));
    
    // Store hardware handles
    manager->huart1 = huart1;
    manager->huart2 = huart2;
    manager->hdma_usart1_rx = hdma_usart1_rx;
    manager->hdma_usart2_rx = hdma_usart2_rx;
    manager->hcan = hcan;
    
    // Initialize default configuration
    telemetry_manager_init_default_config(manager);
    
    // Initialize components
    if (!telemetry_manager_init_components(manager)) {
        return false;
    }
    
    // Initialize LEDs
    telemetry_manager_init_leds(manager);
    
    // Set status
    manager->status = TELEMETRY_STATUS_INITIALIZING;
    manager->initialized = true;
    manager->startup_time = telemetry_manager_get_time();
    
    return true;
}

/**
 * @brief Start telemetry manager
 */
bool telemetry_manager_start(telemetry_manager_t *manager)
{
    if (!manager || !manager->initialized) {
        return false;
    }

    // Start UART DMA handlers
    if (!uart_dma_handlers_start_all()) {
        return false;
    }
    
    // Skip can_publisher_start since CAN is already properly configured and started in main()
    // Just mark the can_publisher as enabled
    if (manager->can_publisher) {
        manager->can_publisher->config.enabled = true;
    }
    
    // Set running status
    manager->running = true;
    manager->status = TELEMETRY_STATUS_RUNNING;
    
    // Initialize timestamps
    uint32_t current_time = telemetry_manager_get_time();
    manager->last_telemetry_time = current_time;
    manager->last_gpio_sample_time = current_time;
    manager->last_led_update_time = current_time;
    manager->last_health_check_time = current_time;
    
    return true;
}

/**
 * @brief Stop telemetry manager
 */
bool telemetry_manager_stop(telemetry_manager_t *manager)
{
    if (!manager) {
        return false;
    }

    // Stop UART DMA handlers
    uart_dma_handlers_stop_all();
    
    // Stop CAN publisher
    can_publisher_stop(manager->can_publisher);
    
    // Set stopped status
    manager->running = false;
    manager->status = TELEMETRY_STATUS_STOPPED;
    
    return true;
}

/**
 * @brief Main telemetry processing loop
 */
void telemetry_manager_process(telemetry_manager_t *manager)
{
    if (!telemetry_manager_is_running(manager)) {
        return;
    }

    uint32_t current_time = telemetry_manager_get_time();
    
    // Process UART DMA handlers (always process for lossless reception)
    uart_dma_handlers_process_all();
    
    // Process telemetry transmission
    if (telemetry_manager_should_process_telemetry(manager, current_time)) {
        telemetry_manager_process_telemetry(manager);
        manager->last_telemetry_time = current_time;
    }
    
    // Process GPIO inputs
    if (telemetry_manager_should_process_gpio(manager, current_time)) {
        telemetry_manager_process_gpio(manager);
        manager->last_gpio_sample_time = current_time;
    }
    
    // Process LED updates
    if (telemetry_manager_should_process_leds(manager, current_time)) {
        telemetry_manager_process_leds(manager);
        manager->last_led_update_time = current_time;
    }
    
    // Process health monitoring
    if (telemetry_manager_should_process_health(manager, current_time)) {
        telemetry_manager_process_health(manager);
        manager->last_health_check_time = current_time;
    }
    
    // Update statistics
    telemetry_manager_update_statistics(manager);
}

/**
 * @brief Process telemetry data transmission
 */
uint8_t telemetry_manager_process_telemetry(telemetry_manager_t *manager)
{
    if (!manager || !manager->auto_can_transmit) {
        return 0;
    }

    // Get combined telemetry data
    kelly_telemetry_t combined_telemetry;
    if (!telemetry_manager_get_combined_telemetry(manager, &combined_telemetry)) {
        return 0;
    }
    
    // Process CAN publisher
    return can_publisher_process(manager->can_publisher, &combined_telemetry, &manager->gpio_inputs);
}

/**
 * @brief Process GPIO input sampling
 */
void telemetry_manager_process_gpio(telemetry_manager_t *manager)
{
    if (!manager) return;
    
    // Read GPIO inputs
    can_publisher_read_gpio_inputs(&manager->gpio_inputs);
    
    // Update statistics
    manager->stats.gpio_samples++;
}

/**
 * @brief Process LED status updates
 */
void telemetry_manager_process_leds(telemetry_manager_t *manager)
{
    if (!manager || !manager->led_enabled) {
        return;
    }

    uint32_t current_time = telemetry_manager_get_time();
    
    // Update LED outputs based on system status
    for (uint8_t i = 0; i < 4; i++) {
        telemetry_manager_update_led_output(&manager->leds[i], current_time);
    }
    
    // Set LED states based on system health
    if (manager->health.controller1_connected) {
        telemetry_manager_set_led_state(manager, 1, LED_STATE_BLINKING_SLOW); // CAN1_G
    } else {
        telemetry_manager_set_led_state(manager, 0, LED_STATE_BLINKING_FAST); // CAN1_Y
    }
    
    if (manager->health.controller2_connected) {
        telemetry_manager_set_led_state(manager, 3, LED_STATE_BLINKING_SLOW); // CAN2_G
    } else {
        telemetry_manager_set_led_state(manager, 2, LED_STATE_BLINKING_FAST); // CAN2_Y
    }
}

/**
 * @brief Process system health monitoring
 */
void telemetry_manager_process_health(telemetry_manager_t *manager)
{
    if (!manager || !manager->health_monitoring_enabled) {
        return;
    }

    telemetry_manager_update_health_status(manager);
    
    // Handle error conditions
    if (!manager->health.system_healthy) {
        telemetry_manager_handle_error(manager, 0);
    }
}

/**
 * @brief Update system health status
 */
void telemetry_manager_update_health_status(telemetry_manager_t *manager)
{
    if (!manager) return;
    
    uint32_t current_time = telemetry_manager_get_time();
    
    // Check controller connections
    manager->health.controller1_connected = kelly_controller_is_connected(&manager->kelly_controllers[0], current_time);
    manager->health.controller2_connected = kelly_controller_is_connected(&manager->kelly_controllers[1], current_time);
    
    // Check UART activity
    uart_dma_handler_t *uart1_handler = uart_dma_get_handler(0);
    uart_dma_handler_t *uart2_handler = uart_dma_get_handler(1);
    
    manager->health.uart1_active = uart1_handler && 
                                  (current_time - uart1_handler->last_activity_time) < TELEMETRY_MANAGER_WATCHDOG_TIMEOUT;
    manager->health.uart2_active = uart2_handler && 
                                  (current_time - uart2_handler->last_activity_time) < TELEMETRY_MANAGER_WATCHDOG_TIMEOUT;
    
    // Check CAN bus activity
    manager->health.can_bus_active = manager->can_publisher && 
                                    (current_time - manager->can_publisher->last_activity_time) < TELEMETRY_MANAGER_WATCHDOG_TIMEOUT;
    
    // Overall system health
    manager->health.system_healthy = (manager->health.controller1_connected || manager->health.controller2_connected) &&
                                    manager->health.can_bus_active;
    
    manager->health.last_health_check_time = current_time;
}

/**
 * @brief Get combined telemetry data from both controllers
 */
bool telemetry_manager_get_combined_telemetry(telemetry_manager_t *manager, kelly_telemetry_t *telemetry)
{
    if (!manager || !telemetry) return false;
    
    // For now, use data from the first connected controller
    // This can be enhanced to combine data from both controllers
    if (manager->health.controller1_connected && manager->kelly_controllers[0].telemetry.valid) {
        *telemetry = manager->kelly_controllers[0].telemetry;
        return true;
    }
    
    if (manager->health.controller2_connected && manager->kelly_controllers[1].telemetry.valid) {
        *telemetry = manager->kelly_controllers[1].telemetry;
        return true;
    }
    
    return false;
}

/**
 * @brief Set LED state
 */
void telemetry_manager_set_led_state(telemetry_manager_t *manager, uint8_t led_index, led_state_t state)
{
    if (!manager || led_index >= 4) return;
    
    manager->leds[led_index].state = state;
    
    // Set blink interval based on state
    switch (state) {
        case LED_STATE_BLINKING_SLOW:
            manager->leds[led_index].blink_interval = TELEMETRY_MANAGER_LED_BLINK_RATE;
            break;
        case LED_STATE_BLINKING_FAST:
            manager->leds[led_index].blink_interval = TELEMETRY_MANAGER_LED_BLINK_RATE / 2;
            break;
        case LED_STATE_BLINKING_ERROR:
            manager->leds[led_index].blink_interval = TELEMETRY_MANAGER_LED_BLINK_RATE / 4;
            break;
        default:
            manager->leds[led_index].blink_interval = 0;
            break;
    }
}

/**
 * @brief Update LED output based on state
 */
void telemetry_manager_update_led_output(led_config_t *led, uint32_t current_time)
{
    if (!led) return;
    
    switch (led->state) {
        case LED_STATE_OFF:
            led->current_output = false;
            break;
            
        case LED_STATE_ON:
            led->current_output = true;
            break;
            
        case LED_STATE_BLINKING_SLOW:
        case LED_STATE_BLINKING_FAST:
        case LED_STATE_BLINKING_ERROR:
            if (telemetry_manager_time_elapsed(led->last_toggle_time, led->blink_interval, current_time)) {
                led->current_output = !led->current_output;
                led->last_toggle_time = current_time;
            }
            break;
    }
    
    // Update GPIO output
    HAL_GPIO_WritePin(led->gpio_port, led->gpio_pin, led->current_output ? GPIO_PIN_SET : GPIO_PIN_RESET);
}

/**
 * @brief Initialize LED configuration
 */
void telemetry_manager_init_leds(telemetry_manager_t *manager)
{
    if (!manager) return;
    
    // Initialize LED configurations based on pin definitions
    manager->leds[0].gpio_port = CAN_LED_1_Y_GPIO_Port;
    manager->leds[0].gpio_pin = CAN_LED_1_Y_Pin;
    manager->leds[0].state = LED_STATE_OFF;
    
    manager->leds[1].gpio_port = CAN_LED_1_G_GPIO_Port;
    manager->leds[1].gpio_pin = CAN_LED_1_G_Pin;
    manager->leds[1].state = LED_STATE_OFF;
    
    manager->leds[2].gpio_port = CAN_LED_2_Y_GPIO_Port;
    manager->leds[2].gpio_pin = CAN_LED_2_Y_Pin;
    manager->leds[2].state = LED_STATE_OFF;
    
    manager->leds[3].gpio_port = CAN_LED_2_G_GPIO_Port;
    manager->leds[3].gpio_pin = CAN_LED_2_G_Pin;
    manager->leds[3].state = LED_STATE_OFF;
    
    // Initialize timestamps
    uint32_t current_time = telemetry_manager_get_time();
    for (uint8_t i = 0; i < 4; i++) {
        manager->leds[i].last_toggle_time = current_time;
        manager->leds[i].blink_interval = TELEMETRY_MANAGER_LED_BLINK_RATE;
        manager->leds[i].current_output = false;
    }
}

/**
 * @brief Initialize default configuration
 */
static void telemetry_manager_init_default_config(telemetry_manager_t *manager)
{
    if (!manager) return;
    
    manager->telemetry_interval = TELEMETRY_MANAGER_DEFAULT_INTERVAL;
    manager->gpio_sample_interval = TELEMETRY_MANAGER_GPIO_INTERVAL;
    manager->led_update_interval = TELEMETRY_MANAGER_LED_BLINK_RATE / 10; // 50ms LED update rate
    manager->health_check_interval = 1000; // 1s health check interval
    
    manager->auto_can_transmit = true;
    manager->led_enabled = true;
    manager->health_monitoring_enabled = true;
}

/**
 * @brief Initialize components
 */
static bool telemetry_manager_init_components(telemetry_manager_t *manager)
{
    if (!manager) return false;
    
    // Initialize Kelly controllers
    kelly_controller_init(&manager->kelly_controllers[0], 0, TELEMETRY_MANAGER_WATCHDOG_TIMEOUT);
    kelly_controller_init(&manager->kelly_controllers[1], 1, TELEMETRY_MANAGER_WATCHDOG_TIMEOUT);
    
    // Initialize UART DMA handlers
    bool uart_success = uart_dma_handlers_init_all(manager->huart1, manager->huart2,
                                                   manager->hdma_usart1_rx, manager->hdma_usart2_rx,
                                                   &manager->kelly_controllers[0], &manager->kelly_controllers[1]);
    
    if (!uart_success) {
        return false;
    }
    
    // Store UART handler references
    manager->uart_handlers[0] = uart_dma_get_handler(0);
    manager->uart_handlers[1] = uart_dma_get_handler(1);
    
    // Initialize CAN publisher
    manager->can_publisher = &can_publisher;
    bool can_success = can_publisher_init(manager->can_publisher, manager->hcan, 
                                          manager->telemetry_interval, manager->auto_can_transmit);
    
    return can_success;
}

/**
 * @brief Update statistics
 */
static void telemetry_manager_update_statistics(telemetry_manager_t *manager)
{
    if (!manager) return;
    
    uint32_t current_time = telemetry_manager_get_time();
    
    // Update uptime
    manager->stats.system_uptime_ms = current_time - manager->startup_time;
    
    // Update packet statistics
    uint32_t controller1_packets_received, controller1_packets_invalid;
    uint32_t controller2_packets_received, controller2_packets_invalid;
    
    kelly_parser_get_stats(&manager->kelly_controllers[0].parser, &controller1_packets_received, &controller1_packets_invalid);
    kelly_parser_get_stats(&manager->kelly_controllers[1].parser, &controller2_packets_received, &controller2_packets_invalid);
    
    manager->stats.controller1_packets = controller1_packets_received;
    manager->stats.controller2_packets = controller2_packets_received;
    manager->stats.total_packets_received = controller1_packets_received + controller2_packets_received;
    manager->stats.total_packets_invalid = controller1_packets_invalid + controller2_packets_invalid;
    
    // Update CAN statistics
    can_publisher_stats_t can_stats;
    can_publisher_get_stats(manager->can_publisher, &can_stats);
    manager->stats.total_can_frames_sent = can_stats.frames_sent;
    manager->stats.total_can_frames_failed = can_stats.frames_failed;
    
    manager->stats.last_stats_update_time = current_time;
}

/**
 * @brief Check if telemetry processing should occur
 */
static bool telemetry_manager_should_process_telemetry(telemetry_manager_t *manager, uint32_t current_time)
{
    return telemetry_manager_time_elapsed(manager->last_telemetry_time, manager->telemetry_interval, current_time);
}

/**
 * @brief Check if GPIO processing should occur
 */
static bool telemetry_manager_should_process_gpio(telemetry_manager_t *manager, uint32_t current_time)
{
    return telemetry_manager_time_elapsed(manager->last_gpio_sample_time, manager->gpio_sample_interval, current_time);
}

/**
 * @brief Check if LED processing should occur
 */
static bool telemetry_manager_should_process_leds(telemetry_manager_t *manager, uint32_t current_time)
{
    return telemetry_manager_time_elapsed(manager->last_led_update_time, manager->led_update_interval, current_time);
}

/**
 * @brief Check if health monitoring should occur
 */
static bool telemetry_manager_should_process_health(telemetry_manager_t *manager, uint32_t current_time)
{
    return telemetry_manager_time_elapsed(manager->last_health_check_time, manager->health_check_interval, current_time);
}

/**
 * @brief Check if time interval has elapsed
 */
bool telemetry_manager_time_elapsed(uint32_t last_time, uint32_t interval, uint32_t current_time)
{
    return telemetry_manager_time_diff(current_time, last_time) >= interval;
}

/**
 * @brief Handle system error condition
 */
void telemetry_manager_handle_error(telemetry_manager_t *manager, uint32_t error_code)
{
    if (!manager) return;
    
    // Set error status
    manager->status = TELEMETRY_STATUS_ERROR;
    
    // Set error LED indicators
    for (uint8_t i = 0; i < 4; i++) {
        telemetry_manager_set_led_state(manager, i, LED_STATE_BLINKING_ERROR);
    }
}

/**
 * @brief Get telemetry statistics
 */
void telemetry_manager_get_stats(telemetry_manager_t *manager, telemetry_stats_t *stats)
{
    if (!manager || !stats) return;
    
    *stats = manager->stats;
}

/**
 * @brief Get system status
 */
telemetry_status_t telemetry_manager_get_status(telemetry_manager_t *manager)
{
    return manager ? manager->status : TELEMETRY_STATUS_UNINIT;
}

/**
 * @brief Set telemetry transmission interval
 */
void telemetry_manager_set_interval(telemetry_manager_t *manager, uint32_t interval_ms)
{
    if (!manager) return;
    
    manager->telemetry_interval = interval_ms;
    
    if (manager->can_publisher) {
        can_publisher_set_interval(manager->can_publisher, interval_ms);
    }
}