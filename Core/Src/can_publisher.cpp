/**
 * @file can_publisher.cpp
 * @brief CAN Frame Publisher Implementation
 *
 * This file implements CAN frame construction and transmission functionality
 * for publishing Kelly motor controller telemetry data.
 *
 * Updated to conform to PROTOCOL.md specifications:
 * - All messages are 8 bytes
 * - Byte 0: Message signature
 * - Byte 7: CRC8 checksum
 * - Motor 1: 0x610 (basic), 0x611 (status)
 * - Motor 2: 0x612 (basic), 0x613 (status)
 */

#include "can_publisher.h"
#include "can_protocol.h"  // For CRC and protocol helpers
#include "kelly_protocol.h"  // For status/fault flag calculation
#include "main.h"
#include <string.h>

/* Global CAN Publisher Instance */
can_publisher_t can_publisher;

/* Private function prototypes */
static bool can_publisher_transmit_frame(can_publisher_t *publisher, uint32_t frame_id, 
                                         const uint8_t *data, uint8_t length);
static void can_publisher_update_tx_header(can_publisher_t *publisher, uint32_t frame_id, uint8_t length);

/**
 * @brief Initialize CAN publisher
 */
bool can_publisher_init(can_publisher_t *publisher, CAN_HandleTypeDef *hcan, 
                        uint32_t transmit_interval, bool auto_transmit)
{
    if (!publisher || !hcan) {
        return false;
    }

    // Initialize publisher structure
    memset(publisher, 0, sizeof(can_publisher_t));
    
    publisher->config.hcan = hcan;
    publisher->config.auto_transmit = auto_transmit;
    publisher->config.transmit_interval = transmit_interval;
    publisher->config.enabled = true;
    publisher->config.last_transmit_time = 0;
    
    // Initialize TX header template
    publisher->tx_header.StdId = 0;
    publisher->tx_header.ExtId = 0;
    publisher->tx_header.IDE = CAN_ID_STD;
    publisher->tx_header.RTR = CAN_RTR_DATA;
    publisher->tx_header.DLC = 0;
    publisher->tx_header.TransmitGlobalTime = DISABLE;
    
    // Clear statistics
    memset(&publisher->stats, 0, sizeof(can_publisher_stats_t));
    
    publisher->initialized = true;
    publisher->last_activity_time = HAL_GetTick();
    
    return true;
}

/**
 * @brief Start CAN publisher
 */
bool can_publisher_start(can_publisher_t *publisher)
{
    if (!publisher || !publisher->initialized) {
        return false;
    }

    // Start CAN peripheral
    HAL_StatusTypeDef status = HAL_CAN_Start(publisher->config.hcan);
    if (status != HAL_OK) {
        return false;
    }
    
    // Activate CAN notifications
    status = HAL_CAN_ActivateNotification(publisher->config.hcan, 
                                          CAN_IT_TX_MAILBOX_EMPTY | CAN_IT_ERROR | CAN_IT_BUSOFF);
    if (status != HAL_OK) {
        return false;
    }
    
    publisher->config.enabled = true;
    return true;
}

/**
 * @brief Stop CAN publisher
 */
bool can_publisher_stop(can_publisher_t *publisher)
{
    if (!publisher || !publisher->initialized) {
        return false;
    }

    // Deactivate CAN notifications
    HAL_CAN_DeactivateNotification(publisher->config.hcan, CAN_IT_TX_MAILBOX_EMPTY | CAN_IT_ERROR | CAN_IT_BUSOFF);
    
    // Stop CAN peripheral
    HAL_StatusTypeDef status = HAL_CAN_Stop(publisher->config.hcan);
    
    publisher->config.enabled = false;
    return status == HAL_OK;
}

/**
 * @brief Publish Motor Basic Data (0x610 for Motor 1, 0x612 for Motor 2)
 *
 * Message format (optimized - no signature):
 * [0-1] RPM (uint16_t, little-endian)
 * [2-3] Current in 0.1A units (uint16_t, little-endian)
 * [4] Motor temperature + 40°C (uint8_t)
 * [5] Controller temperature + 40°C (uint8_t)
 * [6] Throttle (0-100%)
 * [7] CRC8
 */
