/**
 * @file meter_capture.cpp
 * @brief Implementation of Timer Input Capture Driver for Kelly Motor Meter Signals
 *
 * This module provides interrupt-driven frequency measurement for Kelly motor
 * controller meter outputs. The implementation uses hardware timer input capture
 * to measure pulse periods with microsecond precision.
 *
 * Algorithm:
 * 1. Timer captures rising edge timestamp
 * 2. Calculate period = current_capture - last_capture
 * 3. Handle 16-bit timer overflow if needed
 * 4. Convert period to frequency: f = 1,000,000 / period_us
 * 5. Convert frequency to RPM: RPM = (f × 60) / pole_pairs
 * 6. Validate RPM is within reasonable range (10-10000 RPM)
 *
 * @author ril3y
 * @date 2025-10-27
 * @version 1.0
 */

#include "meter_capture.h"
#include <string.h>

/*============================================================================*/
/* PRIVATE VARIABLES                                                          */
/*============================================================================*/

/**
 * @brief Last captured timer value for Motor 1 (TIM3_CH2)
 *
 * Static variable maintains state between interrupt calls.
 * Used to calculate period between consecutive rising edges.
 */
static uint32_t s_motor1_last_capture = 0;

/**
 * @brief Last captured timer value for Motor 2 (TIM2_CH1)
 *
 * Static variable maintains state between interrupt calls.
 * Used to calculate period between consecutive rising edges.
 */
static uint32_t s_motor2_last_capture = 0;

/**
 * @brief Timer handle for stop operation
 *
 * Stored pointer to TIM3 handle for use in meter_capture_stop()
 */
static TIM_HandleTypeDef *s_htim3 = NULL;

/*============================================================================*/
/* PRIVATE FUNCTION PROTOTYPES                                                */
/*============================================================================*/

static bool validate_rpm(uint32_t rpm);
static bool validate_period(uint32_t period_us);
static uint32_t calculate_rpm(uint32_t frequency_hz, uint8_t pole_pairs);

/*============================================================================*/
/* PUBLIC FUNCTION IMPLEMENTATIONS                                            */
/*============================================================================*/

/**
 * @brief Initialize the meter capture module
 */
void meter_capture_init(meter_capture_t *meter, uint8_t pole_pairs, uint32_t timeout_ms)
{
    /* Null pointer check */
    if (meter == NULL) {
        return;
    }

    /* Clear entire structure */
    memset(meter, 0, sizeof(meter_capture_t));

    /* Set configuration */
    meter->motor_pole_pairs = (pole_pairs > 0) ? pole_pairs : METER_DEFAULT_POLE_PAIRS;
    meter->timeout_ms = (timeout_ms > 0) ? timeout_ms : METER_DEFAULT_TIMEOUT_MS;

    /* Initialize state */
    meter->initialized = true;
    meter->started = false;

    /* Clear static variables */
    s_motor1_last_capture = 0;
    s_motor2_last_capture = 0;
}

/**
 * @brief Start timer input capture for both motors
 */
bool meter_capture_start(meter_capture_t *meter, TIM_HandleTypeDef *htim3)
{
    /* Validation checks */
    if (meter == NULL || htim3 == NULL) {
        return false;
    }

    if (!meter->initialized) {
        return false;
    }

    /* Store timer handle */
    s_htim3 = htim3;

    /* Start TIM3_CH1 input capture for Motor 2 (PA6) */
    if (HAL_TIM_IC_Start_IT(htim3, TIM_CHANNEL_1) != HAL_OK) {
        return false;
    }

    /* Start TIM3_CH2 input capture for Motor 1 (PA7) */
    if (HAL_TIM_IC_Start_IT(htim3, TIM_CHANNEL_2) != HAL_OK) {
        /* Cleanup CH1 on failure */
        HAL_TIM_IC_Stop_IT(htim3, TIM_CHANNEL_1);
        return false;
    }

    /* Mark as started */
    meter->started = true;

    return true;
}

/**
 * @brief Stop timer input capture for both motors
 */
void meter_capture_stop(meter_capture_t *meter)
{
    if (meter == NULL) {
        return;
    }

    /* Stop both TIM3 channels if handle is available */
    if (s_htim3 != NULL) {
        HAL_TIM_IC_Stop_IT(s_htim3, TIM_CHANNEL_1);  // Motor 2
        HAL_TIM_IC_Stop_IT(s_htim3, TIM_CHANNEL_2);  // Motor 1
    }

    /* Clear state */
    meter->started = false;
    meter->motor1_valid = false;
    meter->motor2_valid = false;
}

