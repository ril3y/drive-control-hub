/**
 * @file broadcast_handler.cpp
 * @brief CAN Broadcast Query/Response Handler Implementation
 */

#include "broadcast_handler.h"
#include "can_manager.h"
#include "temperature_monitor.h"
#include "crc8.h"

/* Forward declarations */
static uint32_t calculate_response_delay(uint8_t query_type);
static bool create_status_response(broadcast_handler_t *handler, uint8_t data[8]);
static bool create_error_response(broadcast_handler_t *handler, uint8_t data[8]);
static bool send_delayed_response(broadcast_handler_t *handler, broadcast_response_type_t response_type);

bool broadcast_handler_init(broadcast_handler_t *handler, can_manager_t *can_mgr) {
    if (!handler || !can_mgr) {
        return false;
    }
    
    // Initialize structure
    handler->can_manager = can_mgr;
    handler->temp_monitor = NULL;  // Set later via broadcast_handler_set_temp_monitor
    
    // Initialize statistics
    handler->queries_received = 0;
    handler->responses_sent = 0;
    handler->responses_failed = 0;
    
    // Initialize timing
    handler->last_query_time = 0;
    handler->response_delay_ms = 0;
    
    handler->initialized = true;
    return true;
}

void broadcast_handler_set_temp_monitor(broadcast_handler_t *handler, temperature_monitor_t *temp_mon) {
    if (handler) {
        handler->temp_monitor = temp_mon;
    }
}

bool broadcast_handler_process_message(broadcast_handler_t *handler, uint32_t can_id, 
                                     const uint8_t *data, uint8_t length) {
    if (!broadcast_handler_is_initialized(handler) || !data || length < 1) {
        return false;
    }
    
    // Check if this is a broadcast query
    if (can_id != BROADCAST_QUERY_ID) {
        return false;  // Not our message
    }
    
    // Update statistics
    handler->queries_received++;
    handler->last_query_time = HAL_GetTick();
    
    // Parse query type
    broadcast_query_type_t query_type = (broadcast_query_type_t)data[0];
    
    // Calculate random response delay
    handler->response_delay_ms = calculate_response_delay(query_type);
    
    // Schedule appropriate response based on query type
    bool response_scheduled = false;
    switch (query_type) {
        case BROADCAST_QUERY_STATUS:
            response_scheduled = send_delayed_response(handler, BROADCAST_RESPONSE_STATUS);
            break;
            
        case BROADCAST_QUERY_ERRORS:
            response_scheduled = send_delayed_response(handler, BROADCAST_RESPONSE_ERROR);
            break;
            
        default:
            // Unknown query type, ignore
            break;
    }
    
    if (!response_scheduled) {
        handler->responses_failed++;
    }
    
    return true;  // Message was handled (query processed)
}

void broadcast_handler_process(broadcast_handler_t *handler) {
    // This function could handle delayed response processing
    // For now, responses are sent immediately with HAL_Delay
    // Future enhancement: use timer-based delayed responses
}

void broadcast_handler_get_stats(broadcast_handler_t *handler, uint32_t *queries, 
                               uint32_t *responses, uint32_t *failures) {
    if (!handler) return;
    
    if (queries) *queries = handler->queries_received;
    if (responses) *responses = handler->responses_sent;
    if (failures) *failures = handler->responses_failed;
}

void broadcast_handler_reset_stats(broadcast_handler_t *handler) {
    if (handler) {
        handler->queries_received = 0;
        handler->responses_sent = 0;
        handler->responses_failed = 0;
    }
}

/* Private Functions */

static uint32_t calculate_response_delay(uint8_t query_type) {
    // Generate pseudo-random delay based on device ID, query type, and current time
    // This prevents all devices from responding simultaneously
    uint32_t seed = (BROADCAST_DEVICE_ID * 13) + (query_type * 7) + (HAL_GetTick() & 0xFF);
    return seed % BROADCAST_MAX_DELAY_MS;
}

static bool create_status_response(broadcast_handler_t *handler, uint8_t data[8]) {
    // Get system status from CAN manager
    can_system_status_t system_status = CAN_SYSTEM_STATUS_OK;  // Default
    uint32_t error_count = 0;
    
    if (handler->can_manager) {
        can_manager_stats_t stats;
        can_manager_get_stats(handler->can_manager, &stats);
        error_count = stats.bus_errors;
    }
    
    // Build status response
    data[0] = BROADCAST_RESPONSE_STATUS;                    // Response type
    data[1] = BROADCAST_DEVICE_ID;                          // Device ID
    data[2] = (uint8_t)system_status;                       // System status
    data[3] = (uint8_t)(error_count & 0xFF);                // Error count
    data[4] = 0x00;                                         // Reserved
    data[5] = 0x00;                                         // Reserved
    data[6] = 0x00;                                         // Reserved
    data[7] = crc8_calculate(data, 7);                      // CRC8
    
    return true;
}

static bool create_error_response(broadcast_handler_t *handler, uint8_t data[8]) {
    // Get error information
    uint32_t bus_errors = 0;
    uint32_t tx_timeouts = 0;
    uint32_t messages_failed = 0;
    
    if (handler->can_manager) {
        can_manager_stats_t stats;
        can_manager_get_stats(handler->can_manager, &stats);
        bus_errors = stats.bus_errors;
        tx_timeouts = stats.tx_timeouts;
        messages_failed = stats.messages_failed;
    }
    
    // Build error response
    data[0] = BROADCAST_RESPONSE_ERROR;                     // Response type
    data[1] = BROADCAST_DEVICE_ID;                          // Device ID
    data[2] = (uint8_t)(bus_errors & 0xFF);                 // Bus errors
    data[3] = (uint8_t)(tx_timeouts & 0xFF);                // TX timeouts
    data[4] = (uint8_t)(messages_failed & 0xFF);            // Failed messages
    data[5] = 0x00;                                         // Reserved
    data[6] = 0x00;                                         // Reserved
    data[7] = crc8_calculate(data, 7);                      // CRC8
    
    return true;
}

static bool send_delayed_response(broadcast_handler_t *handler, broadcast_response_type_t response_type) {
    if (!handler->can_manager) {
        return false;
    }
    
    // Apply random delay to prevent bus collisions
    if (handler->response_delay_ms > 0) {
        HAL_Delay(handler->response_delay_ms);
    }
    
    // Create response data
    uint8_t response_data[8];
    bool data_created = false;
    
    switch (response_type) {
        case BROADCAST_RESPONSE_STATUS:
            data_created = create_status_response(handler, response_data);
            break;
            
        case BROADCAST_RESPONSE_ERROR:
            data_created = create_error_response(handler, response_data);
            break;
            
        default:
            return false;
    }
    
    if (!data_created) {
        return false;
    }
    
    // Send response
    bool success = can_manager_send_standard_frame(handler->can_manager, 
                                                  BROADCAST_RESPONSE_ID, response_data);
    
    if (success) {
        handler->responses_sent++;
    } else {
        handler->responses_failed++;
    }
    
    return success;
}