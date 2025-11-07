# Golf Cart CAN Protocol Specification

**Version**: 1.6 (Battery Monitor / Coulomb Counter)
**Date**: 2025-10-29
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

## Message Summary Table

| CAN ID Range | Purpose | Message Count | Rate Range | Priority |
|--------------|---------|---------------|------------|----------|
| 0x500-0x50F | Switch States | 1 | Event + 1Hz | Critical |
| 0x600-0x60F | System Heartbeats | 8 (0x600-0x607) | 1Hz | High |
| 0x610-0x61F | Motor Controllers | 4 (0x610-0x613) | 1-10Hz | High |
| 0x620-0x62F | BMS Data | 10 (0x620-0x629) | 0.5-10Hz | High |
| 0x630-0x63F | Solar Charger | 8 (0x630-0x637) | 0.1-10Hz | Medium |
| 0x640-0x64F | GPS/Time Sync | 10 (0x640-0x649) | 0.1-1Hz | High |
| 0x650-0x65F | Battery Monitor | 6 (0x650-0x655) | 0.1-10Hz | Critical |

**Total System CAN Load**: ~12,607 bps = 2.52% of 500kbps bus capacity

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
| 0x60 | SOLAR_OVER_VOLTAGE | Solar panel or battery voltage too high |
| 0x61 | SOLAR_OVER_CURRENT | Solar charging or load current too high |
| 0x62 | CHARGER_OVER_TEMP | Solar charge controller overheating |
| 0x63 | CHARGER_FAULT | Solar charge controller hardware fault |
| 0x64 | CHARGING_TIMEOUT | Charging taking too long (>24hr bulk phase) |
| 0x65 | CHARGER_NOT_RESPONDING | Charge controller communication lost |
| 0x66 | SOLAR_PANEL_FAULT | Solar panel output fault or damage |
| 0x67 | LOAD_SHORT_CIRCUIT | Load output short circuit detected |
| 0x68 | CHARGE_MOS_FAULT | Charging MOSFET failure |
| 0x69 | LOAD_MOS_FAULT | Load MOSFET failure |
| 0x6A | PV_INPUT_SHORT | Solar panel input short circuit |
| 0x6B | BATTERY_TYPE_MISMATCH | Battery settings don't match actual battery |
| 0x6C | CHARGE_REVERSE_CURRENT | Reverse current protection triggered |
| 0x6D-0x6F | Reserved | Future charging system errors |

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
| 0x97 | GEAR_SELECTOR_FAULT | Gear selector position cannot be determined |
| 0x98 | GEAR_SELECTOR_INVALID | Gear selector reading out of valid range |
| 0x99 | GEAR_BETWEEN_POSITIONS | Gear selector between detents (transition state) |
| 0x9A-0x9F | Reserved | Future sensor errors |

#### 0xA0-0xAF - Time Synchronization & GPS Errors
| Code | Error | Description |
|------|-------|-------------|
| 0xA0 | TIME_NEVER_SET | System time has never been initialized |
| 0xA1 | GPS_NO_FIX | GPS module present but no valid fix |
| 0xA2 | GPS_NOT_RESPONDING | GPS module communication lost |
| 0xA3 | RTC_DRIFT_WARNING | RTC drift exceeded acceptable threshold (>±10 PPM) |
| 0xA4 | RTC_BATTERY_LOW | RTC backup battery low voltage |
| 0xA5 | RTC_OSCILLATOR_FAULT | RTC crystal oscillator failure |
| 0xA6 | TIME_SYNC_FAILED | Failed to synchronize time from GPS |
| 0xA7 | TIME_JUMP_DETECTED | Unexpected large time jump detected (>10s) |
| 0xA8 | GPS_ANTENNA_FAULT | GPS antenna disconnected or shorted |
| 0xA9 | GPS_POOR_SIGNAL | GPS signal quality degraded (high DOP) |
| 0xAA | GPS_DATA_CORRUPT | GPS NMEA data CRC/format error |
| 0xAB | LOCATION_INVALID | GPS coordinates out of valid range |
| 0xAC-0xAF | Reserved | Future time/GPS errors |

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
| 4 | Gear Position | PRND selector position (0x00-0x04, see table below) |
| 5 | Reserved | 0x00 |
| 6 | Reserved | 0x00 |
| 7 | CRC8 | Checksum of bytes 0-6 |

#### Switch States Bit Map (Byte 0)
| Bit | Switch | Active State |
|-----|--------|--------------|
| 0 | Brake | 1 = Pressed |
| 1 | Eco Mode | 1 = Enabled |
| 2 | Reverse (Legacy) | 1 = Selected (deprecated, use Byte 4 gear position) |
| 3 | Foot Switch | 1 = Pressed |
| 4 | Forward (Legacy) | 1 = Selected (deprecated, use Byte 4 gear position) |
| 5-7 | Reserved | 0 |

#### Gear Position Encoding (Byte 4)
| Value | Position | Description |
|-------|----------|-------------|
| 0x00 | Unknown/Fault | Selector position cannot be determined or sensor fault |
| 0x01 | Park (P) | Parking lock engaged, no movement allowed |
| 0x02 | Reverse (R) | Reverse direction selected |
| 0x03 | Neutral (N) | No drive engagement, vehicle can roll |
| 0x04 | Drive (D) | Forward drive mode |
| 0x05-0xFF | Reserved | Future expansion (Sport, Low, etc.) |

**Notes**:
- **Gear Position (Byte 4)** is the authoritative source for transmission state
- **Forward/Reverse switch bits (Byte 0, bits 2 and 4)** are maintained for backwards compatibility with older systems but should be considered deprecated
- Motor controllers should primarily use Gear Position field for direction control
- Park position may trigger parking brake engagement logic in vehicle controller
- Neutral allows vehicle to roll - critical for towing or emergency situations

---

## System Heartbeat Messages (0x600-0x60F)

**Purpose**: System health and presence for each device
**Transmission**: 1Hz (every 1 second)

### Heartbeat CAN ID Assignment
| CAN ID | Device |
|--------|--------|
| 0x600 | Wiring Harness Controller |
| 0x601 | Motor Controller 1 |
| 0x602 | Motor Controller 2 |
| 0x603 | Display/Dashboard |
| 0x604 | BMS (Battery Management System) |
| 0x605 | Solar Charge Controller |
| 0x606 | GPS Module |
| 0x607 | Battery Monitor (Coulomb Counter) |
| 0x608-0x60F | Reserved for future devices |

### Heartbeat Message Format (All devices) - v1.4 Optimized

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

#### Status Codes (Byte 0)
| Value | Status | Description |
|-------|--------|-------------|
| 0x01 | OK | Normal operation |
| 0x00 | ERROR | System error detected |
| 0x02 | WARNING | Warning condition |
| 0x03 | INIT | System initializing |

#### Device-Specific Fields (Byte 5)

**Battery Monitor (0x607)**:
| Bit | Field | Description |
|-----|-------|-------------|
| 0 | Shunt Calibrated | 1=Calibrated, 0=Needs calibration |
| 1 | SOC Valid | 1=SOC trustworthy, 0=Needs resync |
| 2 | FRAM Operational | 1=FRAM working, 0=Fault |
| 3 | RTC Synced | 1=Time valid, 0=Time unknown |
| 4-7 | Reserved | 0 |

---

## Motor Controller Messages (0x610-0x61F)

**Source**: Wiring Harness Controller (bridge from UART)
**Purpose**: Motor controller telemetry
**Transmission**: Event-driven (when UART data received)

### 0x610 - Motor 1 Basic Telemetry
**Transmission**: 10Hz (every 100ms)

| Byte | Field | Description |
|------|-------|-------------|
| 0-1 | RPM | Motor RPM (uint16_t, little-endian) |
| 2-3 | Current | Motor current in 0.1A units (uint16_t, little-endian) |
| 4 | Motor Temperature | Motor temp + 40°C (0-215°C range) |
| 5 | Controller Temperature | Controller temp + 40°C (0-215°C range) |
| 6 | Throttle | Throttle position (0-100%) |
| 7 | CRC8 | Checksum of bytes 0-6 |

### 0x611 - Motor 1 Status & Faults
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

### 0x612 - Motor 2 Basic Telemetry
Same format as 0x610

### 0x613 - Motor 2 Status & Faults
Same format as 0x611

---

## BMS Messages (0x620-0x62F)

**Source**: Wiring Harness Controller (bridge from BMS UART)
**Purpose**: Battery Management System telemetry and alarms
**Transmission**: Various rates based on criticality

### 0x620 - BMS Pack Status (CRITICAL)
**Transmission**: 10Hz (every 100ms)
**Priority**: HIGHEST - Real-time pack monitoring

| Byte | Field | Description |
|------|-------|-------------|
| 0-1 | Pack Voltage | Pack voltage in 0.1V units (uint16_t, little-endian) |
| 2-3 | Pack Current | Pack current in 0.1A units (int16_t, signed, little-endian) |
| 4 | State of Charge | SOC 0-100% |
| 5 | Reserved | 0x00 |
| 6 | Reserved | 0x00 |
| 7 | CRC8 | Checksum of bytes 0-6 |

**Notes**:
- Pack current is signed: positive = charging, negative = discharging
- Example: 528 (0x0210) = 52.8V
- Example: -150 (0xFF6A) = -15.0A (discharging)

### 0x621 - BMS Cell Summary
**Transmission**: 1Hz (every 1 second)

| Byte | Field | Description |
|------|-------|-------------|
| 0-1 | Max Cell Voltage | Maximum cell voltage in mV (uint16_t, little-endian) |
| 2-3 | Min Cell Voltage | Minimum cell voltage in mV (uint16_t, little-endian) |
| 4-5 | Cell Voltage Difference | Difference between max and min cell (uint16_t, little-endian) |
| 6 | Reserved | 0x00 |
| 7 | CRC8 | Checksum of bytes 0-6 |

**Notes**:
- Voltage in millivolts for high resolution
- Example: 3650 (0x0E42) = 3.650V
- Cell difference critical for detecting imbalance

### 0x622 - BMS Temperature Status
**Transmission**: 1Hz (every 1 second)

| Byte | Field | Description |
|------|-------|-------------|
| 0 | Max Temperature | Maximum temp sensor reading (int8_t, °C) |
| 1 | Min Temperature | Minimum temp sensor reading (int8_t, °C) |
| 2 | Average Temperature | Average of all temp sensors (int8_t, °C) |
| 3 | Number of Sensors | Total temperature sensor count (1-16) |
| 4 | Reserved | 0x00 |
| 5 | Reserved | 0x00 |
| 6 | Reserved | 0x00 |
| 7 | CRC8 | Checksum of bytes 0-6 |

**Notes**:
- Temperatures are signed int8_t, no offset applied
- Range: -128°C to +127°C
- 0x7F (127) indicates invalid/unavailable sensor

### 0x623 - BMS Power Status
**Transmission**: 1Hz (every 1 second)

| Byte | Field | Description |
|------|-------|-------------|
| 0 | Status Flags | System status bitfield (see below) |
| 1-2 | Residual Capacity | Remaining capacity in 0.1Ah units (uint16_t, little-endian) |
| 3 | Number of Cells | Total cell count (1-48) |
| 4 | Cells Balancing Count | Number of cells currently balancing (0-48) |
| 5 | Charge/Discharge Cycles | Lifetime cycles (lower 8 bits) |
| 6 | Reserved | 0x00 |
| 7 | CRC8 | Checksum of bytes 0-6 |

**Status Flags Bitfield (Byte 0)**:
| Bit | Flag | Description |
|-----|------|-------------|
| 0 | Charge MOSFET Enabled | 1 = Charge FET closed |
| 1 | Discharge MOSFET Enabled | 1 = Discharge FET closed |
| 2 | Charger Connected | 1 = Charger detected |
| 3 | Load Connected | 1 = Load detected |
| 4 | Cell Balance Active | 1 = Balancing in progress |
| 5-6 | Charge/Discharge Status | 00=Idle, 01=Charging, 10=Discharging, 11=Reserved |
| 7 | Reserved | 0 |

### 0x624 - BMS Critical Alarms
**Transmission**: Event-driven (on change) + 1Hz periodic

| Byte | Field | Description |
|------|-------|-------------|
| 0 | Voltage Alarms | Critical voltage faults (see bitfield) |
| 1 | Current/Power Alarms | Critical current/SOC faults (see bitfield) |
| 2 | Temperature Alarms | Critical temperature faults (see bitfield) |
| 3 | System Alarms | Cell/sensor difference alarms (see bitfield) |
| 4 | MOSFET Failures | MOSFET fault flags (see bitfield) |
| 5 | Alarm Change Counter | Increments when any alarm changes |
| 6 | Reserved | 0x00 |
| 7 | CRC8 | Checksum of bytes 0-6 |

