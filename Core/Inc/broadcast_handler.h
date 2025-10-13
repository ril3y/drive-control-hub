/**
 * @file broadcast_handler.h
 * @brief CAN Broadcast Query/Response Handler
 * 
 * Handles broadcast queries (0x7F0) and responds with device status
 * Uses random delays to prevent bus collisions
 */

#ifndef BROADCAST_HANDLER_H
#define BROADCAST_HANDLER_H

#ifdef __cplusplus
extern "C" {
#endif

#include <stdint.h>
#include <stdbool.h>
#include "stm32f1xx_hal.h"

/* Broadcast Configuration */
#define BROADCAST_QUERY_ID          0x7F0    // Standard broadcast query ID
#define BROADCAST_RESPONSE_ID       0x601    // Our device response ID
#define BROADCAST_DEVICE_ID         0x01     // Our device identifier
#define BROADCAST_MAX_DELAY_MS      75       // Maximum random response delay

/* Query Types */
typedef enum {
    BROADCAST_QUERY_STATUS      = 0x01,      // Request status information
    BROADCAST_QUERY_ERRORS      = 0x03       // Request error information
} broadcast_query_type_t;

/* Response Types */
typedef enum {
    BROADCAST_RESPONSE_STATUS   = 0x01,
    BROADCAST_RESPONSE_ERROR    = 0x03
} broadcast_response_type_t;

/* Include required headers for types */
#include "can_manager.h"
#include "temperature_monitor.h"

/* Broadcast Handler Structure */
typedef struct {
    bool initialized;
    can_manager_t *can_manager;
    temperature_monitor_t *temp_monitor;
    
    /* Statistics */
    uint32_t queries_received;
    uint32_t responses_sent;
    uint32_t responses_failed;
    
    /* Timing */
    uint32_t last_query_time;
    uint32_t response_delay_ms;
} broadcast_handler_t;

/* Public Functions */
bool broadcast_handler_init(broadcast_handler_t *handler, can_manager_t *can_mgr);
void broadcast_handler_set_temp_monitor(broadcast_handler_t *handler, temperature_monitor_t *temp_mon);
bool broadcast_handler_process_message(broadcast_handler_t *handler, uint32_t can_id, 
                                     const uint8_t *data, uint8_t length);
void broadcast_handler_process(broadcast_handler_t *handler);
void broadcast_handler_get_stats(broadcast_handler_t *handler, uint32_t *queries, 
                               uint32_t *responses, uint32_t *failures);
void broadcast_handler_reset_stats(broadcast_handler_t *handler);

/* Helper Functions */
static inline bool broadcast_handler_is_initialized(broadcast_handler_t *handler) {
    return handler && handler->initialized;
}

#ifdef __cplusplus
}
#endif

#endif /* BROADCAST_HANDLER_H */