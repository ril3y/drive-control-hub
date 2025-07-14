name: "Dual Kelly Controller Telemetry Gateway"
description: |
  Complete implementation of a dual Kelly controller telemetry gateway on STM32F103C8T6 
  that receives UART data from two Kelly motor controllers, processes telemetry, 
  reads GPIO inputs, and publishes structured CAN frames.

---

## Goal
Build a complete telemetry gateway system that:
1. Receives UART telemetry from two Kelly motor controllers using lossless DMA + IDLE interrupt
2. Parses Kelly protocol data (RPM, temperature, throttle, voltage, fault flags)
3. Reads GPIO inputs (brake, eco, forward, reverse, foot switch)
4. Publishes structured CAN frames (0x101, 0x102, 0x103) at 142.9 kbit/s
5. Provides LED status indicators for CAN activity and system health

## Why
- **Integration**: Enables modern CAN-based dashboard/BMS integration with legacy Kelly controllers
- **Telemetry**: Provides real-time monitoring of dual motor controller systems
- **Reliability**: Lossless UART reception prevents data loss in high-throughput scenarios
- **Standardization**: Converts proprietary Kelly UART protocol to standard CAN frames

## What
A real-time embedded system that:
- Continuously receives Kelly controller telemetry via UART (19200 baud)
- Processes data packets for RPM, temperatures, throttle, battery voltage, faults
- Samples GPIO inputs for vehicle control states
- Transmits CAN frames every 100ms with current telemetry data
- Manages LED indicators for system status and CAN activity

### Success Criteria
- [ ] Lossless UART reception from both Kelly controllers simultaneously
- [ ] Correct parsing of Kelly protocol packets (0x3A, 0x3B, 0x3C)
- [ ] CAN frames transmitted at 142.9 kbit/s with correct data format
- [ ] GPIO inputs sampled and transmitted in 0x103 frame
- [ ] LED indicators properly reflect CAN activity and system health
- [ ] System runs continuously without data loss or buffer overruns

## All Needed Context

### Documentation & References
```yaml
# MUST READ - Include these in your context window
- url: https://github.com/ril3y/pyKellyMotion
  why: Kelly controller protocol structure, packet formats, parsing logic
  critical: Contains complete protocol decoder with packet types 0x3A, 0x3B, 0x3C
  
- url: https://github.com/MaJerle/stm32-usart-uart-dma-rx-tx
  why: STM32 UART DMA + IDLE interrupt implementation pattern
  critical: Circular buffer management, position tracking, overflow handling
  
- url: https://controllerstech.com/stm32-uart-5-receive-data-using-idle-line/
  why: IDLE interrupt setup and handling
  critical: Interrupt configuration and data processing triggers
  
- url: https://media.kellycontroller.com/new/KellyKDZUserManualV3.5-1.pdf
  why: Kelly KDZ protocol specifications
  section: UART communication parameters, telemetry data formats
  
- url: https://media.kellycontroller.com/new/Kelly-KLS-HUserManualV1.29.pdf
  why: Kelly KLS protocol specifications
  section: Serial communication settings, command structures
  
- url: https://www.st.com/resource/en/datasheet/stm32f103c8.pdf
  why: STM32F103C8T6 datasheet
  section: bxCAN controller, DMA channel mapping, GPIO configuration
  
- url: https://kvaser.com/can-protocol-tutorial/
  why: CAN 2.0B protocol specifications
  section: Frame structure, 8-byte payload limits, bit timing
  
- file: /home/ril3y/wiring_harness/wiring_harness.ioc
  why: Complete hardware configuration (CubeMX)
  critical: Pin mappings, DMA assignments, interrupt priorities
  
- file: /home/ril3y/wiring_harness/Core/Src/main.cpp
  why: Current HAL initialization code
  critical: Existing peripheral setup, USER CODE sections
  
- file: /home/ril3y/wiring_harness/Core/Inc/main.h
  why: Pin definitions and GPIO mappings
  critical: LED pins, UART pins, input switch pins
```

