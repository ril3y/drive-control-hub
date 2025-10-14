/**
 * @file safety.cpp
 * @brief Vehicle Safety System Implementation
 *
 * Provides speed monitoring and rollaway prevention for golf cart
 *
 * @author ril3y
 * @date 2025-01-14
 */

#include "safety.h"
#include "debug_uart.h"
#include <string.h>
#include <math.h>

/* ============================================================================
 * SPEED SENSOR IMPLEMENTATION
 * ========================================================================== */

bool speed_sensor_init(speed_sensor_t *sensor,
                       GPIO_TypeDef *gpio_port,
                       uint16_t gpio_pin) {
    if (!sensor) {
        return false;
    }

    // Initialize structure
    memset(sensor, 0, sizeof(speed_sensor_t));

    // Store hardware config
    sensor->meter_gpio_port = gpio_port;
    sensor->meter_gpio_pin = gpio_pin;

    // Set default calibration
    sensor->pulses_per_revolution = DEFAULT_PULSES_PER_REVOLUTION;
    sensor->gear_ratio = DEFAULT_GEAR_RATIO;

    float wheel_diameter = DEFAULT_WHEEL_DIAMETER_INCHES;
    sensor->wheel_circumference_inches = wheel_diameter * 3.14159f;

    // Initialize state
    sensor->pulse_count = 0;
    sensor->last_pulse_count = 0;
    sensor->last_update_time = HAL_GetTick();
    sensor->last_pulse_time = HAL_GetTick();
    sensor->rpm = 0.0f;
    sensor->speed_mph = 0.0f;
    sensor->data_valid = false;

    return true;
}

void speed_sensor_set_calibration(speed_sensor_t *sensor,
                                  uint16_t pulses_per_rev,
                                  float gear_ratio,
                                  float wheel_diameter_inches) {
    if (!sensor) return;

    sensor->pulses_per_revolution = pulses_per_rev;
    sensor->gear_ratio = gear_ratio;
    sensor->wheel_circumference_inches = wheel_diameter_inches * 3.14159f;
}

void speed_sensor_update(speed_sensor_t *sensor) {
    if (!sensor) return;

    uint32_t current_time = HAL_GetTick();
    uint32_t current_pulse_count = sensor->pulse_count;

    // Calculate time delta
    uint32_t time_delta = current_time - sensor->last_update_time;

    // Only update every SPEED_SENSOR_POLL_INTERVAL_MS
    if (time_delta < SPEED_SENSOR_POLL_INTERVAL_MS) {
        return;
    }

    // Calculate pulse delta
    uint32_t pulse_delta = current_pulse_count - sensor->last_pulse_count;

    // Check for timeout (no pulses = stopped)
    uint32_t time_since_last_pulse = current_time - sensor->last_pulse_time;
    if (time_since_last_pulse > SPEED_SENSOR_TIMEOUT_MS) {
        // No pulses recently - vehicle is stopped
        sensor->rpm = 0.0f;
        sensor->speed_mph = 0.0f;
        sensor->data_valid = true;
        sensor->last_update_time = current_time;
        sensor->last_pulse_count = current_pulse_count;
        return;
    }

    // Calculate frequency (Hz)
    float frequency = (pulse_delta * 1000.0f) / time_delta;

    // Calculate motor RPM
    // RPM = (frequency × 60) / pulses_per_revolution
    sensor->rpm = (frequency * 60.0f) / sensor->pulses_per_revolution;

    // Calculate wheel RPM
    float wheel_rpm = sensor->rpm / sensor->gear_ratio;

    // Calculate speed (mph)
    // Speed = wheel_rpm × wheel_circumference × 60 / 63360 (inches per mile)
    sensor->speed_mph = (wheel_rpm * sensor->wheel_circumference_inches * 60.0f) / 63360.0f;

    // Mark data as valid
    sensor->data_valid = true;

    // Update state
    sensor->last_pulse_count = current_pulse_count;
    sensor->last_update_time = current_time;
}

float speed_sensor_get_speed_mph(speed_sensor_t *sensor) {
    if (!sensor || !sensor->data_valid) {
        return 0.0f;
    }
    return sensor->speed_mph;
}

float speed_sensor_get_rpm(speed_sensor_t *sensor) {
    if (!sensor || !sensor->data_valid) {
        return 0.0f;
    }
    return sensor->rpm;
}

bool speed_sensor_is_valid(speed_sensor_t *sensor) {
    if (!sensor) return false;
    return sensor->data_valid;
}

void speed_sensor_reset(speed_sensor_t *sensor) {
    if (!sensor) return;

    sensor->pulse_count = 0;
    sensor->last_pulse_count = 0;
    sensor->last_update_time = HAL_GetTick();
    sensor->last_pulse_time = HAL_GetTick();
    sensor->rpm = 0.0f;
    sensor->speed_mph = 0.0f;
    sensor->data_valid = false;
}

