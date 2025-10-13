/**
 * @file can_manager.h  
 * @brief CAN Bus Management System
 *
 * Handles CAN bus initialization, message transmission, and system keepalive.
 * Provides a clean interface for CAN communication throughout the system.
 */

#ifndef CAN_MANAGER_H
#define CAN_MANAGER_H

#ifdef __cplusplus
extern "C" {
#endif

#include <stdint.h>
#include <stdbool.h>
#include "stm32f1xx_hal.h"

/* CAN Manager Configuration */
#define CAN_MANAGER_KEEPALIVE_ID           0x600   // Wiring harness heartbeat CAN ID (unique to this device)
#define CAN_MANAGER_KEEPALIVE_INTERVAL_MS  5000    // Keepalive every 5 seconds
#define CAN_MANAGER_KEEPALIVE_SIGNATURE    0xAA    // Heartbeat signature byte (per protocol)

/* System Status Codes */
typedef enum {
    CAN_SYSTEM_STATUS_OK = 0x01,
    CAN_SYSTEM_STATUS_ERROR = 0x00,
    CAN_SYSTEM_STATUS_WARNING = 0x02,
    CAN_SYSTEM_STATUS_INIT = 0x03
} can_system_status_t;

/* CAN Manager Statistics */
typedef struct {
    uint32_t messages_sent;
    uint32_t messages_failed;
    uint32_t keepalive_sent;
    uint32_t bus_errors;
    uint32_t tx_timeouts;
    uint32_t last_stats_reset;
} can_manager_stats_t;

/* CAN Manager Instance */
typedef struct {
    // Hardware handle
    CAN_HandleTypeDef *hcan;
    
    // Keepalive management
    uint32_t last_keepalive_time;
    uint32_t keepalive_interval_ms;
    bool keepalive_enabled;
    
    // System status
    can_system_status_t system_status;
    uint32_t system_start_time;
    
    // Statistics
    can_manager_stats_t stats;
    
    // Configuration
    bool initialized;
    bool auto_keepalive;
    
    // Message reception callback
    bool (*rx_callback)(uint32_t can_id, const uint8_t *data, uint8_t length);
    
} can_manager_t;

/* Function Prototypes */

/**
 * @brief Initialize CAN manager and CAN peripheral
 * @param manager Pointer to CAN manager instance
 * @param hcan Pointer to CAN handle
 * @return true if initialization successful
 */
bool can_manager_init(can_manager_t *manager, CAN_HandleTypeDef *hcan);

/**
 * @brief Start CAN manager operation
 * @param manager Pointer to CAN manager instance
 * @return true if start successful
 */
bool can_manager_start(can_manager_t *manager);

/**
 * @brief Stop CAN manager operation
 * @param manager Pointer to CAN manager instance
 * @return true if stop successful
 */
bool can_manager_stop(can_manager_t *manager);

/**
 * @brief Process CAN manager (call from main loop)
 * @param manager Pointer to CAN manager instance
 */
void can_manager_process(can_manager_t *manager);

/**
 * @brief Send CAN message
 * @param manager Pointer to CAN manager instance
 * @param can_id CAN message ID
 * @param data Pointer to message data
 * @param length Data length (0-8 bytes)
 * @return true if message sent successfully
 */
bool can_manager_send_message(can_manager_t *manager, uint32_t can_id, const uint8_t *data, uint8_t length);

/**
 * @brief Send standard CAN data frame
 * @param manager Pointer to CAN manager instance
 * @param can_id Standard CAN ID (11-bit)
 * @param data Pointer to message data (8 bytes)
 * @return true if message sent successfully
 */
bool can_manager_send_standard_frame(can_manager_t *manager, uint32_t can_id, const uint8_t data[8]);

/**
 * @brief Force immediate keepalive transmission
 * @param manager Pointer to CAN manager instance
 * @return true if keepalive sent successfully
 */
bool can_manager_send_keepalive(can_manager_t *manager);

/**
 * @brief Set system status for keepalive messages
 * @param manager Pointer to CAN manager instance
 * @param status System status code
 */
void can_manager_set_system_status(can_manager_t *manager, can_system_status_t status);

/**
 * @brief Enable/disable automatic keepalive
 * @param manager Pointer to CAN manager instance
 * @param enabled Enable flag
 */
void can_manager_set_keepalive_enabled(can_manager_t *manager, bool enabled);

/**
 * @brief Set keepalive interval
 * @param manager Pointer to CAN manager instance
 * @param interval_ms Interval in milliseconds
 */
void can_manager_set_keepalive_interval(can_manager_t *manager, uint32_t interval_ms);

/**
 * @brief Get CAN manager statistics
 * @param manager Pointer to CAN manager instance
 * @param stats Pointer to statistics structure to fill
 */
void can_manager_get_stats(can_manager_t *manager, can_manager_stats_t *stats);

/**
 * @brief Clear CAN manager statistics
 * @param manager Pointer to CAN manager instance
 */
void can_manager_clear_stats(can_manager_t *manager);

/**
 * @brief Check if CAN bus is operational
 * @param manager Pointer to CAN manager instance
 * @return true if CAN bus is operational
 */
bool can_manager_is_operational(can_manager_t *manager);

/**
 * @brief Get system uptime in milliseconds
 * @param manager Pointer to CAN manager instance
 * @return System uptime in milliseconds
 */
uint32_t can_manager_get_uptime(can_manager_t *manager);

/**
 * @brief Set CAN message received callback
 * @param manager Pointer to CAN manager instance
 * @param callback Callback function for received messages
 */
void can_manager_set_rx_callback(can_manager_t *manager, 
                                 bool (*callback)(uint32_t can_id, const uint8_t *data, uint8_t length));

/* Note: Private functions are declared in the source file */

/* Inline Helper Functions */

/**
 * @brief Check if keepalive transmission is due
 * @param manager Pointer to CAN manager instance
 * @return true if keepalive should be sent
 */
static inline bool can_manager_keepalive_due(can_manager_t *manager) {
    return (HAL_GetTick() - manager->last_keepalive_time) >= manager->keepalive_interval_ms;
}

/**
 * @brief Check if CAN manager is initialized
 * @param manager Pointer to CAN manager instance
 * @return true if initialized
 */
static inline bool can_manager_is_initialized(can_manager_t *manager) {
    return manager && manager->initialized && manager->hcan;
}

#ifdef __cplusplus
}
#endif

#endif /* CAN_MANAGER_H */