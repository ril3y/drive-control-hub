/**
 * @file can_manager.cpp
 * @brief CAN Bus Management System Implementation
 */

#include "can_manager.h"
#include "temperature_monitor.h"
#include "crc8.h"
#include "debug_uart.h"

/* External temperature monitor instance */
extern temperature_monitor_t* g_temperature_monitor;

/* Forward declarations of static functions */
static bool can_manager_configure_peripheral(can_manager_t *manager);
static void can_manager_process_keepalive(can_manager_t *manager);
static void can_manager_create_keepalive_data(can_manager_t *manager, uint8_t data[8]);

bool can_manager_init(can_manager_t *manager, CAN_HandleTypeDef *hcan) {
    if (!manager || !hcan) {
        return false;
    }
    
    // Initialize structure
    manager->hcan = hcan;
    manager->last_keepalive_time = 0;
    manager->keepalive_interval_ms = CAN_MANAGER_KEEPALIVE_INTERVAL_MS;
    manager->keepalive_enabled = true;
    manager->system_status = CAN_SYSTEM_STATUS_INIT;
    manager->system_start_time = HAL_GetTick();
    manager->auto_keepalive = true;
    
    // Initialize statistics
    manager->stats.messages_sent = 0;
    manager->stats.messages_failed = 0;
    manager->stats.keepalive_sent = 0;
    manager->stats.bus_errors = 0;
    manager->stats.tx_timeouts = 0;
    manager->stats.last_stats_reset = HAL_GetTick();
    
    // Configure CAN peripheral
    if (!can_manager_configure_peripheral(manager)) {
        return false;
    }
    
    manager->initialized = true;
    manager->rx_callback = NULL;  // No callback by default
    return true;
}

bool can_manager_start(can_manager_t *manager) {
    if (!can_manager_is_initialized(manager)) {
        return false;
    }
    
    // Start CAN peripheral
    if (HAL_CAN_Start(manager->hcan) != HAL_OK) {
        manager->stats.bus_errors++;
        return false;
    }
    
    // Activate CAN notifications
    HAL_StatusTypeDef status = HAL_CAN_ActivateNotification(manager->hcan,
        CAN_IT_RX_FIFO0_MSG_PENDING | CAN_IT_BUSOFF | CAN_IT_TX_MAILBOX_EMPTY);
    
    if (status != HAL_OK) {
        manager->stats.bus_errors++;
        return false;
    }
    
    manager->system_status = CAN_SYSTEM_STATUS_OK;
    return true;
}

bool can_manager_stop(can_manager_t *manager) {
    if (!can_manager_is_initialized(manager)) {
        return false;
    }
    
    // Stop CAN peripheral
    if (HAL_CAN_Stop(manager->hcan) != HAL_OK) {
        return false;
    }
    
    manager->system_status = CAN_SYSTEM_STATUS_ERROR;
    return true;
}

void can_manager_process(can_manager_t *manager) {
    if (!can_manager_is_initialized(manager)) {
        return;
    }
    
    // Process automatic keepalive
    if (manager->auto_keepalive) {
        can_manager_process_keepalive(manager);
    }
}

bool can_manager_send_message(can_manager_t *manager, uint32_t can_id, const uint8_t *data, uint8_t length) {
    if (!can_manager_is_initialized(manager) || !data || length > 8) {
        return false;
    }

    CAN_TxHeaderTypeDef tx_header = {
        .StdId = can_id,
        .IDE   = CAN_ID_STD,
        .RTR   = CAN_RTR_DATA,
        .DLC   = length
    };

    uint32_t mailbox;
    HAL_StatusTypeDef status = HAL_CAN_AddTxMessage(manager->hcan, &tx_header, (uint8_t*)data, &mailbox);

    if (status == HAL_OK) {
        manager->stats.messages_sent++;
        // Debug output removed to reduce spam - only RX messages shown
        return true;
    } else {
        manager->stats.messages_failed++;
        if (status == HAL_TIMEOUT) {
            manager->stats.tx_timeouts++;
        }
        // Errors not printed - CAN needs ACK from another device to succeed
        return false;
    }
}

bool can_manager_send_standard_frame(can_manager_t *manager, uint32_t can_id, const uint8_t data[8]) {
    return can_manager_send_message(manager, can_id, data, 8);
}

bool can_manager_send_keepalive(can_manager_t *manager) {
    if (!can_manager_is_initialized(manager)) {
        return false;
    }
    
    uint8_t keepalive_data[8];
    can_manager_create_keepalive_data(manager, keepalive_data);
    
    if (can_manager_send_standard_frame(manager, CAN_MANAGER_KEEPALIVE_ID, keepalive_data)) {
        manager->stats.keepalive_sent++;
        manager->last_keepalive_time = HAL_GetTick();
        return true;
    }
    
    return false;
}