**Voltage Alarms Bitfield (Byte 0)**:
| Bit | Alarm | Mapped Error Code |
|-----|-------|-------------------|
| 0 | Level 1 Cell Voltage High | 0x50 (BATTERY_OVER_VOLTAGE) |
| 1 | Level 2 Cell Voltage High | 0x50 (BATTERY_OVER_VOLTAGE) |
| 2 | Level 1 Cell Voltage Low | 0x51 (BATTERY_UNDER_VOLTAGE) |
| 3 | Level 2 Cell Voltage Low | 0x51 (BATTERY_UNDER_VOLTAGE) |
| 4 | Level 1 Pack Voltage High | 0x50 (BATTERY_OVER_VOLTAGE) |
| 5 | Level 2 Pack Voltage High | 0x50 (BATTERY_OVER_VOLTAGE) |
| 6 | Level 1 Pack Voltage Low | 0x51 (BATTERY_UNDER_VOLTAGE) |
| 7 | Level 2 Pack Voltage Low | 0x51 (BATTERY_UNDER_VOLTAGE) |

**Current/Power Alarms Bitfield (Byte 1)**:
| Bit | Alarm | Mapped Error Code |
|-----|-------|-------------------|
| 0 | Level 1 Charge Current High | 0x52 (BATTERY_OVER_CURRENT) |
| 1 | Level 2 Charge Current High | 0x52 (BATTERY_OVER_CURRENT) |
| 2 | Level 1 Discharge Current High | 0x52 (BATTERY_OVER_CURRENT) |
| 3 | Level 2 Discharge Current High | 0x52 (BATTERY_OVER_CURRENT) |
| 4 | Level 1 SOC High | - |
| 5 | Level 2 SOC High | - |
| 6 | Level 1 SOC Low | 0x57 (BATTERY_SOC_LOW) |
| 7 | Level 2 SOC Low | 0x57 (BATTERY_SOC_LOW) |

**Temperature Alarms Bitfield (Byte 2)**:
| Bit | Alarm | Mapped Error Code |
|-----|-------|-------------------|
| 0 | Level 1 Charge Temp High | 0x53 (BATTERY_OVER_TEMP) |
| 1 | Level 2 Charge Temp High | 0x53 (BATTERY_OVER_TEMP) |
| 2 | Level 1 Charge Temp Low | 0x54 (BATTERY_UNDER_TEMP) |
| 3 | Level 2 Charge Temp Low | 0x54 (BATTERY_UNDER_TEMP) |
| 4 | Level 1 Discharge Temp High | 0x53 (BATTERY_OVER_TEMP) |
| 5 | Level 2 Discharge Temp High | 0x53 (BATTERY_OVER_TEMP) |
| 6 | Level 1 Discharge Temp Low | 0x54 (BATTERY_UNDER_TEMP) |
| 7 | Level 2 Discharge Temp Low | 0x54 (BATTERY_UNDER_TEMP) |

**System Alarms Bitfield (Byte 3)**:
| Bit | Alarm | Mapped Error Code |
|-----|-------|-------------------|
| 0 | Level 1 Cell Voltage Diff High | 0x56 (CELL_IMBALANCE) |
| 1 | Level 2 Cell Voltage Diff High | 0x56 (CELL_IMBALANCE) |
| 2 | Level 1 Temp Sensor Diff High | 0x53 (BATTERY_OVER_TEMP) |
| 3 | Level 2 Temp Sensor Diff High | 0x53 (BATTERY_OVER_TEMP) |
| 4-7 | Reserved | - |

**MOSFET Failures Bitfield (Byte 4)**:
| Bit | Alarm | Mapped Error Code |
|-----|-------|-------------------|
| 0 | Charge FET Temp High | 0x55 (BMS_FAULT) |
| 1 | Discharge FET Temp High | 0x55 (BMS_FAULT) |
| 2 | Charge FET Adhesion (stuck closed) | 0x71 (CONTACTOR_STUCK_CLOSED) |
| 3 | Discharge FET Adhesion | 0x71 (CONTACTOR_STUCK_CLOSED) |
| 4 | Charge FET Breaker (failed open) | 0x70 (CONTACTOR_STUCK_OPEN) |
| 5 | Discharge FET Breaker | 0x70 (CONTACTOR_STUCK_OPEN) |
| 6-7 | Reserved | - |

### 0x625 - BMS General Alarms
**Transmission**: 1Hz (every 1 second)

| Byte | Field | Description |
|------|-------|-------------|
| 0 | Temp Sensor Failures | Temperature sensor faults (see bitfield) |
| 1 | Module Failures | BMS hardware module faults (see bitfield) |
| 2 | Communication Failures | BMS communication errors (see bitfield) |
| 3 | Protection Failures | Protection circuit faults (see bitfield) |
| 4 | Reserved | 0x00 |
| 5 | Reserved | 0x00 |
| 6 | Reserved | 0x00 |
| 7 | CRC8 | Checksum of bytes 0-6 |

**Temp Sensor Failures Bitfield (Byte 0)**:
| Bit | Alarm | Mapped Error Code |
|-----|-------|-------------------|
| 0 | Charge FET Temp Sensor Failure | 0x14 (TEMP_SENSOR_FAULT) |
| 1 | Discharge FET Temp Sensor Failure | 0x14 (TEMP_SENSOR_FAULT) |
| 2 | General Temp Sensor Failure | 0x14 (TEMP_SENSOR_FAULT) |
| 3-7 | Reserved | - |

**Module Failures Bitfield (Byte 1)**:
| Bit | Alarm | Mapped Error Code |
|-----|-------|-------------------|
| 0 | AFE Acquisition Failure | 0x55 (BMS_FAULT) |
| 1 | Voltage Sensor Failure | 0x27 (VOLTAGE_SENSOR_FAULT) |
| 2 | EEPROM Failure | 0xF1 (MEMORY_CORRUPTION) |
| 3 | RTC Failure | 0xF3 (HARDWARE_FAULT) |
| 4 | Precharge Failure | 0x70 (CONTACTOR_STUCK_OPEN) |
| 5 | Current Sensor Failure | 0x91 (CURRENT_SENSOR_FAULT) |
| 6 | Main Voltage Sensor Failure | 0x27 (VOLTAGE_SENSOR_FAULT) |
| 7 | Reserved | - |

**Communication Failures Bitfield (Byte 2)**:
| Bit | Alarm | Mapped Error Code |
|-----|-------|-------------------|
| 0 | Vehicle Comm Failure | 0x47 (DEVICE_NOT_RESPONDING) |
| 1 | Intranet Comm Failure | 0x47 (DEVICE_NOT_RESPONDING) |
| 2-7 | Reserved | - |

**Protection Failures Bitfield (Byte 3)**:
| Bit | Alarm | Mapped Error Code |
|-----|-------|-------------------|
| 0 | Short Circuit Protection Failure | 0x55 (BMS_FAULT) |
| 1 | Low Voltage No Charging | 0x51 (BATTERY_UNDER_VOLTAGE) |
| 2-7 | Reserved | - |

### 0x626-0x629 - BMS Cell Voltage Banks
**Transmission**: 0.5Hz rotating (each bank transmitted every 2 seconds)
**Purpose**: Individual cell voltage monitoring

**Note**: With 48 cells max and only 4 CAN IDs, we transmit 2 cells per message.
Full cell array requires 24 messages (6 cycles through all 4 banks).

| Byte | Field | Description |
|------|-------|-------------|
| 0 | Bank Index | Bank identifier (0-3 for 0x626-0x629) |
| 1-2 | Cell 1 Voltage | First cell voltage in mV (uint16_t, little-endian) |
| 3-4 | Cell 2 Voltage | Second cell voltage in mV (uint16_t, little-endian) |
| 5 | Reserved | 0x00 |
| 6 | Reserved | 0x00 |
| 7 | CRC8 | Checksum of bytes 0-6 |

**Bank Mapping**:
- 0x626 (Bank 0): Cells 0-1
- 0x627 (Bank 1): Cells 2-3
- 0x628 (Bank 2): Cells 4-5
- 0x629 (Bank 3): Cells 6-7
- Repeat for cells 8-15, 16-23, etc.

**Notes**:
- Bank index byte 0 indicates which pair of cells from the bank
- Transmit in rotating fashion to cover all cells
- If cell doesn't exist, voltage = 0x0000

---

## Solar Charge Controller Messages (0x630-0x63F)

**Source**: Wiring Harness Controller (bridge from Solar Modbus RTU)
**Purpose**: Solar charging system monitoring and alarms
**Transmission**: Various rates based on criticality

### 0x630 - Solar Power Status (CRITICAL)
**Transmission**: 10Hz (every 100ms)
**Priority**: HIGHEST - Real-time charging monitoring

| Byte | Field | Description |
|------|-------|-------------|
| 0-1 | Battery Voltage | Battery voltage in 0.1V units (uint16_t, little-endian) |
| 2-3 | Charging Current | Charging current in 0.1A units (uint16_t, little-endian) |
| 4 | Solar Panel Voltage | Solar voltage in 0.5V units (0-127.5V range) |
| 5 | Charging Power | Charging power in 10W units (0-2550W range) |
| 6 | Reserved | 0x00 |
| 7 | CRC8 | Checksum of bytes 0-6 |

**Notes**:
- Battery voltage: Example 528 (0x0210) = 52.8V
- Charging current: Example 85 (0x0055) = 8.5A
- Solar voltage: Reduced precision to fit in 1 byte (0.5V resolution)
- Charging power: Example 45 = 450W

**Modbus Register Mapping**:
- Bytes 0-1: Register 0x0101 (Battery Voltage, 0.1V)
- Bytes 2-3: Register 0x0102 (Charging Current, 0.01A) - rescaled to 0.1A
- Byte 4: Register 0x0107 (Solar Panel Voltage, 0.1V) - rescaled to 0.5V
- Byte 5: Register 0x0109 (Charging Power, W) - rescaled to 10W units

### 0x631 - Solar Charging Status
**Transmission**: 5Hz (every 200ms)

| Byte | Field | Description |
|------|-------|-------------|
| 0 | Battery SOC | State of charge 0-100% |
| 1 | Status Flags | Charging status bitfield (see below) |
| 2 | Charging Mode | 0x00=Off, 0x01=Bulk, 0x02=Absorption, 0x03=Float, 0x04=Equalization |
| 3 | Load Status | 0x00=Off, 0x01=On, 0x02=Fault |
| 4 | Street Light Status | 0x00=Off, 0x01=On, 0x02=Auto |
| 5 | Brightness Level | LED brightness 0-100% (if applicable) |
| 6 | Reserved | 0x00 |
| 7 | CRC8 | Checksum of bytes 0-6 |

**Status Flags Bitfield (Byte 1)**:
| Bit | Meaning | Description |
|-----|---------|-------------|
| 0 | Charging Active | 1=Charging, 0=Not charging |
| 1 | Load Connected | 1=Load on, 0=Load off |
| 2 | Night Mode | 1=Night detected, 0=Day |
| 3 | Battery Full | 1=Battery 100%, 0=Not full |
| 4 | Over Temp Protection | 1=Temp limiting active |
| 5 | Manual Control Mode | 1=Manual, 0=Auto |
| 6-7 | Reserved | 0 |

**Charging Mode Details**:
- 0x00: Off - No charging, standby
- 0x01: Bulk - Constant current charging
- 0x02: Absorption - Constant voltage, tapering current
- 0x03: Float - Maintenance charging
- 0x04: Equalization - High voltage cell balancing (if supported)

**Modbus Register Mapping**:
- Byte 0: Register 0x0100 (Battery SOC %)
- Bytes 1-5: Derived from register 0x0120 (complex status bitfield)

### 0x632 - Solar Temperature Status
**Transmission**: 1Hz (every 1 second)

| Byte | Field | Description |
|------|-------|-------------|
| 0 | Controller Temperature | Signed temperature in °C (int8_t, -128 to +127) |
| 1 | Battery Temperature | Signed temperature in °C (0x7F=invalid) |
| 2 | Max Temperature Today | Maximum recorded temp today (int8_t, °C) |
| 3 | Thermal Derating | 0-100%, 0=no derating, 100=full derating |
| 4 | Reserved | 0x00 |
| 5 | Reserved | 0x00 |
| 6 | Reserved | 0x00 |
| 7 | CRC8 | Checksum of bytes 0-6 |

**Notes**:
- Temperatures are signed int8_t, no offset applied
- 0x7F (127) indicates invalid/unavailable sensor
- Thermal derating: 0% = full power, 100% = severe limiting

**Modbus Register Mapping**:
- Byte 0: Register 0x0103 (Controller/Battery Temperature, signed °C)
- Bytes 2-3: Derived from historical tracking

### 0x633 - Solar Load Status
**Transmission**: 1Hz (every 1 second)

