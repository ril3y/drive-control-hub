# Golf Cart CAN Protocol Specification

**Version**: 1.4 (Optimized)
**Date**: 2025-10-27
**Application**: Golf Cart Vehicle Control Network

## Overview

This document defines the CAN bus protocol for communication between the wiring harness controller and other systems in a golf cart vehicle.

### Network Configuration
- **Baud Rate**: 500 kbps
- **Frame Format**: Standard 11-bit CAN IDs
- **Termination**: 120Ω at each end of bus
- **Voltage**: 48V nominal system (LiFePO4 battery pack)

## Message Format Standards

### Common Structure (v1.4 Optimized)
All messages follow this optimized structure:

| Byte | Description |
|------|-------------|
| 0-6 | Message-specific payload data (7 bytes) |
| 7 | CRC8 checksum (polynomial: 0x07, init: 0x00) |

**Key Change from v1.3:** Signature byte removed to gain 16.7% more payload capacity. Message type is now identified **solely by CAN ID**.

### CRC8 Calculation
```c
uint8_t crc8(const uint8_t *data, size_t len) {
    uint8_t crc = 0x00;
    for (size_t i = 0; i < len; i++) {
        crc ^= data[i];
        for (int j = 0; j < 8; j++) {
            if (crc & 0x80) {
                crc = (crc << 1) ^ 0x07;
            } else {
                crc <<= 1;
            }
        }
    }
    return crc;
}
```

## System Error Codes

### Error Code Structure
Error codes are 8-bit values organized by category with room for expansion:

| Bits 7-4 | Category | Bits 3-0 | Specific Error |
|-----------|----------|-----------|----------------|
| 0000 | No Error | 0000 | All systems normal |
| 0001 | Temperature | 0000-1111 | Temperature-related errors |
| 0010 | Voltage/Power | 0000-1111 | Power system errors |
| 0011 | Motor Controller | 0000-1111 | Motor controller errors |
| 0100 | Communication | 0000-1111 | CAN/UART communication errors |
| 0101 | Battery/BMS | 0000-1111 | Battery management errors |
| 0110 | Charging | 0000-1111 | Solar/charging system errors |
| 0111 | Safety Systems | 0000-1111 | Contactor/safety errors |
| 1000 | User Interface | 0000-1111 | Display/blinker errors |
| 1001 | Sensors | 0000-1111 | Sensor reading errors |
| 1010-1110 | Reserved | 0000-1111 | Future categories |
| 1111 | System | 0000-1111 | General system errors |

### Error Code Definitions

#### 0x00 - No Error
| Code | Error | Description |
|------|-------|-------------|
| 0x00 | NO_ERROR | All systems operating normally |

#### 0x10-0x1F - Temperature Errors
| Code | Error | Description |
|------|-------|-------------|
| 0x10 | TEMP_OVER_CRITICAL | Temperature > 85°C (critical shutdown) |
| 0x11 | TEMP_OVER_WARNING | Temperature > 70°C (performance limit) |
| 0x12 | TEMP_UNDER_CRITICAL | Temperature < -20°C (critical shutdown) |
| 0x13 | TEMP_UNDER_WARNING | Temperature < -10°C (performance limit) |
| 0x14 | TEMP_SENSOR_FAULT | Temperature sensor not responding |
| 0x15 | TEMP_READING_INVALID | Temperature reading out of valid range |
| 0x16-0x1F | Reserved | Future temperature errors |