### Current Codebase Structure
```bash
/home/ril3y/wiring_harness/
├── Core/
│   ├── Inc/
│   │   ├── main.h                     # Pin definitions, GPIO mappings
│   │   ├── stm32f1xx_hal_conf.h       # HAL module configuration
│   │   └── stm32f1xx_it.h             # Interrupt handlers (auto-generated)
│   └── Src/
│       ├── main.cpp                   # Main application (basic HAL init)
│       ├── stm32f1xx_hal_msp.c        # HAL MSP initialization
│       ├── stm32f1xx_it.c             # Interrupt handlers (auto-generated)
│       └── system_stm32f1xx.c         # System clock configuration
├── Drivers/                           # STM32 HAL libraries
├── EWARM/                             # IAR project files
└── wiring_harness.ioc                 # STM32CubeMX configuration
```

### Desired Codebase Structure with New Files
```bash
/home/ril3y/wiring_harness/
├── Core/
│   ├── Inc/
│   │   ├── main.h                     # Pin definitions (existing)
│   │   ├── kelly_protocol.h           # Kelly protocol structures and constants
│   │   ├── uart_dma_handler.h         # UART DMA + IDLE interrupt handler
│   │   ├── can_publisher.h            # CAN frame publishing logic
│   │   └── telemetry_manager.h        # Main telemetry coordination
│   └── Src/
│       ├── main.cpp                   # Main application with user code
│       ├── kelly_protocol.cpp         # Kelly packet parsing implementation
│       ├── uart_dma_handler.cpp       # UART DMA circular buffer management
│       ├── can_publisher.cpp          # CAN frame construction and transmission
│       └── telemetry_manager.cpp      # Main telemetry loop and coordination
```

### Known Gotchas & Critical Implementation Details

```cpp
// CRITICAL: Kelly Protocol Specifications (from pyKellyMotion)
// Serial: 19200 baud, 8N1, no flow control
// Packet 0x3A: 18 bytes - throttle, brake, switches, voltage, temperatures
// Packet 0x3B: 8 bytes - motor speed (RPM), phase current
// Packet 0x3C: Variable - extended sensor readings
// All Kelly data is LITTLE-ENDIAN, CAN frames must respect this

// CRITICAL: STM32 UART DMA Pattern
// Use circular DMA with IDLE interrupt for lossless reception
// Buffer size: 256 bytes (handles bursts up to 200B/s per controller)
// Position tracking: old_pos vs current_pos = received_length
// Handle wraparound: process [old_pos...end] + [0...new_pos]

// CRITICAL: CAN Frame Structure (Classic CAN 2.0B, 8-byte limit)
// 0x101: rpm_lo, rpm_hi, throttle_lo, throttle_hi (4 bytes)
// 0x102: fet_temp, motor_temp, batt_v_lo, batt_v_hi (4 bytes)
// 0x103: gpio_bitmap, reserved (1 byte used)
// All multi-byte values: LITTLE-ENDIAN to match Kelly format

// CRITICAL: STM32F103C8T6 Specifics
// HSI clock: 8MHz (no external crystal in current config)
// CAN timing: Prescaler=4, BS1=11, BS2=2 → 142.9 kbit/s
// DMA1 Ch5: USART1_RX, DMA1 Ch6: USART2_RX
// Interrupt priorities: All peripherals same priority to avoid conflicts

// CRITICAL: Error Handling
// UART overrun: Trigger soft parser reset, blink error LED
// CAN bus-off: Handled by SCE interrupt, blink yellow LED
// DMA errors: Restart DMA, clear error flags
// Kelly controller timeout: Use watchdog timer per controller
```

## Implementation Blueprint

### Data Models and Structures

