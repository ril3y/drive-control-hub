## FEATURE:
This project is a **dual-Kelly-controller telemetry gateway** built around an STM32F103C8T6 (“Blue-Pill” class) MCU.  Each controller speaks its proprietary UART protocol; the firmware captures both streams via DMA + IDLE-line detection, decodes speed/temperature/throttle/brake data, merges GPIO input states, and re-publishes compact, contents-addressed frames on a classical CAN 2.0B network for downstream dashboards or BMS nodes.  The design leverages the F1’s on-chip bxCAN (up to 1 Mbit/s) ([STMicroelectronics](https://www.st.com/en/microcontrollers-microprocessors/stm32f103c8.html?utm_source=chatgpt.com), [STMicroelectronics](https://www.st.com/resource/en/datasheet/stm32f103c8.pdf?utm_source=chatgpt.com)), while respecting classic-CAN’s 8-byte payload ceiling ([Wikipedia](https://en.wikipedia.org/wiki/CAN_bus?utm_source=chatgpt.com), [Kvaser](https://kvaser.com/can-protocol-tutorial/?utm_source=chatgpt.com)) by splitting the Kelly telemetry into thematic frames (e.g. “speed/brake” vs “temps/inputs”).  The framwork we are using is CubeMX and STM32 libraries. UART reception is lossless thanks to circular-DMA channels 5 & 6 and an IDLE interrupt scheme proven on STM32 targets ([ControllersTech®](https://controllerstech.com/stm32-uart-5-receive-data-using-idle-line/?utm_source=chatgpt.com), [community.st.com](https://community.st.com/t5/stm32-mpus-software-development/uart-circular-dma-with-idle-line-callback-in-stm32mp157/td-p/649410?utm_source=chatgpt.com)).  It will also read various digital inputs 

- PB0 — BRAKE_12V_UC
- PB1 — ECO_SW_UC
- PB13 — REV_SW_UC
- PB14 — FOOT_SW_UC
- PB15 — FWD_SW_IN

Hardware platform – STM32F103C8T6 @ 8 MHz HSE (Blue-Pill footprint), bxCAN enabled, two USARTs, DMA1 Ch5/Ch6 for RX, six GPIO inputs (REV/FWD/ECO/Brake/Foot) and four status LEDs. (STMicroelectronics)

Kelly link – Two independent Kelly BLDC/PM controllers (KLS/KBL/KDZ families) speak an ASCII/binary UART protocol exposing rpm, throttle %, FET & motor temps, battery volts, fault flags, etc. (media.kellycontroller.com, media.kellycontroller.com, media.kellycontroller.com)

UART ingestion – Circular-DMA buffers (256 B each) stream data; the firmware snapshots write-pointers on every UART-IDLE interrupt, feeding a deterministic state-machine parser. (ControllersTech®, community.st.com)

Frame mapping – Parsed values are scaled to engineering units, then packed into fixed CAN frames:

0x101 rpm_lo rpm_hi thr lo thr hi (4 B)
0x102 fet_temp motor_temp batt_V lo batt_V hi (4 B)
0x103 gpio_bitmap + reserved (1 B) The segmentation keeps every frame ≤ 8 bytes, well within classic-CAN limits. (Wikipedia, Reddit)
Bus settings – Prescaler 4, BS1 11 tq, BS2 2 tq → ≈ 142.9 kbit/s on an 8 MHz APB1 clock (parameter block below).

Error handling – CAN SCE IRQ blinks LED Y on bus-off; UART overrun triggers a soft-parser reset.

* **Hardware platform** – STM32F103C8T6 @ 8 MHz HSE (Blue-Pill footprint), bxCAN enabled, two USARTs, DMA1 Ch5/Ch6 for RX, six GPIO inputs (REV/FWD/ECO/Brake/Foot) and four status LEDs. ([STMicroelectronics](https://www.st.com/resource/en/datasheet/stm32f103c8.pdf?utm_source=chatgpt.com))
* **Kelly link** – Two independent Kelly BLDC/PM controllers (KLS/KBL/KDZ families) speak an ASCII/binary UART protocol exposing rpm, throttle %, FET & motor temps, battery volts, fault flags, etc. ([media.kellycontroller.com](https://media.kellycontroller.com/new/KellyKDZUserManualV3.5-1.pdf?utm_source=chatgpt.com), [media.kellycontroller.com](https://media.kellycontroller.com/new/Kelly-KLS-HUserManualV1.29.pdf), [media.kellycontroller.com](https://media.kellycontroller.com/new/KellyKBLUserManualV3.4-2.pdf?utm_source=chatgpt.com))
* **UART ingestion** – Circular-DMA buffers (256 B each) stream data; the firmware snapshots write-pointers on every UART-IDLE interrupt, feeding a deterministic state-machine parser. ([ControllersTech®](https://controllerstech.com/stm32-uart-5-receive-data-using-idle-line/?utm_source=chatgpt.com), [community.st.com](https://community.st.com/t5/stm32-mpus-software-development/uart-circular-dma-with-idle-line-callback-in-stm32mp157/td-p/649410?utm_source=chatgpt.com))
* **Frame mapping** – Parsed values are scaled to engineering units, then packed into fixed CAN frames:

  * **0x101** `rpm_lo rpm_hi thr lo thr hi` (4 B)
  * **0x102** `fet_temp motor_temp batt_V lo batt_V hi` (4 B)
  * **0x103** `gpio_bitmap` + reserved (1 B)
    The segmentation keeps every frame ≤ 8 bytes, well within classic-CAN limits. ([Wikipedia](https://en.wikipedia.org/wiki/CAN_bus?utm_source=chatgpt.com), [Reddit](https://www.reddit.com/r/embedded/comments/119uodi/sending_large_messages_8_bytes_over_classical/?utm_source=chatgpt.com))
* **Bus settings** – Prescaler 4, BS1 11 tq, BS2 2 tq → ≈ 142.9 kbit/s on an 8 MHz APB1 clock (parameter block below).
* **Error handling** – CAN SCE IRQ blinks LED Y on bus-off; UART overrun triggers a soft-parser reset.

---

## EXAMPLES:

At present the repository contains no standalone example programs—only the core parser (parser.py), communication helper (communications.py), and high‑level API (kelly_controller.py). Src/Main.cpp has much  of the scaffolding code for callbacks auto generated etc.
- Use brave mcp search to get additional details.
---

## DOCUMENTATION:

* Kelly KDZ / KBL / KLS-H user manuals (command set, scaling, fault codes) ([media.kellycontroller.com](https://media.kellycontroller.com/new/KellyKDZUserManualV3.5-1.pdf?utm_source=chatgpt.com), [media.kellycontroller.com](https://media.kellycontroller.com/new/Kelly-KLS-HUserManualV1.2-100G-13.pdf?utm_source=chatgpt.com), [media.kellycontroller.com](https://media.kellycontroller.com/new/KellyKBLUserManualV3.4-2.pdf?utm_source=chatgpt.com))
* **pyKellyMotion** reverse-engineering toolkit and protocol decoder tables (UART commands/opcodes) → [https://github.com/ril3y/pyKellyMotion](https://github.com/ril3y/pyKellyMotion)
* STM32F103C8T6 datasheet (bxCAN, DMA channel map) ([STMicroelectronics](https://www.st.com/resource/en/datasheet/stm32f103c8.pdf?utm_source=chatgpt.com))
* Kvaser CAN tutorial (frame structure & timing) ([Kvaser](https://kvaser.com/can-protocol-tutorial/?utm_source=chatgpt.com))
* Controllerstech “UART receive with IDLE line” guide ([ControllersTech®](https://controllerstech.com/stm32-uart-5-receive-data-using-idle-line/?utm_source=chatgpt.com))
* STM32F0xx standard peripherals library → [https://www.st.com/en/embedded-software/stsw-stm32048.html#documentation](https://www.st.com/en/embedded-software/stsw-stm32048.html#documentation)
* Example Code snippets covering STM32 F0 serie
 → [https://www.st.com/en/embedded-software/stm32snippetsf0.html#documentation](https://www.st.com/en/embedded-software/stm32snippetsf0.html#documentation)
* Our controllers DO NOT HAVE BUILT IN CAN this is why we are making uart to CAN.

Wiring Harness.ioc CubeMX configuration file [wiring_harness.ioc]

## OTHER CONSIDERATIONS:

* **Throughput** – Two Kelly streams can exceed 200 B/s each; splitting into 3–4 CAN frames keeps bus load < 10 % at 142 kbit/s.
* **Endianness** – Kelly sends little-endian shorts; be consistent when packing CAN bytes.
* **Fault bursts** – Controllers may spam fault frames on over-current; debounce in firmware to avoid CAN flooding.
* **Power-on sequencing** – Ensure controllers are powered before MCU to prevent floating UART levels.
* **CAN FD** – If payload growth becomes an issue, migrate to CAN-FD (up to 64 B per frame) on a later MCU; protocol mapping is already table-driven. ([Wikipedia](https://en.wikipedia.org/wiki/CAN_bus?utm_source=chatgpt.com))
* **AI assistant gotcha** – Don’t generate blocking `HAL_CAN_AddTxMessage` loops inside ISRs; always use mailbox-empty IRQ or task context.

---