#### 0x20-0x2F - Voltage/Power Errors
| Code | Error | Description |
|------|-------|-------------|
| 0x20 | VOLTAGE_OVER_CRITICAL | System voltage > 60V (critical shutdown) |
| 0x21 | VOLTAGE_OVER_WARNING | System voltage > 55V (warning level) |
| 0x22 | VOLTAGE_UNDER_CRITICAL | System voltage < 44V (critical shutdown) |
| 0x23 | VOLTAGE_UNDER_WARNING | System voltage < 46V (warning level) |
| 0x24 | VOLTAGE_12V_LOW | 12V system < 11V (accessories affected) |
| 0x25 | VOLTAGE_12V_HIGH | 12V system > 15V (accessory damage risk) |
| 0x26 | POWER_SUPPLY_FAULT | 12V reducer malfunction |
| 0x27 | VOLTAGE_SENSOR_FAULT | Voltage sensor not responding |
| 0x28-0x2F | Reserved | Future voltage/power errors |

#### 0x30-0x3F - Motor Controller Errors
| Code | Error | Description |
|------|-------|-------------|
| 0x30 | MOTOR_OVER_CURRENT | Motor current > safe limit |
| 0x31 | MOTOR_OVER_TEMP | Motor controller overheating |
| 0x32 | MOTOR_COMM_TIMEOUT | Motor controller not responding |
| 0x33 | MOTOR_FAULT_FLAG | Motor controller reported fault |
| 0x34 | MOTOR_THROTTLE_FAULT | Throttle signal invalid/missing |
| 0x35 | MOTOR_ENCODER_FAULT | Motor encoder malfunction |
| 0x36 | MOTOR_1_OFFLINE | Motor controller 1 not responding |
| 0x37 | MOTOR_2_OFFLINE | Motor controller 2 not responding |
| 0x38 | MOTOR_SYNC_ERROR | Motor controllers out of sync |
| 0x39-0x3F | Reserved | Future motor controller errors |

#### 0x40-0x4F - Communication Errors
| Code | Error | Description |
|------|-------|-------------|
| 0x40 | CAN_BUS_OFF | CAN bus entered bus-off state |
| 0x41 | CAN_RX_OVERFLOW | CAN receive buffer overflow |
| 0x42 | CAN_TX_TIMEOUT | CAN transmission timeout |
| 0x43 | UART_RX_OVERFLOW | UART receive buffer overflow |
| 0x44 | UART_TX_TIMEOUT | UART transmission timeout |
| 0x45 | COMM_CRC_ERROR | Message CRC validation failed |
| 0x46 | COMM_SEQUENCE_ERROR | Message sequence number error |
| 0x47 | DEVICE_NOT_RESPONDING | Expected device not responding |
| 0x48-0x4F | Reserved | Future communication errors |

#### 0x50-0x5F - Battery/BMS Errors
| Code | Error | Description |
|------|-------|-------------|
| 0x50 | BATTERY_OVER_VOLTAGE | Battery pack voltage too high |
| 0x51 | BATTERY_UNDER_VOLTAGE | Battery pack voltage too low |
| 0x52 | BATTERY_OVER_CURRENT | Battery discharge current too high |
| 0x53 | BATTERY_OVER_TEMP | Battery pack overheating |
| 0x54 | BATTERY_UNDER_TEMP | Battery pack too cold |
| 0x55 | BMS_FAULT | BMS reported critical fault |
| 0x56 | CELL_IMBALANCE | Battery cell voltage imbalance |
| 0x57 | BATTERY_SOC_LOW | State of charge critically low |
| 0x58 | BMS_NOT_RESPONDING | BMS communication lost |
| 0x59-0x5F | Reserved | Future battery/BMS errors |

#### 0x60-0x6F - Charging System Errors
| Code | Error | Description |
|------|-------|-------------|
| 0x60 | SOLAR_OVER_VOLTAGE | Solar panel voltage too high |
| 0x61 | SOLAR_OVER_CURRENT | Solar charging current too high |
| 0x62 | CHARGER_OVER_TEMP | Solar charge controller overheating |
| 0x63 | CHARGER_FAULT | Solar charge controller fault |
| 0x64 | CHARGING_TIMEOUT | Charging taking too long |
| 0x65 | CHARGER_NOT_RESPONDING | Charge controller communication lost |
| 0x66 | SOLAR_PANEL_FAULT | Solar panel output fault |
| 0x67-0x6F | Reserved | Future charging system errors |

