# Hardware Configuration Migration Guide

**Date:** 2025-10-27
**Author:** ril3y

---

## Overview

This guide explains how to migrate existing code to use the new centralized **`hardware_config.h`** file for all pin definitions and hardware-specific constants.

## Benefits

✅ **Single Source of Truth** - All pin definitions in one place
✅ **Easy Hardware Revisions** - Update one file, rebuild project
✅ **Compile-Time Validation** - Catch configuration errors at build time
✅ **Readable Code** - Use semantic names instead of raw GPIO definitions
✅ **Version Tracking** - Hardware revision clearly documented

---

## Migration Steps

### Step 1: Include hardware_config.h

Add this include to any file that uses GPIO pins or peripherals:

```c
#include "hardware_config.h"
```

### Step 2: Replace Raw Pin Definitions

**Before:**
```c
HAL_GPIO_WritePin(GPIOA, GPIO_PIN_0, GPIO_PIN_SET);  // Turn on LED
HAL_GPIO_ReadPin(GPIOB, GPIO_PIN_13);                // Read reverse switch
```

**After:**
```c
LED_CAN1_YELLOW_ON();                                // Turn on LED
SWITCH_REVERSE_SELECTED();                           // Read reverse switch
```

Or using the raw definitions:
```c
HW_SET_PIN(CAN_LED_1_Y_PORT, CAN_LED_1_Y_PIN);
HW_READ_PIN(REV_SW_PORT, REV_SW_PIN);
```

### Step 3: Replace Peripheral Definitions

**Before:**
```c
huart1.Instance = USART1;
huart1.Init.BaudRate = 19200;
```

**After:**
```c
huart1.Instance = MOTOR1_UART;
huart1.Init.BaudRate = MOTOR1_UART_BAUDRATE;
```

---

## Example Conversions

### LED Control

**Old Code:**
```c
// Turn on CAN LED 1 Green
HAL_GPIO_WritePin(GPIOA, GPIO_PIN_1, GPIO_PIN_SET);

// Turn off CAN LED 1 Green
HAL_GPIO_WritePin(GPIOA, GPIO_PIN_1, GPIO_PIN_RESET);

// Toggle CAN LED 1 Green
HAL_GPIO_TogglePin(GPIOA, GPIO_PIN_1);
```

**New Code:**
```c
// Turn on CAN LED 1 Green
LED_CAN1_GREEN_ON();

// Turn off CAN LED 1 Green
LED_CAN1_GREEN_OFF();

// Toggle CAN LED 1 Green
LED_CAN1_GREEN_TOGGLE();
```

### Switch Reading

**Old Code:**
```c
// Read brake switch state
GPIO_PinState brake_state = HAL_GPIO_ReadPin(GPIOB, GPIO_PIN_0);
if (brake_state == GPIO_PIN_SET) {
    // Brake pressed
}

// Read forward switch state
GPIO_PinState fwd_state = HAL_GPIO_ReadPin(GPIOB, GPIO_PIN_15);
if (fwd_state == GPIO_PIN_SET) {
    // Forward selected
}
```

**New Code:**
```c
// Read brake switch state
if (SWITCH_BRAKE_PRESSED()) {
    // Brake pressed
}

// Read forward switch state
if (SWITCH_FORWARD_SELECTED()) {
    // Forward selected
}
```

### Timer Configuration

**Old Code:**
```c
// Configure TIM3 Channel 2 for PA7 meter input
htim3.Instance = TIM3;
GPIO_InitStruct.Pin = GPIO_PIN_7;
GPIO_InitStruct.Mode = GPIO_MODE_AF_PP;
// ... more configuration
```

**New Code:**
```c
// Configure TIM3 Channel 2 for PA7 meter input
htim3.Instance = METER_M1_TIMER;
GPIO_InitStruct.Pin = METER_M1_PIN;
GPIO_InitStruct.Mode = GPIO_MODE_AF_PP;
GPIO_InitStruct.Alternate = METER_M1_TIMER_AF;
// ... more configuration
```

### UART Configuration

**Old Code:**
```c
// Initialize Motor 1 UART
huart1.Instance = USART1;
huart1.Init.BaudRate = 19200;
huart1.Init.WordLength = UART_WORDLENGTH_8B;
huart1.Init.StopBits = UART_STOPBITS_1;
huart1.Init.Parity = UART_PARITY_NONE;
```

**New Code:**
```c
// Initialize Motor 1 UART
huart1.Instance = MOTOR1_UART;
huart1.Init.BaudRate = MOTOR1_UART_BAUDRATE;
huart1.Init.WordLength = UART_WORDLENGTH_8B;
huart1.Init.StopBits = UART_STOPBITS_1;
huart1.Init.Parity = UART_PARITY_NONE;
```

---

## Files to Update

### Priority 1 (High Impact)

- [ ] **main.cpp** - GPIO initialization, peripheral configuration
- [ ] **switch_monitor.cpp** - Switch input reading
- [ ] **heartbeat_manager.cpp** - LED control
- [ ] **can_publisher.cpp** - CAN peripheral access
- [ ] **telemetry_manager.cpp** - UART and LED management

### Priority 2 (Medium Impact)

