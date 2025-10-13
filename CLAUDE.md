# CLAUDE.md

This file provides guidance to Claude Code (claude.ai/code) when working with code in this repository.

## Project Overview

This is an STM32F103C8T6 microcontroller project for a vehicle wiring harness controller. It uses:
- **MCU**: STM32F103C8T6 (ARM Cortex-M3)
- **Language**: C++ (with STM32 HAL wrapped in extern "C")
- **Framework**: STM32 HAL (Hardware Abstraction Layer)
- **IDE**: Visual Studio Code with CMake
- **Configuration Tool**: STM32CubeMX

## Key Features

- **CAN bus communication**: 500kbaud (CAN_MODE_NORMAL) with proper filter configuration
- **Dual UART interfaces**: USART1/USART2 with DMA for Kelly controller telemetry
- **Vehicle control inputs**: Forward, Reverse, Eco mode, Foot switch, Brake (GPIO)
- **LED status indicators**: CAN activity, system health, controller connectivity
- **Telemetry manager**: Real-time processing of Kelly controller data with CAN publishing
- **System clock**: 72MHz (HSE 8MHz + PLL x9) for optimal CAN timing

## Build Commands

### CMake with GCC ARM
```bash
# Configure with preset
cmake --preset debug

# Build
cmake --build --preset debug

# Flash firmware
cube programmer -c port=swd -d build/debug/wiring_harness.bin 0x08000000 -v -rst

# Or use VS Code tasks (Ctrl+Shift+P -> "Tasks: Run Task")
# - CMake: Configure
# - CMake: Build
```

### Note on Toolchain
This project uses CMake with GCC ARM toolchain. STM32CubeMX generates the base HAL code, and CMake handles the build process.

## Project Structure

- `/Core/`: Application code
  - `Src/`: Source files (main.cpp, telemetry manager, CAN publisher, UART handlers)
  - `Inc/`: Headers (main.h, HAL config, interrupts, telemetry headers)
- `/Drivers/`: STM32 HAL and CMSIS libraries
- `/.vscode/`: VS Code configuration files (IntelliSense, debugging, tasks)
- `/cmake/`: CMake configuration and toolchain files
- `/build/debug/`: Build output directory
- `wiring_harness.ioc`: STM32CubeMX configuration

## Key Files to Understand

1. **wiring_harness.ioc**: Pin mappings and peripheral configuration
2. **Core/Inc/main.h**: Pin definitions and function prototypes
3. **Core/Src/main.cpp**: Main application entry and initialization
4. **stm32f1xx_hal_conf.h**: HAL module selection

## Development Workflow

1. **Hardware Changes**: Edit `.ioc` file in STM32CubeMX, regenerate code
2. **Application Code**: Add C++ code between `/* USER CODE BEGIN */` and `/* USER CODE END */` markers
3. **C++ Libraries**: Include C++ libraries in USER CODE sections - HAL headers are already wrapped in extern "C"
4. **Build**: Use CMake to compile and link (`cmake --build build`)
5. **Flash**: Use ST-Link or J-Link debugger

## Important Notes

- **User code placement**: Must be within `/* USER CODE BEGIN */` and `/* USER CODE END */` markers to survive CubeMX regeneration
- **CAN configuration**: 500kbaud, NORMAL mode, filter accepts all messages, proper TX/RX interrupts
- **Telemetry manager**: Handles Kelly controller communication via UART+DMA, publishes to CAN
- **Clock configuration**: 72MHz system clock (HSE 8MHz + PLL x9) for precise CAN timing
- **Build system**: CMake with STM32CubeCLT toolchain, VS Code integration
- **Critical**: CAN must be initialized in main() BEFORE telemetry manager to avoid interference

## CAN Bus Configuration Details

The CAN bus setup follows this exact sequence for working PA12 TX activity:

1. **MX_CAN_Init()**: Configure 500kbaud with prescaler=9, BS1=3TQ, BS2=4TQ
2. **CAN Filter**: Configure filter bank 0 to accept all messages  
3. **HAL_CAN_Start()**: Activate the CAN peripheral
4. **HAL_CAN_ActivateNotification()**: Enable RX, TX, and bus-off interrupts
5. **Telemetry Manager**: Initialize AFTER CAN setup to avoid conflicts

**Important**: The telemetry manager's `can_publisher_start()` has been modified to NOT re-initialize CAN since it's already properly configured in main().