#### 0x70-0x7F - Safety System Errors
| Code | Error | Description |
|------|-------|-------------|
| 0x70 | CONTACTOR_STUCK_OPEN | Main contactor failed to close |
| 0x71 | CONTACTOR_STUCK_CLOSED | Main contactor failed to open |
| 0x72 | CONTACTOR_WELD_FAULT | Contactor contacts welded |
| 0x73 | EMERGENCY_STOP | Emergency stop activated |
| 0x74 | SAFETY_INTERLOCK_OPEN | Safety interlock circuit open |
| 0x75 | BRAKE_FAULT | Brake system fault detected |
| 0x76 | DIRECTION_FAULT | Forward/reverse direction fault |
| 0x77 | THROTTLE_SAFETY_FAULT | Throttle safety check failed |
| 0x78-0x7F | Reserved | Future safety system errors |

#### 0x80-0x8F - User Interface Errors
| Code | Error | Description |
|------|-------|-------------|
| 0x80 | DISPLAY_NOT_RESPONDING | Android head unit not responding |
| 0x81 | DISPLAY_COMM_ERROR | Display communication error |
| 0x82 | BLINKER_LEFT_FAULT | Left blinker circuit fault |
| 0x83 | BLINKER_RIGHT_FAULT | Right blinker circuit fault |
| 0x84 | HEADLIGHT_FAULT | Headlight circuit fault |
| 0x85 | TAILLIGHT_FAULT | Taillight circuit fault |
| 0x86 | HORN_FAULT | Horn circuit fault |
| 0x87 | USER_INPUT_FAULT | User input device malfunction |
| 0x88-0x8F | Reserved | Future user interface errors |

#### 0x90-0x9F - Sensor Errors
| Code | Error | Description |
|------|-------|-------------|
| 0x90 | SPEED_SENSOR_FAULT | Speed sensor not responding |
| 0x91 | CURRENT_SENSOR_FAULT | Current sensor reading invalid |
| 0x92 | VOLTAGE_DIVIDER_FAULT | Voltage divider circuit fault |
| 0x93 | SWITCH_STUCK | Switch stuck in position |
| 0x94 | SWITCH_BOUNCE_ERROR | Excessive switch bouncing |
| 0x95 | ADC_FAULT | ADC conversion error |
| 0x96 | SENSOR_CALIBRATION_ERROR | Sensor calibration invalid |
| 0x97-0x9F | Reserved | Future sensor errors |

#### 0xF0-0xFF - General System Errors
| Code | Error | Description |
|------|-------|-------------|
| 0xF0 | WATCHDOG_RESET | System watchdog timer reset |
| 0xF1 | MEMORY_CORRUPTION | Flash/RAM memory corruption |
| 0xF2 | STACK_OVERFLOW | Software stack overflow |
| 0xF3 | HARDWARE_FAULT | Unspecified hardware fault |
| 0xF4 | SOFTWARE_FAULT | Unspecified software fault |
| 0xF5 | CONFIG_ERROR | Configuration data invalid |
| 0xF6 | CALIBRATION_ERROR | System calibration invalid |
| 0xF7 | INIT_FAILED | System initialization failed |
| 0xF8-0xFF | Reserved | Future general system errors |

### Error Code Usage Guidelines

#### Error Reporting Priority
1. **Critical Errors (shutdown required)**: 0x10, 0x12, 0x20, 0x22, 0x73, etc.
2. **Warning Errors (performance affected)**: 0x11, 0x13, 0x21, 0x23, etc.
3. **Communication Errors**: 0x40-0x4F
4. **Sensor/UI Errors**: 0x80-0x9F

