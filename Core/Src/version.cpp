/**
 * @file version.cpp
 * @brief Software Version Information Implementation
 */

#include "version.h"
#include <stdio.h>
#include <string.h>

void version_get_firmware(firmware_version_t *version) {
    if (!version) return;
    
    version->major = FIRMWARE_VERSION_MAJOR;
    version->minor = FIRMWARE_VERSION_MINOR;
    version->patch = FIRMWARE_VERSION_PATCH;
    version->build_date = FIRMWARE_BUILD_DATE;
    version->build_time = FIRMWARE_BUILD_TIME;
}

void version_get_hardware(hardware_version_t *version) {
    if (!version) return;
    
    version->major = HARDWARE_VERSION_MAJOR;
    version->minor = HARDWARE_VERSION_MINOR;
}

void version_get_firmware_string(char *buffer, size_t buffer_size) {
    if (!buffer || buffer_size == 0) return;
    
    snprintf(buffer, buffer_size, "v%d.%d.%d", 
             FIRMWARE_VERSION_MAJOR, 
             FIRMWARE_VERSION_MINOR, 
             FIRMWARE_VERSION_PATCH);
}

void version_get_hardware_string(char *buffer, size_t buffer_size) {
    if (!buffer || buffer_size == 0) return;
    
    snprintf(buffer, buffer_size, "hw%d.%d", 
             HARDWARE_VERSION_MAJOR, 
             HARDWARE_VERSION_MINOR);
}

uint16_t version_get_firmware_packed(void) {
    // Pack version as: MAJOR(8) | MINOR(4) | PATCH(4)
    return ((uint16_t)FIRMWARE_VERSION_MAJOR << 8) | 
           ((uint16_t)FIRMWARE_VERSION_MINOR << 4) | 
           ((uint16_t)FIRMWARE_VERSION_PATCH & 0x0F);
}

uint16_t version_get_hardware_packed(void) {
    // Pack hardware version as: MAJOR(8) | MINOR(8)
    return ((uint16_t)HARDWARE_VERSION_MAJOR << 8) | 
           ((uint16_t)HARDWARE_VERSION_MINOR & 0xFF);
}