bool can_publisher_publish_motor_basic(can_publisher_t *publisher,
                                       const kelly_telemetry_t *telemetry,
                                       uint8_t motor_id)
{
    if (!publisher || !telemetry || !publisher->config.enabled) {
        return false;
    }

    if (motor_id != 1 && motor_id != 2) {
        return false; // Invalid motor ID
    }

    // Determine CAN ID based on motor ID
    uint32_t can_id = (motor_id == 1) ? CAN_FRAME_ID_MOTOR1_BASIC : CAN_FRAME_ID_MOTOR2_BASIC;

    uint8_t can_data[8];

    // Pack RPM (little-endian)
    can_protocol_pack_uint16_le(telemetry->motor_rpm, &can_data[0]);

    // Pack current in 0.1A units (convert from mA to 0.1A: divide by 100)
    uint16_t current_0_1A = telemetry->phase_current_ma / 100;
    can_protocol_pack_uint16_le(current_0_1A, &can_data[2]);

    // Motor temperature (offset by +40°C)
    can_data[4] = can_protocol_temp_to_can(telemetry->motor_temperature);

    // Controller temperature (offset by +40°C)
    can_data[5] = can_protocol_temp_to_can(telemetry->controller_temperature);

    // Throttle percentage (0-100)
    can_data[6] = can_protocol_clamp_percentage(telemetry->throttle_percent);

    // Calculate and append CRC8
    can_protocol_append_crc8(can_data);

    // Transmit frame
    bool success = can_publisher_transmit_frame(publisher, can_id, can_data, 8);

    if (success) {
        if (motor_id == 1) {
            publisher->stats.frame_0x610_sent++;
        } else {
            publisher->stats.frame_0x612_sent++;
        }
    }

    return success;
}

/**
 * @brief Publish Motor Status Data (0x611 for Motor 1, 0x613 for Motor 2)
 *
 * Message format per PROTOCOL.md v1.4 (optimized - no signature byte):
 * [0-1] Battery voltage in 0.1V units (uint16_t, little-endian)
 * [2] Controller temperature + 40°C
 * [3] PWM duty cycle (0-100%)
 * [4] Status flags (8-bit bitfield)
 * [5] Fault flags (8-bit bitfield)
 * [6] Reserved
 * [7] CRC8
 *
 * Status Flags (Byte 4):
 * Bit 0: Regen Active (Kelly: not available, set to 0)
 * Bit 1: Throttle Active (throttle_percent > 0)
 * Bit 2: Current Limiting (Kelly: not available, set to 0)
 * Bit 3: Voltage Limiting (Kelly: not available, set to 0)
 * Bit 4: Hall Sensors OK (hall_a && hall_b && hall_c)
 * Bit 5: Direction (1=Forward, 0=Reverse)
 * Bit 6: Motor Running (motor_rpm > KELLY_RPM_RUNNING_THRESHOLD)
 * Bit 7: Reserved (0)
 *
 * Fault Flags (Byte 5):
 * Bit 0: Overvoltage
 * Bit 1: Undervoltage
 * Bit 2: Overcurrent
 * Bit 3: Controller Overtemp
 * Bit 4: Motor Overtemp
 * Bit 5: Throttle Fault
 * Bit 6: Hall Sensor Fault
 * Bit 7: General Fault
 */
