/**
 * @file meter_capture.h
 * @brief Timer Input Capture Driver for Kelly Motor Controller Meter Signals
 *
 * This module implements high-precision frequency measurement for Kelly motor
 * controller meter outputs using hardware timer input capture. The meter signals
 * are 5V square waves with frequency proportional to motor RPM.
 *
 * Hardware Configuration:
 * - Motor 1 (Left Wheel):  PA7 (Pin 17) → TIM3_CH2
 * - Motor 2 (Right Wheel): PA6 (Pin 16) → TIM3_CH1 (or TIM16_CH1 - prefer TIM3)
 *
 * Signal Characteristics:
 * - Input: 5V CMOS square wave (Kelly meter output)
 * - Frequency: (Motor RPM / 60) × Motor Pole Pairs
 * - Typical Range: 0-200 Hz (for 3000 RPM, 4 pole pairs)
 *
 * Timer Configuration (in STM32CubeMX):
 * - TIM3: Input capture mode (rising edge trigger) on CH1 and CH2
 * - Prescaler: 71 (72MHz / 72 = 1MHz → 1μs resolution)
 * - Counter Period: 65535 (16-bit auto-reload)
 * - Enable capture/compare interrupts for both channels
 *
 * Alternative: Use TIM16_CH1 for Motor 2 if TIM3 conflicts exist
 *
 * @note This module is interrupt-driven with minimal CPU overhead
 * @note Call meter_capture_process() from main loop to handle timeouts
 *
 * @author ril3y
 * @date 2025-10-27
 * @version 1.0
 */

#ifndef METER_CAPTURE_H
#define METER_CAPTURE_H