/**
 * @brief Process timeout detection for stale data
 */
void meter_capture_process(meter_capture_t *meter)
{
    if (meter == NULL || !meter->initialized) {
        return;
    }

    uint32_t current_time_ms = HAL_GetTick();

    /* Check Motor 1 timeout */
    if (meter->motor1_valid) {
        uint32_t elapsed_ms = current_time_ms - meter->motor1_last_update_ms;
        if (elapsed_ms > meter->timeout_ms) {
            /* Data is stale - motor is stopped */
            meter->motor1_rpm = 0;
            meter->motor1_frequency_hz = 0;
            meter->motor1_valid = false;
        }
    }

    /* Check Motor 2 timeout */
    if (meter->motor2_valid) {
        uint32_t elapsed_ms = current_time_ms - meter->motor2_last_update_ms;
        if (elapsed_ms > meter->timeout_ms) {
            /* Data is stale - motor is stopped */
            meter->motor2_rpm = 0;
            meter->motor2_frequency_hz = 0;
            meter->motor2_valid = false;
        }
    }
}

/**
 * @brief Get Motor 1 RPM with validity flag
 */
void meter_capture_get_motor1_rpm(const meter_capture_t *meter, uint32_t *rpm, bool *valid)
{
    if (meter == NULL || rpm == NULL || valid == NULL) {
        if (rpm != NULL) *rpm = 0;
        if (valid != NULL) *valid = false;
        return;
    }

    *rpm = meter->motor1_rpm;
    *valid = meter->motor1_valid;
}

/**
 * @brief Get Motor 2 RPM with validity flag
 */
void meter_capture_get_motor2_rpm(const meter_capture_t *meter, uint32_t *rpm, bool *valid)
{
    if (meter == NULL || rpm == NULL || valid == NULL) {
        if (rpm != NULL) *rpm = 0;
        if (valid != NULL) *valid = false;
        return;
    }

    *rpm = meter->motor2_rpm;
    *valid = meter->motor2_valid;
}

/**
 * @brief Reset all statistics counters
 */
void meter_capture_reset_stats(meter_capture_t *meter)
{
    if (meter == NULL) {
        return;
    }

    meter->motor1_capture_count = 0;
    meter->motor2_capture_count = 0;
    meter->motor1_overflow_count = 0;
    meter->motor2_overflow_count = 0;
    meter->motor1_error_count = 0;
    meter->motor2_error_count = 0;
}

/*============================================================================*/
/* INTERRUPT SERVICE ROUTINE CALLBACKS                                        */
/*============================================================================*/

/**
 * @brief TIM3 CH1 input capture callback (Motor 2 - PA6)
 *
 * Interrupt handler for Motor 2 meter pulse capture.
 * Calculates period, frequency, and RPM from timer capture value.
 */
void meter_capture_tim3_ch1_callback(meter_capture_t *meter, TIM_HandleTypeDef *htim)
{
    /* Validation */
    if (meter == NULL || htim == NULL || htim->Instance != TIM3) {
        return;
    }

    /* Read captured timer value from CCR1 (TIM3_CH1) */
    uint32_t current_capture = HAL_TIM_ReadCapturedValue(htim, TIM_CHANNEL_1);

    /* Calculate period in timer ticks (1 tick = 1μs with prescaler 71) */
    uint32_t period_ticks;

    if (current_capture >= s_motor2_last_capture) {
        /* Normal case: no overflow */
        period_ticks = current_capture - s_motor2_last_capture;
    } else {
        /* Timer overflow occurred (16-bit counter wrapped) */
        period_ticks = (0xFFFF - s_motor2_last_capture) + current_capture + 1;
        meter->motor2_overflow_count++;
    }

    /* Update last capture value */
    s_motor2_last_capture = current_capture;

    /* Validate period range */
    if (!validate_period(period_ticks)) {
        meter->motor2_error_count++;
        return;
    }

    /* Period is in microseconds (1:1 with ticks at 1MHz timer clock) */
    meter->motor2_period_us = period_ticks;

    /* Calculate frequency: f = 1,000,000 / period_us */
    if (period_ticks > 0) {
        meter->motor2_frequency_hz = METER_TIMER_FREQUENCY_HZ / period_ticks;
    } else {
        meter->motor2_frequency_hz = 0;
    }

    /* Calculate RPM: RPM = (frequency × 60) / pole_pairs */
    meter->motor2_rpm = calculate_rpm(meter->motor2_frequency_hz, meter->motor_pole_pairs);

    /* Validate RPM range */
    if (!validate_rpm(meter->motor2_rpm)) {
        meter->motor2_error_count++;
        meter->motor2_rpm = 0;
        meter->motor2_valid = false;
        return;
    }

    /* Update timestamp and validity */
    meter->motor2_last_update_ms = HAL_GetTick();
    meter->motor2_valid = true;
    meter->motor2_capture_count++;
}