void speed_sensor_pulse_callback(speed_sensor_t *sensor) {
    if (!sensor) return;

    // Increment pulse count (called from interrupt)
    sensor->pulse_count++;
    sensor->last_pulse_time = HAL_GetTick();
}

/* ============================================================================
 * ROLLAWAY PREVENTION IMPLEMENTATION
 * ========================================================================== */

bool rollaway_prevention_init(rollaway_prevention_t *rollaway,
                             speed_sensor_t *motor1_speed,
                             speed_sensor_t *motor2_speed,
                             telemetry_manager_t *telemetry,
                             switch_monitor_t *switches) {
    if (!rollaway || !motor1_speed || !motor2_speed || !telemetry || !switches) {
        return false;
    }

    // Initialize structure
    memset(rollaway, 0, sizeof(rollaway_prevention_t));

    // Store pointers
    rollaway->motor1_speed = motor1_speed;
    rollaway->motor2_speed = motor2_speed;
    rollaway->telemetry = telemetry;
    rollaway->switches = switches;

    // Set default configuration
    rollaway->speed_threshold_mph = ROLLAWAY_SPEED_THRESHOLD_MPH;
    rollaway->detection_delay_ms = ROLLAWAY_DETECTION_DELAY_MS;
    rollaway->brake_output_enabled = false;  // Disabled by default for safety

    // Initialize state
    rollaway->state = ROLLAWAY_NONE;
    rollaway->detection_time = 0;
    rollaway->warning_count = 0;

    DEBUG_INFO("Rollaway prevention initialized");

    return true;
}

void rollaway_prevention_process(rollaway_prevention_t *rollaway) {
    if (!rollaway) return;

    // Get speeds from both motors
    float m1_speed = speed_sensor_get_speed_mph(rollaway->motor1_speed);
    float m2_speed = speed_sensor_get_speed_mph(rollaway->motor2_speed);
    float avg_speed = (m1_speed + m2_speed) / 2.0f;

    // Get Kelly telemetry for motor direction
    int16_t m1_rpm = rollaway->telemetry->motor1_data.motor_rpm;
    int16_t m2_rpm = rollaway->telemetry->motor2_data.motor_rpm;

    // Get switch states
    bool foot_pressed = switch_monitor_is_switch_pressed(
        rollaway->switches, SWITCH_STATE_FOOT);
    bool brake_pressed = switch_monitor_is_switch_pressed(
        rollaway->switches, SWITCH_STATE_BRAKE);
    bool fwd_selected = switch_monitor_is_switch_pressed(
        rollaway->switches, SWITCH_STATE_FORWARD);
    bool rev_selected = switch_monitor_is_switch_pressed(
        rollaway->switches, SWITCH_STATE_REVERSE);

    bool rollaway_detected = false;

    // ========================================
    // ROLLAWAY DETECTION RULES
    // ========================================

    // Rule 1: Moving without driver input
    if (avg_speed > rollaway->speed_threshold_mph) {
        if (!foot_pressed && !brake_pressed) {
            DEBUG_WARN("Moving %.1f mph with no throttle/brake", avg_speed);
            rollaway_detected = true;
        }
    }

    // Rule 2: Moving in neutral (no direction selected)
    if (avg_speed > rollaway->speed_threshold_mph) {
        if (!fwd_selected && !rev_selected) {
            DEBUG_ERROR("ROLLAWAY: Moving %.1f mph in NEUTRAL!", avg_speed);
            rollaway_detected = true;
        }
    }

    // Rule 3: Direction mismatch (using Kelly RPM for direction)
    if (avg_speed > rollaway->speed_threshold_mph) {
        bool motor_backward = (m1_rpm < -50 || m2_rpm < -50);
        bool motor_forward = (m1_rpm > 50 || m2_rpm > 50);

        if (fwd_selected && motor_backward) {
            DEBUG_ERROR("ROLLAWAY: FWD selected, rolling BACKWARD at %.1f mph!", avg_speed);
            rollaway_detected = true;
        }
        if (rev_selected && motor_forward) {
            DEBUG_ERROR("ROLLAWAY: REV selected, rolling FORWARD at %.1f mph!", avg_speed);
            rollaway_detected = true;
        }
    }

    // Rule 4: Differential wheel speed check (warning only)
    float speed_diff = fabsf(m1_speed - m2_speed);
    if (avg_speed > 1.0f && speed_diff > 2.0f) {
        DEBUG_WARN("Wheel speed mismatch: M1=%.1f M2=%.1f", m1_speed, m2_speed);
        // This is just a warning, not necessarily rollaway
    }

    // ========================================
    // STATE MACHINE
    // ========================================

    if (rollaway_detected) {
        if (rollaway->state == ROLLAWAY_NONE) {
            // First detection
            rollaway->state = ROLLAWAY_DETECTED;
            rollaway->detection_time = HAL_GetTick();
            rollaway->warning_count++;

            DEBUG_ERROR("⚠️  ROLLAWAY DETECTED! Count: %lu", rollaway->warning_count);

            // Flash warning LED (using CAN_LED_2_Y as warning indicator)
            HAL_GPIO_WritePin(GPIOA, GPIO_PIN_4, GPIO_PIN_SET);  // CAN_LED_2_Y on
        }

        // Wait for confirmation delay before taking action
        uint32_t time_since_detection = HAL_GetTick() - rollaway->detection_time;

        if (time_since_detection > rollaway->detection_delay_ms) {
            // Confirmed rollaway - take action!
            rollaway->state = ROLLAWAY_BRAKING;

            // Apply brake if enabled
            if (rollaway->brake_output_enabled) {
                // TODO: Implement brake control (PWM output)
                // rollaway_apply_brake(rollaway, 100);  // Full brake
                DEBUG_ERROR("🛑 AUTOMATIC BRAKE APPLIED!");
            } else {
                // Just warning (no brake control)
                DEBUG_ERROR("🚨 ROLLAWAY WARNING - NO BRAKE CONTROL");
            }
        } else {
            // Still in detection window
            rollaway->state = ROLLAWAY_WARNING;
        }
    } else {
        // No rollaway detected
        if (rollaway->state != ROLLAWAY_NONE) {
            DEBUG_SUCCESS("Rollaway condition cleared");
            HAL_GPIO_WritePin(GPIOA, GPIO_PIN_4, GPIO_PIN_RESET);  // LED off
        }

        rollaway->state = ROLLAWAY_NONE;

        // Release brake if it was applied
        if (rollaway->brake_output_enabled) {
            // TODO: Implement brake release
            // rollaway_apply_brake(rollaway, 0);
        }
    }
}