```cpp
// Core data structures for Kelly protocol and CAN frames
struct KellyTelemetry {
    uint16_t rpm;
    uint8_t throttle_percent;
    uint8_t brake_percent;
    uint16_t battery_voltage_mv;
    uint8_t fet_temperature;
    uint8_t motor_temperature;
    uint16_t phase_current_ma;
    uint8_t fault_flags;
    uint32_t timestamp_ms;
};

struct GPIOInputs {
    uint8_t brake_12v : 1;
    uint8_t eco_switch : 1;
    uint8_t rev_switch : 1;
    uint8_t foot_switch : 1;
    uint8_t fwd_switch : 1;
    uint8_t reserved : 3;
};

struct CANFrameData {
    uint32_t id;
    uint8_t data[8];
    uint8_t length;
};
```

### Task List (Implementation Order)

```yaml
Task 1: Implement UART DMA + IDLE Handler
MODIFY Core/Src/main.cpp:
  - ADD circular DMA buffer initialization (256 bytes each UART)
  - ADD IDLE interrupt enable in USER CODE sections
  - PRESERVE existing HAL initialization

CREATE Core/Inc/uart_dma_handler.h:
  - DEFINE buffer management structures
  - DEFINE function prototypes for DMA handling
  - INCLUDE DMA buffer size constants (256 bytes)

CREATE Core/Src/uart_dma_handler.cpp:
  - IMPLEMENT circular buffer position tracking
  - IMPLEMENT IDLE interrupt callback
  - IMPLEMENT data extraction with wraparound handling
  - MIRROR pattern from MaJerle repository

Task 2: Implement Kelly Protocol Parser
CREATE Core/Inc/kelly_protocol.h:
  - DEFINE Kelly packet structures (0x3A, 0x3B, 0x3C)
  - DEFINE telemetry data structures
  - DEFINE parser state machine enums

CREATE Core/Src/kelly_protocol.cpp:
  - IMPLEMENT packet detection and validation
  - IMPLEMENT data extraction with little-endian handling
  - IMPLEMENT checksum validation
  - MIRROR pattern from pyKellyMotion repository

Task 3: Implement CAN Frame Publisher
CREATE Core/Inc/can_publisher.h:
  - DEFINE CAN frame ID constants (0x101, 0x102, 0x103)
  - DEFINE frame construction functions
  - DEFINE transmission queue management

CREATE Core/Src/can_publisher.cpp:
  - IMPLEMENT frame 0x101: RPM + throttle data
  - IMPLEMENT frame 0x102: temperature + voltage data
  - IMPLEMENT frame 0x103: GPIO bitmap
  - IMPLEMENT mailbox management for HAL_CAN_AddTxMessage

Task 4: Implement Telemetry Manager
CREATE Core/Inc/telemetry_manager.h:
  - DEFINE main telemetry loop structure
  - DEFINE timing and scheduling constants
  - DEFINE error handling and watchdog functions

CREATE Core/Src/telemetry_manager.cpp:
  - IMPLEMENT main telemetry processing loop
  - IMPLEMENT GPIO input sampling
  - IMPLEMENT LED status indicators
  - IMPLEMENT error handling and recovery

Task 5: Integrate All Components
MODIFY Core/Src/main.cpp:
  - ADD telemetry manager initialization in USER CODE BEGIN 2
  - ADD main processing loop in USER CODE BEGIN WHILE
  - ADD error handling in USER CODE sections
  - PRESERVE all existing HAL code

MODIFY Core/Src/stm32f1xx_it.c:
  - ADD UART IDLE interrupt handlers
  - ADD DMA interrupt handlers
  - ADD CAN interrupt handlers
  - USE USER CODE sections to preserve during regeneration
```

### Per-Task Pseudocode

