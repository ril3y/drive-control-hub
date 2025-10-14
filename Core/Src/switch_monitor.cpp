/**
 * @file switch_monitor.cpp
 * @brief Vehicle Switch Monitoring System Implementation
 */

#include "switch_monitor.h"
#include "main.h"  // For pin definitions
#include "debug_uart.h"  // For debug output

/* Forward declarations of static functions */
static uint8_t switch_monitor_read_gpio_states(switch_monitor_t *monitor);
static bool switch_monitor_send_can_message(switch_monitor_t *monitor);
static void switch_monitor_update_led_feedback(switch_monitor_t *monitor);
static bool switch_monitor_is_valid_query(const uint8_t *data, uint8_t length);

/* Switch GPIO mapping based on wiring_harness.ioc */
static const switch_gpio_config_t SWITCH_GPIO_MAP[5] = {
    {BRAKE_12V_UC_GPIO_Port, BRAKE_12V_UC_Pin, SWITCH_BIT_BRAKE, "BRAKE"},
    {ECO_SW_UC_GPIO_Port, ECO_SW_UC_Pin, SWITCH_BIT_ECO, "ECO"},
    {REV_SW_UC_GPIO_Port, REV_SW_UC_Pin, SWITCH_BIT_REVERSE, "REVERSE"},
    {FOOT_SW_UC_GPIO_Port, FOOT_SW_UC_Pin, SWITCH_BIT_FOOT, "FOOT"},
    {FWD_SW_IN_GPIO_Port, FWD_SW_IN_Pin, SWITCH_BIT_FORWARD, "FORWARD"}
};

bool switch_monitor_init(switch_monitor_t *monitor, 
                        CAN_HandleTypeDef *hcan,
                        GPIO_TypeDef *led_port, 
                        uint16_t led_pin) {
    
    if (!monitor || !hcan) {
        return false;
    }
    
    // Initialize structure
    monitor->hcan = hcan;
    monitor->led_gpio_port = led_port;
    monitor->led_gpio_pin = led_pin;
    
    // Copy GPIO configuration
    for (int i = 0; i < 5; i++) {
        monitor->switches[i] = SWITCH_GPIO_MAP[i];
    }
    
    // Initialize state
    monitor->current_state = 0;
    monitor->previous_state = 0;
    monitor->last_poll_time = 0;
    monitor->last_change_time = 0;
    
    // Initialize statistics
    monitor->state_changes = 0;
    monitor->messages_sent = 0;
    monitor->poll_cycles = 0;
    
    // Configuration defaults
    monitor->enabled = true;
    monitor->poll_interval_ms = SWITCH_MONITOR_POLL_INTERVAL_MS;
    
    // Configure GPIO pins
    switch_monitor_configure_gpio(monitor);
    
    return true;
}

void switch_monitor_configure_gpio(switch_monitor_t *monitor) {
    GPIO_InitTypeDef GPIO_InitStruct = {0};

    // Configure all switch pins as input with no pull (external voltage divider handles pull)
    GPIO_InitStruct.Pin = BRAKE_12V_UC_Pin | ECO_SW_UC_Pin | REV_SW_UC_Pin |
                         FOOT_SW_UC_Pin | FWD_SW_IN_Pin;
    GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
    GPIO_InitStruct.Pull = GPIO_NOPULL;  // No pull - hardware voltage dividers provide bias
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;

    HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);
}

void switch_monitor_process(switch_monitor_t *monitor) {
    if (!monitor || !monitor->enabled) {
        return;
    }
    
    // Check if polling interval has elapsed
    if (!switch_monitor_should_poll(monitor)) {
        return;
    }
    
    monitor->last_poll_time = HAL_GetTick();
    monitor->poll_cycles++;
    
    // Read current switch states
    monitor->previous_state = monitor->current_state;
    monitor->current_state = switch_monitor_read_gpio_states(monitor);
    
    // If state changed, send CAN message
    if (switch_monitor_state_changed(monitor)) {
        monitor->last_change_time = HAL_GetTick();
        monitor->state_changes++;

        // Debug output - show which switches changed
        uint8_t changed_bits = monitor->current_state ^ monitor->previous_state;
        debug_uart_puts(ANSI_COLOR_MAGENTA "[SWITCH] " ANSI_COLOR_RESET);
        for (int i = 0; i < 5; i++) {
            if (changed_bits & (1 << i)) {
                const char *state = (monitor->current_state & (1 << i)) ? "ON" : "OFF";
                DEBUG_PRINT("%s:%s ", monitor->switches[i].name, state);
            }
        }
        DEBUG_PRINT("(0x%02X)\r\n", monitor->current_state);

        if (switch_monitor_send_can_message(monitor)) {
            monitor->messages_sent++;
            switch_monitor_update_led_feedback(monitor);
        }
    }
}

uint8_t switch_monitor_get_states(switch_monitor_t *monitor) {
    if (!monitor) {
        return 0;
    }
    return monitor->current_state;
}

bool switch_monitor_is_switch_pressed(switch_monitor_t *monitor, switch_state_flags_t switch_flag) {
    if (!monitor) {
        return false;
    }
    return (monitor->current_state & switch_flag) != 0;
}

