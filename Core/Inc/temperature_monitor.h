/**
 * @file temperature_monitor.h
 * @brief STM32 Internal Temperature Sensor Monitor
 * 
 * Provides temperature monitoring using the STM32F103's internal temperature sensor.
 * The sensor is connected to ADC1 channel 16 and provides die temperature readings.
 */

#ifndef TEMPERATURE_MONITOR_H
#define TEMPERATURE_MONITOR_H

#ifdef __cplusplus
extern "C" {
#endif

#include <stdint.h>
#include <stdbool.h>
#include "stm32f1xx_hal.h"

/* Temperature Sensor Calibration Values (from STM32F103 datasheet) */
#define TEMP_SENSOR_V25         1430    // mV at 25°C (typical)
#define TEMP_SENSOR_AVG_SLOPE   4.3f    // mV/°C (typical)
#define TEMP_SENSOR_VREF        3300    // mV reference voltage
#define TEMP_SENSOR_ADC_MAX     4095    // 12-bit ADC max value

/* Temperature limits for sanity checking */
#define TEMP_SENSOR_MIN_CELSIUS  -40    // Minimum reasonable temperature
#define TEMP_SENSOR_MAX_CELSIUS  125    // Maximum reasonable temperature

/* Timing constants */
#define TEMP_SENSOR_STABILIZATION_MS  10  // Time to wait after enabling sensor

/* Temperature Monitor Instance */
typedef struct {
    /* Hardware handle */
    ADC_HandleTypeDef *hadc;
    
    /* State tracking */
    bool initialized;
    bool sensor_enabled;
    uint32_t last_read_time;
    
    /* Temperature data */
    float last_temperature_c;
    uint16_t last_adc_value;
    
    /* Calibration values (can be customized per device) */
    uint16_t v25_mv;           // Voltage at 25°C in mV
    float avg_slope_mv_c;      // Average slope in mV/°C
    
    /* Statistics */
    uint32_t successful_reads;
    uint32_t failed_reads;
    uint32_t out_of_range_reads;
    
} temperature_monitor_t;

/* Function Prototypes */

/**
 * @brief Initialize temperature monitor
 * @param monitor Pointer to temperature monitor instance
 * @param hadc Pointer to ADC handle (must be configured for temp sensor)
 * @return true if initialization successful
 */
bool temperature_monitor_init(temperature_monitor_t *monitor, ADC_HandleTypeDef *hadc);

/**
 * @brief Start temperature monitoring (enables sensor)
 * @param monitor Pointer to temperature monitor instance
 * @return true if started successfully
 */
bool temperature_monitor_start(temperature_monitor_t *monitor);

/**
 * @brief Stop temperature monitoring (disables sensor to save power)
 * @param monitor Pointer to temperature monitor instance
 * @return true if stopped successfully
 */
bool temperature_monitor_stop(temperature_monitor_t *monitor);

/**
 * @brief Read temperature (performs ADC conversion)
 * @param monitor Pointer to temperature monitor instance
 * @return true if read successful
 */
bool temperature_monitor_read(temperature_monitor_t *monitor);

/**
 * @brief Get last temperature reading in Celsius
 * @param monitor Pointer to temperature monitor instance
 * @return Temperature in degrees Celsius
 */
float temperature_monitor_get_celsius(temperature_monitor_t *monitor);

/**
 * @brief Get last temperature reading in Celsius as integer
 * @param monitor Pointer to temperature monitor instance
 * @return Temperature in degrees Celsius (rounded to nearest integer)
 */
int8_t temperature_monitor_get_celsius_int(temperature_monitor_t *monitor);

/**
 * @brief Get temperature offset for protocol (+40°C offset)
 * @param monitor Pointer to temperature monitor instance
 * @return Temperature with +40°C offset for protocol (0-255 range)
 */
uint8_t temperature_monitor_get_protocol_value(temperature_monitor_t *monitor);

/**
 * @brief Get last raw ADC value
 * @param monitor Pointer to temperature monitor instance
 * @return Raw 12-bit ADC value (0-4095)
 */
uint16_t temperature_monitor_get_adc_value(temperature_monitor_t *monitor);

/**
 * @brief Check if temperature is in valid range
 * @param monitor Pointer to temperature monitor instance
 * @return true if temperature is within reasonable limits
 */
bool temperature_monitor_is_valid(temperature_monitor_t *monitor);

/**
 * @brief Set custom calibration values
 * @param monitor Pointer to temperature monitor instance
 * @param v25_mv Voltage at 25°C in millivolts
 * @param avg_slope_mv_c Average slope in mV/°C
 */
void temperature_monitor_set_calibration(temperature_monitor_t *monitor, 
                                         uint16_t v25_mv, 
                                         float avg_slope_mv_c);

/**
 * @brief Get monitor statistics
 * @param monitor Pointer to temperature monitor instance
 * @param successful_reads Pointer to store successful read count
 * @param failed_reads Pointer to store failed read count
 * @param out_of_range_reads Pointer to store out-of-range read count
 */
void temperature_monitor_get_stats(temperature_monitor_t *monitor,
                                   uint32_t *successful_reads,
                                   uint32_t *failed_reads,
                                   uint32_t *out_of_range_reads);

/**
 * @brief Clear monitor statistics
 * @param monitor Pointer to temperature monitor instance
 */
void temperature_monitor_clear_stats(temperature_monitor_t *monitor);

#ifdef __cplusplus
}
#endif

#endif /* TEMPERATURE_MONITOR_H */