/**
 * @file version.h
 * @brief Software Version Information
 * 
 * Contains version definitions for the wiring harness controller firmware
 */

#ifndef VERSION_H
#define VERSION_H

#ifdef __cplusplus
extern "C" {
#endif

#include <stdint.h>
#include <stddef.h>

/* Software Version Information */
#define FIRMWARE_VERSION_MAJOR      1       // Major version (breaking changes)
#define FIRMWARE_VERSION_MINOR      2       // Minor version (new features)
#define FIRMWARE_VERSION_PATCH      0       // Patch version (bug fixes)

/* Hardware Version */
#define HARDWARE_VERSION_MAJOR      1       // Hardware revision
#define HARDWARE_VERSION_MINOR      0       // Hardware sub-revision

/* Build Information */
#define FIRMWARE_BUILD_DATE         __DATE__
#define FIRMWARE_BUILD_TIME         __TIME__

/* Device Information */
#define DEVICE_NAME                 "Wiring Harness Controller"
#define DEVICE_MANUFACTURER         "Custom"
#define DEVICE_MODEL                "WHC-STM32F103"

/* Version String Helpers */
#define VERSION_STRING_BUFFER_SIZE  32

/* Version Structure */
typedef struct {
    uint8_t major;
    uint8_t minor;
    uint8_t patch;
    const char* build_date;
    const char* build_time;
} firmware_version_t;

/* Hardware Version Structure */
typedef struct {
    uint8_t major;
    uint8_t minor;
} hardware_version_t;

/* Function Prototypes */
void version_get_firmware(firmware_version_t *version);
void version_get_hardware(hardware_version_t *version);
void version_get_firmware_string(char *buffer, size_t buffer_size);
void version_get_hardware_string(char *buffer, size_t buffer_size);
uint16_t version_get_firmware_packed(void);
uint16_t version_get_hardware_packed(void);

/* Inline Helper Functions */
static inline uint8_t version_get_firmware_major(void) {
    return FIRMWARE_VERSION_MAJOR;
}

static inline uint8_t version_get_firmware_minor(void) {
    return FIRMWARE_VERSION_MINOR;
}

static inline uint8_t version_get_firmware_patch(void) {
    return FIRMWARE_VERSION_PATCH;
}

static inline uint8_t version_get_hardware_major(void) {
    return HARDWARE_VERSION_MAJOR;
}

static inline uint8_t version_get_hardware_minor(void) {
    return HARDWARE_VERSION_MINOR;
}

#ifdef __cplusplus
}
#endif

#endif /* VERSION_H */