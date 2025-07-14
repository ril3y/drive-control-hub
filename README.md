# STM32F103C8T6 Wiring Harness Controller

A vehicle wiring harness controller firmware for the STM32F103C8T6 microcontroller, featuring CAN bus communication, dual UART interfaces, and telemetry management.

## Hardware

- **MCU**: STM32F103C8T6 (ARM Cortex-M3)
- **Flash**: 64KB
- **RAM**: 20KB
- **Clock**: 8MHz HSI (no external crystal)

## Features

- CAN bus communication (142857 baud)
- Dual UART interfaces (USART1/USART2) with DMA
- Vehicle control inputs: Forward, Reverse, Eco mode, Foot switch, Brake
- Kelly motor controller protocol support
- Telemetry data management
- LED status indicators

## Prerequisites

### Required Tools

1. **STM32CubeCLT** (installed at `/opt/st/stm32cubeclt_1.18.0/`)
   - ARM GCC Toolchain
   - CMake
   - Ninja build system

2. **VS Code** with STM32 extension (optional but recommended)

### Verification

Check that the toolchain is properly installed:

```bash
/opt/st/stm32cubeclt_1.18.0/GNU-tools-for-STM32/bin/arm-none-eabi-gcc --version
```

## Build Instructions

### 1. Configure the Project

**Option A: Using the configure script (recommended for VS Code)**
```bash
./configure.sh
```

**Option B: Manual configuration**
```bash
cmake --preset debug
```

This will:
- Set up the ARM GCC cross-compilation toolchain
- Configure for Debug build with symbols
- Generate build files in `build/debug/`

### 2. Build the Firmware

```bash
cmake --build --preset debug
```

This generates:
- `build/debug/wiring_harness.elf` - Main firmware file
- `build/debug/wiring_harness.hex` - Intel HEX format for programming
- `build/debug/wiring_harness.bin` - Raw binary format

### 3. Build Variants

For different build types:

```bash
# Release build (optimized)
cmake --preset release
cmake --build --preset release

# Release with debug info
cmake --preset relWithDebInfo
cmake --build --preset relWithDebInfo

# Minimum size release
cmake --preset minSizeRel
cmake --build --preset minSizeRel
```

### 4. Clean Build

```bash
rm -rf build/
cmake --preset debug
cmake --build --preset debug
```

## Programming & Debugging

### Programming the MCU

#### Using STM32CubeProgrammer

```bash
# Flash via ST-Link
/opt/st/stm32cubeclt_1.18.0/STM32CubeProgrammer/bin/STM32_Programmer_CLI \
  -c port=SWD -w build/debug/wiring_harness.hex -v -rst

# Flash via UART (if bootloader active)
/opt/st/stm32cubeclt_1.18.0/STM32CubeProgrammer/bin/STM32_Programmer_CLI \
  -c port=/dev/ttyUSB0 br=115200 -w build/debug/wiring_harness.hex -v -rst
```

#### Using OpenOCD

```bash
# Install OpenOCD if not available
sudo apt install openocd

# Flash via ST-Link
openocd -f interface/stlink.cfg -f target/stm32f1x.cfg \
  -c "program build/debug/wiring_harness.elf verify reset exit"
```

### Debugging

#### GDB with ST-Link

1. **Start OpenOCD server:**
```bash
openocd -f interface/stlink.cfg -f target/stm32f1x.cfg
```

2. **Connect GDB:**
```bash
/opt/st/stm32cubeclt_1.18.0/GNU-tools-for-STM32/bin/arm-none-eabi-gdb \
  build/debug/wiring_harness.elf

# In GDB console:
(gdb) target extended-remote localhost:3333
(gdb) monitor reset halt
(gdb) load
(gdb) continue
```

#### VS Code Debugging

1. **Install Extensions:**
   - STM32 VS Code Extension
   - Cortex-Debug

2. **Create `.vscode/launch.json`:**
```json
{
    "version": "0.2.0",
    "configurations": [
        {
            "name": "Debug STM32",
            "cwd": "${workspaceFolder}",
            "executable": "build/debug/wiring_harness.elf",
            "request": "launch",
            "type": "cortex-debug",
            "servertype": "openocd",
            "configFiles": [
                "interface/stlink.cfg",
                "target/stm32f1x.cfg"
            ],
            "svdFile": "/opt/st/stm32cubeclt_1.18.0/STMicroelectronics_CMSIS_SVD/STM32F103.svd"
        }
    ]
}
```

