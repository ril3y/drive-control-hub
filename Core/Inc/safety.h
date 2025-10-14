/**
 * @file safety.h
 * @brief Vehicle Safety System - Speed Monitoring & Rollaway Prevention
 *
 * This module provides:
 * - Speed calculation from motor meter pins (M1/M2)
 * - Rollaway detection using speed + direction + switch states
 * - Safety interventions (warnings, brake control)
 * - Vehicle state monitoring and CAN messaging
 *
 * Hardware Requirements:
 * - PA6: METER_M2 (right motor pulse input)
 * - PA7: METER_M1 (left motor pulse input)
 * - Kelly UART telemetry (motor direction from RPM)
 * - Switch inputs (forward, reverse, brake, foot)
 *
 * @author ril3y
 * @date 2025-01-14
 */

#ifndef SAFETY_H
#define SAFETY_H

#ifdef __cplusplus
extern "C" {
#endif

#include <stdint.h>
#include <stdbool.h>
#include "stm32f1xx_hal.h"
#include "telemetry_manager.h"
#include "switch_monitor.h"

/* ============================================================================
 * CONFIGURATION CONSTANTS
 * ========================================================================== */

#define SPEED_SENSOR_POLL_INTERVAL_MS   100    // Update speed every 100ms
#define ROLLAWAY_SPEED_THRESHOLD_MPH    0.5f   // Minimum speed to detect rollaway
#define ROLLAWAY_DETECTION_DELAY_MS     200    // Confirmation delay before action
#define SPEED_SENSOR_TIMEOUT_MS         2000   // No pulses = stopped

/* Default calibration values (can be adjusted per vehicle) */
#define DEFAULT_PULSES_PER_REVOLUTION   1      // Check Kelly controller manual
#define DEFAULT_GEAR_RATIO              12.5f  // Typical golf cart gear ratio
#define DEFAULT_WHEEL_DIAMETER_INCHES   18.0f  // 18" wheels typical

/* ============================================================================
 * TYPE DEFINITIONS
 * ========================================================================== */

/**
 * @brief Speed sensor state for single motor/wheel
 */
typedef struct {
    // Hardware
    GPIO_TypeDef *meter_gpio_port;
    uint16_t meter_gpio_pin;

    // Pulse counting
    volatile uint32_t pulse_count;      // Total pulses (updated in interrupt)
    uint32_t last_pulse_count;          // Previous reading
    uint32_t last_update_time;          // Last calculation time (ms)
    uint32_t last_pulse_time;           // Last pulse received (for timeout)

    // Calculated values
    float rpm;                          // Motor RPM
    float speed_mph;                    // Ground speed in mph

    // Calibration
    uint16_t pulses_per_revolution;     // Pulses per motor rev
    float gear_ratio;                   // Motor:wheel gear ratio
    float wheel_circumference_inches;   // Wheel circumference

    // Status
    bool data_valid;                    // Speed data is valid

} speed_sensor_t;

/**
 * @brief Rollaway prevention states
 */
typedef enum {
    ROLLAWAY_NONE = 0,          // Normal operation
    ROLLAWAY_DETECTED,          // Rollaway condition detected
    ROLLAWAY_WARNING,           // Warning active, waiting for confirmation
    ROLLAWAY_BRAKING            // Automatic brake applied
} rollaway_state_t;

/**
 * @brief Rollaway prevention system
 */
typedef struct {
    // Speed sensors
    speed_sensor_t *motor1_speed;       // Left motor speed
    speed_sensor_t *motor2_speed;       // Right motor speed

    // Telemetry (for direction)
    telemetry_manager_t *telemetry;

    // Switches (for driver intent)
    switch_monitor_t *switches;

    // State
    rollaway_state_t state;
    uint32_t detection_time;            // When rollaway first detected
    uint32_t warning_count;             // Number of rollaway events

    // Configuration
    float speed_threshold_mph;          // Min speed to trigger
    uint32_t detection_delay_ms;        // Confirmation delay
    bool brake_output_enabled;          // Can we control brake?

} rollaway_prevention_t;

/**
 * @brief Complete vehicle state (combines all sensors)
 */
typedef struct {
    // Speed (from meter pins)
    float left_wheel_speed_mph;
    float right_wheel_speed_mph;
    float vehicle_speed_mph;            // Average of both wheels

    // Direction (from Kelly UART telemetry)
    int8_t motor_direction;             // 1=forward, -1=reverse, 0=stopped

    // Driver intent (from switches)
    bool driver_wants_forward;
    bool driver_wants_reverse;
    bool driver_pressing_throttle;      // Foot switch
    bool driver_pressing_brake;
    bool driver_parking_brake;          // Parking brake

    // Computed states
    bool is_rollaway;
    bool direction_mismatch;
    bool unintended_movement;
    bool data_valid;

    // Timestamp
    uint32_t timestamp;

} vehicle_state_t;

/* ============================================================================
 * FUNCTION PROTOTYPES - SPEED SENSOR
 * ========================================================================== */

/**
 * @brief Initialize speed sensor for one motor/wheel
 * @param sensor Pointer to speed sensor structure
 * @param gpio_port GPIO port for meter pin
 * @param gpio_pin GPIO pin for meter pin
 * @return true if successful
 */
bool speed_sensor_init(speed_sensor_t *sensor,
                       GPIO_TypeDef *gpio_port,
                       uint16_t gpio_pin);

/**
 * @brief Set calibration parameters
 * @param sensor Pointer to speed sensor
 * @param pulses_per_rev Pulses per motor revolution (from Kelly config)
 * @param gear_ratio Motor:wheel gear ratio
 * @param wheel_diameter_inches Wheel diameter in inches
 */
void speed_sensor_set_calibration(speed_sensor_t *sensor,
                                  uint16_t pulses_per_rev,
                                  float gear_ratio,
                                  float wheel_diameter_inches);

/**
 * @brief Update speed calculation (call periodically, e.g., every 100ms)
 * @param sensor Pointer to speed sensor
 */
void speed_sensor_update(speed_sensor_t *sensor);

/**
 * @brief Get current speed in mph
 * @param sensor Pointer to speed sensor
 * @return Speed in mph (0.0 if invalid)
 */
float speed_sensor_get_speed_mph(speed_sensor_t *sensor);

/**
 * @brief Get motor RPM
 * @param sensor Pointer to speed sensor
 * @return Motor RPM (magnitude only, no direction)
 */
float speed_sensor_get_rpm(speed_sensor_t *sensor);

/**
 * @brief Check if speed data is valid
 * @param sensor Pointer to speed sensor
 * @return true if data is current and valid
 */
bool speed_sensor_is_valid(speed_sensor_t *sensor);

/**
 * @brief Clear statistics and reset sensor
 * @param sensor Pointer to speed sensor
 */
void speed_sensor_reset(speed_sensor_t *sensor);

/**
 * @brief Handle meter pin interrupt (call from EXTI handler)
 * @param sensor Pointer to speed sensor
 */
void speed_sensor_pulse_callback(speed_sensor_t *sensor);

/* ============================================================================
 * FUNCTION PROTOTYPES - ROLLAWAY PREVENTION
 * ========================================================================== */

/**
 * @brief Initialize rollaway prevention system
 * @param rollaway Pointer to rollaway structure
 * @param motor1_speed Pointer to motor 1 speed sensor
 * @param motor2_speed Pointer to motor 2 speed sensor
 * @param telemetry Pointer to telemetry manager
 * @param switches Pointer to switch monitor
 * @return true if successful
 */
bool rollaway_prevention_init(rollaway_prevention_t *rollaway,
                             speed_sensor_t *motor1_speed,
                             speed_sensor_t *motor2_speed,
                             telemetry_manager_t *telemetry,
                             switch_monitor_t *switches);

/**
 * @brief Process rollaway detection (call in main loop)
 * @param rollaway Pointer to rollaway structure
 */
void rollaway_prevention_process(rollaway_prevention_t *rollaway);

/**
 * @brief Check if rollaway is currently active
 * @param rollaway Pointer to rollaway structure
 * @return true if rollaway condition exists
 */
bool rollaway_prevention_is_active(rollaway_prevention_t *rollaway);

/**
 * @brief Get current rollaway state
 * @param rollaway Pointer to rollaway structure
 * @return Current state
 */
rollaway_state_t rollaway_prevention_get_state(rollaway_prevention_t *rollaway);

/**
 * @brief Enable/disable brake output control
 * @param rollaway Pointer to rollaway structure
 * @param enabled true to enable automatic braking
 */
void rollaway_prevention_set_brake_enabled(rollaway_prevention_t *rollaway,
                                          bool enabled);

/**
 * @brief Clear rollaway warning count
 * @param rollaway Pointer to rollaway structure
 */
void rollaway_prevention_clear_stats(rollaway_prevention_t *rollaway);

/* ============================================================================
 * FUNCTION PROTOTYPES - VEHICLE STATE
 * ========================================================================== */

/**
 * @brief Update complete vehicle state (combines all sensors)
 * @param state Pointer to vehicle state structure
 * @param motor1_speed Pointer to motor 1 speed sensor
 * @param motor2_speed Pointer to motor 2 speed sensor
 * @param telemetry Pointer to telemetry manager
 * @param switches Pointer to switch monitor
 */
void vehicle_state_update(vehicle_state_t *state,
                         speed_sensor_t *motor1_speed,
                         speed_sensor_t *motor2_speed,
                         telemetry_manager_t *telemetry,
                         switch_monitor_t *switches);

/**
 * @brief Get vehicle speed in mph (average of both wheels)
 * @param state Pointer to vehicle state
 * @return Speed in mph
 */
float vehicle_state_get_speed_mph(vehicle_state_t *state);

/**
 * @brief Check if vehicle is in rollaway condition
 * @param state Pointer to vehicle state
 * @return true if rollaway detected
 */
bool vehicle_state_is_rollaway(vehicle_state_t *state);

#ifdef __cplusplus
}
#endif

#endif /* SAFETY_H */
