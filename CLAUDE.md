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

- CAN bus communication (142857 baud)
- Dual UART interfaces (USART1/USART2) with DMA
- Vehicle control inputs: Forward, Reverse, Eco mode, Foot switch, Brake
- LED status indicators for CAN activity

## Build Commands

### CMake with GCC ARM
```bash
# Configure and build
cmake -B build -DCMAKE_TOOLCHAIN_FILE=cmake/gcc-arm-none-eabi.cmake
cmake --build build

# Or use VS Code tasks (Ctrl+Shift+P -> "Tasks: Run Task")
# - CMake: Configure
# - CMake: Build
```

### Note on Toolchain
This project uses CMake with GCC ARM toolchain. STM32CubeMX generates the base HAL code, and CMake handles the build process.

## Project Structure

- `/Core/`: Application code
  - `Src/`: Source files (main.c, interrupt handlers, HAL MSP)
  - `Inc/`: Headers (main.h, HAL config, interrupts)
- `/Drivers/`: STM32 HAL and CMSIS libraries
- `/.vscode/`: VS Code configuration files
- `/cmake/`: CMake configuration and toolchain files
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

- User code must be placed within USER CODE sections to survive regeneration
- DMA is configured for UART RX in circular mode
- CAN interrupts are enabled for RX0, RX1, and error handling
- System runs on 8MHz HSI (no external crystal configured)