/**
 * @brief TIM3 CH2 input capture callback (Motor 1 - PA7)
 *
 * Interrupt handler for Motor 1 meter pulse capture.
 * Calculates period, frequency, and RPM from timer capture value.
 */
void meter_capture_tim3_ch2_callback(meter_capture_t *meter, TIM_HandleTypeDef *htim)
{
    /* Validation */
    if (meter == NULL || htim == NULL || htim->Instance != TIM3) {
        return;
    }

    /* Read captured timer value from CCR2 (TIM3_CH2) */
    uint32_t current_capture = HAL_TIM_ReadCapturedValue(htim, TIM_CHANNEL_2);

    /* Calculate period in timer ticks (1 tick = 1μs with prescaler 71) */
    uint32_t period_ticks;

    if (current_capture >= s_motor1_last_capture) {
        /* Normal case: no overflow */
        period_ticks = current_capture - s_motor1_last_capture;
    } else {
        /* Timer overflow occurred (16-bit counter wrapped) */
        period_ticks = (0xFFFF - s_motor1_last_capture) + current_capture + 1;
        meter->motor1_overflow_count++;
    }

    /* Update last capture value */
    s_motor1_last_capture = current_capture;

    /* Validate period range */
    if (!validate_period(period_ticks)) {
        meter->motor1_error_count++;
        return;
    }

    /* Period is in microseconds (1:1 with ticks at 1MHz timer clock) */
    meter->motor1_period_us = period_ticks;

    /* Calculate frequency: f = 1,000,000 / period_us */
    if (period_ticks > 0) {
        meter->motor1_frequency_hz = METER_TIMER_FREQUENCY_HZ / period_ticks;
    } else {
        meter->motor1_frequency_hz = 0;
    }

    /* Calculate RPM: RPM = (frequency × 60) / pole_pairs */
    meter->motor1_rpm = calculate_rpm(meter->motor1_frequency_hz, meter->motor_pole_pairs);

    /* Validate RPM range */
    if (!validate_rpm(meter->motor1_rpm)) {
        meter->motor1_error_count++;
        meter->motor1_rpm = 0;
        meter->motor1_valid = false;
        return;
    }

    /* Update timestamp and validity */
    meter->motor1_last_update_ms = HAL_GetTick();
    meter->motor1_valid = true;
    meter->motor1_capture_count++;
}

/*============================================================================*/
/* PRIVATE HELPER FUNCTIONS                                                   */
/*============================================================================*/

/**
 * @brief Validate RPM is within acceptable range
 *
 * @param rpm   RPM value to validate
 * @return true if RPM is valid, false otherwise
 */
static bool validate_rpm(uint32_t rpm)
{
    return (rpm >= METER_MIN_RPM_THRESHOLD && rpm <= METER_MAX_RPM_THRESHOLD);
}

/**
 * @brief Validate period is within acceptable range
 *
 * Filters out noise (very short periods) and detects stopped motor
 * (very long periods).
 *
 * @param period_us     Period in microseconds
 * @return true if period is valid, false otherwise
 */
static bool validate_period(uint32_t period_us)
{
    /* Reject very short periods (noise) */
    if (period_us < METER_MIN_PERIOD_US) {
        return false;
    }

    /* Reject very long periods (motor stopped or invalid) */
    if (period_us > METER_MAX_PERIOD_US) {
        return false;
    }

    return true;
}

/**
 * @brief Calculate RPM from frequency and pole pairs
 *
 * Formula: RPM = (Frequency × 60) / Pole_Pairs
 *
 * @param frequency_hz  Pulse frequency in Hz
 * @param pole_pairs    Motor pole pairs
 * @return Calculated RPM value
 */
static uint32_t calculate_rpm(uint32_t frequency_hz, uint8_t pole_pairs)
{
    if (pole_pairs == 0) {
        return 0;
    }

    /* RPM = (frequency × 60) / pole_pairs */
    return (frequency_hz * 60) / pole_pairs;
}
