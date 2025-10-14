# Drive Control Hub Pinout Reference

## MCU: STM32F103C8T6 (LQFP48)

### System Pins
| Pin | Name | Function | Notes |
|-----|------|----------|-------|
| 34 | PA13 | SWD_SWDIO | SWD programming/debug |
| 37 | PA14 | SWD_SWCLK | SWD programming/debug |
| 39 | PB3 | SWO | Serial Wire Output (trace) |
| 44 | NRST | Reset | External reset input |
| 1 | VBAT | Battery backup | RTC/backup registers |
| 7 | NRST | Reset | Active low reset |
| 5 | PD0 | OSC_IN | 8MHz external crystal |
| 6 | PD1 | OSC_OUT | 8MHz external crystal |

### Power Pins
| Pin | Name | Function | Voltage |
|-----|------|----------|---------|
| 1 | VBAT | Battery backup | 3.3V |
| 9 | VDD | Power | 3.3V |
| 24 | VDD | Power | 3.3V |
| 48 | VDD | Power | 3.3V |
| 8 | VSS | Ground | 0V |
| 23 | VSS | Ground | 0V |
| 35 | VSS | Ground | 0V |
| 47 | VSS | Ground | 0V |

### CAN Bus (500kbaud)
| Pin | MCU Pin | Function | Notes |
|-----|---------|----------|-------|
| 32 | PA11 | CAN_RX | CAN receive |
| 33 | PA12 | CAN_TX | CAN transmit |

### Motor Controller UART Interfaces
| Pin | MCU Pin | Function | Controller | Baudrate |
|-----|---------|----------|------------|----------|
| 30 | PA9 | M1_UART_TX | Motor 1 | 115200 |
| 31 | PA10 | M1_UART_RX | Motor 1 | 115200 (DMA1_Ch5) |
| 12 | PA2 | M2_UART_TX | Motor 2 | 115200 |
| 13 | PA3 | M2_UART_RX | Motor 2 | 115200 (DMA1_Ch6) |

### Debug UART
| Pin | MCU Pin | Function | Notes |
|-----|---------|----------|-------|
| 21 | PB10 | DEBUG_TX | USART3 TX (115200) |
| 22 | PB11 | DEBUG_RX | USART3 RX (115200) |

### Status LEDs (CAN Activity)
| Pin | MCU Pin | Label | Function |
|-----|---------|-------|----------|
| 10 | PA0 | CAN_LED_1_Y | Yellow LED 1 (switch events) |
| 11 | PA1 | CAN_LED_1_G | Green LED 1 (CAN TX success) |
| 14 | PA4 | CAN_LED_2_Y | Yellow LED 2 (switch events) |
| 15 | PA5 | CAN_LED_2_G | Green LED 2 (telemetry) |

### Vehicle Switch Inputs (12V voltage divider → 3.3V logic)
| Pin | MCU Pin | Label | Function | Pull |
|-----|---------|-------|----------|------|
| 18 | PB0 | BRAKE_12V_UC | Brake switch input | Pulldown |
| 19 | PB1 | ECO_SW_UC | Eco mode switch input | Pulldown |
| 25 | PB13 | REV_SW_UC | Reverse switch input | Pulldown |
| 26 | PB14 | FOOT_SW_UC | Foot switch input | Pulldown |
| 27 | PB15 | FWD_SW_IN | Forward switch input | Pulldown |

### Control Outputs
| Pin | MCU Pin | Label | Function |
|-----|---------|-------|----------|
| 20 | PB2 | ECO_UC_GATE | ECO mode MOSFET control (BSS138) |

### Meter Inputs (Future expansion)
| Pin | MCU Pin | Label | Function |
|-----|---------|-------|----------|
| 16 | PA6 | METER_M2 | Motor 2 meter input |
| 17 | PA7 | METER_M1 | Motor 1 meter input |

### Boot Configuration
| Pin | Name | Function | Notes |
|-----|------|----------|-------|
| 44 | BOOT0 | Boot mode select | LOW=Flash, HIGH=Bootloader (sampled at reset only) |

---

## External Connector Pinouts

### Vehicle Input Connector (CART_IN1: CONN-TH_9-6437287-8)
| Pin | Signal | MCU Connection | Notes |
|-----|--------|----------------|-------|
| 1 | FWD | PB15 (FWD_SW_IN) | Forward switch input |
| 2 | REV_SW | PB13 (REV_SW_UC) | Reverse switch input |
| 3 | FOOT_SW | PB14 (FOOT_SW_UC) | Foot switch input |
| 4 | GND | GND | Ground |
| 5 | GND | GND | Ground |
| 6 | 12V | 12V | Power input |
| 7 | THROTTLE_5V | - | Throttle 5V output (not connected) |
| 8 | 12V | 12V | Power input |
| 9 | ECO | PB1 (ECO_SW_UC) | Eco mode switch input |
| 10 | BRAKE_12V | PB0 (BRAKE_12V_UC) | Brake switch input |
| 11 | THROTTLE | - | Throttle analog input (not connected) |
| 12 | CONTACTOR_NEG | - | Contactor negative (not connected) |
| 13 | CONTACTOR_POS | - | Contactor positive (not connected) |
| 14 | 12V_REDUCER_IN | 12V | Power input to reducer |
| 15 | 12V | 12V | Power input |
| 16 | TROTTLE_GND | GND | Throttle ground |
| 17-20 | GND | GND | Ground pins |
| 21 | GND | GND | Ground |
| 22 | EFLASHERS | - | Emergency flashers (not connected) |
| 23 | PARKING_BREAK | - | Parking brake (not connected) |
| 24 | LBLINKER | - | Left blinker (not connected) |
| 25 | RBLINKER | - | Right blinker (not connected) |
| 26 | 48V_KEY_START | - | 48V key start (not connected) |

### Motor Controller Connector (Motor 1)
*TODO: Add connector pinout*

### Motor Controller Connector (Motor 2)
*TODO: Add connector pinout*

### CAN Bus Connector
*TODO: Add connector pinout*

---

## Notes
- All GPIO inputs use 3.3V logic levels
- Switch inputs have external 12V→3.3V voltage dividers
- CAN bus runs at 500kbaud with 72MHz system clock
- UART interfaces use DMA for efficient data transfer
- ECO_UC_GATE controls BSS138 N-channel MOSFET for ECO mode switching
