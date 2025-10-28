/**
 * @file hardware_config.h
 * @brief Centralized Hardware Configuration and Pin Definitions
 *
 * This file contains all hardware-specific pin definitions and peripheral
 * configurations for the Drive Control Hub. Update this file when hardware
 * revisions occur to maintain single-source-of-truth for pin mappings.
 *
 * @note This file is designed to be included throughout the codebase to
 *       ensure consistent pin usage across all modules.
 *
 * Hardware Revision: v1.0
 * MCU: STM32F103C8T6 (LQFP48)
 * Date: 2025-10-27
 */

#ifndef HARDWARE_CONFIG_H
#define HARDWARE_CONFIG_H

#ifdef __cplusplus
extern "C" {
#endif

#include "stm32f1xx_hal.h"

/*============================================================================*/
/* HARDWARE REVISION                                                          */
/*============================================================================*/

#define HARDWARE_REVISION_MAJOR     1
#define HARDWARE_REVISION_MINOR     0
#define HARDWARE_REVISION_STRING    "v1.0"

/*============================================================================*/
/* MCU CONFIGURATION                                                          */
/*============================================================================*/

#define MCU_PART_NUMBER             "STM32F103C8T6"
#define MCU_PACKAGE                 "LQFP48"
#define MCU_FLASH_SIZE_KB           64
#define MCU_RAM_SIZE_KB             20
#define MCU_SYSTEM_CLOCK_MHZ        72

/*============================================================================*/
/* CAN BUS CONFIGURATION                                                      */
/*============================================================================*/

/* CAN Peripheral */
#define CAN_PERIPHERAL              CAN1
#define CAN_BAUDRATE                500000      // 500 kbaud

/* CAN GPIO Pins */
#define CAN_TX_PIN                  GPIO_PIN_12
#define CAN_TX_PORT                 GPIOA
#define CAN_TX_MCU_PIN              33          // Physical pin number

#define CAN_RX_PIN                  GPIO_PIN_11
#define CAN_RX_PORT                 GPIOA
#define CAN_RX_MCU_PIN              32          // Physical pin number

/*============================================================================*/
/* MOTOR CONTROLLER UART INTERFACES                                           */
/*============================================================================*/

/* Motor 1 UART (USART1) */
#define MOTOR1_UART                 USART1
#define MOTOR1_UART_BAUDRATE        19200       // Kelly protocol: 19200 baud
#define MOTOR1_UART_DMA_RX_CHANNEL  DMA1_Channel5

#define MOTOR1_UART_TX_PIN          GPIO_PIN_9
#define MOTOR1_UART_TX_PORT         GPIOA
#define MOTOR1_UART_TX_MCU_PIN      30

#define MOTOR1_UART_RX_PIN          GPIO_PIN_10
#define MOTOR1_UART_RX_PORT         GPIOA
#define MOTOR1_UART_RX_MCU_PIN      31

/* Motor 2 UART (USART2) */
#define MOTOR2_UART                 USART2
#define MOTOR2_UART_BAUDRATE        19200       // Kelly protocol: 19200 baud
#define MOTOR2_UART_DMA_RX_CHANNEL  DMA1_Channel6

#define MOTOR2_UART_TX_PIN          GPIO_PIN_2
#define MOTOR2_UART_TX_PORT         GPIOA
#define MOTOR2_UART_TX_MCU_PIN      12

#define MOTOR2_UART_RX_PIN          GPIO_PIN_3
#define MOTOR2_UART_RX_PORT         GPIOA
#define MOTOR2_UART_RX_MCU_PIN      13

/*============================================================================*/
/* DEBUG UART INTERFACE                                                       */
/*============================================================================*/

/* Debug UART (USART3) */
#define DEBUG_UART                  USART3
#define DEBUG_UART_BAUDRATE         115200

#define DEBUG_UART_TX_PIN           GPIO_PIN_10
#define DEBUG_UART_TX_PORT          GPIOB
#define DEBUG_UART_TX_MCU_PIN       21

#define DEBUG_UART_RX_PIN           GPIO_PIN_11
#define DEBUG_UART_RX_PORT          GPIOB
#define DEBUG_UART_RX_MCU_PIN       22

/*============================================================================*/
/* MOTOR METER INPUTS (Speed Sensing)                                        */
/*============================================================================*/

/* Motor 1 Meter (Left Wheel) */
#define METER_M1_PIN                GPIO_PIN_7
#define METER_M1_PORT               GPIOA
#define METER_M1_MCU_PIN            17
#define METER_M1_TIMER              TIM3
#define METER_M1_TIMER_CHANNEL      TIM_CHANNEL_2
#define METER_M1_TIMER_AF           GPIO_AF2_TIM3
#define METER_M1_LABEL              "METER_M1"

/* Motor 2 Meter (Right Wheel) */
#define METER_M2_PIN                GPIO_PIN_5
#define METER_M2_PORT               GPIOB
#define METER_M2_MCU_PIN            41
#define METER_M2_TIMER              TIM2
#define METER_M2_TIMER_CHANNEL      TIM_CHANNEL_2
#define METER_M2_TIMER_AF           GPIO_AF1_TIM2
#define METER_M2_LABEL              "METER_M2"

/*============================================================================*/
/* STATUS LED INDICATORS                                                      */
/*============================================================================*/

/* CAN LED 1 Yellow (Switch Events) */
#define CAN_LED_1_Y_PIN             GPIO_PIN_0
#define CAN_LED_1_Y_PORT            GPIOA
#define CAN_LED_1_Y_MCU_PIN         10
#define CAN_LED_1_Y_LABEL           "CAN_LED_1_Y"

/* CAN LED 1 Green (CAN TX Success) */
#define CAN_LED_1_G_PIN             GPIO_PIN_1
#define CAN_LED_1_G_PORT            GPIOA
#define CAN_LED_1_G_MCU_PIN         11
#define CAN_LED_1_G_LABEL           "CAN_LED_1_G"

/* CAN LED 2 Yellow (Switch Events) */
#define CAN_LED_2_Y_PIN             GPIO_PIN_4
#define CAN_LED_2_Y_PORT            GPIOA
#define CAN_LED_2_Y_MCU_PIN         14
#define CAN_LED_2_Y_LABEL           "CAN_LED_2_Y"

/* CAN LED 2 Green (Telemetry) */
#define CAN_LED_2_G_PIN             GPIO_PIN_5
#define CAN_LED_2_G_PORT            GPIOA
#define CAN_LED_2_G_MCU_PIN         15
#define CAN_LED_2_G_LABEL           "CAN_LED_2_G"

/*============================================================================*/
/* VEHICLE SWITCH INPUTS (12V → 3.3V via voltage divider)                    */
/*============================================================================*/

/* Brake Switch Input */
#define BRAKE_SW_PIN                GPIO_PIN_0
#define BRAKE_SW_PORT               GPIOB
#define BRAKE_SW_MCU_PIN            18
#define BRAKE_SW_LABEL              "BRAKE_UC_IN"

/* Eco Mode Switch Input */
#define ECO_SW_PIN                  GPIO_PIN_1
#define ECO_SW_PORT                 GPIOB
#define ECO_SW_MCU_PIN              19
#define ECO_SW_LABEL                "ECO_UC_IN"

/* Parking Brake Input */
#define PBRAKE_SW_PIN               GPIO_PIN_6
#define PBRAKE_SW_PORT              GPIOB
#define PBRAKE_SW_MCU_PIN           28
#define PBRAKE_SW_LABEL             "PBRAKE_UC_IN"

/* Emergency Flashers Input */
#define EFLASH_SW_PIN               GPIO_PIN_7
#define EFLASH_SW_PORT              GPIOB
#define EFLASH_SW_MCU_PIN           29
#define EFLASH_SW_LABEL             "EFLASH_UC_IN"

/* Right Blinker Input */
#define RBLINK_SW_PIN               GPIO_PIN_8
#define RBLINK_SW_PORT              GPIOB
#define RBLINK_SW_MCU_PIN           45
#define RBLINK_SW_LABEL             "RBLINK_UC_IN"

/* Left Blinker Input */
#define LBLINK_SW_PIN               GPIO_PIN_9
#define LBLINK_SW_PORT              GPIOB
#define LBLINK_SW_MCU_PIN           46
#define LBLINK_SW_LABEL             "LBLINK_UC_IN"

/* Reverse Switch Input */
#define REV_SW_PIN                  GPIO_PIN_13
#define REV_SW_PORT                 GPIOB
#define REV_SW_MCU_PIN              25
#define REV_SW_LABEL                "REV_UC_IN"

/* Foot Switch Input */
#define FOOTSW_PIN                  GPIO_PIN_14
#define FOOTSW_PORT                 GPIOB
#define FOOTSW_MCU_PIN              26
#define FOOTSW_LABEL                "FOOTSW_UC_IN"

/* Forward Switch Input */
#define FWD_SW_PIN                  GPIO_PIN_15
#define FWD_SW_PORT                 GPIOB
#define FWD_SW_MCU_PIN              27
#define FWD_SW_LABEL                "FWD_UC_IN"

/*============================================================================*/
/* CONTROL OUTPUTS                                                            */
/*============================================================================*/

/* ECO Mode MOSFET Control (BSS138 N-channel) */
#define ECO_GATE_PIN                GPIO_PIN_2
#define ECO_GATE_PORT               GPIOB
#define ECO_GATE_MCU_PIN            20
#define ECO_GATE_LABEL              "ECO_UC_GATE"

/*============================================================================*/
/* SWD DEBUG INTERFACE                                                        */
/*============================================================================*/

#define SWD_SWDIO_PIN               GPIO_PIN_13
#define SWD_SWDIO_PORT              GPIOA
#define SWD_SWDIO_MCU_PIN           34

#define SWD_SWCLK_PIN               GPIO_PIN_14
#define SWD_SWCLK_PORT              GPIOA
#define SWD_SWCLK_MCU_PIN           37

#define SWD_SWO_PIN                 GPIO_PIN_3
#define SWD_SWO_PORT                GPIOB
#define SWD_SWO_MCU_PIN             39

/*============================================================================*/
/* CLOCK CONFIGURATION                                                        */
/*============================================================================*/

/* External Crystal (HSE) */
#define HSE_CRYSTAL_FREQUENCY_MHZ   8

/* System Clock Configuration */
#define SYSTEM_CLOCK_SOURCE         RCC_SYSCLKSOURCE_PLLCLK
#define PLL_SOURCE                  RCC_PLLSOURCE_HSE
#define PLL_MULTIPLIER              RCC_PLL_MUL9
#define AHB_PRESCALER               RCC_SYSCLK_DIV1
#define APB1_PRESCALER              RCC_HCLK_DIV2
#define APB2_PRESCALER              RCC_HCLK_DIV1

/*============================================================================*/
/* HELPER MACROS                                                              */
/*============================================================================*/

/**
 * @brief Read GPIO pin state
 * @param port GPIO port (e.g., GPIOA)
 * @param pin GPIO pin (e.g., GPIO_PIN_0)
 * @return GPIO_PinState (GPIO_PIN_SET or GPIO_PIN_RESET)
 */
#define HW_READ_PIN(port, pin)      HAL_GPIO_ReadPin(port, pin)

/**
 * @brief Write GPIO pin state
 * @param port GPIO port (e.g., GPIOA)
 * @param pin GPIO pin (e.g., GPIO_PIN_0)
 * @param state GPIO_PinState (GPIO_PIN_SET or GPIO_PIN_RESET)
 */
#define HW_WRITE_PIN(port, pin, state)  HAL_GPIO_WritePin(port, pin, state)

/**
 * @brief Toggle GPIO pin state
 * @param port GPIO port (e.g., GPIOA)
 * @param pin GPIO pin (e.g., GPIO_PIN_0)
 */
#define HW_TOGGLE_PIN(port, pin)    HAL_GPIO_TogglePin(port, pin)

/**
 * @brief Set GPIO pin HIGH
 * @param port GPIO port (e.g., GPIOA)
 * @param pin GPIO pin (e.g., GPIO_PIN_0)
 */
#define HW_SET_PIN(port, pin)       HAL_GPIO_WritePin(port, pin, GPIO_PIN_SET)

/**
 * @brief Set GPIO pin LOW
 * @param port GPIO port (e.g., GPIOA)
 * @param pin GPIO pin (e.g., GPIO_PIN_0)
 */
#define HW_CLEAR_PIN(port, pin)     HAL_GPIO_WritePin(port, pin, GPIO_PIN_RESET)

/**
 * @brief Check if GPIO pin is HIGH
 * @param port GPIO port (e.g., GPIOA)
 * @param pin GPIO pin (e.g., GPIO_PIN_0)
 * @return bool (true if HIGH, false if LOW)
 */
#define HW_IS_PIN_SET(port, pin)    (HAL_GPIO_ReadPin(port, pin) == GPIO_PIN_SET)

/**
 * @brief Check if GPIO pin is LOW
 * @param port GPIO port (e.g., GPIOA)
 * @param pin GPIO pin (e.g., GPIO_PIN_0)
 * @return bool (true if LOW, false if HIGH)
 */
#define HW_IS_PIN_RESET(port, pin)  (HAL_GPIO_ReadPin(port, pin) == GPIO_PIN_RESET)

/*============================================================================*/
/* LED CONTROL MACROS                                                         */
/*============================================================================*/

#define LED_CAN1_YELLOW_ON()        HW_SET_PIN(CAN_LED_1_Y_PORT, CAN_LED_1_Y_PIN)
#define LED_CAN1_YELLOW_OFF()       HW_CLEAR_PIN(CAN_LED_1_Y_PORT, CAN_LED_1_Y_PIN)
#define LED_CAN1_YELLOW_TOGGLE()    HW_TOGGLE_PIN(CAN_LED_1_Y_PORT, CAN_LED_1_Y_PIN)

#define LED_CAN1_GREEN_ON()         HW_SET_PIN(CAN_LED_1_G_PORT, CAN_LED_1_G_PIN)
#define LED_CAN1_GREEN_OFF()        HW_CLEAR_PIN(CAN_LED_1_G_PORT, CAN_LED_1_G_PIN)
#define LED_CAN1_GREEN_TOGGLE()     HW_TOGGLE_PIN(CAN_LED_1_G_PORT, CAN_LED_1_G_PIN)

#define LED_CAN2_YELLOW_ON()        HW_SET_PIN(CAN_LED_2_Y_PORT, CAN_LED_2_Y_PIN)
#define LED_CAN2_YELLOW_OFF()       HW_CLEAR_PIN(CAN_LED_2_Y_PORT, CAN_LED_2_Y_PIN)
#define LED_CAN2_YELLOW_TOGGLE()    HW_TOGGLE_PIN(CAN_LED_2_Y_PORT, CAN_LED_2_Y_PIN)

#define LED_CAN2_GREEN_ON()         HW_SET_PIN(CAN_LED_2_G_PORT, CAN_LED_2_G_PIN)
#define LED_CAN2_GREEN_OFF()        HW_CLEAR_PIN(CAN_LED_2_G_PORT, CAN_LED_2_G_PIN)
#define LED_CAN2_GREEN_TOGGLE()     HW_TOGGLE_PIN(CAN_LED_2_G_PORT, CAN_LED_2_G_PIN)

/*============================================================================*/
/* SWITCH INPUT MACROS                                                        */
/*============================================================================*/

#define SWITCH_BRAKE_PRESSED()      HW_IS_PIN_SET(BRAKE_SW_PORT, BRAKE_SW_PIN)
#define SWITCH_ECO_ENABLED()        HW_IS_PIN_SET(ECO_SW_PORT, ECO_SW_PIN)
#define SWITCH_PBRAKE_ENGAGED()     HW_IS_PIN_SET(PBRAKE_SW_PORT, PBRAKE_SW_PIN)
#define SWITCH_EFLASH_ACTIVE()      HW_IS_PIN_SET(EFLASH_SW_PORT, EFLASH_SW_PIN)
#define SWITCH_RBLINK_ACTIVE()      HW_IS_PIN_SET(RBLINK_SW_PORT, RBLINK_SW_PIN)
#define SWITCH_LBLINK_ACTIVE()      HW_IS_PIN_SET(LBLINK_SW_PORT, LBLINK_SW_PIN)
#define SWITCH_REVERSE_SELECTED()   HW_IS_PIN_SET(REV_SW_PORT, REV_SW_PIN)
#define SWITCH_FOOTSW_PRESSED()     HW_IS_PIN_SET(FOOTSW_PORT, FOOTSW_PIN)
#define SWITCH_FORWARD_SELECTED()   HW_IS_PIN_SET(FWD_SW_PORT, FWD_SW_PIN)

/*============================================================================*/
/* CONTROL OUTPUT MACROS                                                      */
/*============================================================================*/

#define ECO_MODE_ENABLE()           HW_SET_PIN(ECO_GATE_PORT, ECO_GATE_PIN)
#define ECO_MODE_DISABLE()          HW_CLEAR_PIN(ECO_GATE_PORT, ECO_GATE_PIN)

/*============================================================================*/
/* HARDWARE VALIDATION                                                        */
/*============================================================================*/

/**
 * @brief Validate hardware configuration at compile time
 *
 * This section contains compile-time checks to ensure hardware
 * configuration is valid and consistent.
 */

/* Ensure system clock is configured correctly */
#if MCU_SYSTEM_CLOCK_MHZ != 72
    #error "System clock must be 72MHz for proper CAN timing"
#endif

/* Ensure CAN baudrate is 500kbaud */
#if CAN_BAUDRATE != 500000
    #warning "CAN baudrate is not 500kbaud - verify timing configuration"
#endif

/* Ensure Kelly UART baudrate is 19200 */
#if MOTOR1_UART_BAUDRATE != 19200 || MOTOR2_UART_BAUDRATE != 19200
    #error "Kelly motor controller UART must be 19200 baud"
#endif

/*============================================================================*/
/* HARDWARE INFORMATION STRUCTURE                                             */
/*============================================================================*/

/**
 * @brief Hardware information structure for runtime access
 */
typedef struct {
    const char *revision_string;
    uint8_t revision_major;
    uint8_t revision_minor;
    const char *mcu_part_number;
    uint32_t system_clock_hz;
    uint32_t can_baudrate;
} hardware_info_t;

/**
 * @brief Get hardware information
 * @return Pointer to hardware_info_t structure
 */
static inline const hardware_info_t* hardware_get_info(void)
{
    static const hardware_info_t hw_info = {
        .revision_string = HARDWARE_REVISION_STRING,
        .revision_major = HARDWARE_REVISION_MAJOR,
        .revision_minor = HARDWARE_REVISION_MINOR,
        .mcu_part_number = MCU_PART_NUMBER,
        .system_clock_hz = MCU_SYSTEM_CLOCK_MHZ * 1000000,
        .can_baudrate = CAN_BAUDRATE
    };
    return &hw_info;
}

#ifdef __cplusplus
}
#endif

#endif /* HARDWARE_CONFIG_H */
