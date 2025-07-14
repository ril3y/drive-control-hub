set(CMAKE_SYSTEM_NAME Generic)
set(CMAKE_SYSTEM_PROCESSOR arm)

# Skip compiler test for cross-compilation
set(CMAKE_TRY_COMPILE_TARGET_TYPE STATIC_LIBRARY)

# Toolchain path
set(TOOLCHAIN_PREFIX /opt/st/stm32cubeclt_1.18.0/GNU-tools-for-STM32)
set(CMAKE_C_COMPILER ${TOOLCHAIN_PREFIX}/bin/arm-none-eabi-gcc)
set(CMAKE_CXX_COMPILER ${TOOLCHAIN_PREFIX}/bin/arm-none-eabi-g++)
set(CMAKE_ASM_COMPILER ${TOOLCHAIN_PREFIX}/bin/arm-none-eabi-gcc)
set(CMAKE_AR ${TOOLCHAIN_PREFIX}/bin/arm-none-eabi-ar)
set(CMAKE_OBJCOPY ${TOOLCHAIN_PREFIX}/bin/arm-none-eabi-objcopy)
set(CMAKE_OBJDUMP ${TOOLCHAIN_PREFIX}/bin/arm-none-eabi-objdump)
set(CMAKE_SIZE ${TOOLCHAIN_PREFIX}/bin/arm-none-eabi-size)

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

# Linker flags
set(CMAKE_EXE_LINKER_FLAGS "-specs=nano.specs -specs=nosys.specs -Wl,--gc-sections -static -Wl,--start-group -lc -lm -Wl,--end-group")

# Search for programs in the build host directories
set(CMAKE_FIND_ROOT_PATH_MODE_PROGRAM NEVER)
# Search for libraries and headers in the target directories
set(CMAKE_FIND_ROOT_PATH_MODE_LIBRARY ONLY)
set(CMAKE_FIND_ROOT_PATH_MODE_INCLUDE ONLY)