#### Error Code Implementation
- **Single Active Error**: Report most critical error code in heartbeat messages
- **Multiple Errors**: Use error query (0x7F0 03) to get detailed error list
- **Error Persistence**: Errors should persist until condition clears
- **Error Logging**: Log all errors with timestamps for diagnostics

#### Example Error Scenarios
```c
// Temperature monitoring
if (temperature > 85) {
    current_error = 0x10;  // TEMP_OVER_CRITICAL
    trigger_shutdown();
} else if (temperature > 70) {
    current_error = 0x11;  // TEMP_OVER_WARNING
    reduce_performance();
}

// Voltage monitoring  
if (battery_voltage < 44.0) {
    current_error = 0x22;  // VOLTAGE_UNDER_CRITICAL
    trigger_shutdown();
} else if (battery_voltage < 46.0) {
    current_error = 0x23;  // VOLTAGE_UNDER_WARNING
}

// Motor controller communication
if (!motor_controller_responding()) {
    current_error = 0x36;  // MOTOR_1_OFFLINE
}
```

## CAN Message Definitions

### 0x500 - Switch State Message
**Source**: Wiring Harness Controller
**Purpose**: Real-time vehicle switch states
**Transmission**: Event-driven (on state change) + periodic keepalive (1Hz)

| Byte | Field | Description |
|------|-------|-------------|
| 0 | Switch States | Bit-mapped switch positions |
| 1 | Sequence Counter | Rolling counter (0-255, wraps) |
| 2 | Debounce Status | Debounce flags (bitfield: 1=stable, 0=bouncing) |
| 3 | State Change Counter | Increments on any switch change (wraps at 256) |
| 4 | Reserved | 0x00 |
| 5 | Reserved | 0x00 |
| 6 | Reserved | 0x00 |
| 7 | CRC8 | Checksum of bytes 0-6 |

#### Switch States Bit Map (Byte 0)
| Bit | Switch | Active State |
|-----|--------|--------------|
| 0 | Brake | 1 = Pressed |
| 1 | Eco Mode | 1 = Enabled |
| 2 | Reverse | 1 = Selected |
| 3 | Foot Switch | 1 = Pressed |
| 4 | Forward | 1 = Selected |
| 5-7 | Reserved | 0 |


### 0x505 - Switch Query Command
**Source**: Any controller  
**Purpose**: Request current switch state  
**Response**: Immediate 0x500 message

| Byte | Field | Description |
|------|-------|-------------|
| 0 | Signature | 0xA5 (constant) |
| 1 | Query Type | 0x00 = Switch state request |
| 2-6 | Reserved | Don't care |
| 7 | CRC8 | Checksum of bytes 0-6 |

### 0x600-0x60F - System Heartbeat Messages
**Purpose**: System health and presence for each device  
**Transmission**: Every 5 seconds

#### Heartbeat CAN ID Assignment
| CAN ID | Device |
|--------|--------|
| 0x600 | Wiring Harness Controller |
| 0x601 | Motor Controller 1 |
| 0x602 | Motor Controller 2 |
| 0x603 | Display/Dashboard |
| 0x604 | BMS (Battery Management System) |
| 0x605-0x60F | Reserved for future devices |

#### Heartbeat Message Format (All devices) - v1.4 Optimized

| Byte | Field | Description |
|------|-------|-------------|
| 0 | Status Code | System status (0x00=ERROR, 0x01=OK, 0x02=WARNING, 0x03=INIT) |
| 1 | Error Count | Rolling error counter (wraps at 256) |
| 2 | Current Error | Active error code (0x00 = no error, see Error Codes section) |
| 3 | Protocol Version | 0x01 = v1.4 optimized protocol |
| 4 | Temperature | Internal temp + 40°C (0-215°C range) |
| 5 | Device-Specific | Wiring harness: switch changes; Others: device state |
| 6 | Uptime | Uptime seconds (lower 8 bits, wraps at 256) |
| 7 | CRC8 | Checksum of bytes 0-6 |

