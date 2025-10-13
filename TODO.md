# Temperature Monitoring Implementation TODO

## ✅ Completed Tasks
- [x] Enable ADC1 and CRC peripherals in CubeMX
- [x] Regenerate code from CubeMX
- [x] Merge ADC and CRC initialization into main.cpp
- [x] Fix ADC sampling time for temperature sensor (239.5 cycles)

## ✅ Recent Additions
- [x] Created `temperature_monitor.h` header file with full API
- [x] Created `temperature_monitor.cpp` implementation
  - Proper ADC initialization and calibration
  - Temperature conversion with STM32 formula
  - Protocol value encoding (+40°C offset)
  - Statistics tracking
- [x] Created `crc8.h` header file
- [x] Created `crc8.cpp` implementation
  - Direct calculation and table-based methods
  - CRC verification and append functions
  - Self-test with multiple test vectors

## ✅ Temperature Integration Complete!
- [x] Updated `can_manager.cpp` heartbeat format to match protocol
  - Changed signature from 0xAA55 to 0xAA
  - Implemented proper message structure:
    - Byte 0: Signature (0xAA)
    - Byte 1: Status
    - Byte 2: Error count
    - Byte 3: CAN RX count (TODO)
    - Byte 4: Temperature ✓
    - Byte 5: Switch changes (TODO)
    - Byte 6: Reserved
    - Byte 7: CRC8 ✓
- [x] Added temperature monitor to system
  - Declared global instance in main.cpp
  - Initialize in system_modules_init()
  - Read temperature every 1 second
  - Pass to can_manager via global pointer
- [x] Integrated CRC8 into heartbeat messages

## 🚧 Remaining Tasks

### Statistics Tracking
- [ ] Add CAN RX message count to can_manager
  - Increment counter in RX callback
  - Include in heartbeat byte 3
- [ ] Add switch change counter
  - Track in switch_monitor
  - Pass to can_manager for heartbeat byte 5

### Testing & Verification
- [ ] Test temperature reading accuracy
  - Verify ADC readings are reasonable
  - Check temperature conversion formula
  - Test at different temperatures
- [ ] Verify CRC8 calculation
  - Run crc8_self_test()
  - Capture actual CAN messages
  - Verify CRC matches expected values

## 📋 Future Enhancements
- [ ] Add temperature averaging/filtering
- [ ] Add over-temperature protection
- [ ] Add temperature to debug output
- [ ] Consider adding external temperature sensor support

## 🔧 Technical Notes

### STM32F103 Temperature Sensor
- Internal sensor on ADC channel 16
- Requires >10μs sampling time (239.5 cycles @ 12MHz ADC)
- Formula: Temperature (°C) = {(V25 - Vsense) / Avg_Slope} + 25
- Typical values:
  - V25 = 1.43V (voltage at 25°C)
  - Avg_Slope = 4.3mV/°C
  - ADC reference = 3.3V

### CRC8 Algorithm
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

### Clock Configuration
- System Clock: 72MHz (HSE 8MHz × PLL 9)
- APB2 Clock: 72MHz
- ADC Clock: 12MHz (APB2 ÷ 6)
- CAN Clock: 36MHz (APB1)