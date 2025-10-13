# STM32F103C8T6 Wiring Harness Controller

A vehicle wiring harness controller firmware for the STM32F103C8T6 microcontroller, featuring CAN bus communication, dual UART interfaces, and telemetry management.

## Hardware

- **MCU**: STM32F103C8T6 (ARM Cortex-M3)
- **Flash**: 64KB
- **RAM**: 20KB
- **Clock**: 72MHz (8MHz HSE + PLL x9) for optimal CAN timing

## Features

- **CAN bus communication**: 500kbaud with real-time switch monitoring and keepalive
- **Dual UART interfaces**: USART1/USART2 with DMA for Kelly motor controller telemetry
- **Vehicle control inputs**: Interrupt-driven switch monitoring (Forward, Reverse, Eco mode, Foot switch, Brake)
- **Kelly motor controller protocol support**: Full telemetry processing and CAN publishing
- **Real-time switch events**: Immediate CAN transmission on any switch state change
- **System keepalive**: 5-second heartbeat CAN messages with uptime and status
- **LED status indicators**: CAN activity, switch events, and system health
- **SWO (Serial Wire Output) debugging**: Non-intrusive debug output when UART ports are occupied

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

#### SWO (Serial Wire Output) Debugging

This project supports SWO debugging for non-intrusive debug output when UART ports are occupied by application communication (Kelly motor controllers).

**Hardware Setup:**
- ST-Link debugger connected via SWD interface
- SWO pin (PB3/TRACESWO) available for debug output
- 8MHz CPU frequency (HSI oscillator)

**VS Code SWO Configuration:**
SWO is pre-configured in `.vscode/launch.json` with:
- CPU Frequency: 8MHz
- SWO Frequency: 2MHz
- ITM Port 0 for console output

**Using SWO Debug:**
1. Build and start debugging (F5 in VS Code)
2. Debug messages appear in the "SWO: ITM Port 0" output panel
3. Use debug macros in your code:

```cpp
#include "swo_debug.h"

// Application-specific logging
SWO_LOG_INFO("System initialized");
SWO_LOG_CAN("Message sent");
SWO_LOG_KELLY("Controller connected");
SWO_LOG_ERROR("Critical error occurred");

// General debugging
SWO_DEBUG("Value: %d, Status: %s\n", value, status);
```

**Manual SWO Setup (if not using VS Code):**
```bash
# Start OpenOCD with SWO support
openocd -f interface/stlink.cfg -f target/stm32f1x.cfg \
  -c "tpiu config internal /tmp/swo.log uart off 8000000"

# Monitor SWO output
tail -f /tmp/swo.log
```

#### UART Debugging (Limited Use)

**Note:** UART ports are typically occupied by Kelly motor controller communication. Use SWO debugging instead.

If UART debugging is needed for testing:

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
│   │   ├── uart_dma_handler.h
│   │   └── swo_debug.h         # SWO debugging utilities
│   └── Src/                    # Source files
│       ├── main.cpp            # Main application
│       ├── can_publisher.cpp
│       ├── kelly_protocol.cpp
│       ├── telemetry_manager.cpp
│       ├── uart_dma_handler.cpp
│       ├── swo_debug.cpp       # SWO debugging implementation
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
- **CAN**: PA11 (RX), PA12 (TX)
- **USART1**: PA9 (TX), PA10 (RX) - Kelly Controller 1
- **USART2**: PA2 (TX), PA3 (RX) - Kelly Controller 2  
- **USART3**: PB10 (TX), PB11 (RX) - Debug UART
- **SWD**: PA13 (SWDIO), PA14 (SWCLK)
- **Vehicle Switches** (all on GPIOB with internal pullups):
  - PB0: BRAKE_12V_UC (Brake switch input)
  - PB1: ECO_SW_UC (Eco mode switch)
  - PB13: REV_SW_UC (Reverse switch)
  - PB14: FOOT_SW_UC (Foot switch)
  - PB15: FWD_SW_IN (Forward switch)

## Vehicle Switch Monitoring