| Byte | Field | Description |
|------|-------|-------------|
| 0-1 | Load Voltage | Load terminal voltage in 0.1V units (uint16_t, little-endian) |
| 2 | Load Current | Load current in 0.1A units (0-25.5A) |
| 3-4 | Load Power | Load power in watts (uint16_t, little-endian, 0-65535W) |
| 5 | Load Control | 0x00=Off, 0x01=On, 0x02=Auto, 0xFF=Manual |
| 6 | Reserved | 0x00 |
| 7 | CRC8 | Checksum of bytes 0-6 |

**Load Control Modes**:
- 0x00: Load manually disabled
- 0x01: Load manually enabled
- 0x02: Automatic control (timer, light sensor, SOC-based)
- 0xFF: Manual override active

**Modbus Register Mapping**:
- Bytes 0-1: Register 0x0104 (Load Voltage, 0.1V)
- Byte 2: Register 0x0105 (Load Current, 0.01A) - rescaled to 0.1A, clamped to 0-255
- Bytes 3-4: Register 0x0106 (Load Power, W)
- Byte 5: Register 0x010A (Load ON/OFF command state)

### 0x634 - Solar Critical Alarms
**Transmission**: Event-driven (on change) + 1Hz periodic

| Byte | Field | Description |
|------|-------|-------------|
| 0 | Voltage Alarms | Critical voltage faults (see bitfield) |
| 1 | Current Alarms | Critical current faults (see bitfield) |
| 2 | Temperature Alarms | Critical temperature faults (see bitfield) |
| 3 | Controller Alarms | Controller hardware faults (see bitfield) |
| 4 | Battery Alarms | Battery condition alarms (see bitfield) |
| 5 | Alarm Change Counter | Increments when any alarm changes |
| 6 | Reserved | 0x00 |
| 7 | CRC8 | Checksum of bytes 0-6 |

**Voltage Alarms Bitfield (Byte 0)**:
| Bit | Alarm | Mapped Error Code |
|-----|-------|-------------------|
| 0 | Battery Over Voltage | 0x60 (SOLAR_OVER_VOLTAGE) |
| 1 | Battery Under Voltage | 0x51 (BATTERY_UNDER_VOLTAGE) |
| 2 | Solar Panel Over Voltage | 0x60 (SOLAR_OVER_VOLTAGE) |
| 3 | Load Over Voltage | 0x60 (SOLAR_OVER_VOLTAGE) |
| 4 | Battery Voltage Abnormal | 0x51 (BATTERY_UNDER_VOLTAGE) |
| 5-7 | Reserved | - |

**Current Alarms Bitfield (Byte 1)**:
| Bit | Alarm | Mapped Error Code |
|-----|-------|-------------------|
| 0 | Charging Over Current | 0x61 (SOLAR_OVER_CURRENT) |
| 1 | Load Over Current | 0x61 (SOLAR_OVER_CURRENT) |
| 2 | Load Short Circuit | 0x67 (LOAD_SHORT_CIRCUIT) |
| 3 | Reverse Current | 0x6C (CHARGE_REVERSE_CURRENT) |
| 4 | Anti-Reverse Protection | 0x63 (CHARGER_FAULT) |
| 5-7 | Reserved | - |

**Temperature Alarms Bitfield (Byte 2)**:
| Bit | Alarm | Mapped Error Code |
|-----|-------|-------------------|
| 0 | Controller Over Temperature | 0x62 (CHARGER_OVER_TEMP) |
| 1 | Battery Over Temperature | 0x53 (BATTERY_OVER_TEMP) |
| 2 | Battery Under Temperature | 0x54 (BATTERY_UNDER_TEMP) |
| 3 | Ambient Over Temperature | 0x62 (CHARGER_OVER_TEMP) |
| 4 | Sensor Fault | 0x96 (SENSOR_CALIBRATION_ERROR) |
| 5-7 | Reserved | - |

**Controller Alarms Bitfield (Byte 3)**:
| Bit | Alarm | Mapped Error Code |
|-----|-------|-------------------|
| 0 | MOSFET Short Circuit | 0x63 (CHARGER_FAULT) |
| 1 | Charging Circuit Fault | 0x63 (CHARGER_FAULT) |
| 2 | Load Circuit Fault | 0x63 (CHARGER_FAULT) |
| 3 | PV Input Short Circuit | 0x6A (PV_INPUT_SHORT) |
| 4 | Charge MOS Break | 0x68 (CHARGE_MOS_FAULT) |
| 5 | Load MOS Break | 0x69 (LOAD_MOS_FAULT) |
| 6 | Controller Fault | 0x63 (CHARGER_FAULT) |
| 7 | System Fault | 0x63 (CHARGER_FAULT) |

**Battery Alarms Bitfield (Byte 4)**:
| Bit | Alarm | Mapped Error Code |
|-----|-------|-------------------|
| 0 | Battery Empty | 0x57 (BATTERY_SOC_LOW) |
| 1 | Battery Over Discharge | 0x52 (BATTERY_OVER_CURRENT) |
| 2 | Battery Open Circuit | 0x55 (BMS_FAULT) |
| 3 | Battery Type Mismatch | 0x6B (BATTERY_TYPE_MISMATCH) |
| 4-7 | Reserved | - |

**Modbus Register Mapping**:
- Bytes 0-4: Derived from registers 0x0121-0x0122 (32-bit fault register)
- Byte 5: Maintained by bridge, increments on alarm state change

### 0x635 - Solar General Alarms
**Transmission**: 1Hz (every 1 second)

| Byte | Field | Description |
|------|-------|-------------|
| 0 | System Warnings | General system warnings (see bitfield) |
| 1 | Operation Warnings | Operational condition warnings (see bitfield) |
| 2 | Configuration Status | Configuration and settings status (see bitfield) |
| 3 | Reserved | 0x00 |
| 4 | Reserved | 0x00 |
| 5 | Reserved | 0x00 |
| 6 | Reserved | 0x00 |
| 7 | CRC8 | Checksum of bytes 0-6 |

**System Warnings Bitfield (Byte 0)**:
| Bit | Warning | Description |
|-----|---------|-------------|
| 0 | Low Solar Power | Solar input below minimum charge threshold |
| 1 | Dust/Shading Warning | Solar panel output reduced (derived) |
| 2 | Night Mode | No solar input, night detected |
| 3 | Maintenance Required | Service interval reached |
| 4 | Equalization Overdue | Battery equalization recommended |
| 5-7 | Reserved | - |

**Operation Warnings Bitfield (Byte 1)**:
| Bit | Warning | Description |
|-----|---------|-------------|
| 0 | Thermal Derating Active | Power limited by temperature |
| 1 | Voltage Limiting Active | Charging limited by voltage |
| 2 | Current Limiting Active | Charging limited by current |
| 3 | Load Disabled by Voltage | Load cutoff due to low voltage |
| 4 | Load Disabled by Timeout | Load timer expired |
| 5-7 | Reserved | - |

**Configuration Status Bitfield (Byte 2)**:
| Bit | Status | Description |
|-----|--------|-------------|
| 0 | Default Settings Active | No custom configuration loaded |
| 1 | Custom Battery Profile | Custom battery parameters active |
| 2 | Street Light Mode Enabled | Automated lighting control active |
| 3 | Load Timer Active | Load output timer running |
| 4-7 | Reserved | - |

### 0x636 - Solar Daily Statistics
**Transmission**: 0.1Hz (every 10 seconds)

| Byte | Field | Description |
|------|-------|-------------|
| 0-1 | Energy Generated | Daily energy generated in 0.1kWh units (uint16_t, little-endian) |
| 2-3 | Energy Consumed | Daily energy consumed in 0.1kWh units (uint16_t, little-endian) |
| 4 | Ah Charged | Amp-hours charged today (0-255Ah) |
| 5 | Ah Discharged | Amp-hours discharged today (0-255Ah) |
| 6 | Reserved | 0x00 |
| 7 | CRC8 | Checksum of bytes 0-6 |

**Notes**:
- Energy values: Example 145 (0x0091) = 14.5kWh
- Resets at midnight or can be manually cleared
- Useful for daily energy budget tracking

**Modbus Register Mapping**:
- Bytes 0-1: Derived from register 0x011A (Power Generation Today, kWh) - rescaled to 0.1kWh
- Bytes 2-3: Derived from register 0x011B (Power Consumption Today, kWh) - rescaled to 0.1kWh
- Byte 4: Register 0x0113 (Charge Ah Today)
- Byte 5: Register 0x0115 (Discharge Ah Today)

### 0x637 - Solar Historical Peak Values
**Transmission**: 0.1Hz (every 10 seconds)

| Byte | Field | Description |
|------|-------|-------------|
| 0-1 | Max Charge Power | Maximum charging power today in 10W units (uint16_t, little-endian) |
| 2 | Max Charge Current | Maximum charge current in 0.5A units (0-127.5A) |
| 3 | Max Battery Voltage | Maximum battery voltage in 0.1V units, offset by 40V (40.0-65.5V) |
| 4 | Min Battery Voltage | Minimum battery voltage in 0.1V units, offset by 40V (40.0-65.5V) |
| 5 | Total Running Days | Days since installation (lower 8 bits, wraps at 256) |
| 6 | Reserved | 0x00 |
| 7 | CRC8 | Checksum of bytes 0-6 |

**Voltage Encoding**:
- Offset by 40V base to fit in 1 byte
- Example: Battery at 52.8V → encode as (52.8-40.0)/0.1 = 128
- Range: 40.0V to 65.5V (typical LiFePO4 48V pack)

**Modbus Register Mapping**:
- Bytes 0-1: Register 0x0112 (Max Charge Power, W) - rescaled to 10W units
- Byte 2: Register 0x0110 (Max Charge Current, 0.01A) - rescaled to 0.5A
- Byte 3: Register 0x010B (Max Battery Voltage, 0.1V) - offset by 40V
- Byte 4: Register 0x010C (Min Battery Voltage, 0.1V) - offset by 40V
- Byte 5: Register 0x011C (Total Running Days, lower 8 bits)

---

## Time Synchronization & GPS Messages (0x640-0x64F)

**Purpose**: Network-wide time synchronization and GPS navigation data
**Architecture**: Battery Monitor recommended as Time Authority (RTC + FRAM)
**Transmission**: Various rates based on criticality (0.1-1Hz)

### Message Overview

| CAN ID | Message | Rate | Source | Priority |
|--------|---------|------|--------|----------|
| 0x640 | Network Time Broadcast | 1Hz | Time Authority (Battery Monitor) | Critical |
| 0x641 | GPS Time Update | 1Hz when locked | GPS Module | High |
| 0x642 | Time Set Command | On-demand | Any node | Low |
| 0x643 | Time Sync Status | 1Hz | Time Authority | Medium |
| 0x644 | Time Query Request | On-demand | Any node | Low |
| 0x645 | GPS Position (Lat/Lon) | 1Hz when locked | GPS Module | High |
| 0x646 | GPS Velocity & Course | 1Hz when locked | GPS Module | Medium |
| 0x647 | GPS Altitude & Accuracy | 1Hz when locked | GPS Module | Medium |
| 0x648 | GPS Satellite Status | 0.2Hz | GPS Module | Low |
| 0x649 | GPS Trip Statistics | 0.1Hz | GPS Module | Low |
| 0x64A-0x64F | Reserved | - | - | - |

---

### 0x640 - Network Time Broadcast (CANONICAL TIME)
**Source**: Time Authority (Battery Monitor recommended)
**Transmission**: 1Hz (every 1 second)
**Purpose**: Canonical time source for entire network

| Byte | Field | Description |
|------|-------|-------------|
| 0-3 | UNIX Timestamp | Seconds since 1970-01-01 00:00:00 UTC (uint32_t, little-endian) |
| 4 | Subsecond | Milliseconds ÷ 4 (0-250 range covers 0-1000ms in 4ms steps) |
| 5 | Status Flags | Time synchronization state (see bitfield) |
| 6 | Sequence Counter | Rolling counter 0-255 (wraps) |
| 7 | CRC8 | Checksum of bytes 0-6 |

**Status Flags Bitfield (Byte 5)**:
| Bit | Flag | Description |
|-----|------|-------------|
| 0 | GPS_SYNCED | 1=Currently GPS-locked, 0=RTC free-running |
| 1 | TIME_VALID | 1=Time has been set at least once, 0=Never synced |
| 2 | GPS_AVAILABLE | 1=GPS module present and responding |
| 3 | DRIFT_WARNING | 1=RTC drift detected, resync recommended |
| 4-7 | Reserved | 0 |

**Notes**:
- All nodes latch this as canonical time - single source of truth
- UNIX timestamp range: 1970-2106 (136 years)
- Subsecond resolution: 4ms (milliseconds = value × 4)
- If TIME_VALID=0, time should not be used for absolute timestamping

---