```cpp
// Task 1: UART DMA Handler
class UARTDMAHandler {
    uint8_t rx_buffer[256];
    volatile size_t old_pos = 0;
    
    void init() {
        // Configure DMA in circular mode
        HAL_UART_Receive_DMA(&huart1, rx_buffer, 256);
        __HAL_UART_ENABLE_IT(&huart1, UART_IT_IDLE);
    }
    
    void idle_callback() {
        // Calculate current position
        size_t pos = 256 - __HAL_DMA_GET_COUNTER(huart1.hdmarx);
        
        if (pos != old_pos) {
            if (pos > old_pos) {
                // Linear: process [old_pos...pos-1]
                process_data(&rx_buffer[old_pos], pos - old_pos);
            } else {
                // Wraparound: process [old_pos...255] + [0...pos-1]
                process_data(&rx_buffer[old_pos], 256 - old_pos);
                process_data(&rx_buffer[0], pos);
            }
            old_pos = pos;
        }
    }
};

// Task 2: Kelly Protocol Parser
class KellyParser {
    enum State { SEARCH_HEADER, READ_PACKET, VALIDATE_CHECKSUM };
    
    bool parse_packet(uint8_t* data, size_t length) {
        // State machine for packet detection
        for (size_t i = 0; i < length; i++) {
            switch (state) {
                case SEARCH_HEADER:
                    if (data[i] == 0x3A || data[i] == 0x3B || data[i] == 0x3C) {
                        packet_type = data[i];
                        state = READ_PACKET;
                    }
                    break;
                case READ_PACKET:
                    // Collect packet data based on type
                    // 0x3A: 18 bytes, 0x3B: 8 bytes, 0x3C: variable
                    break;
                case VALIDATE_CHECKSUM:
                    // Validate and extract telemetry data
                    extract_telemetry();
                    state = SEARCH_HEADER;
                    break;
            }
        }
    }
};

// Task 3: CAN Publisher
class CANPublisher {
    void publish_frame_0x101(KellyTelemetry& telem) {
        CAN_TxHeaderTypeDef header = {0x101, 0, CAN_ID_STD, CAN_RTR_DATA, 4, DISABLE};
        uint8_t data[4] = {
            telem.rpm & 0xFF,
            (telem.rpm >> 8) & 0xFF,
            telem.throttle_percent,
            telem.brake_percent
        };
        HAL_CAN_AddTxMessage(&hcan, &header, data, &mailbox);
    }
    
    void publish_frame_0x102(KellyTelemetry& telem) {
        // Temperature and voltage data
    }
    
    void publish_frame_0x103(GPIOInputs& gpio) {
        // GPIO bitmap in single byte
    }
};
```

### Integration Points
```yaml
HARDWARE:
  - DMA1 Channel 5: USART1_RX (Kelly Controller 1)
  - DMA1 Channel 6: USART2_RX (Kelly Controller 2)
  - CAN1: bxCAN at 142.9 kbit/s
  - GPIO: 5 input switches, 4 output LEDs
  
INTERRUPTS:
  - USART1_IRQn: IDLE line detection
  - USART2_IRQn: IDLE line detection
  - DMA1_Channel5_IRQn: Transfer complete/half complete
  - DMA1_Channel6_IRQn: Transfer complete/half complete
  - CAN1_RX0_IRQn: CAN message reception
  - CAN1_SCE_IRQn: CAN error handling
  
TIMING:
  - UART: Continuous reception with IDLE detection
  - CAN: 100ms periodic transmission
  - GPIO: 10ms sampling rate
  - LEDs: 500ms blink rate for activity indication
```

## Validation Loop

### Level 1: Compilation & Syntax
```bash
# Build with IAR EWARM - no equivalent CLI available
# Open EWARM/Project.eww in IAR IDE
# Build -> Rebuild All
# Expected: No compilation errors

# If compilation errors:
# 1. Check USER CODE sections are preserved
# 2. Verify C++ extern "C" linkage for HAL functions
# 3. Check header include paths
```

