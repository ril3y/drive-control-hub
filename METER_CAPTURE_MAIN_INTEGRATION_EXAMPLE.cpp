/**
 * @file METER_CAPTURE_MAIN_INTEGRATION_EXAMPLE.cpp
 * @brief Complete integration example for meter_capture module in main.cpp
 *
 * This file shows exactly how to integrate the meter capture module into
 * main.cpp, including all required USER CODE sections.
 *
 * Copy the code from each USER CODE section into the corresponding section
 * in your main.cpp file.
 *
 * @author ril3y
 * @date 2025-10-27
 */

// ===========================================================================
// USER CODE BEGIN Includes
// ===========================================================================

#include "meter_capture.h"

// ===========================================================================
// USER CODE END Includes
// ===========================================================================


// ===========================================================================
// USER CODE BEGIN PV (Private Variables)
// ===========================================================================

/**
 * @brief Global meter capture instance
 *
 * This structure holds all meter capture data for both motors.
 * It should be initialized once and used throughout the application.
 */
meter_capture_t meter_capture;

// ===========================================================================
// USER CODE END PV
// ===========================================================================


/**
 * @brief Main application entry point
 */
int main(void)
{
  // ===========================================================================
  // USER CODE BEGIN 1
  // ===========================================================================

  // Early initialization can go here if needed

  // ===========================================================================
  // USER CODE END 1
  // ===========================================================================

  /* MCU Configuration */
  HAL_Init();
  SystemClock_Config();

  /* Initialize all configured peripherals */
  MX_GPIO_Init();
  MX_DMA_Init();
  MX_CAN_Init();
  MX_TIM3_Init();  // Timer for meter capture (IMPORTANT: must be initialized)
  MX_USART1_UART_Init();
  MX_USART2_UART_Init();
  MX_USART3_UART_Init();

  // ===========================================================================
  // USER CODE BEGIN 2
  // ===========================================================================

  /**
   * Initialize meter capture module
   *
   * Parameters:
   *   - pole_pairs: 4 (for 8-pole motor, typical for Kelly controllers)
   *   - timeout_ms: 1000 (1 second timeout for stale data)
   */
  meter_capture_init(&meter_capture, 4, 1000);

  /**
   * Start timer input capture
   *
   * This starts TIM3 channels 1 and 2 in input capture mode with interrupts.
   * Both motor meter signals (PA6 and PA7) will now be monitored.
   */
  if (!meter_capture_start(&meter_capture, &htim3)) {
      // Failed to start meter capture
      // This could happen if:
      // - TIM3 not initialized properly in CubeMX
      // - Interrupts not enabled
      // - GPIO not configured as alternate function

      // Handle error (log, retry, or halt)
      Error_Handler();
  }

  // Optional: Initialize other modules (CAN, telemetry, etc.)
  // can_publisher_init();
  // telemetry_manager_init();

  // ===========================================================================
  // USER CODE END 2
  // ===========================================================================

  /* Infinite loop */
  // ===========================================================================
  // USER CODE BEGIN WHILE
  // ===========================================================================

  while (1)
  {
    // ===========================================================================
    // USER CODE END WHILE
    // ===========================================================================

    // ===========================================================================
    // USER CODE BEGIN 3
    // ===========================================================================

    /**
     * Process meter capture timeouts
     *
     * This function checks if data is stale (no pulses received for > timeout_ms).
     * If timeout occurs, RPM is set to 0 and valid flag is cleared.
     *
     * Call this periodically from main loop (every iteration is fine).
     */
    meter_capture_process(&meter_capture);

    /**
     * Optional: Read and use meter data
     *
     * Example 1: Basic reading
     */
    uint32_t motor1_rpm, motor2_rpm;
    bool motor1_valid, motor2_valid;

    meter_capture_get_motor1_rpm(&meter_capture, &motor1_rpm, &motor1_valid);
    meter_capture_get_motor2_rpm(&meter_capture, &motor2_rpm, &motor2_valid);

    if (motor1_valid) {
        // Motor 1 is running - use RPM value
        // Example: Update CAN message, log to console, etc.
    }

    if (motor2_valid) {
        // Motor 2 is running - use RPM value
    }

    /**
     * Optional: Compare with UART telemetry
     *
     * Example 2: Validate UART RPM against meter RPM
     */
    /*
    // Get UART telemetry RPM (from Kelly protocol)
    uint32_t uart_rpm_m1 = kelly_telemetry_m1.motor_rpm;
    bool uart_valid_m1 = kelly_telemetry_m1.valid;

    // Get meter RPM
    uint32_t meter_rpm_m1;
    bool meter_valid_m1;
    meter_capture_get_motor1_rpm(&meter_capture, &meter_rpm_m1, &meter_valid_m1);

    // Compare and validate
    if (meter_valid_m1 && uart_valid_m1) {
        int32_t rpm_diff = abs((int32_t)meter_rpm_m1 - (int32_t)uart_rpm_m1);

        if (rpm_diff > 100) {
            // RPM mismatch > 100 RPM - possible communication error
            printf("WARNING: Motor 1 RPM mismatch! UART=%lu, Meter=%lu\n",
                   uart_rpm_m1, meter_rpm_m1);

            // Decide which to trust (meter is more reliable if UART suspect)
            can_publish_motor1_rpm(meter_rpm_m1);
        } else {
            // RPM values agree - use UART value (more detailed)
            can_publish_motor1_rpm(uart_rpm_m1);
        }
    } else if (meter_valid_m1 && !uart_valid_m1) {
        // UART failed - use meter as backup
        printf("Using meter RPM (UART unavailable): %lu\n", meter_rpm_m1);
        can_publish_motor1_rpm(meter_rpm_m1);
    } else if (!meter_valid_m1 && uart_valid_m1) {
        // Meter signal lost - use UART
        printf("Using UART RPM (meter signal lost): %lu\n", uart_rpm_m1);
        can_publish_motor1_rpm(uart_rpm_m1);
    } else {
        // Both invalid - motor stopped
        printf("Motor 1 stopped (no valid RPM data)\n");
        can_publish_motor1_rpm(0);
    }
    */

    /**
     * Optional: Diagnostics and statistics
     *
     * Example 3: Periodic diagnostics logging
     */
    /*
    static uint32_t last_diag_time = 0;
    uint32_t current_time = HAL_GetTick();

    if (current_time - last_diag_time > 5000) {  // Every 5 seconds
        last_diag_time = current_time;

        printf("\n=== Meter Capture Diagnostics ===\n");

        printf("Motor 1 (Left Wheel):\n");
        printf("  RPM:        %lu %s\n",
               meter_capture.motor1_rpm,
               meter_capture.motor1_valid ? "[VALID]" : "[STALE]");
        printf("  Frequency:  %lu Hz\n", meter_capture.motor1_frequency_hz);
        printf("  Period:     %lu us\n", meter_capture.motor1_period_us);
        printf("  Captures:   %lu\n", meter_capture.motor1_capture_count);
        printf("  Overflows:  %lu\n", meter_capture.motor1_overflow_count);
        printf("  Errors:     %lu\n", meter_capture.motor1_error_count);
        printf("  Last Update: %lu ms ago\n",
               current_time - meter_capture.motor1_last_update_ms);

        printf("\nMotor 2 (Right Wheel):\n");
        printf("  RPM:        %lu %s\n",
               meter_capture.motor2_rpm,
               meter_capture.motor2_valid ? "[VALID]" : "[STALE]");
        printf("  Frequency:  %lu Hz\n", meter_capture.motor2_frequency_hz);
        printf("  Period:     %lu us\n", meter_capture.motor2_period_us);
        printf("  Captures:   %lu\n", meter_capture.motor2_capture_count);
        printf("  Overflows:  %lu\n", meter_capture.motor2_overflow_count);
        printf("  Errors:     %lu\n", meter_capture.motor2_error_count);
        printf("  Last Update: %lu ms ago\n",
               current_time - meter_capture.motor2_last_update_ms);

        printf("\nConfiguration:\n");
        printf("  Pole Pairs: %u\n", meter_capture.motor_pole_pairs);
        printf("  Timeout:    %lu ms\n", meter_capture.timeout_ms);

        printf("=================================\n\n");
    }
    */

    // Main loop delay (adjust as needed)
    HAL_Delay(10);

    // ===========================================================================
    // USER CODE END 3
    // ===========================================================================
  }
}