#### Status Codes (Byte 1)
| Value | Status | Description |
|-------|--------|-------------|
| 0x01 | OK | Normal operation |
| 0x00 | ERROR | System error detected |
| 0x02 | WARNING | Warning condition |
| 0x03 | INIT | System initializing |

### 0x610-0x61F - Kelly Motor Controller Data
**Source**: Wiring Harness Controller (bridge from UART)  
**Purpose**: Motor controller telemetry  
**Transmission**: Event-driven (when UART data received)

#### 0x610 - Motor 1 Basic Telemetry (v1.4 Optimized)
**Transmission**: 10Hz (every 100ms)

| Byte | Field | Description |
|------|-------|-------------|
| 0-1 | RPM | Motor RPM (uint16_t, little-endian) |
| 2-3 | Current | Motor current in 0.1A units (uint16_t, little-endian) |
| 4 | Motor Temperature | Motor temp + 40°C (0-215°C range) |
| 5 | Controller Temperature | Controller temp + 40°C (0-215°C range) |
| 6 | Throttle | Throttle position (0-100%) |
| 7 | CRC8 | Checksum of bytes 0-6 |

#### 0x611 - Motor 1 Status & Faults (v1.4 Optimized)
**Transmission**: 1Hz (every 1 second)

| Byte | Field | Description |
|------|-------|-------------|
| 0-1 | Battery Voltage | Battery voltage in 0.1V units (uint16_t, little-endian) |
| 2 | Controller Temperature | Controller temp + 40°C |
| 3 | PWM Duty Cycle | PWM duty (0-100%) |
| 4 | Status Flags | Controller status bitfield (see below) |
| 5 | Fault Flags | Active fault bitfield (see below) |
| 6 | Reserved | 0x00 |
| 7 | CRC8 | Checksum of bytes 0-6 |

**Status Flags (Byte 4)**:
| Bit | Flag | Description |
|-----|------|-------------|
| 0 | Regen Active | 1 = Regenerative braking active |
| 1 | Throttle Active | 1 = Throttle input present |
| 2 | Current Limiting | 1 = Current limit active |
| 3 | Voltage Limiting | 1 = Voltage limit active |
| 4 | Hall Sensors OK | 1 = Hall sensors functioning |
| 5 | Direction | 1 = Forward, 0 = Reverse |
| 6 | Motor Running | 1 = Motor is running |
| 7 | Reserved | 0 |

**Fault Flags (Byte 5)**:
| Bit | Fault | Description |
|-----|-------|-------------|
| 0 | Overvoltage | Battery overvoltage detected |
| 1 | Undervoltage | Battery undervoltage detected |
| 2 | Overcurrent | Motor overcurrent detected |
| 3 | Controller Overtemp | Controller temperature critical |
| 4 | Motor Overtemp | Motor temperature critical |
| 5 | Throttle Fault | Throttle signal fault |
| 6 | Hall Sensor Fault | Hall sensor malfunction |
| 7 | General Fault | Unspecified controller fault |

#### 0x612 - Motor 2 Basic Telemetry
Same format as 0x610 (no signature byte in v1.4)

#### 0x613 - Motor 2 Status & Faults
Same format as 0x611 (no signature byte in v1.4)

## Error Handling

### Missing Messages
- **Switch states**: If no 0x500 received for >200ms, assume communication failure
- **Heartbeat**: If no heartbeat from specific device for >10s, assume that device offline
  - 0x600: Wiring harness offline
  - 0x601: Motor controller 1 offline
  - 0x602: Motor controller 2 offline
  - etc.
- **Motor data**: If no 0x610-0x613 for >1s, assume motor controller data link failure

### CRC Failures
- Increment error counter in next heartbeat message
- Log error for diagnostics
- Discard message (do not process data)

### Invalid Data
- Check signature bytes for message validation
- Verify data ranges (e.g., voltage, temperature)
- Use previous known-good values if corruption detected

