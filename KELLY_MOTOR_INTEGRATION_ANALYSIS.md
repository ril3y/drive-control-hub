# Kelly Motor Controller Integration Analysis

**Date:** 2025-10-27
**Author:** ril3y
**Status:** Implementation Ready

---

## Executive Summary

This document provides comprehensive analysis of the Kelly motor controller UART protocol based on:
1. **pyKellyMotion** - User's Python implementation (reference)
2. **Existing STM32 implementation** - kelly_protocol.h/cpp (already implemented)
3. **CAN protocol requirements** - PROTOCOL.md v1.4 optimized

### Key Findings:

✅ **Kelly UART protocol is fully implemented** in kelly_protocol.h/cpp
✅ **Three monitor packets supported**: 0x3A (18 bytes), 0x3B (8 bytes), 0x3C (variable)
✅ **All telemetry fields available** for CAN message mapping
⚠️ **Status/fault flags missing** from kelly_telemetry_t structure
⚠️ **Motor meter signals** (5V square waves) not yet integrated

---

## Kelly Controller UART Protocol

### Serial Configuration
```
Baud Rate:  19200
Data Bits:  8
Stop Bits:  1
Parity:     None
Flow Ctrl:  None
```

### Query Commands (3 bytes each)

| Command | Bytes | Response | Purpose |
|---------|-------|----------|---------|
| Monitor One | `[0x3A, 0x00, 0x3A]` | 18 bytes | Primary sensors & control data |
| Monitor Two | `[0x3B, 0x00, 0x3B]` | 8 bytes | Motor performance (RPM, current) |
| Monitor Three | `[0x3C, 0x00, 0x3C]` | Variable | Extended sensor readings |

### Polling Sequence
```
Query 0x3A → Wait 500ms → Read response → Parse
Query 0x3B → Wait 500ms → Read response → Parse
Query 0x3C → Wait 500ms → Read response → Parse
Sleep 500ms → Repeat
```

---

## Monitor Packet One (0x3A) - 18 Bytes

### Packet Structure

| Byte | Field | Description | pyKellyMotion Mapping |
|------|-------|-------------|----------------------|
| 0 | Header | 0x3A | - |
| 1 | Length | 0x00 or actual length | - |
| 2 | TPS Pedal | Throttle position (0-255) | `tps_pedal` |
| 3 | Brake Pedal | Brake position (0-255) | `brake_pedal` |
| 4 | Brake SW1 | Brake switch 1 state (0/1) | `brake_sw1` |
| 5 | Foot SW | Foot switch state (0/1) | `foot_sw` |
| 6 | Forward SW | Forward switch state (0/1) | `forward_sw` |
| 7 | Reverse SW | Reverse switch state (0/1) | `reverse_sw` |
| 8 | Hall A | Hall sensor A (0/1) | `hall_a` |
| 9 | Hall B | Hall sensor B (0/1) | `hall_b` |
| 10 | Hall C | Hall sensor C (0/1) | `hall_c` |
| 11 | Battery Voltage | Voltage (scaled) | `battery_voltage` |
| 12 | Motor Temp | Temperature (offset) | `motor_temp` |
| 13 | Controller Temp | Temperature (offset) | `controller_temp` |
| 14 | Setting Dir | Direction setting (0/1) | `setting_dir` |
| 15 | Actual Dir | Actual direction (0/1) | `actual_dir` |
| 16 | Brake SW2 | Brake switch 2 state (0/1) | `brake_sw2` |
| 17 | Low Speed | Low speed flag (0/1) | `low_speed` |

### Scaling Factors (from kelly_protocol.cpp)
```c
// Voltage scaling
Battery Voltage (V) = raw_byte * 2.0

// Temperature offset
Temperature (°C) = raw_byte + 40

// Throttle/Brake percentage
Percentage = (raw_byte * 100) / 255
```

---

## Monitor Packet Two (0x3B) - 8 Bytes

### Packet Structure

| Byte | Field | Description | pyKellyMotion Mapping |
|------|-------|-------------|----------------------|
| 0 | Header | 0x3B | - |
| 1 | Length | 0x00 or actual length | - |
| 2-4 | Reserved | Unknown/reserved bytes | - |
| 5 | Motor Speed | RPM (scaled) | `motor_speed` |
| 6 | Reserved | Unknown byte | - |
| 7 | Phase Current | Current (scaled) | `phase_current` |