#ifdef __cplusplus
extern "C" {
#endif

#include "stm32f1xx_hal.h"
#include <stdint.h>
#include <stdbool.h>

/*============================================================================*/
/* CONFIGURATION CONSTANTS                                                    */
/*============================================================================*/

/** Timer prescaler: 72MHz / 72 = 1MHz (1μs resolution) */
#define METER_TIMER_PRESCALER       71

/** Timer clock frequency after prescaler (Hz) */
#define METER_TIMER_FREQUENCY_HZ    1000000

/** Minimum detectable RPM threshold (below this = stopped) */
#define METER_MIN_RPM_THRESHOLD     10

/** Maximum reasonable RPM threshold (above this = invalid/noise) */
#define METER_MAX_RPM_THRESHOLD     10000

/** Default motor pole pairs (4 pole pairs = 8-pole motor) */
#define METER_DEFAULT_POLE_PAIRS    4

/** Default timeout for stale data (milliseconds) */
#define METER_DEFAULT_TIMEOUT_MS    1000

/** Minimum period threshold to avoid noise (microseconds) */
#define METER_MIN_PERIOD_US         100

/** Maximum period threshold for low RPM detection (microseconds) */
#define METER_MAX_PERIOD_US         1000000

/*============================================================================*/
/* DATA STRUCTURES                                                            */
/*============================================================================*/

/**
 * @brief Meter capture data structure
 *
 * Contains all measured data and configuration for both motor meter inputs.
 * This structure should be allocated by the application and passed to all
 * meter_capture_* functions.
 */
typedef struct {
    /* Motor 1 Data (PA7 - TIM3_CH2) */
    uint32_t motor1_rpm;              /**< Calculated RPM */
    uint32_t motor1_frequency_hz;     /**< Pulse frequency in Hz */
    uint32_t motor1_period_us;        /**< Period between pulses in microseconds */
    uint32_t motor1_last_update_ms;   /**< Timestamp of last pulse (HAL_GetTick) */
    bool motor1_valid;                /**< True if recent data (< timeout_ms old) */

    /* Motor 2 Data (PA6 - TIM3_CH1) */
    uint32_t motor2_rpm;              /**< Calculated RPM */
    uint32_t motor2_frequency_hz;     /**< Pulse frequency in Hz */
    uint32_t motor2_period_us;        /**< Period between pulses in microseconds */
    uint32_t motor2_last_update_ms;   /**< Timestamp of last pulse (HAL_GetTick) */
    bool motor2_valid;                /**< True if recent data (< timeout_ms old) */

    /* Configuration */
    uint8_t motor_pole_pairs;         /**< Motor pole pairs (default: 4 for 8-pole motor) */
    uint32_t timeout_ms;              /**< Timeout for stale data (default: 1000ms) */

    /* Statistics */
    uint32_t motor1_capture_count;    /**< Total valid captures for motor 1 */
    uint32_t motor2_capture_count;    /**< Total valid captures for motor 2 */
    uint32_t motor1_overflow_count;   /**< Timer overflow events for motor 1 */
    uint32_t motor2_overflow_count;   /**< Timer overflow events for motor 2 */
    uint32_t motor1_error_count;      /**< Invalid capture events for motor 1 */
    uint32_t motor2_error_count;      /**< Invalid capture events for motor 2 */

    /* Internal State (do not modify directly) */
    bool initialized;                 /**< Internal: true if module initialized */
    bool started;                     /**< Internal: true if capture started */
} meter_capture_t;

/*============================================================================*/
/* PUBLIC FUNCTION PROTOTYPES                                                 */
/*============================================================================*/

/**
 * @brief Initialize the meter capture module
 *
 * Sets up the meter_capture_t structure with default values and configuration.
 * Must be called before meter_capture_start().
 *
 * @param meter         Pointer to meter_capture_t structure
 * @param pole_pairs    Motor pole pairs (typically 4 for 8-pole motor)
 * @param timeout_ms    Timeout for stale data in milliseconds
 *
 * @note Does not start timer capture - call meter_capture_start() after init
 */
void meter_capture_init(meter_capture_t *meter, uint8_t pole_pairs, uint32_t timeout_ms);

/**
 * @brief Start timer input capture for both motors
 *
 * Configures and starts TIM3 input capture on both channels.
 * Enables interrupts for capture events.
 *
 * @param meter     Pointer to initialized meter_capture_t structure
 * @param htim3     Pointer to TIM3 handle (Motor 1 CH2, Motor 2 CH1)
 *
 * @return true if started successfully, false on error
 *
 * @note Timer must be configured in CubeMX with:
 *       - TIM3_CH1: Input Capture Mode (rising edge) for Motor 2 (PA6)
 *       - TIM3_CH2: Input Capture Mode (rising edge) for Motor 1 (PA7)
 *       - Prescaler = 71 (1μs resolution)
 *       - Interrupts enabled
 */
bool meter_capture_start(meter_capture_t *meter, TIM_HandleTypeDef *htim3);

/**
 * @brief Stop timer input capture for both motors
 *
 * Disables timer capture interrupts and stops the timers.
 *
 * @param meter     Pointer to meter_capture_t structure
 */
void meter_capture_stop(meter_capture_t *meter);

/**
 * @brief Process timeout detection for stale data
 *
 * Call this function periodically from main loop (e.g., every 100ms).
 * Checks if data is stale and sets RPM to 0 if timeout exceeded.
 *
 * @param meter     Pointer to meter_capture_t structure
 *
 * @note This function is not time-critical and can be called from main loop
 */
void meter_capture_process(meter_capture_t *meter);

/**
 * @brief Check if Motor 1 data is valid
 *
 * @param meter     Pointer to meter_capture_t structure
 * @return true if data is valid and recent, false otherwise
 */
static inline bool meter_capture_is_motor1_valid(const meter_capture_t *meter)
{
    return meter ? meter->motor1_valid : false;
}

/**
 * @brief Check if Motor 2 data is valid
 *
 * @param meter     Pointer to meter_capture_t structure
 * @return true if data is valid and recent, false otherwise
 */
static inline bool meter_capture_is_motor2_valid(const meter_capture_t *meter)
{
    return meter ? meter->motor2_valid : false;
}

/**
 * @brief Get Motor 1 RPM with validity flag
 *
 * @param meter     Pointer to meter_capture_t structure
 * @param rpm       Output: Current RPM value
 * @param valid     Output: true if data is valid and recent
 *
 * @note Both rpm and valid pointers must not be NULL
 */
void meter_capture_get_motor1_rpm(const meter_capture_t *meter, uint32_t *rpm, bool *valid);

/**
 * @brief Get Motor 2 RPM with validity flag
 *
 * @param meter     Pointer to meter_capture_t structure
 * @param rpm       Output: Current RPM value
 * @param valid     Output: true if data is valid and recent
 *
 * @note Both rpm and valid pointers must not be NULL
 */
void meter_capture_get_motor2_rpm(const meter_capture_t *meter, uint32_t *rpm, bool *valid);

/**
 * @brief Reset all statistics counters
 *
 * Clears capture counts, overflow counts, and error counts.
 * Does not reset current RPM values or timestamps.
 *
 * @param meter     Pointer to meter_capture_t structure
 */
void meter_capture_reset_stats(meter_capture_t *meter);

/*============================================================================*/
/* INTERRUPT SERVICE ROUTINE CALLBACKS                                        */
/*============================================================================*/

/**
 * @brief TIM3 CH1 input capture callback (Motor 2)
 *
 * Called from HAL_TIM_IC_CaptureCallback() when TIM3_CH1 capture event occurs.
 * Calculates period, frequency, and RPM for Motor 2.
 *
 * @param meter     Pointer to meter_capture_t structure
 * @param htim      Pointer to TIM3 handle
 *
 * @note This function runs in interrupt context - keep it fast!
 * @note Must be called from HAL_TIM_IC_CaptureCallback() for TIM3_CH1
 */
void meter_capture_tim3_ch1_callback(meter_capture_t *meter, TIM_HandleTypeDef *htim);

/**
 * @brief TIM3 CH2 input capture callback (Motor 1)
 *
 * Called from HAL_TIM_IC_CaptureCallback() when TIM3_CH2 capture event occurs.
 * Calculates period, frequency, and RPM for Motor 1.
 *
 * @param meter     Pointer to meter_capture_t structure
 * @param htim      Pointer to TIM3 handle
 *
 * @note This function runs in interrupt context - keep it fast!
 * @note Must be called from HAL_TIM_IC_CaptureCallback() for TIM3_CH2
 */
void meter_capture_tim3_ch2_callback(meter_capture_t *meter, TIM_HandleTypeDef *htim);

#ifdef __cplusplus
}
#endif

#endif /* METER_CAPTURE_H */
