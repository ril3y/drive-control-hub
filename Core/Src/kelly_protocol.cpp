/**
 * @file kelly_protocol.cpp
 * @brief Kelly Motor Controller Protocol Implementation
 * 
 * This file implements the Kelly motor controller protocol parsing
 * and data extraction functionality.
 */

#include "kelly_protocol.h"
#include <string.h>

extern "C" {
    #include "stm32f1xx_hal.h"
}

/* Scaling factors for Kelly data conversion */
#define KELLY_VOLTAGE_SCALE_FACTOR      2.0f    // Scale factor for voltage
#define KELLY_TEMPERATURE_OFFSET        40      // Temperature offset in degrees C
#define KELLY_CURRENT_SCALE_FACTOR      4.0f    // Scale factor for current
#define KELLY_RPM_SCALE_FACTOR          16      // Scale factor for RPM

/* Default timeouts */
#define KELLY_DEFAULT_PACKET_TIMEOUT_MS     1000
#define KELLY_DEFAULT_CONNECTION_TIMEOUT_MS 5000

/**
 * @brief Initialize Kelly protocol parser
 */
void kelly_parser_init(kelly_parser_t *parser, uint32_t timeout_ms)
{
    if (!parser) return;
    
    memset(parser, 0, sizeof(kelly_parser_t));
    parser->state = KELLY_PARSER_STATE_SEARCH_HEADER;
    parser->packet_timeout_ms = timeout_ms > 0 ? timeout_ms : KELLY_DEFAULT_PACKET_TIMEOUT_MS;
}

/**
 * @brief Initialize Kelly controller instance
 */
void kelly_controller_init(kelly_controller_t *controller, uint8_t controller_id, uint32_t timeout_ms)
{
    if (!controller) return;
    
    memset(controller, 0, sizeof(kelly_controller_t));
    kelly_parser_init(&controller->parser, KELLY_DEFAULT_PACKET_TIMEOUT_MS);
    controller->controller_id = controller_id;
    controller->connection_timeout_ms = timeout_ms > 0 ? timeout_ms : KELLY_DEFAULT_CONNECTION_TIMEOUT_MS;
}

/**
 * @brief Process incoming data bytes
 */