The firmware provides **interrupt-driven switch monitoring** with immediate CAN messaging when any vehicle switch changes state.

### Switch Configuration

All vehicle switches are configured as:
- **Input mode**: GPIO_MODE_IT_RISING_FALLING (interrupt on both edges)
- **Pull configuration**: GPIO_PULLUP (internal pullups enabled)  
- **Logic**: Active LOW (switch closed = 0V, switch open = 3.3V)
- **Debouncing**: 50ms software debouncing to prevent switch bounce

### CAN Message Formats

#### Switch State Message (CAN ID: 0x500)
**Triggered**: Immediately when any switch changes state  
**Frequency**: Event-driven (real-time)

| Byte | Description | Format |
|------|-------------|--------|
| 0 | Message signature | 0x5A |
| 1 | Switch states (packed bits) | Bit 0: Brake<br>Bit 1: Eco<br>Bit 2: Reverse<br>Bit 3: Foot<br>Bit 4: Forward<br>Bits 5-7: Reserved |
| 2-5 | Timestamp (HAL_GetTick()) | 32-bit little-endian |
| 6 | Reserved | 0x00 |
| 7 | End marker | 0xFF |

**Example**: Switch states byte = 0b00010110 means:
- Brake: OFF (bit 0 = 0)
- Eco: ON (bit 1 = 1) 
- Reverse: ON (bit 2 = 1)
- Foot: OFF (bit 3 = 0)
- Forward: ON (bit 4 = 1)

#### Keepalive Message (CAN ID: 0x600)
**Triggered**: Every 5 seconds  
**Purpose**: System health monitoring and uptime reporting

| Byte | Description | Format |
|------|-------------|--------|
| 0-1 | Message signature | 0xAA55 |
| 2-5 | System uptime (HAL_GetTick()) | 32-bit little-endian (milliseconds) |
| 6 | System status | 0x01 = OK, 0x00 = Error |
| 7 | Reserved | 0x00 |

### Visual Indicators

- **CAN_LED_2_Y (PA4)**: Flashes briefly (2ms) when any switch event occurs
- **CAN_LED_1_G (PA1)**: Toggles on regular CAN transmission success
- **Built-in LED (PC13)**: Heartbeat every 500ms (system alive indicator)

### Integration Example

```cpp
// CAN message handler example for receiving switch states
void handle_switch_message(uint8_t* data) {
    if (data[0] == 0x5A) {  // Verify signature
        bool brake_pressed = data[1] & 0x01;
        bool eco_mode = (data[1] >> 1) & 0x01;
        bool reverse_selected = (data[1] >> 2) & 0x01;
        bool foot_switch_pressed = (data[1] >> 3) & 0x01;
        bool forward_selected = (data[1] >> 4) & 0x01;
        
        uint32_t timestamp = data[2] | (data[3] << 8) | (data[4] << 16) | (data[5] << 24);
        
        // Process switch states...
    }
}
```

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

### ST-Link Connection Issues

1. **"ST-LINK: GDB Server Quit Unexpectedly"**:
   - Check ST-Link USB connection: `lsusb | grep -i stm`
   - Install ST-Link tools: `sudo apt install stlink-tools`
   - Try connecting manually: `st-info --probe`
   - Check ST-Link firmware version and update if needed

2. **ST-Link not detected**:
   - Unplug and reconnect ST-Link USB cable
   - Try different USB port
   - Check if ST-Link is recognized: `dmesg | tail -20`
   - Install udev rules: `sudo apt install stlink-tools` (includes udev rules)

3. **Target not found**:
   - Check SWD connections (SWDIO/PA13, SWCLK/PA14, GND, 3.3V)
   - Ensure target MCU is powered
   - Try holding RESET while connecting
   - Check for proper wiring and no shorts

4. **SWO debugging not working**:
   - Verify SWO pin (PB3/TRACESWO) is not used by application
   - Check SWO frequency matches CPU frequency (8MHz)
   - Ensure ITM Port 0 is enabled in VS Code SWO decoder configuration
   - Try lower SWO frequency if connection is unstable

## License

This project is part of a vehicle wiring harness controller system.