bool can_publisher_publish_motor_status(can_publisher_t *publisher,
                                        const kelly_telemetry_t *telemetry,
                                        uint8_t motor_id)
{
    if (!publisher || !telemetry || !publisher->config.enabled) {
        return false;
    }

    if (motor_id != 1 && motor_id != 2) {
        return false; // Invalid motor ID
    }

    // Determine CAN ID based on motor ID
    uint32_t can_id = (motor_id == 1) ? CAN_FRAME_ID_MOTOR1_STATUS : CAN_FRAME_ID_MOTOR2_STATUS;

    uint8_t can_data[8];

    // Pack battery voltage (convert mV to 0.1V units: divide by 100)
    uint16_t voltage_0_1v = telemetry->battery_voltage_mv / 100;
    can_protocol_pack_uint16_le(voltage_0_1v, &can_data[0]);

    // Controller temperature (offset by +40°C)
    can_data[2] = can_protocol_temp_to_can(telemetry->controller_temperature);

    // PWM duty cycle (0-100%)
    // Kelly doesn't provide PWM directly, use pwm_duty_percent if available, otherwise throttle as estimate
    can_data[3] = can_protocol_clamp_percentage(
        (telemetry->pwm_duty_percent > 0) ? telemetry->pwm_duty_percent : telemetry->throttle_percent
    );

    // Status flags - calculated from telemetry data
    can_data[4] = kelly_calculate_status_flags(telemetry);

    // Fault flags - calculated from telemetry data
    can_data[5] = kelly_calculate_fault_flags(telemetry);

    // Reserved
    can_data[6] = 0x00;

    // Calculate and append CRC8
    can_protocol_append_crc8(can_data);

    // Transmit frame
    bool success = can_publisher_transmit_frame(publisher, can_id, can_data, 8);

    if (success) {
        if (motor_id == 1) {
            publisher->stats.frame_0x611_sent++;
        } else {
            publisher->stats.frame_0x613_sent++;
        }
    }

    return success;
}

/* ========================================================================
 * Legacy Function Wrappers (DEPRECATED - kept for backwards compatibility)
 * ======================================================================== */

/**
 * @brief Legacy: Publish CAN frame 0x101 (now redirects to Motor 1 Basic)
 * @deprecated Use can_publisher_publish_motor_basic() instead
 */
bool can_publisher_publish_frame_0x101(can_publisher_t *publisher, const kelly_telemetry_t *telemetry)
{
    return can_publisher_publish_motor_basic(publisher, telemetry, 1);
}

/**
 * @brief Legacy: Publish CAN frame 0x102 (now redirects to Motor 1 Status)
 * @deprecated Use can_publisher_publish_motor_status() instead
 */
bool can_publisher_publish_frame_0x102(can_publisher_t *publisher, const kelly_telemetry_t *telemetry)
{
    return can_publisher_publish_motor_status(publisher, telemetry, 1);
}

/**
 * @brief Legacy: Publish CAN frame 0x103 (GPIO Status)
 * @deprecated GPIO status now handled by switch_monitor (0x500)
 * @note This function is deprecated and does nothing. Use switch_monitor instead.
 */
bool can_publisher_publish_frame_0x103(can_publisher_t *publisher, const gpio_inputs_t *gpio_inputs)
{
    // GPIO status is now handled by switch_monitor at CAN ID 0x500
    // This function is kept for backwards compatibility but does nothing
    return false;
}

/**
 * @brief Publish all CAN frames for Motor 1
 * @note Updated to publish new protocol-compliant messages (0x610, 0x611)
 *       GPIO status (0x500) is now handled by switch_monitor
 */
uint8_t can_publisher_publish_all_frames(can_publisher_t *publisher,
                                         const kelly_telemetry_t *telemetry,
                                         const gpio_inputs_t *gpio_inputs)
{
    if (!publisher || !telemetry) {
        return 0;
    }

    uint8_t frames_sent = 0;

    // Publish Motor 1 Basic Data (0x610)
    if (can_publisher_publish_motor_basic(publisher, telemetry, 1)) {
        frames_sent++;
    }

    // Publish Motor 1 Status Data (0x611)
    if (can_publisher_publish_motor_status(publisher, telemetry, 1)) {
        frames_sent++;
    }

    // Note: GPIO status (0x500) is now published by switch_monitor
    // Motor 2 data (0x612, 0x613) would need separate telemetry data

    return frames_sent;
}

/**
 * @brief Process CAN publisher (call periodically)
 */
uint8_t can_publisher_process(can_publisher_t *publisher, 
                              const kelly_telemetry_t *telemetry,
                              const gpio_inputs_t *gpio_inputs)
{
    if (!publisher || !publisher->config.enabled || !publisher->config.auto_transmit) {
        return 0;
    }

    uint32_t current_time = HAL_GetTick();
    
    // Check if transmission interval has elapsed
    if (!can_publisher_should_transmit(publisher, current_time)) {
        return 0;
    }
    
    // Publish all frames
    uint8_t frames_sent = can_publisher_publish_all_frames(publisher, telemetry, gpio_inputs);
    
    // Update last transmit time
    publisher->config.last_transmit_time = current_time;
    
    return frames_sent;
}