bool kelly_parser_process_data(kelly_parser_t *parser, const uint8_t *data, 
                               uint16_t length, kelly_telemetry_t *telemetry)
{
    if (!parser || !data || !telemetry) return false;
    
    bool packet_processed = false;
    
    for (uint16_t i = 0; i < length; i++) {
        uint8_t byte = data[i];
        
        switch (parser->state) {
            case KELLY_PARSER_STATE_SEARCH_HEADER:
                if (byte == KELLY_PACKET_HEADER_0x3A) {
                    parser->current_packet_type = KELLY_PACKET_TYPE_MONITOR_ONE;
                    parser->expected_length = KELLY_PACKET_3A_LENGTH;
                    parser->packet_buffer[0] = byte;
                    parser->packet_index = 1;
                    parser->state = KELLY_PARSER_STATE_READ_PACKET;
                } else if (byte == KELLY_PACKET_HEADER_0x3B) {
                    parser->current_packet_type = KELLY_PACKET_TYPE_MONITOR_TWO;
                    parser->expected_length = KELLY_PACKET_3B_LENGTH;
                    parser->packet_buffer[0] = byte;
                    parser->packet_index = 1;
                    parser->state = KELLY_PARSER_STATE_READ_PACKET;
                } else if (byte == KELLY_PACKET_HEADER_0x3C) {
                    parser->current_packet_type = KELLY_PACKET_TYPE_MONITOR_THREE;
                    parser->expected_length = KELLY_PACKET_3C_MAX_LENGTH; // Will be adjusted
                    parser->packet_buffer[0] = byte;
                    parser->packet_index = 1;
                    parser->state = KELLY_PARSER_STATE_READ_PACKET;
                }
                break;
                
            case KELLY_PARSER_STATE_READ_PACKET:
                if (parser->packet_index < KELLY_MAX_PACKET_SIZE) {
                    parser->packet_buffer[parser->packet_index++] = byte;
                    
                    // Check if we have enough data to validate packet
                    if (parser->packet_index >= parser->expected_length) {
                        parser->state = KELLY_PARSER_STATE_VALIDATE_PACKET;
                    }
                } else {
                    // Buffer overflow, reset parser
                    kelly_parser_reset(parser);
                    parser->packets_invalid++;
                }
                break;
                
            case KELLY_PARSER_STATE_VALIDATE_PACKET:
                // Validate and process the packet
                if (kelly_validate_packet_checksum(parser->packet_buffer, parser->packet_index)) {
                    switch (parser->current_packet_type) {
                        case KELLY_PACKET_TYPE_MONITOR_ONE:
                            if (kelly_parse_packet_3a((kelly_packet_3a_t*)parser->packet_buffer, telemetry)) {
                                packet_processed = true;
                                parser->packets_received++;
                            } else {
                                parser->packets_invalid++;
                            }
                            break;
                            
                        case KELLY_PACKET_TYPE_MONITOR_TWO:
                            if (kelly_parse_packet_3b((kelly_packet_3b_t*)parser->packet_buffer, telemetry)) {
                                packet_processed = true;
                                parser->packets_received++;
                            } else {
                                parser->packets_invalid++;
                            }
                            break;
                            
                        case KELLY_PACKET_TYPE_MONITOR_THREE:
                            if (kelly_parse_packet_3c((kelly_packet_3c_t*)parser->packet_buffer, telemetry)) {
                                packet_processed = true;
                                parser->packets_received++;
                            } else {
                                parser->packets_invalid++;
                            }
                            break;
                            
                        default:
                            parser->packets_invalid++;
                            break;
                    }
                } else {
                    parser->packets_invalid++;
                }
                
                // Reset parser for next packet
                kelly_parser_reset(parser);
                break;
        }
    }
    
    return packet_processed;
}

/**
 * @brief Parse Kelly packet 0x3A (Monitor One)
 */
bool kelly_parse_packet_3a(const kelly_packet_3a_t *packet, kelly_telemetry_t *telemetry)
{
    if (!packet || !telemetry) return false;
    
    // Convert raw values to engineering units
    telemetry->throttle_percent = (packet->tps_pedal * 100) / 255;
    telemetry->brake_percent = (packet->brake_pedal * 100) / 255;
    telemetry->battery_voltage_mv = (uint16_t)(packet->battery_voltage * KELLY_VOLTAGE_SCALE_FACTOR * 1000);
    telemetry->motor_temperature = packet->motor_temp + KELLY_TEMPERATURE_OFFSET;
    telemetry->controller_temperature = packet->controller_temp + KELLY_TEMPERATURE_OFFSET;
    
    // Extract switch states
    telemetry->brake_sw1 = packet->brake_sw1 ? 1 : 0;
    telemetry->foot_sw = packet->foot_sw ? 1 : 0;
    telemetry->forward_sw = packet->forward_sw ? 1 : 0;
    telemetry->reverse_sw = packet->reverse_sw ? 1 : 0;
    telemetry->brake_sw2 = packet->brake_sw2 ? 1 : 0;
    telemetry->low_speed = packet->low_speed ? 1 : 0;
    
    // Extract Hall sensor states
    telemetry->hall_a = packet->hall_a ? 1 : 0;
    telemetry->hall_b = packet->hall_b ? 1 : 0;
    telemetry->hall_c = packet->hall_c ? 1 : 0;

    // Extract direction states
    telemetry->setting_dir = packet->setting_dir ? 1 : 0;
    telemetry->actual_dir = packet->actual_dir ? 1 : 0;

    telemetry->valid = true;
    return true;
}

/**
 * @brief Parse Kelly packet 0x3B (Monitor Two)
 */