### 0x641 - GPS Time Update
**Source**: GPS Module
**Transmission**: 1Hz when GPS lock acquired, stops when lock lost
**Purpose**: Provide precise UTC time to Time Authority for disciplining

| Byte | Field | Description |
|------|-------|-------------|
| 0-3 | UNIX Timestamp | Seconds since epoch (uint32_t, little-endian) |
| 4 | Subsecond | Milliseconds ÷ 4 (0-250 = 0-1000ms) |
| 5 | GPS Status | Fix quality and validity flags (see bitfield) |
| 6 | Satellite Count | Number of satellites tracked (0-32) |
| 7 | CRC8 | Checksum of bytes 0-6 |

**GPS Status Bitfield (Byte 5)**:
| Bit | Flag | Description |
|-----|------|-------------|
| 0-1 | Fix Type | 00=No fix, 01=2D fix, 10=3D fix, 11=DGPS |
| 2 | Time Valid | 1=Time is valid from GPS |
| 3 | Date Valid | 1=Date is valid from GPS |
| 4 | Leap Second Warning | 1=Leap second pending this month |
| 5-7 | Reserved | 0 |

**Notes**:
- Only transmitted when GPS has valid fix (stops when lock lost)
- Time Authority should only discipline RTC when Time Valid=1
- Satellite count helps diagnose GPS signal quality
- Time Authority ignores updates if delta > 10 seconds (sanity check)

---

### 0x642 - Time Set Command
**Source**: Any node (typically Display/Debug Console)
**Transmission**: On-demand
**Purpose**: Manually set system time when GPS unavailable

| Byte | Field | Description |
|------|-------|-------------|
| 0-3 | UNIX Timestamp | Desired time (uint32_t, little-endian) |
| 4 | Subsecond | Milliseconds ÷ 4 |
| 5 | Authority Level | Source priority: 0x00=Manual, 0x01=Network, 0x02=GPS |
| 6 | Set Flags | Control flags (see bitfield) |
| 7 | CRC8 | Checksum of bytes 0-6 |

**Set Flags Bitfield (Byte 6)**:
| Bit | Flag | Description |
|-----|------|-------------|
| 0 | Force Set | 1=Override even if GPS locked, 0=Only if not GPS locked |
| 1 | Reset Drift Stats | 1=Clear drift tracking |
| 2-7 | Reserved | 0 |

**Authority Level**:
- 0x00: Manual set (user input, lowest priority)
- 0x01: Network sync (from another vehicle/system)
- 0x02: GPS sync (highest priority, normally via 0x641)
- 0x03-0xFF: Reserved

**Notes**:
- Time Authority acknowledges with 0x643 status update
- If GPS active and Force Set=0, command is ignored
- Use case: Setting initial time before GPS lock, or when indoors

---

### 0x643 - Time Sync Status
**Source**: Time Authority
**Transmission**: Event-driven (on state change) + 1Hz periodic
**Purpose**: Report time synchronization health and statistics

| Byte | Field | Description |
|------|-------|-------------|
| 0 | Sync State | Current synchronization state (see codes below) |
| 1 | Last Sync Source | 0x00=Never, 0x01=Manual, 0x02=GPS, 0x03=Network |
| 2-5 | Seconds Since Last Sync | Time since last GPS/manual sync (uint32_t, little-endian) |
| 6 | RTC Drift Estimate | Signed PPM × 10 (int8_t: -128 to +127 → -12.8 to +12.7 PPM) |
| 7 | CRC8 | Checksum of bytes 0-6 |

**Sync State Codes (Byte 0)**:
| Value | State | Description |
|-------|-------|-------------|
| 0x00 | UNINITIALIZED | No time set yet |
| 0x01 | GPS_LOCKED | Actively synced to GPS (high confidence) |
| 0x02 | GPS_RECENT | GPS available <5 min ago, RTC free-running |
| 0x03 | RTC_FREE_RUN | GPS not available >5 min, confidence degrading |
| 0x04 | RTC_DRIFT_WARNING | Significant drift detected, resync needed |
| 0x05 | RTC_FAULT | RTC hardware issue |
| 0x06-0xFF | Reserved | - |

**Notes**:
- Helps diagnose time quality across network
- Drift estimate useful for maintenance/diagnostics
- Display can show "GPS Locked" vs "RTC Free-Run" indicator
- Example drift: +5.0 PPM = +0.43 seconds/day drift

---

### 0x644 - Time Query Request (Optional)
**Source**: Any node
**Transmission**: On-demand
**Purpose**: Request immediate time broadcast (for nodes waking from sleep)

| Byte | Field | Description |
|------|-------|-------------|
| 0 | Requesting Node ID | Heartbeat CAN ID of requesting node (0x00-0xFF) |
| 1-6 | Reserved | 0x00 |
| 7 | CRC8 | Checksum of bytes 0-6 |

**Notes**:
- Time Authority responds with immediate 0x640 broadcast
- Useful for nodes that sleep between 1Hz broadcasts
- Optional feature - nodes can just wait for next periodic broadcast

---

### 0x645 - GPS Position (Lat/Lon)
**Source**: GPS Module
**Transmission**: 1Hz when GPS lock acquired
**Purpose**: Primary location data for navigation and logging

| Byte | Field | Description |
|------|-------|-------------|
| 0-3 | Latitude | Signed int32_t in units of 1e-7 degrees (little-endian) |
| 4-6 | Longitude | Signed int24_t in units of 1e-6 degrees (little-endian, 3 bytes) |
| 7 | CRC8 | Checksum of bytes 0-6 |

**Coordinate Encoding**:
- **Latitude**: int32_t × 1e-7 degrees
  - Range: ±180° (full globe)
  - Resolution: ~11mm at equator
  - Example: 37.7749000° → 377749000 (0x1681F2B8)

- **Longitude**: int24_t × 1e-6 degrees (3 bytes to save space)
  - Range: ±8.388607° (sufficient for regional use)
  - Resolution: ~111mm at equator
  - Example: -122.4194000° → -122419400 (0x8B5188)
  - **Note**: If longitude exceeds ±8.388607°, use reference offset in 0x648

**Notes**:
- High-precision coordinates for mapping/logging
- Latitude gets 4 bytes (int32) for higher precision
- Longitude compressed to 3 bytes (int24) - sufficient for golf cart navigation
- If longitude out of int24 range, offset stored in 0x648

---

### 0x646 - GPS Velocity & Course
**Source**: GPS Module
**Transmission**: 1Hz when GPS lock acquired
**Purpose**: Speed, heading, and motion data

| Byte | Field | Description |
|------|-------|-------------|
| 0-1 | Ground Speed | Speed in 0.01 m/s units (uint16_t, little-endian, 0-655.35 m/s) |
| 2-3 | Course Over Ground | Heading in 0.01° units (uint16_t, little-endian, 0-359.99°) |
| 4 | Vertical Speed | Signed vertical rate in 0.1 m/s units (int8_t, -12.8 to +12.7 m/s) |
| 5 | Speed Accuracy | DOP-based speed accuracy in 0.1 m/s units (0-25.5 m/s) |
| 6 | Course Accuracy | Heading accuracy in degrees (0-180°) |
| 7 | CRC8 | Checksum of bytes 0-6 |

**Unit Conversions**:
- Ground Speed: value × 0.01 = m/s, × 0.036 = km/h, × 0.0224 = mph
  - Example: 1000 (0x03E8) = 10.00 m/s = 36 km/h = 22.4 mph
- Course: value × 0.01 = degrees (0° = North, 90° = East, 180° = South, 270° = West)
  - Example: 12500 (0x30D4) = 125.00° (Southeast)
- Vertical Speed: value × 0.1 = m/s (positive = climbing, negative = descending)

**Notes**:
- All values derived from GPS NMEA sentences (RMC, VTG, GGA)
- Course valid only when moving (speed > 0.5 m/s)
- Accuracy values help display/logger assess data quality

---

### 0x647 - GPS Altitude & Accuracy
**Source**: GPS Module
**Transmission**: 1Hz when GPS lock acquired
**Purpose**: Elevation and dilution of precision metrics

| Byte | Field | Description |
|------|-------|-------------|
| 0-1 | Altitude MSL | Altitude above mean sea level in meters + 500 (uint16_t, -500 to +65035m) |
| 2 | Horizontal DOP | HDOP × 10 (0-25.5, typical 0.5-2.0) |
| 3 | Vertical DOP | VDOP × 10 (0-25.5, typical 1.0-3.0) |
| 4 | Position DOP | PDOP × 10 (0-25.5, typical 1.0-3.0) |
| 5 | Horizontal Accuracy | Est. horizontal error in meters (0-255m) |
| 6 | Vertical Accuracy | Est. vertical error in meters (0-255m) |
| 7 | CRC8 | Checksum of bytes 0-6 |

**Altitude Encoding**:
- Offset by +500m to handle negative elevations
- Actual altitude = (value - 500) meters
- Example: Death Valley (-86m) → encode as 414 (0x019E)
- Example: Mt. Everest (8849m) → encode as 9349 (0x2485)

**DOP (Dilution of Precision)**:
- Lower is better: <2.0 = excellent, 2-5 = good, 5-10 = moderate, >10 = poor
- HDOP: Horizontal accuracy factor
- VDOP: Vertical accuracy factor
- PDOP: Combined 3D position accuracy

**Notes**:
- Altitude from GPS barometric sensors or geodetic calculations
- Accuracy estimates help filter out poor-quality fixes
- DOP values critical for determining fix quality

---

### 0x648 - GPS Satellite Status
**Source**: GPS Module
**Transmission**: 0.2Hz (every 5 seconds)
**Purpose**: Satellite constellation health and longitude reference

| Byte | Field | Description |
|------|-------|-------------|
| 0 | Satellites Used | Number of satellites used in fix (0-32) |
| 1 | Satellites Visible | Number of satellites in view (0-64) |
| 2 | GPS Constellation | Number of GPS satellites (0-32) |
| 3 | GLONASS Constellation | Number of GLONASS satellites (0-24) |
| 4 | BeiDou Constellation | Number of BeiDou satellites (0-35) |
| 5 | Galileo Constellation | Number of Galileo satellites (0-24) |
| 6 | Longitude Reference | Longitude offset in degrees (int8_t, -128° to +127°) |
| 7 | CRC8 | Checksum of bytes 0-6 |

**Longitude Reference (Byte 6)**:
- Used to extend 0x645 longitude range beyond ±8.388607°
- Full longitude calculation: `(0x645 longitude × 1e-6) + (0x648 reference × 1)`
- Example: California -122.4194°:
  - Reference = -122° (0x86)
  - 0x645 stores -0.4194° → -419400 (0x9998E8)
  - Reconstruction: -419400e-6 + (-122) = -122.4194°
- For typical use within ±8° region, reference = 0

**Notes**:
- Multi-constellation support (GPS, GLONASS, BeiDou, Galileo)
- More satellites = better accuracy and faster fix
- Useful for diagnostics and antenna placement optimization

---

### 0x649 - GPS Trip Statistics
**Source**: GPS Module
**Transmission**: 0.1Hz (every 10 seconds)
**Purpose**: Cumulative trip data and historical metrics

| Byte | Field | Description |
|------|-------|-------------|
| 0-2 | Trip Distance | Distance traveled in meters (uint24_t, 0-16,777,215m = 16,777 km) |
| 3 | Max Speed Recorded | Maximum speed in 0.5 m/s units (0-127.5 m/s = 459 km/h) |
| 4 | Average Speed | Average moving speed in 0.5 m/s units (0-127.5 m/s) |
| 5 | Trip Duration | Minutes since trip start (0-255 min = 4.25 hours, wraps) |
| 6 | Motion Time | Minutes actually moving (speed > 0.5 m/s) |
| 7 | CRC8 | Checksum of bytes 0-6 |

**Trip Distance Encoding**:
- uint24_t (3 bytes) covers up to 16,777 km
- Wraps at 16,777,216 meters
- Resolution: 1 meter
- Example: 42,500m (42.5 km) → 0x00A5F4

**Speed Statistics**:
- Max Speed: Highest instantaneous speed recorded
- Average Speed: Total distance ÷ motion time (excludes stopped time)
- Resolution: 0.5 m/s = 1.8 km/h = 1.12 mph

**Trip Management**:
- Trip resets on vehicle power cycle or manual reset command
- Duration wraps at 255 minutes (display should track overflows)
- Motion time excludes periods with speed < 0.5 m/s

**Notes**:
- Useful for range estimation and driving behavior analysis
- Can correlate with battery SOC data for efficiency calculations
- Low transmission rate (0.1Hz) to minimize bus load

---

## Battery Monitor Messages (0x650-0x65F)

**Source**: Battery Monitor Board (High-Current Coulomb Counter)
**Purpose**: Authoritative pack current, SOC, and energy monitoring
**Architecture**: Always-powered node, Time Authority (RTC + FRAM), high-current shunt (500A capable)