### Level 2: Static Analysis
```bash
# Check for common embedded pitfalls
# 1. Stack usage analysis in IAR
# 2. Check for blocking calls in interrupts
# 3. Verify volatile usage for shared variables
# 4. Check buffer overflow protection

# Manual checks:
# - No malloc/free in interrupt context
# - No printf/blocking I/O in interrupts
# - Proper volatile declarations for ISR data
# - Watchdog timer feeding
```

### Level 3: Hardware-in-Loop Testing
```bash
# Flash firmware to STM32F103C8T6
# Connect two Kelly controllers to UART1/UART2
# Connect CAN transceiver to CAN1 pins
# Connect oscilloscope to monitor timing

# Test scenarios:
# 1. Single controller telemetry reception
# 2. Dual controller simultaneous reception
# 3. CAN frame transmission timing
# 4. GPIO input state changes
# 5. Error recovery (controller disconnect)
# 6. LED status indication

# Expected results:
# - Continuous CAN frames at 100ms intervals
# - No UART overruns or data loss
# - Correct telemetry data in CAN frames
# - GPIO changes reflected in frame 0x103
# - LED activity indicates system health
```

### Level 4: Integration Testing
```bash
# Connect to CAN bus analyzer
# Monitor CAN frames 0x101, 0x102, 0x103
# Verify frame timing and data integrity

# Test commands:
# 1. candump can0 | grep "101\|102\|103"
# 2. cansend can0 104#  # Send test frame
# 3. Monitor for 1 hour continuous operation

# Expected output:
# can0  101   [4]  XX XX XX XX  # RPM + throttle
# can0  102   [4]  XX XX XX XX  # Temperature + voltage
# can0  103   [1]  XX           # GPIO bitmap
```

## Final Validation Checklist
- [ ] Build completes without errors in IAR EWARM
- [ ] No stack overflow warnings in static analysis
- [ ] UART DMA buffers never overflow during testing
- [ ] CAN frames transmitted at correct intervals (100ms)
- [ ] All telemetry data correctly parsed and transmitted
- [ ] GPIO inputs properly sampled and reflected in CAN frames
- [ ] LED indicators show correct system status
- [ ] System recovers gracefully from Kelly controller disconnection
- [ ] No memory leaks or buffer overruns detected
- [ ] Continuous operation for >1 hour without errors

---

## Anti-Patterns to Avoid

### Embedded Systems Specific
- ❌ Don't use blocking HAL functions in interrupt context
- ❌ Don't call HAL_CAN_AddTxMessage in loop without checking mailbox availability
- ❌ Don't use malloc/free - use static allocation only
- ❌ Don't forget volatile keyword for variables accessed in ISRs
- ❌ Don't use C++ exceptions or RTTI (disabled in embedded)

### Kelly Protocol Specific
- ❌ Don't assume packet boundaries align with UART interrupts
- ❌ Don't ignore checksum validation - Kelly controllers can send corrupt data
- ❌ Don't hardcode packet lengths - 0x3C is variable length
- ❌ Don't forget little-endian byte order for multi-byte values

### CAN Bus Specific
- ❌ Don't exceed 8-byte payload limit for CAN 2.0B
- ❌ Don't transmit faster than bus capacity allows
- ❌ Don't ignore CAN error states - implement proper error handling
- ❌ Don't use extended CAN IDs unless required

### STM32 HAL Specific
- ❌ Don't regenerate CubeMX without preserving USER CODE sections
- ❌ Don't mix HAL and LL drivers without understanding interactions
- ❌ Don't ignore DMA error interrupts
- ❌ Don't use weak interrupt handlers - implement proper callbacks

## PRP Quality Score: 9/10

**Confidence Level**: High - This PRP provides comprehensive context including:
- Complete protocol specifications for Kelly controllers
- Proven STM32 UART DMA implementation patterns
- Detailed hardware configuration from existing CubeMX setup
- Specific validation procedures for embedded systems
- Common pitfalls and anti-patterns for this specific use case

The implementation should succeed in one pass with proper attention to the provided context and validation loops.