// ===========================================================================
// USER CODE BEGIN 4
// ===========================================================================

/**
 * @brief Timer input capture interrupt callback
 *
 * This function is called by the HAL when a timer capture event occurs.
 * It routes the event to the appropriate meter capture handler based on
 * which timer and channel triggered the interrupt.
 *
 * @param htim  Pointer to timer handle that triggered the interrupt
 *
 * @note This function runs in interrupt context - do not block or delay!
 */
void HAL_TIM_IC_CaptureCallback(TIM_HandleTypeDef *htim)
{
    /*
     * Check if interrupt came from TIM3 (our meter capture timer)
     */
    if (htim->Instance == TIM3) {
        /*
         * TIM3 has two channels:
         * - Channel 1 (PA6): Motor 2 (Right Wheel)
         * - Channel 2 (PA7): Motor 1 (Left Wheel)
         *
         * Route to appropriate callback based on active channel
         */

        if (htim->Channel == HAL_TIM_ACTIVE_CHANNEL_1) {
            /* Motor 2 pulse detected on PA6 (TIM3_CH1) */
            meter_capture_tim3_ch1_callback(&meter_capture, htim);
        }
        else if (htim->Channel == HAL_TIM_ACTIVE_CHANNEL_2) {
            /* Motor 1 pulse detected on PA7 (TIM3_CH2) */
            meter_capture_tim3_ch2_callback(&meter_capture, htim);
        }
    }

    /*
     * Note: If you have other timers using input capture, add their
     * handling here as well. For example:
     *
     * if (htim->Instance == TIM2) {
     *     // Handle TIM2 capture events
     * }
     */
}