### Device Characteristics
- **Current Sensing**: ±500A shunt (420A peak operational)
- **Resolution**: 0.1A (suitable for 500A range)
- **Always-On**: Powered 24/7 from pack to track parasitic drain
- **Time Authority**: RTC + coin cell backup for timestamped SOC history
- **FRAM Storage**: Non-volatile SOC checkpoints with GPS coordinates
- **Cross-Validation**: Monitors BMS full-charge flag and voltage alarms

### Message Overview

| CAN ID | Message | Rate | Purpose |
|--------|---------|------|---------|
| 0x650 | Pack Current & Power | 10Hz | **CRITICAL** - Real-time current/power monitoring |
| 0x651 | SOC & Capacity | 1Hz | **AUTHORITATIVE SOC** + remaining capacity |
| 0x652 | Energy Statistics | 1Hz | Energy in/out, efficiency tracking |
| 0x653 | Current Limits & Warnings | 1Hz | Peak current, thermal limits |
| 0x654 | Calibration Status | 0.1Hz | Shunt calibration, zero offset, drift |
| 0x655 | SOC History Checkpoints | Event | Timestamped SOC + GPS position (FRAM backed) |
| 0x656-0x65F | Reserved | - | Future expansion |

---

### 0x650 - Pack Current & Power (CRITICAL)
**Transmission**: 10Hz (every 100ms)
**Purpose**: Real-time current and power monitoring - highest priority data

| Byte | Field | Description |
|------|-------|-------------|
| 0-1 | Pack Current | Signed current in 0.1A units (int16_t, little-endian, ±3276.7A) |
| 2-3 | Instantaneous Power | Signed power in 10W units (int16_t, little-endian, ±327.67kW) |
| 4-5 | Pack Voltage | Pack voltage in 0.1V units (uint16_t, little-endian, 0-6553.5V) |
| 6 | Load Percentage | Current as % of 420A peak (0-100%, clamps at 100) |
| 7 | CRC8 | Checksum of bytes 0-6 |

**Notes**:
- **Pack Current**: Signed int16_t × 0.1A
  - Positive = discharging (motors drawing power)
  - Negative = charging (solar/charger supplying power)
  - Example: -1500 (0xFA24) = -150.0A (charging at 150A)
  - Example: +4200 (0x1068) = +420.0A (peak motor load)
- **Instantaneous Power**: Current × Voltage, signed int16_t × 10W
  - Example: 20kW motor load = 2000 (0x07D0)
- **Pack Voltage**: Same as BMS voltage but measured at load (shows voltage sag)
- **Load Percentage**: (abs(current) / 420A) × 100, useful for thermal management

**Cross-Validation with BMS**:
- Compare pack voltage (0x650 byte 4-5) with BMS voltage (0x620 byte 0-1)
- Difference >1.0V under load indicates wiring resistance issue
- Difference >2.0V triggers voltage sensor fault

---

### 0x651 - SOC & Capacity
**Transmission**: 1Hz (every 1 second)
**Purpose**: **AUTHORITATIVE** state of charge and remaining capacity

| Byte | Field | Description |
|------|-------|-------------|
| 0 | State of Charge | **AUTHORITATIVE SOC** 0-100% (uint8_t) |
| 1-2 | Remaining Capacity | Capacity remaining in 0.1Ah units (uint16_t, little-endian, 0-6553.5Ah) |
| 3-4 | Full Capacity | Total pack capacity in 0.1Ah units (uint16_t, little-endian) |
| 5 | SOC Confidence | Confidence level 0-100% (based on time since full charge) |
| 6 | Sync Flags | SOC sync status (see bitfield) |
| 7 | CRC8 | Checksum of bytes 0-6 |

**Sync Flags Bitfield (Byte 6)**:
| Bit | Flag | Description |
|-----|------|-------------|
| 0 | BMS Full Charge Seen | 1=BMS reported full charge recently (<24hr) |
| 1 | Coulomb Counter Synced | 1=SOC reset to 100% on full charge |
| 2 | SOC Drifting | 1=SOC confidence degrading (>7 days since sync) |
| 3 | Low SOC Warning | 1=SOC < 20% |
| 4 | Critical SOC Warning | 1=SOC < 10% |
| 5-7 | Reserved | 0 |

**Notes**:
- **Byte 0 (SOC)**: This is THE authoritative SOC for all vehicle systems
  - Display shows this value
  - Motor controllers use this for power limiting
  - BMS SOC (0x620 byte 4) is informational only
- **Remaining Capacity**: Updated by integrating current over time
  - Example: 200.0Ah remaining = 2000 (0x07D0)
- **Full Capacity**: Set during commissioning or updated after full charge cycles
  - Example: 280Ah pack = 2800 (0x0AF0)
- **SOC Confidence**: Degrades over time without full charge sync
  - 100%: Synced within last 24 hours
  - 80-99%: Synced within last week
  - <80%: Needs full charge calibration

**SOC Synchronization Logic**:
1. Monitor BMS power status (0x623) for charging completion
2. When BMS indicates full charge + current < 1A for 5 minutes:
   - Set SOC = 100%
   - Reset coulomb counter integrator
   - Set "BMS Full Charge Seen" flag
   - Reset SOC confidence to 100%
3. SOC confidence degrades 1% per day without resync

---

### 0x652 - Energy Statistics
**Transmission**: 1Hz (every 1 second)
**Purpose**: Energy flow tracking and efficiency monitoring

| Byte | Field | Description |
|------|-------|-------------|
| 0-1 | Energy Discharged Today | Energy out in 0.01kWh units (uint16_t, 0-655.35kWh) |
| 2-3 | Energy Charged Today | Energy in in 0.01kWh units (uint16_t, 0-655.35kWh) |
| 4 | Round-Trip Efficiency | Charge efficiency % (0-100%, typical 85-95%) |
| 5 | Peak Power Today | Peak power in 0.1kW units (0-25.5kW) |
| 6 | Reserved | 0x00 |
| 7 | CRC8 | Checksum of bytes 0-6 |

**Notes**:
- **Energy Discharged**: Integral of (current × voltage × time) when current > 0
  - Example: 15.50kWh discharged = 1550 (0x060E)
- **Energy Charged**: Integral of (current × voltage × time) when current < 0
  - Example: 18.00kWh charged = 1800 (0x0708)
- **Round-Trip Efficiency**: (Energy Discharged / Energy Charged) × 100%
  - Useful for monitoring battery health degradation
  - LiFePO4 typically 90-95% efficient
- **Peak Power**: Maximum instantaneous power recorded today
  - Example: 20.5kW peak = 205 (0xCD)
- Resets at midnight (from RTC time authority)

---

### 0x653 - Current Limits & Warnings
**Transmission**: 1Hz (every 1 second)
**Purpose**: Thermal management and current limit enforcement

| Byte | Field | Description |
|------|-------|-------------|
| 0-1 | Peak Current Recorded | Peak current magnitude in 0.1A units (uint16_t, 0-6553.5A) |
| 2 | Current Limit Active | Current limit in A (0-255A, 0=no limit, multiply by 2 for actual) |
| 3 | Shunt Temperature | Shunt temperature + 40°C (0-215°C range, 0xFF=no sensor) |
| 4 | Thermal Derating | Percentage derating 0-100% (0=no derating, 100=full cutoff) |
| 5 | Warning Flags | Current warning bitfield (see below) |
| 6 | Reserved | 0x00 |
| 7 | CRC8 | Checksum of bytes 0-6 |

**Warning Flags Bitfield (Byte 5)**:
| Bit | Warning | Description |
|-----|---------|-------------|
| 0 | Overcurrent Warning | Current > 450A (>107% of 420A peak) |
| 1 | Sustained Overcurrent | Current > 400A for >10 seconds |
| 2 | Shunt Overtemp Warning | Shunt temp > 70°C |
| 3 | Shunt Overtemp Critical | Shunt temp > 85°C |
| 4 | Thermal Derating Active | Current limit reduced due to temperature |
| 5 | Short Circuit Detected | Current > 500A instantaneous |
| 6-7 | Reserved | 0 |

**Notes**:
- **Peak Current Recorded**: Daily peak (resets at midnight)
  - Example: 435.0A peak = 4350 (0x10FE)
- **Current Limit Active**: Actual limit = value × 2 (allows 0-510A range)
  - Example: Limited to 300A → byte value = 150 (0x96)
  - 0 = no active limit
- **Shunt Temperature**: Optional if temp sensor on shunt
  - Critical for high-current applications
  - 0xFF if no sensor installed
- **Thermal Derating**: Linear derating curve
  - 60-70°C: 0% derating
  - 70-85°C: 0-100% linear derating
  - >85°C: 100% derating (motor cutoff)

---

### 0x654 - Calibration Status
**Transmission**: 0.1Hz (every 10 seconds)
**Purpose**: Shunt calibration health and diagnostics

| Byte | Field | Description |
|------|-------|-------------|
| 0-1 | Shunt Zero Offset | Zero-current ADC offset in raw counts (int16_t, little-endian) |
| 2-3 | Calibration Gain | Shunt gain calibration factor × 1000 (uint16_t, typical ~1000) |
| 4 | Calibration Age | Days since last calibration (0-255 days, wraps) |
| 5 | ADC Noise Level | RMS noise in LSB counts (0-255, typical <5) |
| 6 | Calibration Flags | Status flags (see bitfield) |
| 7 | CRC8 | Checksum of bytes 0-6 |

**Calibration Flags Bitfield (Byte 6)**:
| Bit | Flag | Description |
|-----|------|-------------|
| 0 | Factory Calibrated | 1=Factory calibration loaded |
| 1 | Field Calibrated | 1=User performed field calibration |
| 2 | Auto-Zero Enabled | 1=Automatic zero offset correction |
| 3 | Calibration Expired | 1=Calibration >365 days old, recalibration recommended |
| 4 | Shunt Drift Detected | 1=Significant drift from calibration |
| 5 | ADC Saturated | 1=ADC clipping occurred (overcurrent) |
| 6-7 | Reserved | 0 |

**Notes**:
- **Shunt Zero Offset**: ADC reading when current = 0A
  - Used for automatic zero correction
  - Should be stable within ±10 counts
- **Calibration Gain**: Shunt sensitivity calibration
  - Example: 1.005 gain = 1005 (0x03ED)
  - Typical range: 0.95-1.05 (950-1050)
- **Calibration Age**: Tracks time since last calibration
  - Recommend annual recalibration
- **ADC Noise Level**: Diagnostic for electrical noise issues
  - <5 LSB: Excellent
  - 5-10 LSB: Acceptable
  - >10 LSB: Check wiring/shielding

---

### 0x655 - SOC History Checkpoints (Event-Driven)
**Transmission**: Event-driven (on significant state changes) + periodic backup
**Purpose**: Non-volatile SOC history with timestamps and GPS coordinates

| Byte | Field | Description |
|------|-------|-------------|
| 0 | SOC Snapshot | SOC at checkpoint time (0-100%) |
| 1 | Event Trigger | Trigger reason (see table below) |
| 2 | Sequence Counter | Increments with each checkpoint (0-255, wraps) |
| 3-4 | Time Since Boot | Seconds since power-on (uint16_t, 0-65535s = 18.2 hours) |
| 5 | GPS Fix Quality | GPS HDOP × 10 (0-25.5, 0xFF=no GPS) |
| 6 | Temperature | Pack temperature + 40°C (from BMS or local sensor) |
| 7 | CRC8 | Checksum of bytes 0-6 |

**Event Trigger Types (Byte 1)**:
| Value | Event | Description |
|-------|-------|-------------|
| 0x01 | Power-On | Vehicle powered on |
| 0x02 | Power-Off | Vehicle shutting down |
| 0x03 | SOC Milestone | SOC crossed 10% boundary (90%, 80%, 70%...) |
| 0x04 | Full Charge | BMS indicated full charge, SOC reset to 100% |
| 0x05 | Low SOC Warning | SOC < 20% |
| 0x06 | Critical SOC | SOC < 10% |
| 0x07 | High Current Event | Current > 400A sustained |
| 0x08 | Periodic Checkpoint | Auto-checkpoint every hour while vehicle active |
| 0x09-0xFF | Reserved | Future event types |

**Notes**:
- **This message triggers FRAM write** on coulomb counter board
- **Associated data written to FRAM**:
  - Full UNIX timestamp (from RTC Time Authority 0x640)
  - GPS coordinates (from 0x645 if available)
  - Pack voltage, current, power at checkpoint time
  - Total energy discharged/charged counters
  - SOC confidence level
- **FRAM Storage**: Circular buffer of last 256 checkpoints
  - ~2KB FRAM required (8 bytes per checkpoint)
  - Survives power cycles indefinitely
- **Logging Use Case**: Extract FRAM data via diagnostic tool
  - Reconstruct SOC history vs GPS path
  - Analyze energy consumption patterns
  - Identify efficiency degradation over time

