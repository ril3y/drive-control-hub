/**
 * @file switch_monitor.h
 * @brief Vehicle Switch Monitoring System
 * 
 * Handles GPIO monitoring of vehicle switches (Forward, Reverse, Eco, Foot, Brake)
 * and immediate CAN message transmission on state changes.
 * 
 * Features:
 * - Polling-based switch monitoring (100ms interval)
 * - Immediate CAN transmission on state change
 * - Hardware debouncing support for voltage divider inputs
 * - LED feedback on switch events
 */

#ifndef SWITCH_MONITOR_H
#define SWITCH_MONITOR_H

#ifdef __cplusplus
extern "C" {
#endif

#include <stdint.h>
#include <stdbool.h>
#include "stm32f1xx_hal.h"

/* Switch Monitor Configuration */
#define SWITCH_MONITOR_POLL_INTERVAL_MS     100     // Polling interval
#define SWITCH_MONITOR_CAN_ID              0x500   // Switch state CAN message ID
#define SWITCH_MONITOR_QUERY_ID            0x505   // Switch query CAN message ID
#define SWITCH_MONITOR_MESSAGE_SIGNATURE   0x5A    // Message signature byte
#define SWITCH_MONITOR_QUERY_SIGNATURE     0xA5    // Query message signature byte

/* Switch Bit Definitions */
#define SWITCH_BIT_BRAKE                   0       // Bit 0: Brake switch
#define SWITCH_BIT_ECO                     1       // Bit 1: Eco mode switch
#define SWITCH_BIT_REVERSE                 2       // Bit 2: Reverse switch
#define SWITCH_BIT_FOOT                    3       // Bit 3: Foot switch
#define SWITCH_BIT_FORWARD                 4       // Bit 4: Forward switch

/* Switch States Enumeration */
typedef enum {
    SWITCH_STATE_BRAKE   = (1 << SWITCH_BIT_BRAKE),
    SWITCH_STATE_ECO     = (1 << SWITCH_BIT_ECO),
    SWITCH_STATE_REVERSE = (1 << SWITCH_BIT_REVERSE),
    SWITCH_STATE_FOOT    = (1 << SWITCH_BIT_FOOT),
    SWITCH_STATE_FORWARD = (1 << SWITCH_BIT_FORWARD)
} switch_state_flags_t;

/* Switch GPIO Configuration */
typedef struct {
    GPIO_TypeDef *gpio_port;
    uint16_t gpio_pin;
    uint8_t bit_position;
    const char *name;
} switch_gpio_config_t;

/* Switch Monitor Instance */
typedef struct {
    // GPIO configuration
    switch_gpio_config_t switches[5];
    
    // State tracking
    uint8_t current_state;
    uint8_t previous_state;
    uint32_t last_poll_time;
    uint32_t last_change_time;
    
    // CAN communication
    CAN_HandleTypeDef *hcan;
    
    // LED feedback
    GPIO_TypeDef *led_gpio_port;
    uint16_t led_gpio_pin;
    
    // Statistics
    uint32_t state_changes;
    uint32_t messages_sent;
    uint32_t poll_cycles;
    
    // Configuration
    bool enabled;
    uint32_t poll_interval_ms;
    
} switch_monitor_t;

/* Function Prototypes */

/**
 * @brief Initialize switch monitor
 * @param monitor Pointer to switch monitor instance
 * @param hcan Pointer to CAN handle
 * @param led_port GPIO port for feedback LED
 * @param led_pin GPIO pin for feedback LED
 * @return true if initialization successful
 */
bool switch_monitor_init(switch_monitor_t *monitor, 
                        CAN_HandleTypeDef *hcan,
                        GPIO_TypeDef *led_port, 
                        uint16_t led_pin);

/**
 * @brief Configure switch GPIO mapping
 * @param monitor Pointer to switch monitor instance
 */
void switch_monitor_configure_gpio(switch_monitor_t *monitor);

/**
 * @brief Process switch monitoring (call from main loop)
 * @param monitor Pointer to switch monitor instance
 */
void switch_monitor_process(switch_monitor_t *monitor);

/**
 * @brief Get current switch states
 * @param monitor Pointer to switch monitor instance
 * @return Current switch state bitmap
 */
uint8_t switch_monitor_get_states(switch_monitor_t *monitor);

/**
 * @brief Check if specific switch is pressed
 * @param monitor Pointer to switch monitor instance
 * @param switch_flag Switch flag to check
 * @return true if switch is pressed
 */
bool switch_monitor_is_switch_pressed(switch_monitor_t *monitor, switch_state_flags_t switch_flag);

/**
 * @brief Force immediate switch state transmission
 * @param monitor Pointer to switch monitor instance
 * @return true if message sent successfully
 */
bool switch_monitor_force_transmit(switch_monitor_t *monitor);

/**
 * @brief Enable/disable switch monitoring
 * @param monitor Pointer to switch monitor instance
 * @param enabled Enable flag
 */
void switch_monitor_set_enabled(switch_monitor_t *monitor, bool enabled);

/**
 * @brief Set polling interval
 * @param monitor Pointer to switch monitor instance
 * @param interval_ms Polling interval in milliseconds
 */
void switch_monitor_set_poll_interval(switch_monitor_t *monitor, uint32_t interval_ms);

/**
 * @brief Get switch monitoring statistics
 * @param monitor Pointer to switch monitor instance
 * @param state_changes Pointer to receive state change count
 * @param messages_sent Pointer to receive message count
 * @param poll_cycles Pointer to receive poll cycle count
 */
void switch_monitor_get_stats(switch_monitor_t *monitor, 
                             uint32_t *state_changes, 
                             uint32_t *messages_sent, 
                             uint32_t *poll_cycles);

/**
 * @brief Clear switch monitoring statistics
 * @param monitor Pointer to switch monitor instance
 */
void switch_monitor_clear_stats(switch_monitor_t *monitor);

/**
 * @brief Process incoming CAN message (check for query commands)
 * @param monitor Pointer to switch monitor instance
 * @param can_id Received CAN message ID
 * @param data Pointer to received data (8 bytes)
 * @param length Data length
 * @return true if message was processed (query command)
 */
bool switch_monitor_process_can_message(switch_monitor_t *monitor, 
                                       uint32_t can_id, 
                                       const uint8_t *data, 
                                       uint8_t length);

/**
 * @brief Get switch name string
 * @param switch_flag Switch flag
 * @return Switch name string
 */
const char* switch_monitor_get_switch_name(switch_state_flags_t switch_flag);

/* Note: Private functions are declared in the source file */

/* Inline Helper Functions */

/**
 * @brief Check if polling interval has elapsed
 * @param monitor Pointer to switch monitor instance
 * @return true if time to poll
 */
static inline bool switch_monitor_should_poll(switch_monitor_t *monitor) {
    return (HAL_GetTick() - monitor->last_poll_time) >= monitor->poll_interval_ms;
}

/**
 * @brief Check if state has changed
 * @param monitor Pointer to switch monitor instance
 * @return true if state changed
 */
static inline bool switch_monitor_state_changed(switch_monitor_t *monitor) {
    return monitor->current_state != monitor->previous_state;
}

#ifdef __cplusplus
}
#endif

#endif /* SWITCH_MONITOR_H */