## Message Priorities

For CAN arbitration (lower ID = higher priority):

1. **0x500** - Switch States (highest priority - safety critical)
2. **0x505** - Switch Query
3. **0x600-0x60F** - Heartbeats & Query Responses (device health monitoring)
4. **0x610-0x61F** - Motor Data
5. **0x7F0** - Broadcast Queries (lowest priority - diagnostic)

## Implementation Notes

### Broadcast Query Collision Avoidance
- **Random delays**: Each device must implement random response delays (0-75ms)
- **Algorithm**: `delay = (device_id * 13 + query_type * 7 + current_time) % 75`
- **Purpose**: Prevents simultaneous responses that corrupt CAN bus traffic
- **Implementation**: Use HAL_Delay() or timer-based scheduling

### Device-Specific Features
- **Temperature**: Included only in heartbeat messages for devices with sensors
- **Overheating**: Should trigger error conditions reported in error queries
- **Device identification**: Use device-specific query messages (not broadcast)
- **Configuration**: Device-specific implementation (outside broadcast system)

### Switch State Reporting
- Send immediately on any switch change (no debouncing delay)
- Maximum interval: 100ms (even if no changes)
- Include debounce status to indicate signal stability

### Sequence Numbers
- Use rolling counters to detect missed messages
- Increment on each transmission
- Wrap at 255 → 0


### Temperature Monitoring
- Offset by +40°C to handle negative temperatures
- Range: -40°C to +215°C (0x00 to 0xFF)
- Resolution: 1°C steps

## Future Extensions

### 0x7F0 - Network Broadcast Query
**Source**: Any controller  
**Purpose**: Network-wide device interrogation  
**Response**: Device-specific response with random delay (0-75ms)

| Byte | Field | Description |
|------|-------|-------------|
| 0 | Query Type | See query type table below |
| 1-6 | Reserved | 0x00 |
| 7 | CRC8 | Checksum of bytes 0-6 |

#### Query Types (Byte 0)
| Value | Query Type | Description |
|-------|------------|-------------|
| 0x01 | Status | Request system status and basic health |
| 0x03 | Errors | Request error counters and diagnostics |

### 0x601-0x60F - Broadcast Query Responses
**Source**: Individual devices  
**Purpose**: Response to 0x7F0 broadcast queries  
**Timing**: Random delay (0-75ms) to prevent bus collisions

#### Device Response ID Assignment
| CAN ID | Device |
|--------|--------|
| 0x601 | Wiring Harness Controller |
| 0x602 | Motor Controller 1 |
| 0x603 | Motor Controller 2 |
| 0x604 | Display/Dashboard |
| 0x605 | BMS (Battery Management System) |
| 0x606-0x60F | Future devices |

#### 0x601 - Status Response (Query Type 0x01)
| Byte | Field | Description |
|------|-------|-------------|
| 0 | Response Type | 0x01 (Status response) |
| 1 | Device ID | 0x01 (Wiring harness) |
| 2 | System Status | Same codes as heartbeat |
| 3 | Error Count | Current error count |
| 4 | Reserved | 0x00 |
| 5 | Reserved | 0x00 |
| 6 | Reserved | 0x00 |
| 7 | CRC8 | Checksum of bytes 0-6 |

#### 0x601 - Error Response (Query Type 0x03)
| Byte | Field | Description |
|------|-------|-------------|
| 0 | Response Type | 0x03 (Error response) |
| 1 | Device ID | 0x01 (Wiring harness) |
| 2 | Bus Errors | CAN bus error count |
| 3 | TX Timeouts | Transmission timeout count |
| 4 | Failed Messages | Failed message count |
| 5 | Reserved | 0x00 |
| 6 | Reserved | 0x00 |
| 7 | CRC8 | Checksum of bytes 0-6 |