---

## Configuration Messages (0x700-0x70F)

These messages allow runtime configuration of device parameters without recompilation. Configuration is stored in non-volatile flash memory and persists across power cycles.

### 0x700 - Configuration Read Request

**Purpose**: Request current configuration parameter(s) from a device

**Format**:
| Byte | Field | Description |
|------|-------|-------------|
| 0 | Target Device ID | Device to query (0x00 = broadcast to all) |
| 1 | Config Parameter ID | Which parameter to read (see table below) |
| 2-7 | Reserved | Must be 0x00 |

**Parameter IDs**:
| ID | Parameter | Units | Description |
|----|-----------|-------|-------------|
| 0x00 | All Parameters | - | Request all config values (device sends multiple responses) |
| 0x01 | Wheel Diameter | 0.01 inches | Drive wheel diameter for speed calculation |
| 0x02 | Motor Pole Pairs | count | Number of motor pole pairs (typically 4-16) |
| 0x03 | CAN Baud Rate | kbps | CAN bus speed (250, 500, 1000) |
| 0x04 | Device Address | - | This device's CAN address/ID |
| 0x05 | Heartbeat Interval | ms | Heartbeat transmission period (0 = disabled) |
| 0x10 | Calibration Offset | varies | Device-specific calibration offset |
| 0x11 | Calibration Scale | 0.001x | Device-specific calibration scale factor |
| 0xFF | Factory Reset | - | Request factory default restoration |

### 0x701 - Configuration Read Response

**Purpose**: Response to configuration read request

**Format**:
| Byte | Field | Description |
|------|-------|-------------|
| 0 | Source Device ID | Device responding |
| 1 | Config Parameter ID | Which parameter this response contains |
| 2-5 | Parameter Value | Value (uint32_t, little-endian) |
| 6 | Value Valid | 0x01 = valid, 0x00 = invalid/not set |
| 7 | CRC8 | Checksum of bytes 0-6 |

**Examples**:
- Wheel Diameter = 20.00 inches → Value = 2000 (0xD0 0x07 0x00 0x00)
- Motor Pole Pairs = 16 → Value = 16 (0x10 0x00 0x00 0x00)

### 0x702 - Configuration Write Request

**Purpose**: Write a new configuration parameter value

**Format**:
| Byte | Field | Description |
|------|-------|-------------|
| 0 | Target Device ID | Device to configure (0x00 = broadcast) |
| 1 | Config Parameter ID | Which parameter to write |
| 2-5 | New Value | Value to write (uint32_t, little-endian) |
| 6 | Write Flags | Bit 0: Save to flash, Bit 1: Apply immediately |
| 7 | CRC8 | Checksum of bytes 0-6 |

**Write Flags**:
- Bit 0 (0x01): Save to flash (persist across power cycles)
- Bit 1 (0x02): Apply immediately (update running config)
- Typical value: 0x03 (save and apply)

**Security**: Only certain authorized devices should be allowed to write configuration. Implementation should include authentication or physical button confirmation.

### 0x703 - Configuration Write Response

**Purpose**: Confirmation of configuration write operation

**Format**:
| Byte | Field | Description |
|------|-------|-------------|
| 0 | Source Device ID | Device that processed the write |
| 1 | Config Parameter ID | Which parameter was written |
| 2-5 | Written Value | Value that was actually written (echo) |
| 6 | Status | 0x00 = success, error codes below |
| 7 | CRC8 | Checksum of bytes 0-6 |

**Status Codes**:
| Code | Meaning |
|------|---------|
| 0x00 | Success - parameter written |
| 0x01 | Invalid parameter ID |
| 0x02 | Value out of range |
| 0x03 | Flash write failed |
| 0x04 | Parameter read-only |
| 0x05 | Authentication required |
| 0x06 | Device busy/not ready |

### 0x704 - Vehicle Speed Message

**Purpose**: Calculated ground speed from wheel rotation sensors

**Transmission**: 10 Hz when moving, 1 Hz when stopped

**Format**:
| Byte | Field | Description |
|------|-------|-------------|
| 0-1 | Ground Speed | Speed in 0.01 m/s units (uint16_t, little-endian, 0-655.35 m/s) |
| 2-3 | Motor 1 RPM | Left motor RPM (uint16_t, little-endian) |
| 4-5 | Motor 2 RPM | Right motor RPM (uint16_t, little-endian) |
| 6 | Speed Valid | 0x01 = valid, 0x00 = sensors not ready |
| 7 | CRC8 | Checksum of bytes 0-6 |

**Calculations**:
- Ground Speed (m/s) = Motor RPM × Wheel Circumference / 60
- Wheel Circumference (m) = π × Wheel Diameter (m)
- Average speed used from both motors if available

**Notes**:
- Ground speed calculation requires valid wheel diameter configuration
- Speed marked invalid if wheel diameter not configured or RPM sensors not reading
- Transmission rate increases when vehicle is moving for better responsiveness

### Configuration Storage

**Flash Memory Layout**:
Configuration parameters are stored in the last page of STM32 flash (typically page 63 for STM32F103C8). Each parameter uses 8 bytes:
- Bytes 0-3: Parameter value (uint32_t)
- Byte 4: Parameter ID
- Byte 5: Valid flag (0xA5 = valid, other = invalid)
- Bytes 6-7: CRC16 of bytes 0-5

**Default Values** (used when flash is empty or corrupted):
| Parameter | Default Value | Notes |
|-----------|---------------|-------|
| Wheel Diameter | 20.00 inches (2000) | Common 20" wheel |
| Motor Pole Pairs | 4 pairs | Typical 8-pole motor |
| CAN Baud Rate | 500 kbps | Standard automotive |
| Heartbeat Interval | 1000 ms | 1 Hz heartbeat |

**Factory Reset**: Writing 0xFFFFFFFF to Parameter ID 0xFF triggers factory reset, restoring all defaults and clearing saved configuration.

---

## Device Responsibility Matrix

This matrix clarifies which device is authoritative for each type of data:

| Data Type | BMS (0x620-0x629) | Battery Monitor (0x650-0x655) | Authority |
|-----------|-------------------|--------------------------------|-----------|
| **Pack Voltage** | Yes (no-load) | Yes (under-load) | Both valid (cross-validate) |
| **Pack Current** | ❌ No (bypassed) | ✅ Yes (all loads) | **Battery Monitor** |
| **SOC** | Voltage-based (inaccurate) | ✅ Coulomb counting | **Battery Monitor (0x651)** |
| **Cell Voltages** | ✅ Yes (individual cells) | ❌ No | **BMS** |
| **Cell Balance** | ✅ Yes | ❌ No | **BMS** |
| **Temperature** | ✅ Yes (cells) | Optional (shunt) | **BMS** (cells), Monitor (shunt) |
| **Alarms** | ✅ Yes (cell/temp/voltage) | Yes (current/thermal) | Both (different domains) |
| **Full Charge Flag** | ✅ Yes | Monitors BMS flag | **BMS (0x623)** |
| **Energy Tracking** | ❌ No | ✅ Yes (kWh in/out) | **Battery Monitor** |
| **Time Authority** | ❌ No | ✅ Yes (RTC + FRAM) | **Battery Monitor (0x640-0x643)** |

**Key Integration Points**:
1. **SOC Synchronization**: Battery Monitor listens to BMS full-charge flag (0x623 byte 0 bits 5-6) to reset SOC to 100%
2. **Voltage Cross-Validation**: Compare Battery Monitor voltage (0x650) vs BMS voltage (0x620) to detect sensor faults
3. **Temperature Monitoring**: BMS monitors cell temperatures, Battery Monitor optionally monitors shunt temperature
4. **Alarm Coordination**: BMS triggers cell-level alarms, Battery Monitor triggers pack-level current/power alarms

---

## Reserved Message IDs

### Currently Allocated
- **0x500-0x50F**: Switch states and vehicle control (1 message active)
- **0x600-0x60F**: System heartbeats (8 messages active: 0x600-0x607)
- **0x610-0x61F**: Motor controller data (4 messages active: 0x610-0x613)
- **0x620-0x62F**: BMS data (10 messages active: 0x620-0x629)
- **0x630-0x63F**: Solar charger data (8 messages active: 0x630-0x637)
- **0x640-0x64F**: GPS/Time sync data (10 messages active: 0x640-0x649)
- **0x650-0x65F**: Battery monitor data (6 messages active: 0x650-0x655)

### Reserved for Future Use
- **0x501-0x504**: Additional switch/vehicle control data
- **0x505-0x50F**: Configuration/calibration commands
- **0x608-0x60F**: Future device heartbeats
- **0x614-0x61F**: Additional motor controllers
- **0x638-0x63F**: Solar charger expansion
- **0x64A-0x64F**: GPS/Time expansion
- **0x656-0x65F**: Battery monitor expansion
- **0x660-0x6FF**: Future device types
- **0x700-0x7EF**: Diagnostic and test modes
- **0x7F0-0x7FF**: Network management and broadcast queries

---

## Error Handling

### Missing Messages
- **Switch states (0x500)**: If no message received for >200ms, assume communication failure
- **Heartbeat messages**: If no heartbeat from device for >5s, assume device offline
  - 0x600: Wiring harness offline
  - 0x601: Motor controller 1 offline
  - 0x602: Motor controller 2 offline
  - 0x603: Display/dashboard offline
  - 0x604: BMS offline
  - 0x605: Solar controller offline
  - 0x606: GPS module offline
  - 0x607: Battery monitor offline (CRITICAL - no SOC data)
- **Motor data (0x610-0x613)**: If no message for >1s, assume motor data link failure
- **BMS critical data (0x620)**: If no message for >200ms, assume BMS communication failure
- **Solar critical data (0x630)**: If no message for >200ms, assume solar communication failure
- **GPS time (0x641)**: If no message for >2s while GPS_AVAILABLE=1, assume GPS lost fix
- **GPS position (0x645-0x647)**: If no message for >2s, stop using location data
- **Network time (0x640)**: If no time broadcast for >2s, enter TIME_INVALID state
- **Battery monitor current (0x650)**: If no message for >200ms, assume sensor failure (CRITICAL)
- **Battery monitor SOC (0x651)**: If no message for >2s, use last known SOC with warning

### CRC Failures
- Increment error counter in next heartbeat message
- Log error for diagnostics
- Discard message (do not process data)

### Invalid Data
- Verify data ranges (e.g., voltage, temperature, SOC)
- Use previous known-good values if corruption detected
- Set appropriate error code in heartbeat

### Invalid GPS Data
- Verify latitude range: -900000000 to +900000000 (±90.0°)
- Verify longitude range: -1800000000 to +1800000000 (±180.0°)
- Verify altitude range: 0 to 65535 (after +500 offset: -500m to +65035m)
- Verify DOP values: 0 to 255 (scaled by 10: 0.0 to 25.5)
- If invalid, discard message and increment error counter
- Set error code 0xAB (LOCATION_INVALID) in heartbeat

---

## Time Synchronization Architecture

### Recommended Time Authority: Battery Monitor Node

**Why Battery Monitor should be Time Authority:**

1. **Always powered** - stays awake to monitor coulomb counter
2. **Already has FRAM** - perfect for time-stamped SOC checkpoints
3. **Critical node** - if battery monitor is down, system is already compromised
4. **Low complexity** - no additional always-on node needed

### RTC Hardware Options

**Option 1: STM32 Internal RTC + External Crystal**
- 32.768 kHz crystal on LSE pins
- CR2032 coin cell on VBAT pin
- Drift: ±20 PPM (~1.7 sec/day) at 25°C
- Cost: ~$1

**Option 2: External I²C RTC (Recommended)**
- **RV-3028-C7** or **DS3231** I²C RTC chip
- Integrated TCXO (temperature compensated)
- Drift: ±2 PPM (~0.17 sec/day) at 25°C
- Built-in backup battery management
- Cost: ~$3-5

**Backup Power Strategy**:
- RTC powered by 12V→3.3V LDO when system is on
- CR2032 coin cell backup when system is off
- RTC runs continuously whenever battery pack connected
- Can run for **years** on coin cell during storage

### GPS Module Recommendations

**Suggested GPS Modules:**

1. **u-blox NEO-6M / NEO-7M** (Budget)
   - UART output (9600 baud NMEA)
   - Cold start: 26s, Hot start: 1s
   - Accuracy: 2.5m CEP
   - Cost: ~$10-15

2. **u-blox NEO-M8N / NEO-M9N** (Recommended)
   - Multi-GNSS (GPS + GLONASS + Galileo + BeiDou)
   - Cold start: 24s, Hot start: <1s
   - Accuracy: 2.0m CEP (M9N: 1.5m)
   - UART + I²C interfaces
   - Cost: ~$25-40