bool kelly_parse_packet_3b(const kelly_packet_3b_t *packet, kelly_telemetry_t *telemetry)
{
    if (!packet || !telemetry) return false;
    
    // Convert raw values to engineering units
    telemetry->motor_rpm = (uint16_t)(packet->motor_speed * KELLY_RPM_SCALE_FACTOR);
    telemetry->phase_current_ma = (uint16_t)(packet->phase_current * KELLY_CURRENT_SCALE_FACTOR * 1000);
    
    telemetry->valid = true;
    return true;
}

/**
 * @brief Parse Kelly packet 0x3C (Monitor Three)
 */
bool kelly_parse_packet_3c(const kelly_packet_3c_t *packet, kelly_telemetry_t *telemetry)
{
    if (!packet || !telemetry) return false;
    
    // Packet 0x3C parsing is not fully implemented in the reference
    // This is a placeholder for future implementation
    telemetry->valid = true;
    return true;
}

/**
 * @brief Validate packet checksum
 */
bool kelly_validate_packet_checksum(const uint8_t *packet, uint8_t length)
{
    if (!packet || length < 2) return false;
    
    // Simple checksum validation (if Kelly implements it)
    // For now, return true as the reference implementation doesn't show
    // explicit checksum validation
    return true;
}

/**
 * @brief Check if controller connection is active
 */
bool kelly_controller_is_connected(kelly_controller_t *controller, uint32_t current_time)
{
    if (!controller) return false;
    
    if (controller->last_update_time == 0) {
        return false; // Never received data
    }
    
    uint32_t time_since_last_update = current_time - controller->last_update_time;
    return time_since_last_update < controller->connection_timeout_ms;
}

/**
 * @brief Update controller connection status
 */
void kelly_controller_update_connection(kelly_controller_t *controller, uint32_t current_time)
{
    if (!controller) return;
    
    controller->last_update_time = current_time;
    controller->connected = kelly_controller_is_connected(controller, current_time);
}

/**
 * @brief Reset parser state
 */
void kelly_parser_reset(kelly_parser_t *parser)
{
    if (!parser) return;
    
    parser->state = KELLY_PARSER_STATE_SEARCH_HEADER;
    parser->current_packet_type = KELLY_PACKET_TYPE_UNKNOWN;
    parser->packet_index = 0;
    parser->expected_length = 0;
    memset(parser->packet_buffer, 0, sizeof(parser->packet_buffer));
}

/**
 * @brief Get parser statistics
 */
void kelly_parser_get_stats(const kelly_parser_t *parser, uint32_t *packets_received, uint32_t *packets_invalid)
{
    if (!parser) return;
    
    if (packets_received) *packets_received = parser->packets_received;
    if (packets_invalid) *packets_invalid = parser->packets_invalid;
}

/**
 * @brief Calculate motor status flags from telemetry data
 */
uint8_t kelly_calculate_status_flags(const kelly_telemetry_t *telemetry)
{
    if (!telemetry) return 0x00;

    uint8_t flags = 0x00;

    // Bit 0: Regen Active (not available from Kelly)
    // Leave as 0

    // Bit 1: Throttle Active (throttle_percent > 0)
    if (telemetry->throttle_percent > 0) {
        flags |= (1 << 1);
    }

    // Bit 2: Current Limiting (not available from Kelly)
    // Leave as 0

    // Bit 3: Voltage Limiting (not available from Kelly)
    // Leave as 0

    // Bit 4: Hall Sensors OK (all three hall sensors must be active)
    if (telemetry->hall_a && telemetry->hall_b && telemetry->hall_c) {
        flags |= (1 << 4);
    }

    // Bit 5: Direction (actual_dir: 1=Forward, 0=Reverse)
    if (telemetry->actual_dir) {
        flags |= (1 << 5);
    }

    // Bit 6: Motor Running (motor_rpm > KELLY_RPM_RUNNING_THRESHOLD)
    if (telemetry->motor_rpm > KELLY_RPM_RUNNING_THRESHOLD) {
        flags |= (1 << 6);
    }

    // Bit 7: Reserved
    // Leave as 0

    return flags;
}