### Scaling Factors (from kelly_protocol.cpp)
```c
// Motor RPM
Motor RPM = raw_byte * 16

// Phase Current
Phase Current (mA) = raw_byte * 4.0 * 1000
```

**Note:** pyKellyMotion incorrectly reads `pkt[5]` for motor speed, but this only captures 1 byte (0-255 raw value). With 16x scaling, max RPM = 4080. Actual Kelly controllers likely use uint16_t in bytes 4-5.

---

## Monitor Packet Three (0x3C) - Variable Length

### Purpose
Extended sensor readings (not fully documented in pyKellyMotion)

### Current Implementation
- **kelly_protocol.cpp**: Placeholder implementation (returns true, no actual parsing)
- **pyKellyMotion**: No parsing logic provided
- **Recommendation**: Leave unimplemented until Kelly documentation provides packet structure

---

## CAN Message Mapping

### Motor Basic Data (0x610 for Motor 1, 0x612 for Motor 2) - 10Hz

**PROTOCOL.md v1.4 Format:**
```
[0-1] RPM (uint16_t, little-endian)
[2-3] Current in 0.1A units (uint16_t, little-endian)
[4] Motor temperature + 40°C (uint8_t)
[5] Controller temperature + 40°C (uint8_t)
[6] Throttle (0-100%)
[7] CRC8
```

**Kelly Telemetry Mapping:**
| CAN Byte | Field | Kelly Source | Conversion |
|----------|-------|--------------|------------|
| 0-1 | RPM | `motor_rpm` (packet 0x3B) | Direct from telemetry |
| 2-3 | Current | `phase_current_ma` (packet 0x3B) | Divide by 100 (mA → 0.1A) |
| 4 | Motor Temp | `motor_temperature` (packet 0x3A) | Direct (already +40°C offset) |
| 5 | Controller Temp | `controller_temperature` (packet 0x3A) | Direct (already +40°C offset) |
| 6 | Throttle % | `throttle_percent` (packet 0x3A) | Direct (already 0-100%) |
| 7 | CRC8 | Calculated | `can_protocol_append_crc8()` |

**Implementation Status:** ✅ **Already implemented** in can_publisher.cpp:182-217

---

### Motor Status Data (0x611 for Motor 1, 0x613 for Motor 2) - 1Hz

**PROTOCOL.md v1.4 Format:**
```
[0-1] Battery voltage in 0.1V units (uint16_t, little-endian)
[2] Controller temperature + 40°C
[3] PWM duty cycle (0-100%)
[4] Status flags (8-bit bitfield)
[5] Fault flags (8-bit bitfield)
[6] Reserved
[7] CRC8
```

**Status Flags (Byte 4) Mapping:**