3. **Quectel L76-L / L80-R** (Compact)
   - GPS + GLONASS
   - Cold start: 30s, Hot start: 1s
   - Accuracy: 2.5m CEP
   - Very low power
   - Cost: ~$8-12

**GPS Module Interface**:
- UART connection to wiring harness controller
- Parse NMEA sentences: GGA (position), RMC (time/speed), VTG (course), GSA (DOP)
- Bridge GPS data to CAN messages 0x641, 0x645-0x649

### Time Synchronization Flow

#### Scenario 1: Startup - No GPS

```
1. Battery Monitor boots → initializes RTC from backup domain
2. RTC has valid time (previously set) → broadcast 0x640:
   - GPS_SYNCED=0, TIME_VALID=1, GPS_AVAILABLE=0
3. All nodes use RTC time for timestamping
4. 0x643 status: SYNC_STATE=RTC_FREE_RUN, Last Sync=2 days ago
```

#### Scenario 2: Startup - With GPS

```
1. Battery Monitor boots → RTC has approximate time
2. GPS Module boots → acquiring fix (sends 0x606 heartbeat, no 0x641 yet)
3. Battery Monitor broadcasts 0x640: GPS_SYNCED=0, GPS_AVAILABLE=1
4. GPS acquires fix → begins broadcasting 0x641 @ 1Hz
5. Battery Monitor receives 0x641:
   - Compares GPS time vs RTC time
   - Delta = 127ms → disciplines RTC (smooth adjustment)
6. Battery Monitor now broadcasts 0x640: GPS_SYNCED=1, TIME_VALID=1
7. 0x643 status: SYNC_STATE=GPS_LOCKED
```

#### Scenario 3: GPS Lock Lost (Tunnel/Garage)

```
1. GPS loses fix → stops sending 0x641 (timeout after 2 seconds)
2. Battery Monitor detects GPS timeout
3. Battery Monitor updates 0x640:
   - GPS_SYNCED=0, GPS_AVAILABLE=1 (module still responding to heartbeat)
4. RTC continues free-running
5. 0x643 status transitions:
   - GPS_LOCKED → GPS_RECENT (< 5 min) → RTC_FREE_RUN (> 5 min)
```

#### Scenario 4: GPS Lock Regained

```
1. GPS reacquires fix → resumes 0x641 @ 1Hz
2. Battery Monitor receives 0x641 after 10 min RTC free-run
3. Compare times:
   - Delta = 230ms (within expected drift) → smooth adjustment
4. Battery Monitor updates 0x640: GPS_SYNCED=1
5. 0x643 status: SYNC_STATE=GPS_LOCKED, Last Sync=0 seconds ago
```

#### Scenario 5: Manual Time Set

```
1. Display node sends 0x642:
   - Time = 2025-10-29T15:30:00Z
   - Authority Level = 0x00 (Manual)
   - Force Set = 0 (only if not GPS locked)
2. Battery Monitor checks: GPS not locked → accept command
3. Battery Monitor sets RTC to provided time
4. Battery Monitor broadcasts 0x643: Last Sync Source=0x01 (Manual)
5. Battery Monitor broadcasts 0x640: TIME_VALID=1, GPS_SYNCED=0
```

### Drift Management

#### Acceptable Drift Thresholds

| Condition | Max Acceptable Drift | Action |
|-----------|---------------------|--------|
| GPS locked | ±10ms | Immediate sync |
| GPS recent (<5 min) | ±100ms | Good, continue RTC |
| GPS recent (<1 hour) | ±1s | Acceptable for logging |
| GPS recent (<24 hours) | ±10s | Resync recommended |
| GPS recent (>24 hours) | >±10s | Set DRIFT_WARNING flag |

#### Drift Calculation (Battery Monitor)

```cpp
// When GPS time received
int32_t delta_ms = (gps_time_ms - rtc_time_ms);
uint32_t elapsed_sec = (current_time - last_sync_time);

// Calculate drift in PPM
float drift_ppm = ((float)delta_ms / (elapsed_sec * 1000.0)) * 1e6;

// Store for reporting in 0x643 (scaled by 10 to fit in int8_t)
int8_t drift_report = (int8_t)(drift_ppm * 10);
// Example: +5.0 PPM → drift_report = 50
```

### GPS Data Integration Examples

#### Example 1: Logging SOC with Location

```cpp
// Battery Monitor receives 0x640 time + 0x645 position
void log_soc_checkpoint() {
    uint32_t unix_time = can_get_network_time();
    int32_t latitude = can_get_gps_latitude();   // 1e-7 degrees
    int32_t longitude = can_get_gps_longitude(); // 1e-6 degrees + reference

    fram_write_checkpoint({
        .timestamp_ms = unix_time * 1000,
        .latitude = latitude,
        .longitude = longitude,
        .soc_percent = current_soc,
        .pack_voltage = pack_voltage,
        .pack_current = pack_current
    });
}
```

#### Example 2: Range Estimation

```cpp
// Display node correlates GPS trip distance with SOC consumption
void calculate_range_estimate() {
    uint32_t trip_distance_m = can_get_gps_trip_distance();  // 0x649
    uint8_t soc_start = fram_read_trip_start_soc();
    uint8_t soc_current = can_get_bms_soc();  // 0x620

    uint8_t soc_consumed = soc_start - soc_current;
    if (soc_consumed > 5) {  // Only estimate after 5% consumed
        float efficiency = (float)trip_distance_m / soc_consumed;  // meters/SOC%
        uint16_t estimated_range_m = efficiency * soc_current;

        display_range_km(estimated_range_m / 1000.0);
    }
}
```

#### Example 3: Geo-Fencing Alert

```cpp
// Wiring harness controller monitors location boundaries
void check_geofence() {
    int32_t lat = can_get_gps_latitude();   // 1e-7 degrees
    int32_t lon = can_get_gps_longitude();  // 1e-6 degrees

    // Example: Check if vehicle left property bounds
    if (lat > property_north || lat < property_south ||
        lon > property_east || lon < property_west) {
        trigger_alarm(GEOFENCE_VIOLATION);
        can_send_error(0xAB);  // LOCATION_INVALID
    }
}
```

---

## Message Priorities

For CAN arbitration (lower ID = higher priority):

1. **0x500** - Switch States (highest priority - safety critical)
2. **0x600-0x60F** - Heartbeats (device health monitoring)
3. **0x610-0x61F** - Motor Data (vehicle operation)
4. **0x620** - BMS Pack Status (critical battery monitoring)
5. **0x621-0x629** - BMS Details (battery health)
6. **0x630** - Solar Power Status (critical charging monitoring)
7. **0x631-0x637** - Solar Details (charging health)
8. **0x640** - Network Time Broadcast (canonical time source)
9. **0x641-0x645** - GPS Time & Position (navigation critical data)
10. **0x646-0x649** - GPS Details (navigation health)
11. **0x650** - Battery Monitor Current & Power (CRITICAL - authoritative current/power)
12. **0x651** - Battery Monitor SOC (CRITICAL - authoritative state of charge)
13. **0x652-0x655** - Battery Monitor Details (energy statistics, calibration)
14. **0x7F0-0x7FF** - Diagnostic queries (lowest priority)

---

## Implementation Notes

### Temperature Monitoring
- Offset by +40°C to handle negative temperatures (motor controllers only)
- BMS and solar use signed int8_t with no offset
- Range: -128°C to +127°C (signed) or -40°C to +215°C (with offset)
- Resolution: 1°C steps
- Invalid sensor: 0x7F (127) for signed types

### Voltage Measurements
- Multiple voltage sources for cross-validation:
  - BMS Pack Voltage (0x620): Authoritative for battery state
  - Solar Battery Voltage (0x630): Charging perspective
  - Motor Controller Battery Voltage (0x611): Load perspective
- Expected difference < 0.5V due to wiring resistance
- If difference > 1.0V: Voltage sensor fault or wiring issue

### Current Measurements
- Signed values: positive = charging, negative = discharging
- BMS Pack Current (0x620): Authoritative for battery state
- Solar Charging Current (0x630): Unsigned, charging only
- Motor Current (0x610): Load current, unsigned

### State of Charge (SOC)
- BMS SOC (0x620): Coulomb counting, authoritative
- Solar SOC (0x631): Voltage-based estimation
- Use BMS SOC for vehicle decisions
- Solar SOC useful for quick estimation and validation

### Sequence Numbers
- Use rolling counters to detect missed messages
- Increment on each transmission
- Wrap at 255 → 0

### Alarm Change Counters
- Increment when alarm states change
- Enables receivers to detect new alarms without comparing all bits
- Used in BMS Critical Alarms (0x624) and Solar Critical Alarms (0x634)

---

## Testing & Validation

### Message Rate Testing
```bash
# Expected message rates on CAN bus:
# 0x500: 1-10 Hz (depending on switch activity)
# 0x600-0x606: 1 Hz (heartbeats)
# 0x610-0x613: 10 Hz (motor basic), 1 Hz (motor status)
# 0x620: 10 Hz (BMS pack status - CRITICAL)
# 0x621-0x625: 1 Hz (BMS details and alarms)
# 0x626-0x629: 0.5 Hz rotating (BMS cell voltages)
# 0x630: 10 Hz (solar power status - CRITICAL)
# 0x631: 5 Hz (solar charging status)
# 0x632-0x635: 1 Hz (solar details and alarms)
# 0x636-0x637: 0.1 Hz (solar historical data)
# 0x640: 1 Hz (network time broadcast - CANONICAL)
# 0x641: 1 Hz when GPS locked (GPS time update)
# 0x642-0x644: On-demand (time set/query)
# 0x645-0x647: 1 Hz when GPS locked (GPS position/velocity/altitude)
# 0x648: 0.2 Hz (GPS satellite status)
# 0x649: 0.1 Hz (GPS trip statistics)
# 0x650: 10 Hz (battery monitor current/power - CRITICAL)
# 0x651-0x653: 1 Hz (battery monitor SOC, energy, limits)
# 0x654: 0.1 Hz (battery monitor calibration status)
# 0x655: Event-driven (battery monitor SOC history checkpoints)
```

### CRC Validation
All implementations must pass CRC test vectors:
```c
// Test vector 1: Switch message (Forward + Foot pressed)
uint8_t test1[] = {0x18, 0x42, 0x00, 0x00, 0x00, 0x00, 0x00};
assert(crc8(test1, 7) == expected_crc);

// Test vector 2: Heartbeat message
uint8_t test2[] = {0x01, 0x00, 0x00, 0x01, 0x50, 0x0A, 0x00};
assert(crc8(test2, 7) == expected_crc);
```

### Cross-Validation Testing
```c
// BMS vs Solar voltage difference check
float voltage_diff = abs(bms_pack_voltage - solar_battery_voltage);
if (voltage_diff > 1.0) {
    // Sensor fault or wiring issue
    trigger_error(0x27); // VOLTAGE_SENSOR_FAULT
}

// BMS vs Solar SOC validation
if (abs(bms_soc - solar_soc) > 10) {
    // Potential calibration issue, BMS is authoritative
    log_warning("SOC mismatch: BMS=%d%%, Solar=%d%%", bms_soc, solar_soc);
}
```

### GPS/Time Synchronization Testing

| # | Scenario | Expected Behavior |
|---|----------|-------------------|
| 1 | Cold boot, no GPS, manual time set | Accept manual time, TIME_VALID=1, GPS_SYNCED=0 |
| 2 | Cold boot with GPS, wait for lock | Acquire GPS, sync RTC, GPS_SYNCED=1 |
| 3 | GPS lock → tunnel → reacquire | Smooth transition, no time jumps, position updates stop/resume |
| 4 | Manual time set while GPS locked | Reject (unless Force Set=1) |
| 5 | Battery Monitor power cycle | RTC continues from backup battery |
| 6 | Full system power down 24 hours | RTC maintains time within ±2 sec |
| 7 | GPS module failure | Continue with RTC, set GPS_AVAILABLE=0, stop position broadcasts |
| 8 | Large time delta on GPS reacquire | Log TIME_JUMP_DETECTED, hard set RTC |
| 9 | GPS position stability test | Stationary vehicle: lat/lon variance <2m over 5 minutes |
| 10 | Speed accuracy validation | Compare GPS speed vs wheel speed sensors (if available) |
| 11 | Coordinate encoding accuracy | Verify no precision loss in lat/lon encoding/decoding |
| 12 | Drift tracking over 7 days | RTC drift should match datasheet specs (±2-20 PPM) |

**Validation Criteria**:
- Time never jumps backwards (monotonic)
- SOC checkpoints always timestamped (if TIME_VALID=1)
- Position data within accuracy bounds (HDOP < 5.0 for good fixes)
- Graceful degradation: GPS → RTC → drift warning
- CAN bus load within budget (~11,957 bps = 2.39% of 500kbps)

### Battery Monitor / Coulomb Counter Testing

