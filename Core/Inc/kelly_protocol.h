/**
 * @file kelly_protocol.h
 * @brief Kelly Motor Controller Protocol Definitions
 * 
 * This file contains the protocol definitions for communicating with
 * Kelly motor controllers (KDZ, KBL, KLS families) over UART.
 * 
 * Protocol: 19200 baud, 8N1, no flow control
 * Packet types: 0x3A (18 bytes), 0x3B (8 bytes), 0x3C (variable)
 */

#ifndef KELLY_PROTOCOL_H
#define KELLY_PROTOCOL_H

#ifdef __cplusplus
extern "C" {
#endif

#include <stdint.h>
#include <stdbool.h>

/* Kelly Protocol Constants */
#define KELLY_BAUD_RATE                 19200
#define KELLY_PACKET_HEADER_0x3A        0x3A
#define KELLY_PACKET_HEADER_0x3B        0x3B
#define KELLY_PACKET_HEADER_0x3C        0x3C

#define KELLY_PACKET_3A_LENGTH          18
#define KELLY_PACKET_3B_LENGTH          8
#define KELLY_PACKET_3C_MAX_LENGTH      32

#define KELLY_QUERY_CMD_LENGTH          3
#define KELLY_MAX_PACKET_SIZE           32

/* Motor Safety Thresholds */
#define KELLY_OVERVOLTAGE_THRESHOLD_MV      60000   // 60V (for 48V system)
#define KELLY_UNDERVOLTAGE_THRESHOLD_MV     40000   // 40V (for 48V system)
#define KELLY_OVERCURRENT_THRESHOLD_MA      150000  // 150A (adjustable per system)
#define KELLY_CONTROLLER_TEMP_MAX           80      // 80°C
#define KELLY_MOTOR_TEMP_MAX                100     // 100°C
#define KELLY_RPM_RUNNING_THRESHOLD         50      // 50 RPM minimum for "running"
#define KELLY_THROTTLE_FAULT_THRESHOLD      90      // 90% throttle with 0 RPM = fault

/* Kelly Query Commands */
#define KELLY_CMD_QUERY_MONITOR_ONE     {0x3A, 0x00, 0x3A}
#define KELLY_CMD_QUERY_MONITOR_TWO     {0x3B, 0x00, 0x3B}
#define KELLY_CMD_QUERY_MONITOR_THREE   {0x3C, 0x00, 0x3C}

/* Kelly Packet Types */
typedef enum {
    KELLY_PACKET_TYPE_UNKNOWN = 0,
    KELLY_PACKET_TYPE_MONITOR_ONE = 0x3A,
    KELLY_PACKET_TYPE_MONITOR_TWO = 0x3B,
    KELLY_PACKET_TYPE_MONITOR_THREE = 0x3C
} kelly_packet_type_t;

/* Kelly Parser States */
typedef enum {
    KELLY_PARSER_STATE_SEARCH_HEADER = 0,
    KELLY_PARSER_STATE_READ_PACKET,
    KELLY_PARSER_STATE_VALIDATE_PACKET
} kelly_parser_state_t;

/* Kelly Packet 0x3A Structure (18 bytes) - Monitor One */
typedef struct __attribute__((packed)) {
    uint8_t header;           // 0x3A
    uint8_t length;           // 0x00 (or actual length)
    uint8_t tps_pedal;        // Throttle Position Sensor (TPS) pedal (0-255)
    uint8_t brake_pedal;      // Brake pedal position (0-255)
    uint8_t brake_sw1;        // Brake switch 1 state
    uint8_t foot_sw;          // Foot switch state
    uint8_t forward_sw;       // Forward switch state
    uint8_t reverse_sw;       // Reverse switch state
    uint8_t hall_a;           // Hall sensor A state
    uint8_t hall_b;           // Hall sensor B state
    uint8_t hall_c;           // Hall sensor C state
    uint8_t battery_voltage;  // Battery voltage (scaled)
    uint8_t motor_temp;       // Motor temperature (scaled)
    uint8_t controller_temp;  // Controller temperature (scaled)
    uint8_t setting_dir;      // Direction setting
    uint8_t actual_dir;       // Actual direction
    uint8_t brake_sw2;        // Brake switch 2 state
    uint8_t low_speed;        // Low speed flag
} kelly_packet_3a_t;

/* Kelly Packet 0x3B Structure (8 bytes) - Monitor Two */
typedef struct __attribute__((packed)) {
    uint8_t header;           // 0x3B
    uint8_t length;           // 0x00 (or actual length)
    uint8_t reserved[2];      // Reserved/unknown bytes
    uint8_t reserved2;        // Reserved/unknown byte
    uint8_t motor_speed;      // Motor speed/RPM (scaled)
    uint8_t reserved3;        // Reserved/unknown byte
    uint8_t phase_current;    // Phase current (scaled)
} kelly_packet_3b_t;

/* Kelly Packet 0x3C Structure (variable length) - Monitor Three */
typedef struct __attribute__((packed)) {
    uint8_t header;           // 0x3C
    uint8_t length;           // Actual data length
    uint8_t data[KELLY_PACKET_3C_MAX_LENGTH - 2]; // Variable data
} kelly_packet_3c_t;

/* Kelly Telemetry Data Structure */
typedef struct {
    /* Data from Packet 0x3A */
    uint8_t throttle_percent;    // Throttle position (0-100%)
    uint8_t brake_percent;       // Brake position (0-100%)
    uint16_t battery_voltage_mv; // Battery voltage in millivolts
    uint8_t motor_temperature;   // Motor temperature in degrees C
    uint8_t controller_temperature; // Controller temperature in degrees C
    
    /* Switch states from Packet 0x3A */
    uint8_t brake_sw1 : 1;
    uint8_t foot_sw : 1;
    uint8_t forward_sw : 1;
    uint8_t reverse_sw : 1;
    uint8_t brake_sw2 : 1;
    uint8_t low_speed : 1;
    uint8_t reserved_sw : 2;
    
    /* Hall sensor states from Packet 0x3A */
    uint8_t hall_a : 1;
    uint8_t hall_b : 1;
    uint8_t hall_c : 1;
    uint8_t reserved_hall : 5;
    
    /* Data from Packet 0x3B */
    uint16_t motor_rpm;          // Motor RPM
    uint16_t phase_current_ma;   // Phase current in milliamps

    /* Direction and status from Packet 0x3A */
    uint8_t actual_dir : 1;      // Actual motor direction (1=Forward, 0=Reverse)
    uint8_t setting_dir : 1;     // Direction setting
    uint8_t reserved_dir : 6;

    /* Calculated status flags for CAN transmission */
    uint8_t status_flags;        // Status bitfield (see PROTOCOL.md byte 4)

    /* PWM duty cycle (if available from packet 0x3C or derived) */
    uint8_t pwm_duty_percent;    // PWM duty cycle 0-100% (placeholder, may not be available)

    /* Status and metadata */
    uint8_t fault_flags;         // Fault bitfield (see PROTOCOL.md byte 5)
    uint32_t timestamp_ms;       // Timestamp when data was received
    bool valid;                  // Data validity flag
} kelly_telemetry_t;

/* Kelly Parser Structure */
typedef struct {
    kelly_parser_state_t state;
    kelly_packet_type_t current_packet_type;
    uint8_t packet_buffer[KELLY_MAX_PACKET_SIZE];
    uint8_t packet_index;
    uint8_t expected_length;
    uint32_t last_packet_time;
    uint32_t packet_timeout_ms;
    uint32_t packets_received;
    uint32_t packets_invalid;
} kelly_parser_t;

/* Kelly Controller Instance */
typedef struct {
    kelly_parser_t parser;
    kelly_telemetry_t telemetry;
    uint8_t controller_id;       // 0 for controller 1, 1 for controller 2
    bool connected;
    uint32_t last_update_time;
    uint32_t connection_timeout_ms;
} kelly_controller_t;

/* Function Prototypes */

/**
 * @brief Initialize Kelly protocol parser
 * @param parser Pointer to parser structure
 * @param timeout_ms Packet timeout in milliseconds
 */
void kelly_parser_init(kelly_parser_t *parser, uint32_t timeout_ms);

/**
 * @brief Initialize Kelly controller instance
 * @param controller Pointer to controller structure
 * @param controller_id Controller ID (0 or 1)
 * @param timeout_ms Connection timeout in milliseconds
 */
void kelly_controller_init(kelly_controller_t *controller, uint8_t controller_id, uint32_t timeout_ms);

/**
 * @brief Process incoming data bytes
 * @param parser Pointer to parser structure
 * @param data Pointer to data buffer
 * @param length Number of bytes to process
 * @param telemetry Pointer to telemetry structure to update
 * @return true if complete packet was processed, false otherwise
 */
bool kelly_parser_process_data(kelly_parser_t *parser, const uint8_t *data, 
                               uint16_t length, kelly_telemetry_t *telemetry);

/**
 * @brief Parse Kelly packet 0x3A (Monitor One)
 * @param packet Pointer to packet data
 * @param telemetry Pointer to telemetry structure to update
 * @return true if packet parsed successfully, false otherwise
 */
bool kelly_parse_packet_3a(const kelly_packet_3a_t *packet, kelly_telemetry_t *telemetry);

/**
 * @brief Parse Kelly packet 0x3B (Monitor Two)
 * @param packet Pointer to packet data
 * @param telemetry Pointer to telemetry structure to update
 * @return true if packet parsed successfully, false otherwise
 */
bool kelly_parse_packet_3b(const kelly_packet_3b_t *packet, kelly_telemetry_t *telemetry);

/**
 * @brief Parse Kelly packet 0x3C (Monitor Three)
 * @param packet Pointer to packet data
 * @param telemetry Pointer to telemetry structure to update
 * @return true if packet parsed successfully, false otherwise
 */
bool kelly_parse_packet_3c(const kelly_packet_3c_t *packet, kelly_telemetry_t *telemetry);

/**
 * @brief Validate packet checksum (if implemented)
 * @param packet Pointer to packet data
 * @param length Packet length
 * @return true if checksum valid, false otherwise
 */
bool kelly_validate_packet_checksum(const uint8_t *packet, uint8_t length);

/**
 * @brief Check if controller connection is active
 * @param controller Pointer to controller structure
 * @param current_time Current system time in milliseconds
 * @return true if controller is connected, false otherwise
 */
bool kelly_controller_is_connected(kelly_controller_t *controller, uint32_t current_time);

/**
 * @brief Update controller connection status
 * @param controller Pointer to controller structure
 * @param current_time Current system time in milliseconds
 */
void kelly_controller_update_connection(kelly_controller_t *controller, uint32_t current_time);

/**
 * @brief Reset parser state
 * @param parser Pointer to parser structure
 */
void kelly_parser_reset(kelly_parser_t *parser);

/**
 * @brief Get parser statistics
 * @param parser Pointer to parser structure
 * @param packets_received Pointer to store packets received count
 * @param packets_invalid Pointer to store invalid packets count
 */
void kelly_parser_get_stats(const kelly_parser_t *parser, uint32_t *packets_received, uint32_t *packets_invalid);

/**
 * @brief Calculate motor status flags from telemetry data
 * @param telemetry Pointer to telemetry structure
 * @return 8-bit status flags (see PROTOCOL.md Motor Status Data byte 4)
 *
 * Status Flags (Byte 4):
 * Bit 0: Regen Active (set to 0 - not available from Kelly)
 * Bit 1: Throttle Active (throttle_percent > 0)
 * Bit 2: Current Limiting (set to 0 - not available)
 * Bit 3: Voltage Limiting (set to 0 - not available)
 * Bit 4: Hall Sensors OK (hall_a && hall_b && hall_c)
 * Bit 5: Direction (actual_dir: 1=Forward, 0=Reverse)
 * Bit 6: Motor Running (motor_rpm > KELLY_RPM_RUNNING_THRESHOLD)
 * Bit 7: Reserved (0)
 */
uint8_t kelly_calculate_status_flags(const kelly_telemetry_t *telemetry);

/**
 * @brief Calculate motor fault flags from telemetry data
 * @param telemetry Pointer to telemetry structure
 * @return 8-bit fault flags (see PROTOCOL.md Motor Status Data byte 5)
 *
 * Fault Flags (Byte 5):
 * Bit 0: Overvoltage (battery_voltage_mv > OVERVOLTAGE_THRESHOLD)
 * Bit 1: Undervoltage (battery_voltage_mv < UNDERVOLTAGE_THRESHOLD)
 * Bit 2: Overcurrent (phase_current_ma > OVERCURRENT_THRESHOLD)
 * Bit 3: Controller Overtemp (controller_temperature > CONTROLLER_TEMP_MAX)
 * Bit 4: Motor Overtemp (motor_temperature > MOTOR_TEMP_MAX)
 * Bit 5: Throttle Fault (throttle_percent > 90 && motor_rpm == 0)
 * Bit 6: Hall Sensor Fault (!(hall_a && hall_b && hall_c))
 * Bit 7: General Fault (any other bit set in fault_flags)
 */
uint8_t kelly_calculate_fault_flags(const kelly_telemetry_t *telemetry);

#ifdef __cplusplus
}
#endif

#endif /* KELLY_PROTOCOL_H */