bool switch_monitor_force_transmit(switch_monitor_t *monitor) {
    if (!monitor) {
        return false;
    }
    
    // Update current state and force transmission
    monitor->current_state = switch_monitor_read_gpio_states(monitor);
    
    if (switch_monitor_send_can_message(monitor)) {
        monitor->messages_sent++;
        switch_monitor_update_led_feedback(monitor);
        return true;
    }
    
    return false;
}

void switch_monitor_set_enabled(switch_monitor_t *monitor, bool enabled) {
    if (monitor) {
        monitor->enabled = enabled;
    }
}

void switch_monitor_set_poll_interval(switch_monitor_t *monitor, uint32_t interval_ms) {
    if (monitor && interval_ms > 0) {
        monitor->poll_interval_ms = interval_ms;
    }
}

void switch_monitor_get_stats(switch_monitor_t *monitor, 
                             uint32_t *state_changes, 
                             uint32_t *messages_sent, 
                             uint32_t *poll_cycles) {
    if (!monitor) {
        return;
    }
    
    if (state_changes) *state_changes = monitor->state_changes;
    if (messages_sent) *messages_sent = monitor->messages_sent;
    if (poll_cycles) *poll_cycles = monitor->poll_cycles;
}

void switch_monitor_clear_stats(switch_monitor_t *monitor) {
    if (monitor) {
        monitor->state_changes = 0;
        monitor->messages_sent = 0;
        monitor->poll_cycles = 0;
    }
}

const char* switch_monitor_get_switch_name(switch_state_flags_t switch_flag) {
    switch (switch_flag) {
        case SWITCH_STATE_BRAKE:   return "BRAKE";
        case SWITCH_STATE_ECO:     return "ECO";
        case SWITCH_STATE_REVERSE: return "REVERSE";
        case SWITCH_STATE_FOOT:    return "FOOT";
        case SWITCH_STATE_FORWARD: return "FORWARD";
        default:                   return "UNKNOWN";
    }
}

bool switch_monitor_process_can_message(switch_monitor_t *monitor, 
                                       uint32_t can_id, 
                                       const uint8_t *data, 
                                       uint8_t length) {
    if (!monitor || !data) {
        return false;
    }
    
    // Check if this is a switch query message
    if (can_id == SWITCH_MONITOR_QUERY_ID) {
        if (switch_monitor_is_valid_query(data, length)) {
            // Valid query received - force immediate switch state transmission
            monitor->current_state = switch_monitor_read_gpio_states(monitor);
            
            if (switch_monitor_send_can_message(monitor)) {
                monitor->messages_sent++;
                switch_monitor_update_led_feedback(monitor);
                return true;  // Message was processed
            }
        }
    }
    
    return false;  // Message not processed
}

/* Private Function Implementations */

static uint8_t switch_monitor_read_gpio_states(switch_monitor_t *monitor) {
    uint8_t state = 0;
    
    for (int i = 0; i < 5; i++) {
        if (HAL_GPIO_ReadPin(monitor->switches[i].gpio_port, monitor->switches[i].gpio_pin)) {
            state |= (1 << monitor->switches[i].bit_position);
        }
    }
    
    return state;
}

static bool switch_monitor_send_can_message(switch_monitor_t *monitor) {
    if (!monitor || !monitor->hcan) {
        return false;
    }
    
    CAN_TxHeaderTypeDef switch_header = {
        .StdId = SWITCH_MONITOR_CAN_ID,
        .IDE   = CAN_ID_STD,
        .RTR   = CAN_RTR_DATA,
        .DLC   = 8
    };
    
    uint32_t timestamp = HAL_GetTick();
    uint8_t switch_data[8] = {
        SWITCH_MONITOR_MESSAGE_SIGNATURE,           // [0] Message signature
        monitor->current_state,                     // [1] Switch states bitmap
        (uint8_t)(timestamp & 0xFF),               // [2] Timestamp LSB
        (uint8_t)((timestamp >> 8) & 0xFF),        // [3] Timestamp byte 1
        (uint8_t)((timestamp >> 16) & 0xFF),       // [4] Timestamp byte 2
        (uint8_t)((timestamp >> 24) & 0xFF),       // [5] Timestamp MSB
        0x00,                                      // [6] Reserved
        0xFF                                       // [7] End marker
    };
    
    uint32_t mailbox;
    return HAL_CAN_AddTxMessage(monitor->hcan, &switch_header, switch_data, &mailbox) == HAL_OK;
}

static void switch_monitor_update_led_feedback(switch_monitor_t *monitor) {
    if (!monitor || !monitor->led_gpio_port) {
        return;
    }
    
    // Toggle LED to indicate switch event
    HAL_GPIO_TogglePin(monitor->led_gpio_port, monitor->led_gpio_pin);
}

static bool switch_monitor_is_valid_query(const uint8_t *data, uint8_t length) {
    // Query message format:
    // [0] = 0xA5 (Query signature)
    // [1] = 0x00 (Query type: 0x00 = switch state)
    // [2-7] = Reserved (can be anything)
    
    if (length < 2) {
        return false;
    }
    
    return (data[0] == SWITCH_MONITOR_QUERY_SIGNATURE) && (data[1] == 0x00);
}