| # | Scenario | Expected Behavior |
|---|----------|-------------------|
| 1 | Current measurement accuracy at 420A | Reading within ±1% of calibrated shunt |
| 2 | Zero offset stability over 24 hours | Drift < ±0.5A with no load |
| 3 | SOC integration over full discharge | 100% → 0% tracking within ±3% of nameplate capacity |
| 4 | BMS full charge sync | Monitor detects BMS full-charge flag, resets SOC to 100% |
| 5 | Voltage cross-validation with BMS | Under 200A load: voltage difference < 1.5V |
| 6 | Power calculation accuracy | Power = current × voltage within ±2% |
| 7 | Energy statistics reset at midnight | Daily counters reset correctly via RTC |
| 8 | SOC confidence degradation | Confidence drops 1% per day without full charge |
| 9 | FRAM checkpoint persistence | Power cycle, verify last SOC checkpoint restored |
| 10 | Overcurrent warning at 450A | Warning flag set, thermal derating engaged |
| 11 | Shunt temperature monitoring | Temp rises >70°C, derating begins |
| 12 | Calibration drift detection | Simulated drift >5%, drift flag set |

**Validation Criteria**:
- **SOC accuracy**: Within ±5% after full charge/discharge cycle
- **Current accuracy**: ±1% of reading or ±1A (whichever greater)
- **Voltage accuracy**: ±0.5% of reading
- **SOC sync**: Resets to 100% within 5 minutes of BMS full-charge signal
- **FRAM reliability**: 100% checkpoint recovery after power cycle
- **Cross-validation**: Battery Monitor voltage vs BMS voltage difference <2V under load
- **CAN bus load**: Total system load < 3% of 500kbps (12,607 bps = 2.52%)

---

## Document Control

**Created**: 2025-01-22
**Modified**: 2025-10-29 (v1.6 - Battery Monitor / Coulomb Counter)
**Author**: ril3y
**Review**: Complete

---

## Changelog

### v1.6 (2025-10-29) - BATTERY MONITOR / COULOMB COUNTER PROTOCOL

**Battery Monitor System (0x650-0x655 + 0x607 heartbeat):**
- **Added Battery Monitor heartbeat (0x607)**: 8th heartbeat device with calibration/SOC/FRAM status
- **Added Pack Current & Power (0x650)**: 10Hz CRITICAL - Authoritative current/power measurement
  - ±500A shunt capability (420A peak operational)
  - Signed current: positive = discharging, negative = charging
  - Instantaneous power calculation
  - Pack voltage under load (shows voltage sag)
  - Load percentage for thermal management
- **Added SOC & Capacity (0x651)**: 1Hz - **AUTHORITATIVE SOC** for entire vehicle
  - Coulomb counting integration (bypasses BMS for motor loads)
  - Remaining capacity + full capacity tracking
  - SOC confidence level (degrades without full charge sync)
  - Sync flags: BMS full charge seen, coulomb counter synced, SOC drifting
- **Added Energy Statistics (0x652)**: 1Hz - Energy flow tracking
  - Daily energy discharged/charged (kWh)
  - Round-trip efficiency monitoring (typical 90-95% for LiFePO4)
  - Peak power tracking
  - Midnight reset via RTC time authority
- **Added Current Limits & Warnings (0x653)**: 1Hz - Thermal management
  - Peak current recording
  - Active current limiting for thermal derating
  - Shunt temperature monitoring
  - Overcurrent/overtemp warning flags
- **Added Calibration Status (0x654)**: 0.1Hz - Shunt calibration health
  - Zero offset tracking
  - Gain calibration factor
  - Calibration age (recommend annual recalibration)
  - ADC noise level diagnostics
- **Added SOC History Checkpoints (0x655)**: Event-driven - FRAM-backed history
  - Timestamped SOC snapshots (via RTC Time Authority 0x640)
  - GPS coordinates (via 0x645 when available)
  - Event triggers: power on/off, SOC milestones, full charge, low SOC warnings
  - Circular buffer of 256 checkpoints (~2KB FRAM)

**Architecture & Integration:**
- **Device Responsibility Matrix**: Clarifies BMS vs Battery Monitor authority
  - BMS: Cell voltages, cell balance, cell temperature, full-charge flag
  - Battery Monitor: Pack current, authoritative SOC, energy tracking, time authority
- **SOC Synchronization Logic**: Battery Monitor listens to BMS full-charge flag (0x623) to reset SOC to 100%
- **Voltage Cross-Validation**: Compare Battery Monitor voltage (0x650) vs BMS voltage (0x620) to detect sensor faults
- **Always-On Architecture**: Battery Monitor powered 24/7 to track parasitic drain
- **Time Authority**: Battery Monitor serves as RTC + FRAM time authority (from v1.5)

**System Updates:**
- **Updated Message Summary Table**: 46 total messages (added 6 Battery Monitor messages)
- **Updated CAN bus load**: 12,607 bps (2.52% of 500kbps) - increased by 0.13%
- **Updated heartbeat assignment**: 8 heartbeat devices (added Battery Monitor 0x607)
- **Updated error handling**: Battery monitor offline = CRITICAL (no authoritative SOC)
- **Updated message priorities**: Battery Monitor 0x650/0x651 = CRITICAL priority

**Use Cases Enabled:**
- Accurate SOC tracking with high-power motor loads bypassing BMS
- Real-time pack current monitoring (±500A range)
- Energy efficiency tracking (charge/discharge kWh, round-trip efficiency)
- SOC history logging with timestamps + GPS coordinates
- Thermal management via shunt temperature and current limiting
- Cross-validation of BMS voltage vs Battery Monitor voltage under load
- Persistent SOC checkpoints across power cycles (FRAM backed)

**Hardware Recommendations:**
- **Current Shunt**: 500A/75mV or similar (420A peak operational)
- **ADC**: 16-bit minimum for 0.1A resolution over ±500A range
- **RTC**: External I²C RTC (RV-3028-C7 or DS3231) for ±2 PPM drift
- **FRAM**: 4KB or larger for SOC history (e.g., Fujitsu MB85RC256V)
- **Shunt Temperature**: Optional NTC thermistor for thermal management
- **Backup Power**: CR2032 coin cell for RTC during system off

**Total messages defined**: 46 (was 39, added 7)
**Total CAN load**: 12,607 bps = 2.52% of 500kbps bus (was 2.39%)

### v1.5 (2025-10-29) - GPS/TIME SYNCHRONIZATION PROTOCOL

**Time Synchronization System (0x640-0x644):**
- **Added Network Time Broadcast (0x640)**: Canonical 1Hz time source for entire network
  - UNIX timestamp with 4ms subsecond resolution
  - Status flags: GPS_SYNCED, TIME_VALID, GPS_AVAILABLE, DRIFT_WARNING
  - Battery Monitor recommended as Time Authority node
- **Added GPS Time Update (0x641)**: Precise UTC time from GPS for RTC disciplining
  - Transmitted only when GPS has valid fix
  - Includes satellite count and fix quality flags
- **Added Time Set Command (0x642)**: Manual time setting for GPS-denied environments
  - Authority levels: Manual, Network, GPS
  - Force set option for override scenarios
- **Added Time Sync Status (0x643)**: Time synchronization health reporting
  - Sync states: UNINITIALIZED, GPS_LOCKED, GPS_RECENT, RTC_FREE_RUN, etc.
  - RTC drift estimation in PPM × 10
  - Seconds since last sync tracking
- **Added Time Query Request (0x644)**: On-demand time broadcast trigger

**GPS Navigation System (0x645-0x649):**
- **Added GPS Position (0x645)**: High-precision latitude/longitude
  - Latitude: int32 × 1e-7 degrees (~11mm resolution)
  - Longitude: int24 × 1e-6 degrees with reference offset
- **Added GPS Velocity & Course (0x646)**: Speed, heading, and motion data
  - Ground speed: 0.01 m/s resolution (0-655 m/s range)
  - Course over ground: 0.01° resolution
  - Vertical speed and accuracy metrics
- **Added GPS Altitude & Accuracy (0x647)**: Elevation and DOP metrics
  - Altitude: 1m resolution, -500m to +65km range
  - HDOP, VDOP, PDOP for fix quality assessment
  - Horizontal/vertical accuracy estimates
- **Added GPS Satellite Status (0x648)**: Constellation health
  - Multi-GNSS support (GPS, GLONASS, BeiDou, Galileo)
  - Satellites used vs visible tracking
  - Longitude reference for extended range
- **Added GPS Trip Statistics (0x649)**: Cumulative trip data
  - Trip distance (0-16,777 km)
  - Max/average speed tracking
  - Trip duration and motion time

**System Updates:**
- **Added GPS Module heartbeat (0x606)**: 7th heartbeat device
- **Added error codes 0xA0-0xAF**: Time/GPS error category (12 codes defined)
  - Time errors: TIME_NEVER_SET, RTC_DRIFT_WARNING, TIME_JUMP_DETECTED
  - GPS errors: GPS_NO_FIX, GPS_ANTENNA_FAULT, GPS_POOR_SIGNAL, LOCATION_INVALID
- **Updated Message Summary Table**: 39 total messages (added 10 GPS/time messages)
- **Updated CAN bus load**: 11,957 bps (2.39% of 500kbps) - increased by 0.11%

**Architecture Recommendations:**
- Battery Monitor node as Time Authority (RTC + FRAM)
- External I²C RTC (RV-3028-C7 or DS3231) for ±2 PPM drift
- CR2032 coin cell backup for RTC continuity
- u-blox NEO-M8N/M9N GPS module recommended
- UART interface for GPS NMEA parsing

**Use Cases Enabled:**
- Timestamped SOC history with GPS lock status
- Location-tagged battery checkpoints for efficiency analysis
- Trip distance correlation with energy consumption
- Geo-fencing and boundary monitoring
- Real-time navigation data for dashboard display
- Drift-tolerant timekeeping during GPS outages

**Total messages defined**: 39 (was 29, added 10)
**Total CAN load**: 11,957 bps = 2.39% of 500kbps bus (was 2.28%)

### v1.4 (2025-10-28) - CONSOLIDATED PROTOCOL
- **CONSOLIDATED ALL PROTOCOL DOCUMENTATION** into single specification
- **Added complete BMS message definitions** (0x620-0x629):
  - 0x620: BMS Pack Status (10Hz CRITICAL)
  - 0x621: BMS Cell Summary (1Hz)
  - 0x622: BMS Temperature Status (1Hz)
  - 0x623: BMS Power Status (1Hz)
  - 0x624: BMS Critical Alarms (event-driven + 1Hz)
  - 0x625: BMS General Alarms (1Hz)
  - 0x626-0x629: BMS Cell Voltage Banks (0.5Hz rotating)
- **Added complete Solar message definitions** (0x630-0x637):
  - 0x630: Solar Power Status (10Hz CRITICAL)
  - 0x631: Solar Charging Status (5Hz)
  - 0x632: Solar Temperature (1Hz)
  - 0x633: Solar Load Status (1Hz)
  - 0x634: Solar Critical Alarms (event-driven + 1Hz)
  - 0x635: Solar General Alarms (1Hz)
  - 0x636: Solar Daily Statistics (0.1Hz)
  - 0x637: Solar Historical Peak Values (0.1Hz)
- **Removed signature bytes from ALL messages** (v1.4 format)
- **Added comprehensive message summary table** showing all 29 CAN messages
- **Added expanded charging system error codes** (0x60-0x6F)
- **Added Modbus register mappings** for all solar messages
- **Added cross-validation guidelines** for BMS/Solar coordination
- **Added alarm change counter documentation** for event-driven messages
- **Total CAN messages defined**: 29 (1 switch, 6 heartbeats, 4 motor, 10 BMS, 8 solar)
- **Total system CAN load**: ~11,400 bps (2.3% of 500kbps bus)

### v1.3 (Previous)
- Added comprehensive error code system with 8-bit structured codes
- Defined error categories: Temperature, Voltage, Motor, Communication, Battery, Charging, Safety, UI, Sensors
- Golf cart specific error codes: Solar charger, BMS, LiFePO4, 12V reducer, contactor, blinkers
- Added error reporting guidelines and usage examples
- Reserved ranges for future expansion (144 codes defined, 112 reserved)

### v1.2 (Previous)
- Simplified broadcast system to status (0x01) and errors (0x03) only
- Removed temperature query (0x02) - not all devices have sensors
- Removed identify query (0x04) - use device-specific messages
- Updated response formats to remove temperature fields
- Added device-specific feature guidelines

### v1.1 (Previous)
- Added 0x7F0 Network Broadcast Query system
- Added 0x601-0x60F Query Response messages
- Corrected heartbeat format (removed CAN RX count, marked byte 3 as reserved)
- Added collision avoidance algorithm documentation
- Updated message priorities and testing examples

---

**End of Document**