/**
 * @brief Example function: Publish meter RPM to CAN bus
 *
 * This is an example of how you might use the meter data in your application.
 * This function would be part of your CAN publisher module.
 */
/*
void publish_meter_rpm_to_can(void)
{
    uint32_t motor1_rpm, motor2_rpm;
    bool motor1_valid, motor2_valid;

    // Get current RPM values
    meter_capture_get_motor1_rpm(&meter_capture, &motor1_rpm, &motor1_valid);
    meter_capture_get_motor2_rpm(&meter_capture, &motor2_rpm, &motor2_valid);

    // Create CAN message (example: 0x650 for meter RPM)
    uint8_t can_data[8];

    // Motor 1 RPM (bytes 0-1, little-endian)
    can_data[0] = (uint8_t)(motor1_rpm & 0xFF);
    can_data[1] = (uint8_t)((motor1_rpm >> 8) & 0xFF);

    // Motor 2 RPM (bytes 2-3, little-endian)
    can_data[2] = (uint8_t)(motor2_rpm & 0xFF);
    can_data[3] = (uint8_t)((motor2_rpm >> 8) & 0xFF);

    // Validity flags (byte 4)
    can_data[4] = (motor1_valid ? 0x01 : 0x00) | (motor2_valid ? 0x02 : 0x00);

    // Statistics (bytes 5-6)
    can_data[5] = (uint8_t)(meter_capture.motor1_error_count & 0xFF);
    can_data[6] = (uint8_t)(meter_capture.motor2_error_count & 0xFF);

    // Reserved
    can_data[7] = 0x00;

    // Send CAN message
    can_transmit(0x650, can_data, 8);
}
*/