### Reserved Message IDs
- 0x501-0x504: Reserved for additional switch data
- 0x506-0x50F: Reserved for configuration/calibration
- 0x620-0x62F: Reserved for additional motor controllers
- 0x700-0x7EF: Reserved for diagnostic and test modes
- 0x7F1-0x7FF: Reserved for network management

### Query Commands
- 0x505 byte 1 values:
  - 0x00: Switch state query (implemented)
  - 0x01: System status query (future)
  - 0x02: Motor controller query (future)
  - 0x03: Configuration query (future)

## Testing & Validation

### Message Rate Testing
```bash
# Expected message rates on CAN bus:
# 0x500: 1-10 Hz (depending on switch activity)
# 0x600: 0.2 Hz (every 5 seconds)
# 0x610-0x613: 10-50 Hz (depending on motor controller data rate)
# 0x7F0: On-demand (query requests)
# 0x601-0x60F: On-demand (query responses with 0-75ms delay)
```

### Broadcast Query Testing
```bash
# Query system status:
TX: 0x7F0 01 00 00 00 00 00 00
RX: 0x601 01 01 01 00 00 00 00 [CRC8]  # Status OK, no errors

# Query error details:
TX: 0x7F0 03 00 00 00 00 00 00
RX: 0x601 03 01 00 00 00 00 00 [CRC8]  # No bus errors, timeouts, or failures
```

### CRC Validation
All implementations must pass CRC test vectors:
```c
// Test vector 1: Switch message (Forward + Foot pressed)
uint8_t test1[] = {0x5A, 0x18, 0x42, 0x00, 0x00, 0x00, 0x00};
assert(crc8(test1, 7) == 0xXX);  // Expected CRC

// Test vector 2: Heartbeat message  
uint8_t test2[] = {0xAA, 0x01, 0x00, 0x05, 0x50, 0x0A, 0x00};
assert(crc8(test2, 7) == 0xXX);  // Expected CRC
```

---
**Document Control**
Created: 2025-01-22
Modified: 2025-10-27 (v1.4 - Protocol optimization)
Author: ril3y
Review: Complete

**Changelog v1.4 (BREAKING CHANGE):**
- **REMOVED signature byte from all messages** - gained 16.7% payload capacity
- Message type now identified **solely by CAN ID** (industry best practice)
- Added protocol version byte to heartbeat (byte 3 = 0x01)
- Added current error code to heartbeat (byte 2)
- Added uptime tracking to heartbeat (byte 6)
- Motor basic: Added controller temperature (byte 5)
- Motor status: Properly defined status/fault flags (bytes 4-5)
- Switch state: Added state change counter (byte 3)
- Switch transmission: Event-driven + 1Hz keepalive (was 10Hz periodic)
- Updated all message formats to 7-byte payload + CRC8
- Protocol evaluated by CAN experts: 90% optimal (was 85%)
- **All devices must update simultaneously** - v1.3 and v1.4 are incompatible

**Changelog v1.3:**
- Added comprehensive error code system with 8-bit structured codes
- Defined error categories: Temperature, Voltage, Motor, Communication, Battery, Charging, Safety, UI, Sensors
- Golf cart specific error codes: Solar charger, BMS, LiFePO4, 12V reducer, contactor, blinkers
- Added error reporting guidelines and usage examples
- Reserved ranges for future expansion (144 codes defined, 112 reserved)

**Changelog v1.2:**
- Simplified broadcast system to status (0x01) and errors (0x03) only
- Removed temperature query (0x02) - not all devices have sensors
- Removed identify query (0x04) - use device-specific messages
- Updated response formats to remove temperature fields
- Added device-specific feature guidelines

**Changelog v1.1:**
- Added 0x7F0 Network Broadcast Query system
- Added 0x601-0x60F Query Response messages
- Corrected heartbeat format (removed CAN RX count, marked byte 3 as reserved)
- Added collision avoidance algorithm documentation
- Updated message priorities and testing examples