# InverTech — Smart IoT Greenhouse Control & Telemetry System

![Platform](https://img.shields.io/badge/MCU-2x%20STM32F429ZI%20(ARM%20Cortex--M4)-03234B?style=flat-square)
![RTOS](https://img.shields.io/badge/RTOS-CMSIS--RTOS2%20(Keil%20RTX5)-0091BD?style=flat-square)
![Language](https://img.shields.io/badge/Firmware-Embedded%20C%20%7C%20HTML%2FJS%20CGI-A8B9CC?style=flat-square)
![Hardware](https://img.shields.io/badge/Hardware-Custom%20Analog%20PCBs%20%7C%20OrCAD%20PSpice-2E7D32?style=flat-square)
![Institution](https://img.shields.io/badge/UPM-Electronic%20Systems%20Engineering-1565C0?style=flat-square)

**InverTech** is an end-to-end distributed embedded system designed for automated environmental monitoring, power profiling, and remote/local management of a smart greenhouse. Built on a **dual-STM32F429ZI Master–Slave architecture** running **CMSIS-RTOS2**, the system combines custom analog signal-conditioning PCBs, digital sensor buses (`I2C`, `SPI`, `UART`, `GPIO`), deterministic low-power `SLEEP` mode control, non-volatile `EEPROM` data logging, RFID physical access control, and an embedded **Ethernet HTTP Web Server** with real-time AJAX telemetry.

---

## System Architecture

```mermaid
flowchart LR
    subgraph MASTER["Master Node — STM32F429ZI (Nucleo-144 + mbed Shield)"]
        M_FSM["Main FSM & CMSIS-RTOS2\n(INIT / STANDBY / PRESENCIAL / WEB)"]
        M_WEB["Embedded HTTP Server\n(Ethernet + CGI/CGX + SNTP/RTC)"]
        M_EEP["AT24C256 EEPROM\n(I2C · 256 Kbit)"]
        M_LCD["128x32 Graphic LCD\n(SPI)"]
        M_RFID["MFRC522 RFID Reader\n(SPI)"]
        M_UI["RGB LED + 1 kHz PWM Buzzer\n(GPIO / PWM)"]
        M_FSM --- M_WEB
        M_FSM --- M_EEP
        M_FSM --- M_LCD
        M_FSM --- M_RFID
        M_FSM --- M_UI
    end

    subgraph SLAVE["Slave Sensing Node — STM32F429ZI (Battery-Powered)"]
        S_RTOS["Slave Controller & CMSIS-RTOS2\n(Low-Power SLEEP / WFI)"]
        S_BME["BME680\nHumidity & Air Quality (I2C)"]
        S_BH["BH1750FVI\nLuminosity (I2C)"]
        S_US["HC-SR04\nWater Tank Level (GPIO)"]
        S_RTD["Custom PCB: 3-Wire Pt-100 RTD\nWheatstone + Inst. Amp (ADC)"]
        S_PWR["Custom PCB: Power & Shunt\n3x18650 + LM7809/LMC7660 + OP07 (ADC)"]
        S_RTOS --- S_BME
        S_RTOS --- S_BH
        S_RTOS --- S_US
        S_RTOS --- S_RTD
        S_RTOS --- S_PWR
    end

    M_FSM <-->|"USART3 (9600 8N1)\nFramed 0x7E..0x7F"| S_RTOS
    M_FSM -->|"PB1 Rising-Edge EXTI1\nHardware Wake-Up"| S_RTOS
    M_WEB <-->|"LAN / Browser"| USER["Remote User\n(Web Dashboard)"]
```

---

## Key Features & Operating Modes

The Master controller orchestrates the greenhouse through a four-state Finite State Machine (`Estados_Principal_t`: `INIT`, `STANDBY`, `PRESENCIAL`, `WEB`):

| Mode | Trigger | Behavior |
| :--- | :--- | :--- |
| **`STANDBY` (Low-Power & Periodic Logging)** | Idle / session closed | Slave enters STM32 `SLEEP` mode (`WFI`) with unused GPIO banks set to analog and clocks gated. Master periodically wakes the Slave via **SNTP/RTC alarms** (`PB1` rising edge), polls all sensors over UART, timestamps the snapshot, stores it in **AT24C256 EEPROM**, and returns the Slave to sleep. |
| **`PRESENCIAL` (Local Access)** | Valid **MFRC522 RFID** tag scan | Master wakes the Slave, confirms authentication via **1 kHz PWM buzzer** and **RGB LED** (which also signals water tank level), and cycles live telemetry (power consumption, luminosity, water level, air quality, temperature, humidity) on the **128×32 SPI LCD** every 10 seconds until the user scans out. |
| **`WEB` (Remote Telemetry)** | User request via **Ethernet HTTP Server** | Wakes the Slave on demand and serves live measurements, power consumption, RTC time, and historical **EEPROM** records via dynamic **CGI/CGX + AJAX (`xml_http.js`)** endpoints. |

---

## Hardware Architecture & Custom Analog PCBs

### 1. Processing & Digital Subsystems
| Subsystem | Device / Component | Host Node | Interface | Function |
| :--- | :--- | :---: | :---: | :--- |
| **Microcontrollers** | 2 × **STM32F429ZI** (Nucleo-144) | Master & Slave | — | Dual-node real-time processing & networking |
| **Environmental Sensor** | **Bosch BME680** | Slave | I2C | Relative humidity & indoor air quality (IAQ) |
| **Light Sensor** | **ROHM BH1750FVI** | Slave | I2C | Ambient luminosity measurement (lux) |
| **Ultrasonic Sensor** | **HC-SR04** | Slave | GPIO (Trig/Echo) | Irrigation water tank level sensing |
| **RFID Access Control** | **NXP MFRC522** (13.56 MHz) | Master | SPI | Physical user authentication (*Presencial* mode) |
| **Local Display** | **128×32 Graphic LCD** (mbed shield) | Master | SPI | Local real-time parameter cycling |
| **Non-Volatile Storage** | **AT24C256** (256 Kbit EEPROM) | Master | I2C | Persistent timestamped telemetry (64-byte pages) |
| **Network & Time** | On-board Ethernet + Internal RTC | Master | RMII / SNTP | Embedded HTTP Server & NTP clock sync |
| **Audio / Visual Feedback** | RGB LED + Buzzer (mbed shield) | Master | GPIO / 1 kHz PWM | Access status & tank-level alarm indicators |

### 2. Custom Designed & Fabricated Analog PCBs (`Analogico/`)
Simulated in **OrCAD Capture / PSpice** and manufactured as two dedicated PCBs for the battery-powered Slave node:

* **Autonomous Power Supply & Current-Sensing PCB (`Analogico/PCBs/Consumo_Alimentacion/`):**
  * Powered by **3 × 18650 Li-ion cells** (`3000 mAh`, `11.1 V` nominal in series).
  * **LM7809** linear regulator generating `+9 V` (feeding Slave `Vin` and analog positive rail) paired with an **LMC7660** charge-pump voltage inverter generating `−9 V` for bipolar op-amp operation.
  * **High-sensitivity current monitor:** `0.1 Ω` shunt resistor (`R_shunt`) in series with the supply rail, amplified by a **3-op-amp `OP07` Instrumentation Amplifier** (`Gain = 100`) routed directly into the Slave STM32 ADC channel.
* **3-Wire Pt-100 RTD Temperature Conditioning PCB (`Analogico/PCBs/RTD/`):**
  * **Pt-100 RTD** wired in a **3-wire Wheatstone bridge** (minimizing lead-resistance error) feeding a **2-stage Instrumentation Amplifier** with high CMRR plus a **voltage-follower offset-trimming stage**.
  * Linearly calibrated to the `0–3.3 V` STM32 ADC input range for greenhouse ambient temperature (`−5 °C` to `+45 °C`, hardware-characterized up to `51.95 °C`).

---

## Embedded Firmware, RTOS & Communication Protocol

All firmware was developed in **C** using **Keil µVision**, **STM32 HAL**, **ARM CMSIS-Driver**, and **CMSIS-RTOS2 (Keil RTX5)**.

### 1. Multithreaded RTOS Design (`Proyecto_final_versiones/MASTERandSLAVE_Final.v11.1Previaentrega/`)
* **Event-Driven Synchronization:** Independent RTOS threads (`osThreadNew`) for UART TX/RX (`TID_UartTx`, `TID_UartRx`), Master state machine (`TID_PRINC_MASTER`), LCD rendering (`Thlcd.c`), RFID polling (`rfid.c`), HTTP server (`HTTP_Server.c`), RTC/SNTP (`RTC.c`, `SNTP.c`), and Slave sensor acquisition (`slave.c`).
* **Inter-Thread Communication:** Structured sensor payloads (`MEDIDAS_t`, `MSGQUEUE_OBJ_MEAS`) passed safely via **CMSIS-RTOS2 Message Queues** (`osMessageQueueId_t`) and interrupt-driven **Thread Flags** (`osThreadFlagsSet` / `osThreadFlagsWait`).

### 2. Inter-Board Framed UART Protocol (`Driver_USART3`)
* **Physical & Link Layer:** Full-duplex asynchronous **UART3** (`TX ↔ RX` + shared `GND`), **9600 baud, 8N1** (8 data bits, no parity, 1 stop bit, no flow control).
* **Custom Packet Framing:**
  * Start-of-frame delimiter: `0x7E` (`COMIENZO_TRAMA`)
  * Command opcodes: `0x01` (Measurement transfer / Web init), `0xAA` / `0xBB` (Wake-Up / Sleep handshake), `0xFF` (`ERROR_TRAMA` / NACK recovery)
  * End-of-frame delimiter: `0x7F` (`FINAL_TRAMA`)

### 3. Hardware-Validated Low-Power Management (`lowmode.c`)
To maximize battery autonomy on the Slave node, `Enter_SleepMode()` performs a strict low-power sequence:
1. Reconfigures all unused GPIO banks (`GPIOA`, `GPIOC`–`GPIOK`) to `GPIO_MODE_ANALOG` (`GPIO_NOPULL`) and disables their RCC peripheral clocks to eliminate floating-pin leakage.
2. Enables **rising-edge EXTI interrupt** (`EXTI1_IRQn`) on **`PB1`** (`GPIO_PULLDOWN`) driven by the Master.
3. Suspends the 1 ms SysTick timer (`HAL_SuspendTick()`) to avoid spurious wake-ups and enters **`HAL_PWR_EnterSLEEPMode(PWR_MAINREGULATOR_ON, PWR_SLEEPENTRY_WFI)`**.
4. Restores SysTick and peripheral clocks immediately upon `PB1` rising-edge interrupt.

---

## Web Interface & Verification Evidence

The embedded HTTP server exposes real-time telemetry, power profiling, and persistent EEPROM history directly from the Master STM32F429ZI over Ethernet:

| Main Dashboard | Real-Time Sensor Telemetry |
| :---: | :---: |
| ![Main Web Interface](Pruebas_fotos/WEB/Interfaz_Pinrc_web.PNG) | ![Real-Time Measurements](Pruebas_fotos/WEB/Apartado_medidas_tiempo_real_web.PNG) |

| Power Consumption Monitor | Non-Volatile EEPROM History |
| :---: | :---: |
| ![Power Consumption View](Pruebas_fotos/WEB/Apartado_consumo_presencial.PNG) | ![EEPROM Logged History](Pruebas_fotos/WEB/Apartado_EEPROM.PNG) |

* **Logic Analyzer Debugging (`Pulse_view_depuracion/`):** Complete **Sigrok PulseView** captures (`.sr` / `.pvs`) validating the `PB1` hardware wake-up pulse (`D6`), UART3 TX/RX command frames, and mode transitions (`modo_presencial.sr`, `modo_web.sr`, `capturascom.sr`).
* **Bench Validation (`Pruebas_fotos/Consumo/`):** Hardware bench photos and oscilloscope/multimeter verification of the analog conditioning stages and battery power rail.

---

## Quick Navigation Guide (Where to Find Everything)

Use this table to jump straight to the exact code, hardware schematics, captures, or documentation you want to review:

| If you want to inspect... | Go directly to... | Key Files |
| :--- | :--- | :--- |
| **Final Integrated Master & Slave Firmware** | `Proyecto_final_versiones/MASTERandSLAVE_Final.v11.1Previaentrega/` | `PRINC_MASTER/` (`Principal_Master.c`, `HTTP_Server.c`, `AT24C256.c`, `rfid.c`, `Thlcd.c`, `uart.c`), `PRINC_SLAVE/` (`slave.c`, `com.c`, `lowmode.c`, `bme680.c`, `bh1750.c`, `hcsr04.c`) |
| **Custom Analog PCBs & PSpice Simulations** | `Analogico/` | `PCBs/Consumo_Alimentacion/`, `PCBs/RTD/`, `SIM_CONSUMO/consumo.dsn`, `Acondicionador/LDR.DSN` |
| **Embedded Web Interface (CGI / AJAX)** | `WEB/WEB_IMPLEMENTADA_CONMEM/Web/` | `index.htm`, `rtm.cgi`, `consumption.cgi`, `week_aver.cgi`, `rtc.cgi`, `xml_http.js` |
| **Logic Analyzer Debugging Traces** | `Pulse_view_depuracion/` | `modo_presencial.sr`, `modo_web.sr`, `capturascom.sr` (open with Sigrok PulseView) |
| **Complete Engineering Report & Slides** | Repository root / `Documentacion/` | `InverTech_ISE_M2.pdf`, `PresentacionFinal_InverTech - ISE.pdf`, `Conexiones STM-MBED.xlsx` |
| **Standalone Sensor & Low-Power Unit Tests** | `Sensores_externos/` & `Bajo_consumo/` | `BME660/`, `BH1750/`, `HC-SR04/`, `RFID/`, `AT24C256/`, `RTC_SNTP/`, `Low_Power/lowMode.c` |

---

## Repository Structure

```text
Invertech/
├── Proyecto_final_versiones/
│   ├── MASTERandSLAVE_Final.v11.1Previaentrega/   # Full integrated Keil uVision Master + Slave firmware
│   │   ├── PRINC_MASTER/                          # Master RTOS firmware (HTTP, SNTP, RTC, RFID, LCD, EEPROM, UART)
│   │   └── PRINC_SLAVE/                           # Slave RTOS firmware (BME680, BH1750, HC-SR04, ADCs, Sleep, UART)
│   └── MASTERandSLAVE_Final.v12_versionfinalissima.7z  # Final archived release
├── Analogico/
│   ├── Acondicionador/                            # OrCAD Capture / PSpice simulations (LDR)
│   ├── SIM_CONSUMO/                               # OrCAD PSpice current-sensing simulations
│   └── PCBs/                                      # Custom PCB designs (Consumo_Alimentacion & RTD Pt-100)
├── Bajo_consumo/                                  # Standalone STM32 Sleep / EXTI PB1 wake-up validation projects
├── Comunicacion_Placas/                           # Master–Slave UART & SPI test prototypes and protocol docs
├── Sensores_externos/                             # Isolated unit-test drivers (BME680, BH1750, HC-SR04, RFID, LCD, AT24C256, ADC, RTC/SNTP)
├── WEB/                                           # Embedded HTTP Server & CGI/CGX/AJAX web interface modules
├── Pulse_view_depuracion/                         # Sigrok PulseView (.sr/.pvs) logic analyzer traces
├── Pruebas_fotos/                                 # Web UI screenshots, EEPROM standby tests & lab hardware photos
├── Explicacion_modulos/                           # Technical module notes (UART 2.0, Low Power, EEPROM)
├── Documentacion/                                 # Full project report, component datasheets & weekly progress logs
├── InverTech_ISE_M2.pdf                           # Complete final engineering report (PDF)
├── PresentacionFinal_InverTech - ISE.pdf          # Final project defense presentation (PDF)
└── Conexiones STM-MBED.xlsx                       # Master/Slave STM32F429ZI pinout & wiring matrix
```

---

## How to Open & Build

* **Master & Slave Firmware (`Keil µVision 5` + ARM Compiler / CMSIS-RTOS2):**
  1. Open `Proyecto_final_versiones/MASTERandSLAVE_Final.v11.1Previaentrega/PRINC_MASTER/HTTP_Server.uvprojx` and `.../PRINC_SLAVE/slave.uvprojx` in **Keil µVision**.
  2. Wire both **STM32F429ZI** boards according to `Conexiones STM-MBED.xlsx` (`USART3 TX ↔ RX`, shared `GND`, and `PB1` hardware wake-up line).
  3. Build and flash each target via ST-LINK; connect the Master board to Ethernet to access the embedded HTTP dashboard.
* **Analog Simulations & PCBs (`OrCAD Capture / PSpice`):**
  1. Open `Analogico/SIM_CONSUMO/consumo.opj` or `Analogico/Acondicionador/LDR.opj` for PSpice simulations, and `Analogico/PCBs/` for the fabricated PCB layouts.
* **Logic Analyzer Traces (`Sigrok PulseView`):**
  1. Open any `.sr` capture under `Pulse_view_depuracion/` in **PulseView** to inspect UART3 frames and `PB1` wake-up timing.

---

## Authors & Academic Context

Developed within the **Electronic Systems Engineering (*Ingeniería de Sistemas Electrónicos — Bloque 2*)** course at the **Departamento de Ingeniería Telemática y Electrónica, Universidad Politécnica de Madrid (UPM)** (Academic Year 2024–2025).

* **Nizar El Azeouzi Amine**
* **Ignacio Sánchez Gil**
* **Álvaro Salvador Ruiz**
* **Aitor Casado de la Fuente**