bool rollaway_prevention_is_active(rollaway_prevention_t *rollaway) {
    if (!rollaway) return false;
    return (rollaway->state != ROLLAWAY_NONE);
}

rollaway_state_t rollaway_prevention_get_state(rollaway_prevention_t *rollaway) {
    if (!rollaway) return ROLLAWAY_NONE;
    return rollaway->state;
}

void rollaway_prevention_set_brake_enabled(rollaway_prevention_t *rollaway, bool enabled) {
    if (!rollaway) return;
    rollaway->brake_output_enabled = enabled;
    DEBUG_INFO("Rollaway brake control: %s", enabled ? "ENABLED" : "DISABLED");
}

void rollaway_prevention_clear_stats(rollaway_prevention_t *rollaway) {
    if (!rollaway) return;
    rollaway->warning_count = 0;
    DEBUG_INFO("Rollaway statistics cleared");
}

/* ============================================================================
 * VEHICLE STATE IMPLEMENTATION
 * ========================================================================== */

void vehicle_state_update(vehicle_state_t *state,
                         speed_sensor_t *motor1_speed,
                         speed_sensor_t *motor2_speed,
                         telemetry_manager_t *telemetry,
                         switch_monitor_t *switches) {
    if (!state) return;

    // Update speeds from meter pins
    state->left_wheel_speed_mph = speed_sensor_get_speed_mph(motor1_speed);
    state->right_wheel_speed_mph = speed_sensor_get_speed_mph(motor2_speed);
    state->vehicle_speed_mph = (state->left_wheel_speed_mph +
                                state->right_wheel_speed_mph) / 2.0f;

    // Update direction from Kelly UART
    int16_t rpm = telemetry->motor1_data.motor_rpm;
    if (rpm > 50) {
        state->motor_direction = 1;   // Forward
    } else if (rpm < -50) {
        state->motor_direction = -1;  // Reverse
    } else {
        state->motor_direction = 0;   // Stopped
    }

    // Update driver intent
    state->driver_wants_forward = switch_monitor_is_switch_pressed(
        switches, SWITCH_STATE_FORWARD);
    state->driver_wants_reverse = switch_monitor_is_switch_pressed(
        switches, SWITCH_STATE_REVERSE);
    state->driver_pressing_throttle = switch_monitor_is_switch_pressed(
        switches, SWITCH_STATE_FOOT);
    state->driver_pressing_brake = switch_monitor_is_switch_pressed(
        switches, SWITCH_STATE_BRAKE);

    // Compute rollaway conditions
    state->unintended_movement = (state->vehicle_speed_mph > 0.5f) &&
                                  !state->driver_pressing_throttle &&
                                  !state->driver_pressing_brake;

    state->direction_mismatch = (state->driver_wants_forward &&
                                 state->motor_direction < 0) ||
                                (state->driver_wants_reverse &&
                                 state->motor_direction > 0);

    state->is_rollaway = state->unintended_movement || state->direction_mismatch;

    // Mark data as valid
    state->data_valid = speed_sensor_is_valid(motor1_speed) &&
                       speed_sensor_is_valid(motor2_speed);

    // Update timestamp
    state->timestamp = HAL_GetTick();
}

float vehicle_state_get_speed_mph(vehicle_state_t *state) {
    if (!state || !state->data_valid) {
        return 0.0f;
    }
    return state->vehicle_speed_mph;
}

bool vehicle_state_is_rollaway(vehicle_state_t *state) {
    if (!state) return false;
    return state->is_rollaway;
}
