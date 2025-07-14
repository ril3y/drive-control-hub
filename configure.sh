#!/bin/bash

# STM32F103C8T6 CMake Configuration Script
# This script helps configure the project for VS Code

set -e

echo "Configuring STM32F103C8T6 Project..."

# Check if STM32CubeCLT is installed
if [ ! -d "/opt/st/stm32cubeclt_1.18.0" ]; then
    echo "STM32CubeCLT not found at /opt/st/stm32cubeclt_1.18.0"
    echo "Please install STM32CubeCLT first"
    exit 1
fi

# Set up environment
export PATH="/opt/st/stm32cubeclt_1.18.0/CMake/bin:/opt/st/stm32cubeclt_1.18.0/GNU-tools-for-STM32/bin:/opt/st/stm32cubeclt_1.18.0/Ninja/bin:$PATH"

# Clean previous build
echo "Cleaning previous build..."
rm -rf build/

# Configure with debug preset
echo "Configuring Debug preset..."
cmake --preset debug

echo "Configuration complete!"
echo ""
echo "Next steps:"
echo "1. Build: cmake --build --preset debug"
echo "2. Flash: /opt/st/stm32cubeclt_1.18.0/STM32CubeProgrammer/bin/STM32_Programmer_CLI -c port=SWD -w build/debug/wiring_harness.hex -v -rst"
echo "3. Debug: Press F5 in VS Code"