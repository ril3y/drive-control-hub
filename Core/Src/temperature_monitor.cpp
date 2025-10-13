/**
 * @file temperature_monitor.cpp
 * @brief STM32 Internal Temperature Sensor Monitor Implementation
 */

#include "temperature_monitor.h"

/* Static helper function prototypes */
static float temperature_monitor_adc_to_celsius(uint16_t adc_value, uint16_t v25_mv, float avg_slope_mv_c);

bool temperature_monitor_init(temperature_monitor_t *monitor, ADC_HandleTypeDef *hadc) {
    if (!monitor || !hadc) {
        return false;
    }
    
    /* Initialize structure */
    monitor->hadc = hadc;
    monitor->initialized = false;
    monitor->sensor_enabled = false;
    monitor->last_read_time = 0;
    monitor->last_temperature_c = 25.0f;  // Default to room temperature
    monitor->last_adc_value = 0;
    
    /* Set default calibration values from datasheet */
    monitor->v25_mv = TEMP_SENSOR_V25;
    monitor->avg_slope_mv_c = TEMP_SENSOR_AVG_SLOPE;
    
    /* Clear statistics */
    monitor->successful_reads = 0;
    monitor->failed_reads = 0;
    monitor->out_of_range_reads = 0;
    
    monitor->initialized = true;
    return true;
}

bool temperature_monitor_start(temperature_monitor_t *monitor) {
    if (!monitor || !monitor->initialized) {
        return false;
    }
    
    /* Enable temperature sensor and Vrefint */
    /* Note: This is typically done in HAL_ADC_MspInit but we ensure it here */
    SET_BIT(monitor->hadc->Instance->CR2, ADC_CR2_TSVREFE);
    
    /* Wait for sensor stabilization */
    HAL_Delay(TEMP_SENSOR_STABILIZATION_MS);
    
    monitor->sensor_enabled = true;
    return true;
}

bool temperature_monitor_stop(temperature_monitor_t *monitor) {
    if (!monitor || !monitor->initialized) {
        return false;
    }
    
    /* Disable temperature sensor to save power */
    CLEAR_BIT(monitor->hadc->Instance->CR2, ADC_CR2_TSVREFE);
    
    monitor->sensor_enabled = false;
    return true;
}

bool temperature_monitor_read(temperature_monitor_t *monitor) {
    if (!monitor || !monitor->initialized || !monitor->sensor_enabled) {
        return false;
    }
    
    /* Configure ADC channel for temperature sensor */
    ADC_ChannelConfTypeDef sConfig = {0};
    sConfig.Channel = ADC_CHANNEL_TEMPSENSOR;
    sConfig.Rank = ADC_REGULAR_RANK_1;
    sConfig.SamplingTime = ADC_SAMPLETIME_239CYCLES_5;  // Long sampling time for accuracy
    
    if (HAL_ADC_ConfigChannel(monitor->hadc, &sConfig) != HAL_OK) {
        monitor->failed_reads++;
        return false;
    }
    
    /* Perform ADC calibration if first read */
    static bool calibrated = false;
    if (!calibrated) {
        HAL_ADCEx_Calibration_Start(monitor->hadc);
        calibrated = true;
    }
    
    /* Start ADC conversion */
    if (HAL_ADC_Start(monitor->hadc) != HAL_OK) {
        monitor->failed_reads++;
        return false;
    }
    
    /* Wait for conversion to complete (with timeout) */
    if (HAL_ADC_PollForConversion(monitor->hadc, 10) != HAL_OK) {
        HAL_ADC_Stop(monitor->hadc);
        monitor->failed_reads++;
        return false;
    }
    
    /* Read ADC value */
    uint16_t adc_value = HAL_ADC_GetValue(monitor->hadc);
    HAL_ADC_Stop(monitor->hadc);
    
    /* Convert to temperature */
    float temperature = temperature_monitor_adc_to_celsius(adc_value, 
                                                          monitor->v25_mv, 
                                                          monitor->avg_slope_mv_c);
    
    /* Sanity check temperature */
    if (temperature < TEMP_SENSOR_MIN_CELSIUS || temperature > TEMP_SENSOR_MAX_CELSIUS) {
        monitor->out_of_range_reads++;
        return false;
    }
    
    /* Update stored values */
    monitor->last_adc_value = adc_value;
    monitor->last_temperature_c = temperature;
    monitor->last_read_time = HAL_GetTick();
    monitor->successful_reads++;
    
    return true;
}