void can_manager_set_system_status(can_manager_t *manager, can_system_status_t status) {
    if (manager) {
        manager->system_status = status;
    }
}

void can_manager_set_keepalive_enabled(can_manager_t *manager, bool enabled) {
    if (manager) {
        manager->keepalive_enabled = enabled;
    }
}

void can_manager_set_keepalive_interval(can_manager_t *manager, uint32_t interval_ms) {
    if (manager && interval_ms > 0) {
        manager->keepalive_interval_ms = interval_ms;
    }
}

void can_manager_get_stats(can_manager_t *manager, can_manager_stats_t *stats) {
    if (manager && stats) {
        *stats = manager->stats;
    }
}

void can_manager_clear_stats(can_manager_t *manager) {
    if (manager) {
        manager->stats.messages_sent = 0;
        manager->stats.messages_failed = 0;
        manager->stats.keepalive_sent = 0;
        manager->stats.bus_errors = 0;
        manager->stats.tx_timeouts = 0;
        manager->stats.last_stats_reset = HAL_GetTick();
    }
}

bool can_manager_is_operational(can_manager_t *manager) {
    if (!can_manager_is_initialized(manager)) {
        return false;
    }
    
    // Check CAN peripheral state
    HAL_CAN_StateTypeDef can_state = HAL_CAN_GetState(manager->hcan);
    return (can_state == HAL_CAN_STATE_LISTENING) || (can_state == HAL_CAN_STATE_READY);
}

uint32_t can_manager_get_uptime(can_manager_t *manager) {
    if (!manager) {
        return 0;
    }
    
    return HAL_GetTick() - manager->system_start_time;
}

void can_manager_set_rx_callback(can_manager_t *manager, 
                                 bool (*callback)(uint32_t can_id, const uint8_t *data, uint8_t length)) {
    if (manager) {
        manager->rx_callback = callback;
    }
}

/* Private Function Implementations */

static bool can_manager_configure_peripheral(can_manager_t *manager) {
    if (!manager || !manager->hcan) {
        return false;
    }
    
    // Configure CAN filter to accept all messages (correct field order)
    CAN_FilterTypeDef filter_config = {
        .FilterIdHigh = 0x0000,      // Accept all IDs
        .FilterIdLow = 0x0000,
        .FilterMaskIdHigh = 0x0000,  // Don't mask any bits
        .FilterMaskIdLow = 0x0000,
        .FilterFIFOAssignment = CAN_RX_FIFO0,
        .FilterBank = 0,
        .FilterMode = CAN_FILTERMODE_IDMASK,
        .FilterScale = CAN_FILTERSCALE_32BIT,
        .FilterActivation = ENABLE
    };
    
    if (HAL_CAN_ConfigFilter(manager->hcan, &filter_config) != HAL_OK) {
        manager->stats.bus_errors++;
        return false;
    }
    
    return true;
}

static void can_manager_process_keepalive(can_manager_t *manager) {
    if (!manager->keepalive_enabled) {
        return;
    }
    
    if (can_manager_keepalive_due(manager)) {
        can_manager_send_keepalive(manager);
    }
}

static void can_manager_create_keepalive_data(can_manager_t *manager, uint8_t data[8]) {
    /* Protocol format per specification:
     * Byte 0: Signature (0xAA)
     * Byte 1: Status
     * Byte 2: Error count
     * Byte 3: Reserved
     * Byte 4: Temperature
     * Byte 5: Switch changes
     * Byte 6: Reserved
     * Byte 7: CRC8
     */
    
    /* Get temperature value (with +40°C offset for protocol) */
    uint8_t temperature = 40;  // Default to 0°C if no temperature monitor
    if (g_temperature_monitor && temperature_monitor_is_valid(g_temperature_monitor)) {
        temperature = temperature_monitor_get_protocol_value(g_temperature_monitor);
    }
    
    /* Build message */
    data[0] = CAN_MANAGER_KEEPALIVE_SIGNATURE;                      // 0xAA
    data[1] = (uint8_t)manager->system_status;                      // Status
    data[2] = (uint8_t)(manager->stats.bus_errors & 0xFF);          // Error count (mod 256)
    data[3] = 0x00;                                                 // Reserved
    data[4] = temperature;                                          // Temperature
    data[5] = 0x00;  // TODO: Get switch change count               // Switch changes
    data[6] = 0x00;                                                 // Reserved
    
    /* Calculate and append CRC8 */
    data[7] = crc8_calculate(data, 7);
}