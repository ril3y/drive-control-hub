/**
 * @file can_publisher.h
 * @brief CAN Frame Publisher for Kelly Telemetry Data
 * 
 * This file provides CAN frame construction and transmission functionality
 * for publishing Kelly motor controller telemetry data on the CAN bus.
 * 
 * CAN Frame Structure:
 * - 0x101: RPM + throttle data (4 bytes)
 * - 0x102: temperature + voltage data (4 bytes)
 * - 0x103: GPIO bitmap (1 byte + 7 reserved)
 */

#ifndef CAN_PUBLISHER_H
#define CAN_PUBLISHER_H

#ifdef __cplusplus
extern "C" {
#endif

#include <stdint.h>
#include <stdbool.h>
#include "stm32f1xx_hal.h"
#include "kelly_protocol.h"

/* CAN Frame IDs (per PROTOCOL.md) */
#define CAN_FRAME_ID_MOTOR1_BASIC       0x610  // Motor 1 basic data (RPM, current, temp, throttle)
#define CAN_FRAME_ID_MOTOR1_STATUS      0x611  // Motor 1 status (voltage, etc.)
#define CAN_FRAME_ID_MOTOR2_BASIC       0x612  // Motor 2 basic data
#define CAN_FRAME_ID_MOTOR2_STATUS      0x613  // Motor 2 status

/* Legacy IDs (DEPRECATED - kept for reference) */
#define CAN_FRAME_ID_RPM_THROTTLE       0x101  // Old ID - replaced by 0x610
#define CAN_FRAME_ID_TEMP_VOLTAGE       0x102  // Old ID - replaced by 0x611
#define CAN_FRAME_ID_GPIO_STATUS        0x103  // Old ID - removed (now handled by switch_monitor 0x500)

/* CAN Frame Lengths (all protocol messages are 8 bytes) */
#define CAN_FRAME_LENGTH_MOTOR_DATA     8

/* CAN Configuration */
#define CAN_MAX_FRAME_LENGTH            8
#define CAN_PUBLISHER_MAX_MAILBOXES     3
#define CAN_PUBLISHER_TIMEOUT_MS        100

/* CAN Publisher Statistics */
typedef struct {
    uint32_t frames_sent;
    uint32_t frames_failed;
    uint32_t mailbox_full_errors;
    uint32_t timeout_errors;
    uint32_t frame_0x610_sent;   // Motor 1 basic
    uint32_t frame_0x611_sent;   // Motor 1 status
    uint32_t frame_0x612_sent;   // Motor 2 basic
    uint32_t frame_0x613_sent;   // Motor 2 status
} can_publisher_stats_t;

/* GPIO Input Structure for CAN Frame 0x103 */
typedef struct {
    uint8_t brake_12v : 1;
    uint8_t eco_switch : 1;
    uint8_t rev_switch : 1;
    uint8_t foot_switch : 1;
    uint8_t fwd_switch : 1;
    uint8_t reserved : 3;
} gpio_inputs_t;

/* CAN Frame Data Structures */
typedef struct {
    uint16_t rpm;              // Motor RPM (little-endian)
    uint8_t throttle_percent;  // Throttle percentage (0-100)
    uint8_t brake_percent;     // Brake percentage (0-100)
} can_frame_0x101_t;

typedef struct {
    uint8_t fet_temp;          // FET temperature (degrees C)
    uint8_t motor_temp;        // Motor temperature (degrees C)
    uint16_t battery_voltage;  // Battery voltage in 0.1V units (little-endian)
} can_frame_0x102_t;

typedef struct {
    uint8_t gpio_bitmap;       // GPIO state bitmap
} can_frame_0x103_t;

/* CAN Publisher Configuration */
typedef struct {
    CAN_HandleTypeDef *hcan;
    bool auto_transmit;         // Auto-transmit on data update
    uint32_t transmit_interval; // Transmit interval in milliseconds
    uint32_t last_transmit_time; // Last transmission timestamp
    bool enabled;               // Publisher enabled flag
} can_publisher_config_t;

/* CAN Publisher Instance */
typedef struct {
    can_publisher_config_t config;
    can_publisher_stats_t stats;
    CAN_TxHeaderTypeDef tx_header;
    uint32_t tx_mailbox;
    bool initialized;
    uint32_t last_activity_time;
} can_publisher_t;

/* Global CAN Publisher Instance */
extern can_publisher_t can_publisher;

/* Function Prototypes */

/**
 * @brief Initialize CAN publisher
 * @param publisher Pointer to CAN publisher instance
 * @param hcan Pointer to CAN handle
 * @param transmit_interval Transmit interval in milliseconds
 * @param auto_transmit Enable automatic transmission
 * @return true if initialization successful, false otherwise
 */
bool can_publisher_init(can_publisher_t *publisher, CAN_HandleTypeDef *hcan, 
                        uint32_t transmit_interval, bool auto_transmit);

/**
 * @brief Start CAN publisher
 * @param publisher Pointer to CAN publisher instance
 * @return true if start successful, false otherwise
 */
bool can_publisher_start(can_publisher_t *publisher);

/**
 * @brief Stop CAN publisher
 * @param publisher Pointer to CAN publisher instance
 * @return true if stop successful, false otherwise
 */
bool can_publisher_stop(can_publisher_t *publisher);

/**
 * @brief Publish CAN frame 0x610 (Motor 1 Basic Data)
 * @param publisher Pointer to CAN publisher instance
 * @param telemetry Pointer to Kelly telemetry data
 * @param motor_id Motor ID (1 or 2)
 * @return true if frame published successfully, false otherwise
 */
bool can_publisher_publish_motor_basic(can_publisher_t *publisher,
                                       const kelly_telemetry_t *telemetry,
                                       uint8_t motor_id);

/**
 * @brief Publish CAN frame 0x611 (Motor 1 Status Data)
 * @param publisher Pointer to CAN publisher instance
 * @param telemetry Pointer to Kelly telemetry data
 * @param motor_id Motor ID (1 or 2)
 * @return true if frame published successfully, false otherwise
 */
bool can_publisher_publish_motor_status(can_publisher_t *publisher,
                                        const kelly_telemetry_t *telemetry,
                                        uint8_t motor_id);

/* Legacy function prototypes (DEPRECATED) */
bool can_publisher_publish_frame_0x101(can_publisher_t *publisher, const kelly_telemetry_t *telemetry);
bool can_publisher_publish_frame_0x102(can_publisher_t *publisher, const kelly_telemetry_t *telemetry);
bool can_publisher_publish_frame_0x103(can_publisher_t *publisher, const gpio_inputs_t *gpio_inputs);

/**
 * @brief Publish all CAN frames
 * @param publisher Pointer to CAN publisher instance
 * @param telemetry Pointer to Kelly telemetry data
 * @param gpio_inputs Pointer to GPIO input data
 * @return Number of frames published successfully
 */
uint8_t can_publisher_publish_all_frames(can_publisher_t *publisher, 
                                         const kelly_telemetry_t *telemetry,
                                         const gpio_inputs_t *gpio_inputs);

/**
 * @brief Process CAN publisher (call periodically)
 * @param publisher Pointer to CAN publisher instance
 * @param telemetry Pointer to Kelly telemetry data
 * @param gpio_inputs Pointer to GPIO input data
 * @return Number of frames transmitted
 */
uint8_t can_publisher_process(can_publisher_t *publisher, 
                              const kelly_telemetry_t *telemetry,
                              const gpio_inputs_t *gpio_inputs);

/**
 * @brief Check if CAN mailbox is available
 * @param publisher Pointer to CAN publisher instance
 * @return true if mailbox available, false otherwise
 */
bool can_publisher_is_mailbox_available(can_publisher_t *publisher);

/**
 * @brief Get CAN publisher statistics
 * @param publisher Pointer to CAN publisher instance
 * @param stats Pointer to statistics structure to fill
 */
void can_publisher_get_stats(can_publisher_t *publisher, can_publisher_stats_t *stats);

/**
 * @brief Clear CAN publisher statistics
 * @param publisher Pointer to CAN publisher instance
 */
void can_publisher_clear_stats(can_publisher_t *publisher);

/**
 * @brief Set CAN publisher transmit interval
 * @param publisher Pointer to CAN publisher instance
 * @param interval_ms New transmit interval in milliseconds
 */
void can_publisher_set_interval(can_publisher_t *publisher, uint32_t interval_ms);

/**
 * @brief Enable/disable CAN publisher
 * @param publisher Pointer to CAN publisher instance
 * @param enabled Enable flag
 */
void can_publisher_set_enabled(can_publisher_t *publisher, bool enabled);

/**
 * @brief Check if transmission interval has elapsed
 * @param publisher Pointer to CAN publisher instance
 * @param current_time Current system time in milliseconds
 * @return true if interval elapsed, false otherwise
 */
bool can_publisher_should_transmit(can_publisher_t *publisher, uint32_t current_time);

/**
 * @brief CAN transmission complete callback
 * @param publisher Pointer to CAN publisher instance
 * @param mailbox Mailbox number that completed transmission
 */
void can_publisher_tx_complete_callback(can_publisher_t *publisher, uint32_t mailbox);

/**
 * @brief CAN transmission error callback
 * @param publisher Pointer to CAN publisher instance
 * @param mailbox Mailbox number that had error
 */
void can_publisher_tx_error_callback(can_publisher_t *publisher, uint32_t mailbox);

/**
 * @brief Read GPIO inputs from STM32 pins
 * @param gpio_inputs Pointer to GPIO inputs structure to fill
 */
void can_publisher_read_gpio_inputs(gpio_inputs_t *gpio_inputs);

/**
 * @brief Convert Kelly telemetry to CAN frame 0x101 format
 * @param telemetry Pointer to Kelly telemetry data
 * @param frame_data Pointer to CAN frame data structure
 */
void can_publisher_convert_to_frame_0x101(const kelly_telemetry_t *telemetry, can_frame_0x101_t *frame_data);

/**
 * @brief Convert Kelly telemetry to CAN frame 0x102 format
 * @param telemetry Pointer to Kelly telemetry data
 * @param frame_data Pointer to CAN frame data structure
 */
void can_publisher_convert_to_frame_0x102(const kelly_telemetry_t *telemetry, can_frame_0x102_t *frame_data);

/**
 * @brief Convert GPIO inputs to CAN frame 0x103 format
 * @param gpio_inputs Pointer to GPIO inputs
 * @param frame_data Pointer to CAN frame data structure
 */
void can_publisher_convert_to_frame_0x103(const gpio_inputs_t *gpio_inputs, can_frame_0x103_t *frame_data);

/**
 * @brief Pack CAN frame data into byte array (little-endian)
 * @param frame_data Pointer to frame data structure
 * @param data_size Size of frame data structure
 * @param can_data Pointer to CAN data buffer (8 bytes)
 * @param can_length Pointer to store actual CAN data length
 */
void can_publisher_pack_frame_data(const void *frame_data, uint8_t data_size, 
                                   uint8_t *can_data, uint8_t *can_length);

/**
 * @brief Validate CAN frame data
 * @param frame_id CAN frame ID
 * @param data Pointer to CAN data
 * @param length CAN data length
 * @return true if data valid, false otherwise
 */
bool can_publisher_validate_frame_data(uint32_t frame_id, const uint8_t *data, uint8_t length);

/* Inline helper functions */

/**
 * @brief Convert voltage to CAN format (0.1V units)
 * @param voltage_mv Voltage in millivolts
 * @return Voltage in 0.1V units
 */
static inline uint16_t can_publisher_voltage_to_can_format(uint16_t voltage_mv)
{
    return voltage_mv / 100; // Convert mV to 0.1V units
}

/**
 * @brief Convert percentage to CAN format (0-100)
 * @param percent_raw Raw percentage value (0-255)
 * @return Percentage (0-100)
 */
static inline uint8_t can_publisher_percent_to_can_format(uint8_t percent_raw)
{
    return (percent_raw > 100) ? 100 : percent_raw;
}

/**
 * @brief Convert RPM to CAN format (little-endian)
 * @param rpm RPM value
 * @return RPM in little-endian format
 */
static inline uint16_t can_publisher_rpm_to_can_format(uint16_t rpm)
{
    return rpm; // Already in correct format
}

/**
 * @brief Pack uint16_t into little-endian byte array
 * @param value 16-bit value to pack
 * @param buffer Pointer to 2-byte buffer
 */
static inline void can_publisher_pack_uint16_le(uint16_t value, uint8_t *buffer)
{
    buffer[0] = value & 0xFF;
    buffer[1] = (value >> 8) & 0xFF;
}

/**
 * @brief Unpack uint16_t from little-endian byte array
 * @param buffer Pointer to 2-byte buffer
 * @return 16-bit value
 */
static inline uint16_t can_publisher_unpack_uint16_le(const uint8_t *buffer)
{
    return (uint16_t)buffer[0] | ((uint16_t)buffer[1] << 8);
}

#ifdef __cplusplus
}
#endif

#endif /* CAN_PUBLISHER_H */