- [ ] **kelly_protocol.cpp** - UART baudrate references
- [ ] **uart_dma_handler.cpp** - UART peripheral configuration
- [ ] Future meter capture driver - Timer pin configuration

### Priority 3 (Low Impact / Future)

- [ ] **stm32f1xx_hal_msp.c** - HAL MSP initialization (if using raw pins)
- [ ] **stm32f1xx_it.c** - Interrupt handlers (if referencing pins directly)

---

## Hardware Revision Process

When creating a new hardware revision (e.g., v1.1, v2.0):

### Step 1: Update hardware_config.h

```c
// Update revision numbers
#define HARDWARE_REVISION_MAJOR     2
#define HARDWARE_REVISION_MINOR     0
#define HARDWARE_REVISION_STRING    "v2.0"
```

### Step 2: Update Changed Pin Definitions

Example: If METER_M1 moves from PA7 to PA8:

```c
/* Motor 1 Meter (Left Wheel) */
#define METER_M1_PIN                GPIO_PIN_8      // Changed from GPIO_PIN_7
#define METER_M1_PORT               GPIOA
#define METER_M1_MCU_PIN            18              // Changed from 17
#define METER_M1_TIMER              TIM3
#define METER_M1_TIMER_CHANNEL      TIM_CHANNEL_3   // Changed from TIM_CHANNEL_2
```

### Step 3: Rebuild Project

```bash
cmake --build --preset debug
```

### Step 4: Test Hardware

- Verify all pins function correctly
- Check LED indicators
- Test switch inputs
- Validate UART communication
- Confirm CAN bus operation

---

## Compile-Time Validation

The hardware_config.h file includes automatic validation:

```c
/* Ensure system clock is configured correctly */
#if MCU_SYSTEM_CLOCK_MHZ != 72
    #error "System clock must be 72MHz for proper CAN timing"
#endif

/* Ensure CAN baudrate is 500kbaud */
#if CAN_BAUDRATE != 500000
    #warning "CAN baudrate is not 500kbaud - verify timing configuration"
#endif

/* Ensure Kelly UART baudrate is 19200 */
#if MOTOR1_UART_BAUDRATE != 19200 || MOTOR2_UART_BAUDRATE != 19200
    #error "Kelly motor controller UART must be 19200 baud"
#endif
```

These checks will **catch configuration errors at compile time** before flashing to hardware.

---

## Runtime Hardware Information

You can query hardware information at runtime:

```c
#include "hardware_config.h"

void print_hardware_info(void) {
    const hardware_info_t *hw = hardware_get_info();

    printf("Hardware Revision: %s\n", hw->revision_string);
    printf("MCU: %s\n", hw->mcu_part_number);
    printf("System Clock: %lu Hz\n", hw->system_clock_hz);
    printf("CAN Baudrate: %lu baud\n", hw->can_baudrate);
}
```

---

## Best Practices

### DO ✅

- Always use semantic macros (e.g., `LED_CAN1_GREEN_ON()`)
- Use port/pin constants (e.g., `CAN_LED_1_G_PORT`, `CAN_LED_1_G_PIN`)
- Update `hardware_config.h` for hardware changes
- Document hardware revision in git commits
- Test all pin assignments after hardware revision

### DON'T ❌

- Don't use raw `GPIOA`, `GPIO_PIN_0` in application code
- Don't hardcode peripheral instances (`USART1` → use `MOTOR1_UART`)
- Don't hardcode baudrates (`19200` → use `MOTOR1_UART_BAUDRATE`)
- Don't skip compile-time validation checks
- Don't forget to update `HARDWARE_REVISION_STRING`

---

## Migration Checklist

- [ ] Add `#include "hardware_config.h"` to all relevant files
- [ ] Replace raw GPIO port/pin definitions with semantic constants
- [ ] Replace raw peripheral instances with hardware config constants
- [ ] Replace hardcoded baudrates with config constants
- [ ] Update LED control code to use LED macros
- [ ] Update switch reading code to use SWITCH macros
- [ ] Update timer configuration to use timer constants
- [ ] Build project and resolve any compilation errors
- [ ] Test all hardware functionality
- [ ] Update documentation to reference `hardware_config.h`
- [ ] Commit changes with descriptive message

---

## Example Pull Request Message

```
Add centralized hardware configuration (hardware_config.h)

- Created Core/Inc/hardware_config.h with all pin definitions
- Migrated LED control to use semantic macros
- Migrated switch inputs to use SWITCH_* macros
- Updated UART/CAN peripheral references
- Added compile-time validation for critical config
- Added runtime hardware info query function
- Updated PINOUT.md to reference hardware_config.h

Benefits:
- Single source of truth for pin definitions
- Easy hardware revision management
- Improved code readability
- Compile-time configuration validation

Hardware Revision: v1.0
Tested: CAN bus, UART, switches, LEDs, meter inputs
```

---

## Questions?

If you encounter issues during migration or have questions about the hardware configuration system:

1. Check this migration guide
2. Review `Core/Inc/hardware_config.h` comments
3. Refer to the hardware schematic
4. Check git history for migration examples

---

**END OF MIGRATION GUIDE**