/**
 * @brief Check if CAN mailbox is available
 */
bool can_publisher_is_mailbox_available(can_publisher_t *publisher)
{
    if (!publisher || !publisher->initialized) {
        return false;
    }

    return HAL_CAN_GetTxMailboxesFreeLevel(publisher->config.hcan) > 0;
}

/**
 * @brief Check if transmission interval has elapsed
 */
bool can_publisher_should_transmit(can_publisher_t *publisher, uint32_t current_time)
{
    if (!publisher) {
        return false;
    }

    if (publisher->config.last_transmit_time == 0) {
        return true; // First transmission
    }
    
    uint32_t elapsed_time = current_time - publisher->config.last_transmit_time;
    return elapsed_time >= publisher->config.transmit_interval;
}

/**
 * @brief Transmit CAN frame
 */
static bool can_publisher_transmit_frame(can_publisher_t *publisher, uint32_t frame_id, 
                                         const uint8_t *data, uint8_t length)
{
    if (!publisher || !data || length > CAN_MAX_FRAME_LENGTH) {
        return false;
    }

    // Check if mailbox is available
    if (!can_publisher_is_mailbox_available(publisher)) {
        publisher->stats.mailbox_full_errors++;
        return false;
    }
    
    // Update TX header
    can_publisher_update_tx_header(publisher, frame_id, length);
    
    // Transmit frame
    HAL_StatusTypeDef status = HAL_CAN_AddTxMessage(publisher->config.hcan, 
                                                    &publisher->tx_header, 
                                                    (uint8_t*)data, 
                                                    &publisher->tx_mailbox);
    
    if (status == HAL_OK) {
        publisher->stats.frames_sent++;
        publisher->last_activity_time = HAL_GetTick();
        return true;
    } else {
        publisher->stats.frames_failed++;
        return false;
    }
}

/**
 * @brief Update TX header for frame transmission
 */
static void can_publisher_update_tx_header(can_publisher_t *publisher, uint32_t frame_id, uint8_t length)
{
    if (!publisher) return;
    
    publisher->tx_header.StdId = frame_id;
    publisher->tx_header.DLC = length;
}

/**
 * @brief Read GPIO inputs from STM32 pins
 */
void can_publisher_read_gpio_inputs(gpio_inputs_t *gpio_inputs)
{
    if (!gpio_inputs) return;
    
    // Read GPIO pins based on main.h definitions
    gpio_inputs->brake_12v = HAL_GPIO_ReadPin(BRAKE_UC_IN_GPIO_Port, BRAKE_UC_IN_Pin) ? 1 : 0;
    gpio_inputs->eco_switch = HAL_GPIO_ReadPin(ECO_UC_IN_GPIO_Port, ECO_UC_IN_Pin) ? 1 : 0;
    gpio_inputs->rev_switch = HAL_GPIO_ReadPin(REV_UC_IN_GPIO_Port, REV_UC_IN_Pin) ? 1 : 0;
    gpio_inputs->foot_switch = HAL_GPIO_ReadPin(FOOTSW_UC_IN_GPIO_Port, FOOTSW_UC_IN_Pin) ? 1 : 0;
    gpio_inputs->fwd_switch = HAL_GPIO_ReadPin(FWD_UC_IN_GPIO_Port, FWD_UC_IN_Pin) ? 1 : 0;
    gpio_inputs->reserved = 0;
}

/**
 * @brief Convert Kelly telemetry to CAN frame 0x101 format
 */
void can_publisher_convert_to_frame_0x101(const kelly_telemetry_t *telemetry, can_frame_0x101_t *frame_data)
{
    if (!telemetry || !frame_data) return;
    
    frame_data->rpm = telemetry->motor_rpm;
    frame_data->throttle_percent = can_publisher_percent_to_can_format(telemetry->throttle_percent);
    frame_data->brake_percent = can_publisher_percent_to_can_format(telemetry->brake_percent);
}

/**
 * @brief Convert Kelly telemetry to CAN frame 0x102 format
 */
