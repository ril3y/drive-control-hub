cmake_minimum_required(VERSION 3.22)

project(wiring_harness C CXX ASM)

set(CMAKE_C_STANDARD 11)
set(CMAKE_CXX_STANDARD 17)

# Set executable suffix to .elf
set(CMAKE_EXECUTABLE_SUFFIX ".elf")

# Create executable
add_executable(${PROJECT_NAME})

# Add STM32CubeMX generated configuration
add_subdirectory(cmake/stm32cubemx)

# Add additional C++ source files for all modules
file(GLOB_RECURSE CXX_SOURCES
    "Core/Src/can_publisher.cpp"
    "Core/Src/kelly_protocol.cpp"
    "Core/Src/telemetry_manager.cpp"
    "Core/Src/uart_dma_handler.cpp"
    "Core/Src/switch_monitor.cpp"
    "Core/Src/can_manager.cpp"
    "Core/Src/temperature_monitor.cpp"
    "Core/Src/crc8.cpp"
    "Core/Src/broadcast_handler.cpp"
    "Core/Src/version.cpp"
    "Core/Src/debug_uart.cpp"
    "Core/Src/can_diagnostics.cpp"
    "Core/Src/debug_console.cpp"
    "Core/Src/error_manager.cpp"
    "Core/Src/heartbeat_manager.cpp"
    "Core/Src/network_monitor.cpp"
)

# Add C++ sources to the executable
target_sources(${PROJECT_NAME} PRIVATE ${CXX_SOURCES})

# Link stm32cubemx interface library
target_link_libraries(${PROJECT_NAME} stm32cubemx)

# Linker script (use the CubeMX generated one)
set(LINKER_SCRIPT ${CMAKE_CURRENT_SOURCE_DIR}/STM32F103XX_FLASH.ld)

# Set linker script
set_target_properties(${PROJECT_NAME} PROPERTIES LINK_FLAGS "-T${LINKER_SCRIPT}")

# Create hex file
add_custom_command(TARGET ${PROJECT_NAME} POST_BUILD
    COMMAND ${CMAKE_OBJCOPY} -O ihex $<TARGET_FILE:${PROJECT_NAME}> ${PROJECT_NAME}.hex
    COMMENT "Building ${PROJECT_NAME}.hex"
)

# Create bin file
add_custom_command(TARGET ${PROJECT_NAME} POST_BUILD
    COMMAND ${CMAKE_OBJCOPY} -O binary $<TARGET_FILE:${PROJECT_NAME}> ${PROJECT_NAME}.bin
    COMMENT "Building ${PROJECT_NAME}.bin"
)

# Print size
add_custom_command(TARGET ${PROJECT_NAME} POST_BUILD
    COMMAND ${CMAKE_SIZE} $<TARGET_FILE:${PROJECT_NAME}>
    COMMENT "Size of ${PROJECT_NAME}"
)


