set(CMAKE_SYSTEM_NAME Generic)
set(CMAKE_SYSTEM_PROCESSOR arm)

# Skip compiler test for cross-compilation
set(CMAKE_TRY_COMPILE_TARGET_TYPE STATIC_LIBRARY)

# Detect platform and set toolchain path
if(WIN32)
    # Windows path
    set(TOOLCHAIN_PREFIX C:/ST/STM32CubeCLT_1.18.0/GNU-tools-for-STM32)
    set(TOOLCHAIN_EXT ".exe")
else()
    # Linux/WSL path
    if(EXISTS "/mnt/c/ST/STM32CubeCLT_1.18.0")
        # WSL using Windows tools
        set(TOOLCHAIN_PREFIX /mnt/c/ST/STM32CubeCLT_1.18.0/GNU-tools-for-STM32)
        set(TOOLCHAIN_EXT ".exe")
    elseif(EXISTS "/opt/st/stm32cubeclt_1.18.0")
        # Native Linux installation
        set(TOOLCHAIN_PREFIX /opt/st/stm32cubeclt_1.18.0/GNU-tools-for-STM32)
        set(TOOLCHAIN_EXT "")
    else()
        message(FATAL_ERROR "STM32CubeCLT not found. Please install it or set TOOLCHAIN_PREFIX manually.")
    endif()
endif()

set(CMAKE_C_COMPILER ${TOOLCHAIN_PREFIX}/bin/arm-none-eabi-gcc${TOOLCHAIN_EXT})
set(CMAKE_CXX_COMPILER ${TOOLCHAIN_PREFIX}/bin/arm-none-eabi-g++${TOOLCHAIN_EXT})
set(CMAKE_ASM_COMPILER ${TOOLCHAIN_PREFIX}/bin/arm-none-eabi-gcc${TOOLCHAIN_EXT})
set(CMAKE_AR ${TOOLCHAIN_PREFIX}/bin/arm-none-eabi-ar${TOOLCHAIN_EXT})
set(CMAKE_OBJCOPY ${TOOLCHAIN_PREFIX}/bin/arm-none-eabi-objcopy${TOOLCHAIN_EXT})
set(CMAKE_OBJDUMP ${TOOLCHAIN_PREFIX}/bin/arm-none-eabi-objdump${TOOLCHAIN_EXT})
set(CMAKE_SIZE ${TOOLCHAIN_PREFIX}/bin/arm-none-eabi-size${TOOLCHAIN_EXT})

# Processor specific flags
set(CPU_FLAGS "-mcpu=cortex-m3 -mthumb")

# Common flags
set(CMAKE_C_FLAGS "${CPU_FLAGS} -Wall -fdata-sections -ffunction-sections")
set(CMAKE_CXX_FLAGS "${CPU_FLAGS} -Wall -fdata-sections -ffunction-sections -fno-exceptions -fno-rtti")
set(CMAKE_ASM_FLAGS "${CPU_FLAGS} -Wall -fdata-sections -ffunction-sections")

# Debug flags
set(CMAKE_C_FLAGS_DEBUG "-g -O0")
set(CMAKE_CXX_FLAGS_DEBUG "-g -O0")

# Release flags
set(CMAKE_C_FLAGS_RELEASE "-Os -DNDEBUG")
set(CMAKE_CXX_FLAGS_RELEASE "-Os -DNDEBUG")

# Linker flags (with float printf support)
set(CMAKE_EXE_LINKER_FLAGS "-specs=nano.specs -specs=nosys.specs -Wl,--gc-sections -static -u _printf_float -Wl,--start-group -lc -lm -Wl,--end-group")

# Search for programs in the build host directories
set(CMAKE_FIND_ROOT_PATH_MODE_PROGRAM NEVER)
# Search for libraries and headers in the target directories
set(CMAKE_FIND_ROOT_PATH_MODE_LIBRARY ONLY)
set(CMAKE_FIND_ROOT_PATH_MODE_INCLUDE ONLY)