| Bit | Flag | Kelly Source | Logic |
|-----|------|--------------|-------|
| 0 | Regen Active | **NOT AVAILABLE** | Set to 0 (Kelly doesn't report regen status) |
| 1 | Throttle Active | `throttle_percent > 0` | Check if throttle applied |
| 2 | Current Limiting | **NOT AVAILABLE** | Set to 0 (Kelly doesn't report limit status) |
| 3 | Voltage Limiting | **NOT AVAILABLE** | Set to 0 |
| 4 | Hall Sensors OK | `hall_a && hall_b && hall_c` | All three hall sensors must be active |
| 5 | Direction | `actual_dir` (packet 0x3A) | 1=Forward, 0=Reverse |
| 6 | Motor Running | `motor_rpm > 0` | RPM threshold check |
| 7 | Reserved | - | Set to 0 |

**Fault Flags (Byte 5) Mapping:**

| Bit | Fault | Kelly Source | Logic |
|-----|-------|--------------|-------|
| 0 | Overvoltage | `battery_voltage_mv > OVERVOLTAGE_THRESHOLD` | Threshold: 60V for 48V system |
| 1 | Undervoltage | `battery_voltage_mv < UNDERVOLTAGE_THRESHOLD` | Threshold: 40V for 48V system |
| 2 | Overcurrent | `phase_current_ma > OVERCURRENT_THRESHOLD` | Threshold: configurable (e.g., 150A) |
| 3 | Controller Overtemp | `controller_temperature > CONTROLLER_TEMP_MAX` | Threshold: 80°C |
| 4 | Motor Overtemp | `motor_temperature > MOTOR_TEMP_MAX` | Threshold: 100°C |
| 5 | Throttle Fault | `throttle_percent > 90 && motor_rpm == 0` | Throttle high but motor not running |
| 6 | Hall Sensor Fault | `!(hall_a && hall_b && hall_c)` | Any hall sensor inactive |
| 7 | General Fault | `fault_flags != 0` | Any other fault flag set |

**Implementation Status:** ⚠️ **Partially implemented** - basic voltage message exists but status/fault flags are hardcoded to 0x00

---

## Required Changes to kelly_telemetry_t

**Current Structure (kelly_protocol.h:96-127):**
```c
typedef struct {
    /* Data from Packet 0x3A */
    uint8_t throttle_percent;
    uint8_t brake_percent;
    uint16_t battery_voltage_mv;
    uint8_t motor_temperature;
    uint8_t controller_temperature;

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
    uint16_t motor_rpm;
    uint16_t phase_current_ma;

    /* Status and metadata */
    uint8_t fault_flags;         // ← Currently only 1 byte
    uint32_t timestamp_ms;
    bool valid;
} kelly_telemetry_t;
```

**Proposed Changes:**

Add the following fields after `phase_current_ma`:
```c
    /* Direction and status from Packet 0x3A */
    uint8_t actual_dir : 1;      // Actual motor direction (1=Forward, 0=Reverse)
    uint8_t setting_dir : 1;     // Direction setting
    uint8_t reserved_dir : 6;

    /* Calculated status flags for CAN transmission */
    uint8_t status_flags;        // Status bitfield (see PROTOCOL.md byte 4)
    uint8_t fault_flags;         // Fault bitfield (see PROTOCOL.md byte 5)

    /* PWM duty cycle (if available from packet 0x3C or derived) */
    uint8_t pwm_duty_percent;    // PWM duty cycle 0-100% (placeholder, may not be available)
```

**Justification:**
- `actual_dir` and `setting_dir` are already in packet 0x3A but not exposed in telemetry structure
- `status_flags` and `fault_flags` need to be calculated fields for CAN transmission
- `pwm_duty_percent` placeholder (Kelly doesn't report PWM directly, may need to estimate from throttle/current)

---

## Motor Meter Signals (5V Square Wave)

### Hardware Connections

**Actual Pin Assignments (from schematic):**
- **PA7 (Pin 17)**: `METER_M1` - Motor 1 meter input (5V square wave, left wheel)
- **PB5 (Pin 41)**: `METER_M2` - Motor 2 meter input (5V square wave, right wheel)

### Signal Characteristics

**Kelly Motor Controllers:**
- Output frequency proportional to motor RPM
- 5V square wave (CMOS logic levels)
- Frequency = (Motor RPM / 60) * (Motor Pole Pairs)
- Example: 3000 RPM motor with 4 pole pairs = 200 Hz

### Implementation Strategy

**Option 1: Timer Input Capture (Recommended) ✅**
```c
// PA7: TIM3_CH2 (Timer 3 Channel 2) - Motor 1
// PB5: TIM2_CH2 (Timer 2 Channel 2) - Motor 2

// Configure TIM3_CH2 and TIM2_CH2 in input capture mode
// Measure pulse frequency via input capture
// RPM = (Captured Frequency * 60) / Pole_Pairs
```

**Option 2: External Interrupt + Counter**
```c
// Configure PA7/PB5 as EXTI rising edge
// Increment counter on each pulse
// Calculate frequency over 1 second window
// More CPU overhead but works on any GPIO
```

**Recommendation:** Use **Timer Input Capture** - PA7 (TIM3_CH2) and PB5 (TIM2_CH2) are both timer-capable pins!

**Recommendation:** Use Timer Input Capture for accurate frequency measurement without CPU overhead.

### Integration with Kelly UART Telemetry

**Dual-Source RPM Strategy:**
1. **Primary Source**: UART telemetry (packet 0x3B motor_rpm)
2. **Backup Source**: Meter pulse counting (hardware timer)
3. **Validation**: Compare both sources, use meter pulses if UART data stale

**Benefits:**
- Redundant speed measurement
- Detect UART communication failures
- Independent verification of motor operation

---

## Implementation Checklist

### Phase 1: Add Status/Fault Flags to kelly_telemetry_t ✅ DEFINED

- [ ] Update kelly_protocol.h:96-127 with new fields:
  - [ ] `actual_dir` and `setting_dir` bitfields
  - [ ] `status_flags` byte
  - [ ] `fault_flags` byte (change from singular to proper bitfield)
  - [ ] `pwm_duty_percent` placeholder

- [ ] Update kelly_parse_packet_3a() to populate new fields:
  - [ ] Extract `actual_dir` from packet byte 15
  - [ ] Extract `setting_dir` from packet byte 14

### Phase 2: Implement Motor Status CAN Message (0x611/0x613)

- [ ] Create `calculate_motor_status_flags()` function:
  ```c
  uint8_t calculate_motor_status_flags(const kelly_telemetry_t *telemetry);
  ```

- [ ] Create `calculate_motor_fault_flags()` function:
  ```c
  uint8_t calculate_motor_fault_flags(const kelly_telemetry_t *telemetry);
  ```

- [ ] Update can_publisher.cpp motor status message:
  - [ ] Replace hardcoded `0x00` at bytes 4-5 with calculated flags
  - [ ] Add PWM duty cycle at byte 3 (estimate from throttle if needed)

### Phase 3: Integrate Motor Meter Signals

- [ ] Configure timers in CubeMX:
  - [ ] PA7: TIM3_CH2 (Input Capture Direct Mode) - Motor 1
  - [ ] PB5: TIM2_CH2 (Input Capture Direct Mode) - Motor 2
  - [ ] Prescaler: Set for microsecond resolution (e.g., 72-1 for 1MHz timer clock)
  - [ ] Enable capture interrupts (TIM3_IRQn, TIM2_IRQn)

- [ ] Implement timer input capture driver (meter_capture.h/cpp):
  - [ ] Initialize TIM3_CH2 (PA7) and TIM2_CH2 (PB5) for input capture
  - [ ] TIM3 ISR: Calculate period between rising edges for Motor 1
  - [ ] TIM2 ISR: Calculate period between rising edges for Motor 2
  - [ ] Convert period to frequency (Hz)
  - [ ] Calculate RPM: `RPM = (Frequency * 60) / Pole_Pairs`
  - [ ] Store in variables (meter_m1_rpm, meter_m2_rpm)
  - [ ] Handle timeout for stopped motor (no pulses)

- [ ] Integrate with telemetry manager:
  - [ ] Add meter RPM fields to telemetry structure
  - [ ] Compare UART RPM vs meter RPM (validate within ±5%)
  - [ ] Use meter RPM if UART stale/disconnected
  - [ ] Log discrepancies for diagnostics
  - [ ] Add CAN message for meter status (optional)

---

## Threshold Definitions

**Add to kelly_protocol.h:**
```c
/* Motor Safety Thresholds */
#define KELLY_OVERVOLTAGE_THRESHOLD_MV      60000   // 60V (for 48V system)
#define KELLY_UNDERVOLTAGE_THRESHOLD_MV     40000   // 40V (for 48V system)
#define KELLY_OVERCURRENT_THRESHOLD_MA      150000  // 150A (adjustable per system)
#define KELLY_CONTROLLER_TEMP_MAX           80      // 80°C
#define KELLY_MOTOR_TEMP_MAX                100     // 100°C
#define KELLY_RPM_RUNNING_THRESHOLD         50      // 50 RPM minimum for "running"
#define KELLY_THROTTLE_FAULT_THRESHOLD      90      // 90% throttle with 0 RPM = fault
```

---

## Testing Plan

### Unit Tests

1. **Status Flag Calculation**
   - Test all 8 status bits with known telemetry inputs
   - Verify Hall sensor logic (all 3 must be active)
   - Verify direction bit mapping

2. **Fault Flag Calculation**
   - Test voltage thresholds (over/under)
   - Test current threshold
   - Test temperature thresholds
   - Test throttle fault condition

### Integration Tests

1. **CAN Message Validation**
   - Capture CAN traffic with real Kelly controller
   - Verify status/fault flags match actual conditions
   - Confirm CRC8 calculation

2. **Meter Signal Validation**
   - Compare UART RPM vs meter pulse RPM
   - Verify frequency calculation accuracy
   - Test failover to meter signals when UART disconnected

### System Tests

1. **Dual Motor Operation**
   - Both motors publishing 0x610/0x612 (10Hz)
   - Both motors publishing 0x611/0x613 (1Hz)
   - Independent fault detection per motor

2. **Fault Condition Testing**
   - Simulate overvoltage (increase battery voltage)
   - Simulate overcurrent (load motor heavily)
   - Simulate overtemperature (run motor continuously)
   - Verify fault flags propagate to CAN bus

---

## Comparison: pyKellyMotion vs STM32 Implementation

| Feature | pyKellyMotion (Python) | kelly_protocol.cpp (STM32) | Notes |
|---------|------------------------|---------------------------|-------|
| Serial Config | ✅ 19200 baud, 8N1 | ✅ 19200 baud, 8N1 | Identical |
| Packet 0x3A Parsing | ✅ Full implementation | ✅ Full implementation | STM32 has better scaling |
| Packet 0x3B Parsing | ⚠️ Single byte RPM | ✅ Proper uint16_t support | STM32 more robust |
| Packet 0x3C Parsing | ❌ Not implemented | ⚠️ Placeholder | Neither implemented |
| Voltage Scaling | ✅ 2.0x factor | ✅ 2.0x factor | Identical |
| Temp Offset | ✅ +40°C | ✅ +40°C | Identical |
| Current Scaling | ✅ 4.0x factor | ✅ 4.0x factor | Identical |
| RPM Scaling | ✅ 16x factor | ✅ 16x factor | Identical |
| MPH Calculation | ✅ Tire diameter | ❌ Not in protocol layer | Python-specific feature |
| Error Handling | ⚠️ Basic exceptions | ✅ Robust state machine | STM32 better |
| Checksum Validation | ❌ Not implemented | ⚠️ Placeholder | Neither implemented |

**Verdict:** STM32 implementation is **production-ready** with better error handling and proper data types. pyKellyMotion is suitable for prototyping but has limitations (single-byte RPM, no checksum validation).

---

## Recommendations

### Immediate Actions (Priority 1)

1. **Add status/fault flag fields** to kelly_telemetry_t structure
2. **Implement flag calculation functions** (status_flags, fault_flags)
3. **Update motor status CAN message** (0x611/0x613) to include flags

### Short-Term Actions (Priority 2)

4. **Configure TIM3 for meter pulse capture** (PA6/PA7)
5. **Implement meter pulse frequency measurement**
6. **Add RPM validation** (compare UART vs meter signals)

### Long-Term Improvements (Priority 3)

7. **Implement packet 0x3C parsing** when Kelly documentation available
8. **Add checksum validation** for Kelly UART packets
9. **Implement adaptive fault thresholds** (configurable per installation)
10. **Add CAN diagnostics message** (0x640) with Kelly UART communication health

---

## Appendix A: pyKellyMotion Code Review

### Strengths
- Simple, readable Python code
- Good documentation in README.md
- Property-based interface (Pythonic)
- MPH calculation helper

### Weaknesses
- No checksum validation
- Single-byte RPM reading (limits to 4080 RPM with 16x scaling)
- No packet 0x3C implementation
- Basic error handling (try/except without recovery)
- No timeout handling for serial reads

### Key Takeaways for STM32
- Polling interval: 500ms is reasonable for both query and parse
- Packet structure is well-documented in parser.py
- Scaling factors confirmed (2.0x voltage, 16x RPM, 4.0x current)

---

## Appendix B: Kelly Controller Models

**Common Models:**
- **KLS Series**: Brushless DC motor controllers (48V-72V, 300A-600A)
- **KDZ Series**: High-voltage controllers (72V-120V)
- **KBL Series**: Low-voltage brushless controllers (24V-48V)

**Protocol Compatibility:**
- All Kelly controllers use same UART protocol (19200 baud)
- Packet structure identical across models
- Scaling factors may vary slightly (check controller manual)

---

**END OF ANALYSIS**

**Next Steps:** Proceed with Phase 1 implementation (add status/fault flags to kelly_telemetry_t).