3. **Press F5** to start debugging (automatically builds if needed)

#### VS Code Keyboard Shortcuts

- **F5**: Start debugging (builds automatically if needed)
- **Ctrl+Shift+B**: Build project (default build task)
- **Ctrl+Shift+P**: Command palette
  - "Tasks: Run Task" → "Build Debug"
  - "Tasks: Run Task" → "Build + Flash"
  - "Developer: Reload Window" (if CMake issues)

#### Serial Debugging

Monitor UART output:

```bash
# USART1 (typically on PA9/PA10)
screen /dev/ttyUSB0 115200

# Or using minicom
minicom -D /dev/ttyUSB0 -b 115200
```

## Project Structure

```
wiring_harness/
├── CMakeLists.txt              # Main CMake configuration
├── CMakePresets.json           # CMake build presets
├── README.md                   # This file
├── CLAUDE.md                   # Development instructions
├── wiring_harness.ioc          # STM32CubeMX configuration
├── STM32F103XX_FLASH.ld        # Linker script
├── startup_stm32f103xb.s       # Startup assembly
├── cmake/
│   ├── gcc-arm-none-eabi.cmake # ARM GCC toolchain
│   └── stm32cubemx/
│       └── CMakeLists.txt      # CubeMX generated config
├── Core/
│   ├── Inc/                    # Header files
│   │   ├── main.h
│   │   ├── can_publisher.h
│   │   ├── kelly_protocol.h
│   │   ├── telemetry_manager.h
│   │   └── uart_dma_handler.h
│   └── Src/                    # Source files
│       ├── main.cpp            # Main application
│       ├── can_publisher.cpp
│       ├── kelly_protocol.cpp
│       ├── telemetry_manager.cpp
│       ├── uart_dma_handler.cpp
│       └── stm32f1xx_*.c       # HAL integration
└── Drivers/                    # STM32 HAL and CMSIS
    ├── STM32F1xx_HAL_Driver/
    └── CMSIS/
```

## Development

### Adding New Features

1. Modify hardware configuration in `wiring_harness.ioc` using STM32CubeMX
2. Regenerate code (ensure toolchain is set to "Makefile" or "STM32CubeIDE")
3. Add C++ application code in `Core/Src/` and `Core/Inc/`
4. Keep user code within `/* USER CODE BEGIN */` and `/* USER CODE END */` blocks
5. Update `CMakeLists.txt` if adding new source files

### Code Style

- C++ code for application logic
- C code for HAL integration (auto-generated)
- Use `extern "C"` blocks when including HAL headers in C++ files

### Pin Configuration

Key pins (see `wiring_harness.ioc` for complete mapping):
- **CAN**: PB8 (RX), PB9 (TX)
- **USART1**: PA9 (TX), PA10 (RX)
- **USART2**: PA2 (TX), PA3 (RX)
- **SWD**: PA13 (SWDIO), PA14 (SWCLK)

## Troubleshooting

### Build Issues

1. **Toolchain not found**: Ensure STM32CubeCLT is installed at `/opt/st/stm32cubeclt_1.18.0/`
2. **CMake errors**: Try cleaning build directory: `rm -rf build/`
3. **Linker errors**: Check that `STM32F103XX_FLASH.ld` exists and is valid

### Programming Issues

1. **ST-Link not detected**: 
   - Check USB connection
   - Try: `lsusb | grep STM`
   - Install ST-Link rules: `sudo apt install stlink-tools`

2. **Flash protection**: Use STM32CubeProgrammer to disable read protection

3. **Boot mode**: Ensure BOOT0 pin is pulled low for normal operation

### Runtime Issues

1. **No output**: Check UART connections and baud rate (115200)
2. **CAN issues**: Verify CAN transceiver and termination resistors
3. **Reset loops**: Check power supply and decoupling capacitors

### VS Code Issues

1. **"No configure preset is active"**: 
   - Run `./configure.sh` first
   - Or manually: `cmake --preset debug`
   - Reload VS Code window (Ctrl+Shift+P → "Developer: Reload Window")

2. **CMake extension not working**:
   - Install "CMake Tools" extension
   - Check that `STM32VSCodeExtension.cubeCLT.path` is set correctly in settings.json

3. **Debugging not working**:
   - Install "Cortex-Debug" extension
   - Ensure ST-Link is connected and detected: `lsusb | grep STM`
   - Check that executable path exists: `ls -la build/debug/wiring_harness.elf`

## License

This project is part of a vehicle wiring harness controller system.