float temperature_monitor_get_celsius(temperature_monitor_t *monitor) {
    if (!monitor) {
        return 0.0f;
    }
    return monitor->last_temperature_c;
}

int8_t temperature_monitor_get_celsius_int(temperature_monitor_t *monitor) {
    if (!monitor) {
        return 0;
    }
    
    /* Round to nearest integer */
    float temp = monitor->last_temperature_c;
    if (temp >= 0) {
        return (int8_t)(temp + 0.5f);
    } else {
        return (int8_t)(temp - 0.5f);
    }
}

uint8_t temperature_monitor_get_protocol_value(temperature_monitor_t *monitor) {
    if (!monitor) {
        return 40;  // Return 0°C encoded as default
    }
    
    /* Protocol uses +40°C offset to handle negative temperatures */
    int16_t temp_with_offset = (int16_t)monitor->last_temperature_c + 40;
    
    /* Clamp to uint8_t range */
    if (temp_with_offset < 0) {
        return 0;
    } else if (temp_with_offset > 255) {
        return 255;
    }
    
    return (uint8_t)temp_with_offset;
}

uint16_t temperature_monitor_get_adc_value(temperature_monitor_t *monitor) {
    if (!monitor) {
        return 0;
    }
    return monitor->last_adc_value;
}

bool temperature_monitor_is_valid(temperature_monitor_t *monitor) {
    if (!monitor || !monitor->initialized) {
        return false;
    }
    
    /* Check if we have a recent reading */
    uint32_t time_since_read = HAL_GetTick() - monitor->last_read_time;
    if (time_since_read > 10000) {  // More than 10 seconds old
        return false;
    }
    
    /* Check if temperature is in reasonable range */
    if (monitor->last_temperature_c < TEMP_SENSOR_MIN_CELSIUS || 
        monitor->last_temperature_c > TEMP_SENSOR_MAX_CELSIUS) {
        return false;
    }
    
    return true;
}

void temperature_monitor_set_calibration(temperature_monitor_t *monitor, 
                                         uint16_t v25_mv, 
                                         float avg_slope_mv_c) {
    if (!monitor) {
        return;
    }
    
    monitor->v25_mv = v25_mv;
    monitor->avg_slope_mv_c = avg_slope_mv_c;
}

void temperature_monitor_get_stats(temperature_monitor_t *monitor,
                                   uint32_t *successful_reads,
                                   uint32_t *failed_reads,
                                   uint32_t *out_of_range_reads) {
    if (!monitor) {
        return;
    }
    
    if (successful_reads) {
        *successful_reads = monitor->successful_reads;
    }
    if (failed_reads) {
        *failed_reads = monitor->failed_reads;
    }
    if (out_of_range_reads) {
        *out_of_range_reads = monitor->out_of_range_reads;
    }
}

void temperature_monitor_clear_stats(temperature_monitor_t *monitor) {
    if (!monitor) {
        return;
    }
    
    monitor->successful_reads = 0;
    monitor->failed_reads = 0;
    monitor->out_of_range_reads = 0;
}

/* Static helper functions */

/**
 * @brief Convert ADC value to temperature in Celsius
 * @param adc_value Raw ADC value (0-4095)
 * @param v25_mv Voltage at 25°C in millivolts
 * @param avg_slope_mv_c Average slope in mV/°C
 * @return Temperature in degrees Celsius
 * 
 * Formula from STM32 reference manual:
 * Temperature (°C) = {(V25 - Vsense) / Avg_Slope} + 25
 * where Vsense = (ADC_value × Vref) / ADC_max
 */
static float temperature_monitor_adc_to_celsius(uint16_t adc_value, uint16_t v25_mv, float avg_slope_mv_c) {
    /* Convert ADC value to voltage in mV */
    float vsense_mv = ((float)adc_value * TEMP_SENSOR_VREF) / TEMP_SENSOR_ADC_MAX;
    
    /* Apply temperature formula */
    float temperature = ((float)v25_mv - vsense_mv) / avg_slope_mv_c + 25.0f;
    
    return temperature;
}