void can_publisher_convert_to_frame_0x102(const kelly_telemetry_t *telemetry, can_frame_0x102_t *frame_data)
{
    if (!telemetry || !frame_data) return;
    
    frame_data->fet_temp = telemetry->controller_temperature;
    frame_data->motor_temp = telemetry->motor_temperature;
    frame_data->battery_voltage = can_publisher_voltage_to_can_format(telemetry->battery_voltage_mv);
}

/**
 * @brief Convert GPIO inputs to CAN frame 0x103 format
 */
void can_publisher_convert_to_frame_0x103(const gpio_inputs_t *gpio_inputs, can_frame_0x103_t *frame_data)
{
    if (!gpio_inputs || !frame_data) return;
    
    frame_data->gpio_bitmap = *(uint8_t*)gpio_inputs;
}

/**
 * @brief Pack CAN frame data into byte array (little-endian)
 */
void can_publisher_pack_frame_data(const void *frame_data, uint8_t data_size, 
                                   uint8_t *can_data, uint8_t *can_length)
{
    if (!frame_data || !can_data || !can_length || data_size > CAN_MAX_FRAME_LENGTH) {
        return;
    }

    // Simple byte copy for little-endian data
    memcpy(can_data, frame_data, data_size);
    *can_length = data_size;
}

/**
 * @brief Validate CAN frame data
 */
bool can_publisher_validate_frame_data(uint32_t frame_id, const uint8_t *data, uint8_t length)
{
    if (!data) return false;

    switch (frame_id) {
        case CAN_FRAME_ID_RPM_THROTTLE:
        case CAN_FRAME_ID_TEMP_VOLTAGE:
        case CAN_FRAME_ID_GPIO_STATUS:
            return length == CAN_FRAME_LENGTH_MOTOR_DATA;

        default:
            return false;
    }
}

/**
 * @brief Get CAN publisher statistics
 */
void can_publisher_get_stats(can_publisher_t *publisher, can_publisher_stats_t *stats)
{
    if (!publisher || !stats) return;
    
    *stats = publisher->stats;
}

/**
 * @brief Clear CAN publisher statistics
 */
void can_publisher_clear_stats(can_publisher_t *publisher)
{
    if (!publisher) return;
    
    memset(&publisher->stats, 0, sizeof(can_publisher_stats_t));
}

/**
 * @brief Set CAN publisher transmit interval
 */
void can_publisher_set_interval(can_publisher_t *publisher, uint32_t interval_ms)
{
    if (!publisher) return;
    
    publisher->config.transmit_interval = interval_ms;
}

/**
 * @brief Enable/disable CAN publisher
 */
void can_publisher_set_enabled(can_publisher_t *publisher, bool enabled)
{
    if (!publisher) return;
    
    publisher->config.enabled = enabled;
}

/**
 * @brief CAN transmission complete callback
 */
void can_publisher_tx_complete_callback(can_publisher_t *publisher, uint32_t mailbox)
{
    if (!publisher) return;
    
    // Update statistics
    publisher->last_activity_time = HAL_GetTick();
}

/**
 * @brief CAN transmission error callback
 */
void can_publisher_tx_error_callback(can_publisher_t *publisher, uint32_t mailbox)
{
    if (!publisher) return;
    
    // Update error statistics
    publisher->stats.frames_failed++;
}

/* HAL CAN Callbacks */

/**
 * @brief CAN TX complete callback (HAL)
 */
void HAL_CAN_TxMailbox0CompleteCallback(CAN_HandleTypeDef *hcan)
{
    can_publisher_tx_complete_callback(&can_publisher, CAN_TX_MAILBOX0);
}

void HAL_CAN_TxMailbox1CompleteCallback(CAN_HandleTypeDef *hcan)
{
    can_publisher_tx_complete_callback(&can_publisher, CAN_TX_MAILBOX1);
}

void HAL_CAN_TxMailbox2CompleteCallback(CAN_HandleTypeDef *hcan)
{
    can_publisher_tx_complete_callback(&can_publisher, CAN_TX_MAILBOX2);
}

/**
 * @brief CAN error callback (HAL)
 */
void HAL_CAN_ErrorCallback(CAN_HandleTypeDef *hcan)
{
    can_publisher_tx_error_callback(&can_publisher, 0);
}