# Golf Cart CAN Protocol Specification

**Version**: 1.4 (Optimized)
**Date**: 2025-10-28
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
| 0x600-0x60F | System Heartbeats | 6 (0x600-0x605) | 1Hz | High |
| 0x610-0x61F | Motor Controllers | 4 (0x610-0x613) | 1-10Hz | High |
| 0x620-0x62F | BMS Data | 10 (0x620-0x629) | 0.5-10Hz | High |
| 0x630-0x63F | Solar Charger | 8 (0x630-0x637) | 0.1-10Hz | Medium |

**Total System CAN Load**: ~11,400 bps = 2.3% of 500kbps bus capacity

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
| 0x606-0x60F | Reserved for future devices |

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

## Reserved Message IDs

### Currently Allocated
- **0x500-0x50F**: Switch states and vehicle control (1 message active)
- **0x600-0x60F**: System heartbeats (6 messages active: 0x600-0x605)
- **0x610-0x61F**: Motor controller data (4 messages active: 0x610-0x613)
- **0x620-0x62F**: BMS data (10 messages active: 0x620-0x629)
- **0x630-0x63F**: Solar charger data (8 messages active: 0x630-0x637)

### Reserved for Future Use
- **0x501-0x504**: Additional switch/vehicle control data
- **0x505-0x50F**: Configuration/calibration commands
- **0x606-0x60F**: Future device heartbeats
- **0x614-0x61F**: Additional motor controllers
- **0x638-0x63F**: Solar charger expansion
- **0x640-0x6FF**: Future device types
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
- **Motor data (0x610-0x613)**: If no message for >1s, assume motor data link failure
- **BMS critical data (0x620)**: If no message for >200ms, assume BMS communication failure
- **Solar critical data (0x630)**: If no message for >200ms, assume solar communication failure

### CRC Failures
- Increment error counter in next heartbeat message
- Log error for diagnostics
- Discard message (do not process data)

### Invalid Data
- Verify data ranges (e.g., voltage, temperature, SOC)
- Use previous known-good values if corruption detected
- Set appropriate error code in heartbeat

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
8. **0x7F0-0x7FF** - Diagnostic queries (lowest priority)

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
# 0x600-0x605: 1 Hz (heartbeats)
# 0x610-0x613: 10 Hz (motor basic), 1 Hz (motor status)
# 0x620: 10 Hz (BMS pack status - CRITICAL)
# 0x621-0x625: 1 Hz (BMS details and alarms)
# 0x626-0x629: 0.5 Hz rotating (BMS cell voltages)
# 0x630: 10 Hz (solar power status - CRITICAL)
# 0x631: 5 Hz (solar charging status)
# 0x632-0x635: 1 Hz (solar details and alarms)
# 0x636-0x637: 0.1 Hz (solar historical data)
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

---

## Document Control

**Created**: 2025-01-22
**Modified**: 2025-10-28 (v1.4 - Consolidated protocol with BMS and Solar)
**Author**: ril3y
**Review**: Complete

---

## Changelog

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