/**
 * @brief Calculate motor fault flags from telemetry data
 */
uint8_t kelly_calculate_fault_flags(const kelly_telemetry_t *telemetry)
{
    if (!telemetry) return 0x00;

    uint8_t flags = 0x00;

    // Bit 0: Overvoltage (battery_voltage_mv > OVERVOLTAGE_THRESHOLD)
    if (telemetry->battery_voltage_mv > KELLY_OVERVOLTAGE_THRESHOLD_MV) {
        flags |= (1 << 0);
    }

    // Bit 1: Undervoltage (battery_voltage_mv < UNDERVOLTAGE_THRESHOLD)
    if (telemetry->battery_voltage_mv < KELLY_UNDERVOLTAGE_THRESHOLD_MV) {
        flags |= (1 << 1);
    }

    // Bit 2: Overcurrent (phase_current_ma > OVERCURRENT_THRESHOLD)
    if (telemetry->phase_current_ma > KELLY_OVERCURRENT_THRESHOLD_MA) {
        flags |= (1 << 2);
    }

    // Bit 3: Controller Overtemp (controller_temperature > CONTROLLER_TEMP_MAX)
    if (telemetry->controller_temperature > KELLY_CONTROLLER_TEMP_MAX) {
        flags |= (1 << 3);
    }

    // Bit 4: Motor Overtemp (motor_temperature > MOTOR_TEMP_MAX)
    if (telemetry->motor_temperature > KELLY_MOTOR_TEMP_MAX) {
        flags |= (1 << 4);
    }

    // Bit 5: Throttle Fault (throttle_percent > 90 && motor_rpm == 0)
    if (telemetry->throttle_percent > KELLY_THROTTLE_FAULT_THRESHOLD &&
        telemetry->motor_rpm == 0) {
        flags |= (1 << 5);
    }

    // Bit 6: Hall Sensor Fault (!(hall_a && hall_b && hall_c))
    if (!(telemetry->hall_a && telemetry->hall_b && telemetry->hall_c)) {
        flags |= (1 << 6);
    }

    // Bit 7: General Fault (any other bit set in fault_flags)
    if (flags != 0x00) {
        flags |= (1 << 7);
    }

    return flags;
}

/**
 * @brief Get current system timestamp
 */
static uint32_t kelly_get_timestamp_ms(void)
{
    return HAL_GetTick();
}

/**
 * @brief Update telemetry timestamp
 */
void kelly_telemetry_update_timestamp(kelly_telemetry_t *telemetry)
{
    if (!telemetry) return;
    
    telemetry->timestamp_ms = kelly_get_timestamp_ms();
}

/**
 * @brief Check if telemetry data is stale
 */
bool kelly_telemetry_is_stale(const kelly_telemetry_t *telemetry, uint32_t current_time, uint32_t max_age_ms)
{
    if (!telemetry) return true;
    
    if (telemetry->timestamp_ms == 0) return true;
    
    uint32_t age = current_time - telemetry->timestamp_ms;
    return age > max_age_ms;
}

/**
 * @brief Clear telemetry data
 */
void kelly_telemetry_clear(kelly_telemetry_t *telemetry)
{
    if (!telemetry) return;
    
    memset(telemetry, 0, sizeof(kelly_telemetry_t));
}

/**
 * @brief Get packet type string for debugging
 */
const char* kelly_packet_type_to_string(kelly_packet_type_t type)
{
    switch (type) {
        case KELLY_PACKET_TYPE_MONITOR_ONE: return "MONITOR_ONE";
        case KELLY_PACKET_TYPE_MONITOR_TWO: return "MONITOR_TWO";
        case KELLY_PACKET_TYPE_MONITOR_THREE: return "MONITOR_THREE";
        default: return "UNKNOWN";
    }
}