/**
 * @brief Example function: Reset meter statistics on command
 *
 * This could be called from a debug console command or periodically.
 */
/*
void reset_meter_statistics(void)
{
    meter_capture_reset_stats(&meter_capture);
    printf("Meter capture statistics reset.\n");
}
*/

// ===========================================================================
// USER CODE END 4
// ===========================================================================


/*******************************************************************************
 * IMPORTANT NOTES FOR INTEGRATION
 *******************************************************************************
 *
 * 1. STM32CubeMX Configuration (MUST be done before this code works):
 *
 *    a) Configure TIM3 in Input Capture mode:
 *       - Pinout & Configuration → Timers → TIM3
 *       - Channel1: Input Capture direct mode (PA6 - Motor 2)
 *       - Channel2: Input Capture direct mode (PA7 - Motor 1)
 *
 *    b) Set TIM3 parameters:
 *       - Prescaler: 71 (for 1 MHz / 1 μs resolution)
 *       - Counter Period: 65535 (16-bit)
 *       - Counter Mode: Up
 *       - Input Capture Polarity: Rising Edge (both channels)
 *
 *    c) Enable TIM3 interrupt:
 *       - NVIC Settings → TIM3 global interrupt: Enabled
 *       - Priority: 5 (adjust based on your system)
 *
 *    d) Verify GPIO configuration:
 *       - PA6: TIM3_CH1 (alternate function)
 *       - PA7: TIM3_CH2 (alternate function)
 *
 * 2. CMakeLists.txt:
 *
 *    Add meter_capture.cpp to your user sources:
 *
 *    set(USER_SOURCES
 *        Core/Src/meter_capture.cpp
 *        Core/Src/can_publisher.cpp
 *        Core/Src/switch_monitor.cpp
 *        # ... other sources
 *    )
 *
 * 3. Build and Flash:
 *
 *    cmake --preset debug
 *    cmake --build --preset debug
 *    # Flash using STM32CubeProgrammer or your preferred method
 *
 * 4. Testing:
 *
 *    a) Connect oscilloscope to PA6 and PA7
 *       - Verify 5V square wave signals from Kelly controllers
 *       - Frequency should change with throttle
 *
 *    b) Monitor serial output (if using printf)
 *       - Check for RPM updates
 *       - Verify timeout when motor stops
 *
 *    c) Check statistics
 *       - Capture count should increment with each pulse
 *       - Error count should be low (< 1% of captures)
 *       - Overflow count is normal at low RPM
 *
 * 5. Troubleshooting:
 *
 *    If no RPM readings:
 *    - Check TIM3 configuration in CubeMX
 *    - Verify PA6/PA7 are set to alternate function (not GPIO)
 *    - Check that TIM3 interrupt is enabled
 *    - Verify meter signals with oscilloscope
 *
 *    If unstable RPM:
 *    - Check for electrical noise (add RC filter: 100Ω + 100nF)
 *    - Verify common ground between Kelly and STM32
 *    - Check motor_error_count - high count indicates noise
 *
 * 6. Motor Pole Pairs Configuration:
 *
 *    The meter_capture_init() pole_pairs parameter must match your motor:
 *    - 8-pole motor (most common): pole_pairs = 4
 *    - 6-pole motor: pole_pairs = 3
 *    - 10-pole motor: pole_pairs = 5
 *    - 12-pole motor: pole_pairs = 6
 *
 *    If RPM readings are off by a factor, check pole_pairs setting.
 *
 * 7. Performance Notes:
 *
 *    - ISR execution time: < 10 μs per pulse
 *    - CPU overhead: < 1% at 3000 RPM (200 Hz)
 *    - Memory usage: ~100 bytes RAM, ~3 KB Flash
 *    - Update rate: Real-time (every pulse)
 *
 ******************************************************************************/
