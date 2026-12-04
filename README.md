# InverTech: Dual-STM32 Smart Greenhouse Monitor

Distributed embedded system for greenhouse environmental monitoring, local RFID access control, and remote web telemetry. Built around two **STM32F429ZI (Nucleo-144)** boards running **CMSIS-RTOS2 (Keil RTX5)**, paired with two custom analog conditioning PCBs (Pt-100 RTD temperature and shunt current measurement) designed and simulated in **OrCAD Capture / PSpice**.

Developed for *Ingeniería de Sistemas Electrónicos (Bloque 2)* at the Departamento de Ingeniería Telemática y Electrónica, Universidad Politécnica de Madrid (UPM), 2024–2025.

## Architecture

```mermaid
flowchart LR
    subgraph MASTER["Master Node — STM32F429ZI + mbed Shield"]
        M_FSM["Principal_Master.c\nFSM: INIT / STANDBY / PRESENCIAL / WEB"]
        M_WEB["HTTP_Server.c + CGI/CGX\nEthernet + SNTP/RTC"]
        M_EEP["AT24C256 EEPROM\nI2C · 256 Kbit"]
        M_IO["MFRC522 RFID (SPI) + 128x32 LCD (SPI)\nRGB LED + 1 kHz PWM Buzzer"]
        M_FSM --- M_WEB
        M_FSM --- M_EEP
        M_FSM --- M_IO
    end

    subgraph SLAVE["Slave Node — STM32F429ZI (Battery-Powered)"]
        S_CTRL["slave.c + lowmode.c\nCMSIS-RTOS2 + SLEEP (WFI)"]
        S_DIG["BME680 (I2C) · BH1750FVI (I2C)\nHC-SR04 Ultrasonic (GPIO)"]
        S_ANA["Custom PCBs -> STM32 ADC\nPt-100 RTD + 0.1 Ω Shunt (OP07)"]
        S_CTRL --- S_DIG
        S_CTRL --- S_ANA
    end

    M_FSM <-->|"USART3 · 9600 8N1\n0x7E..0x7F frames"| S_CTRL
    M_FSM -->|"PB1 rising edge (EXTI1)\nHardware wake-up"| S_CTRL
    M_WEB <-->|"LAN"| CLIENT["Web Browser"]
```

## Operating Modes (`Estados_Principal_t`)

- **`STANDBY`:** The Slave puts unused GPIO banks (`A`, `C–K`) into `GPIO_MODE_ANALOG`, gates their RCC clocks, suspends SysTick (`HAL_SuspendTick()`), and enters `HAL_PWR_EnterSLEEPMode(PWR_MAINREGULATOR_ON, PWR_SLEEPENTRY_WFI)`. Periodically, the Master's **RTC/SNTP** alarm pulls `PB1` high (`EXTI1_IRQn`) to wake the Slave, fetch a sensor frame over `USART3`, log the timestamped sample to the **AT24C256** EEPROM (64-byte pages), and return the Slave to sleep.
- **`PRESENCIAL`:** Triggered by scanning an authorized tag on the **MFRC522** SPI reader. Confirms access with a `1 kHz` PWM tone and RGB LED (which also indicates tank water level), then cycles telemetry screens on the `128x32` SPI LCD every 10 s until the user scans out.
- **`WEB`:** Served directly from the Master over Ethernet (`HTTP_Server.c`, `HTTP_Server_CGI.c`, `xml_http.js`). Wakes the Slave on demand to display live readings, current draw, RTC clock, and stored EEPROM records.

## Hardware & Analog PCBs

| Node | Subsystem | Component / Spec | Interface |
| :--- | :--- | :--- | :--- |
| Master | Access / UI | MFRC522 RFID, 128×32 LCD, RGB LED, 1 kHz buzzer | SPI / GPIO / PWM |
| Master | Storage / Net | AT24C256 (256 Kbit EEPROM), Ethernet RMII, RTC/SNTP | I2C / LAN |
| Slave | Digital Sensors | Bosch BME680 (humidity, IAQ), BH1750FVI (lux), HC-SR04 (water level) | I2C / GPIO |
| Slave | Power & Current PCB | 3×18650 (`11.1 V`) -> `LM7809` (`+9 V`) + `LMC7660` (`−9 V`); `0.1 Ω` shunt + 3×`OP07` Inst. Amp (G = 100) | Analog -> ADC |
| Slave | Temperature PCB | 3-wire Pt-100 Wheatstone bridge + 2-stage Inst. Amp + follower offset trim (`0–3.3 V`, `−5 °C..+45 °C`) | Analog -> ADC |

### Design Trade-Offs (Initial vs. Built Hardware)

- **Inter-board link (`SPI -> UART3`):** Board-to-board SPI proved unstable under concurrent RTOS scheduling, so the link was moved to asynchronous **`USART3` (`9600 8N1`)** driven by CMSIS-RTOS2 thread flags (`TID_UartTx`, `TID_UartRx`) with framed packets (`0x7E` start, `0x01` measurement / `0xAA`–`0xBB` wake-sleep / `0xFF` NACK, `0x7F` end).
- **Negative rail (`LM7909 -> LMC7660`):** Replacing a second negative battery pack and `LM7909` with an `LMC7660` charge-pump inverter cut battery count in half while keeping `±9 V` rails for the `OP07` instrumentation amplifiers.

## Verification & Web Dashboard

| Main Dashboard | Real-Time Telemetry |
| :---: | :---: |
| ![Main Web Interface](Pruebas_fotos/WEB/Interfaz_Pinrc_web.PNG) | ![Real-Time Measurements](Pruebas_fotos/WEB/Apartado_medidas_tiempo_real_web.PNG) |

| Current Consumption | EEPROM History |
| :---: | :---: |
| ![Power Consumption View](Pruebas_fotos/WEB/Apartado_consumo_presencial.PNG) | ![EEPROM Logged History](Pruebas_fotos/WEB/Apartado_EEPROM.PNG) |

- **Logic analyzer traces (`Pulse_view_depuracion/`):** Sigrok PulseView captures (`modo_presencial.sr`, `modo_web.sr`, `capturascom.sr`) recording the `PB1` wake-up edge (`D6`) and `USART3` TX/RX frames.
- **Bench photos (`Pruebas_fotos/Consumo/`):** Lab measurements of the battery supply rail, shunt amplifier, and RTD board characterization (`99.688 Ω` to `120.01 Ω`, `−0.85 °C` to `51.95 °C`).

## Repository Layout

```text
Invertech/
├── Proyecto_final_versiones/
│   ├── MASTERandSLAVE_Final.v11.1Previaentrega/   # Full integrated Keil uVision projects (start here)
│   │   ├── PRINC_MASTER/                          # Principal_Master.c, HTTP_Server.c, AT24C256.c, rfid.c, Thlcd.c, uart.c
│   │   └── PRINC_SLAVE/                           # slave.c, com.c, lowmode.c, bme680.c, bh1750.c, hcsr04.c, adcs.c
│   └── MASTERandSLAVE_Final.v12_versionfinalissima.7z  # Final packaged archive
├── Analogico/
│   ├── PCBs/                                      # Fabricated layouts: Consumo_Alimentacion/ and RTD/
│   ├── SIM_CONSUMO/                               # OrCAD PSpice current-sensing simulations (consumo.dsn)
│   └── Acondicionador/                            # OrCAD PSpice conditioning circuits (LDR.DSN)
├── Bajo_consumo/                                  # Standalone STM32 SLEEP & PB1 EXTI wake-up tests
├── Comunicacion_Placas/                           # UART/SPI inter-board prototypes and protocol notes
├── Sensores_externos/                             # Unit-test projects per sensor (BME680, BH1750, HC-SR04, RFID, LCD, EEPROM, RTC)
├── WEB/                                           # Embedded HTTP CGI/CGX/AJAX assets (index.htm, *.cgi, xml_http.js)
├── Pulse_view_depuracion/                         # Sigrok PulseView (.sr/.pvs) traces
├── Pruebas_fotos/                                 # Web UI screenshots & hardware bench photos
├── Explicacion_modulos/                           # Module notes (UART 2.0, Low Power, EEPROM)
├── Documentacion/                                 # Full report (.docx/.pdf), datasheets & weekly logs
├── InverTech_ISE_M2.pdf                           # Final engineering report
├── PresentacionFinal_InverTech - ISE.pdf          # Project defense slides
└── Conexiones STM-MBED.xlsx                       # Master/Slave pinout & wiring sheet
```

**Where to start:** Read [`InverTech_ISE_M2.pdf`](InverTech_ISE_M2.pdf) for the full design report, inspect [`Proyecto_final_versiones/MASTERandSLAVE_Final.v11.1Previaentrega/`](Proyecto_final_versiones/MASTERandSLAVE_Final.v11.1Previaentrega/) for the integrated Master/Slave firmware, or open the `.sr` traces in [`Pulse_view_depuracion/`](Pulse_view_depuracion/) with PulseView.

## Building & Flashing

1. Open `PRINC_MASTER/HTTP_Server.uvprojx` and `PRINC_SLAVE/slave.uvprojx` inside `Proyecto_final_versiones/MASTERandSLAVE_Final.v11.1Previaentrega/` using **Keil µVision 5** (ARM CMSIS-RTOS2 / Keil RTX5 + STM32F4 DFP).
2. Wire both **STM32F429ZI** boards per `Conexiones STM-MBED.xlsx` (`USART3 TX <-> RX`, common `GND`, and `PB1` wake-up line).
3. Build and flash both MCUs via ST-LINK; connect Ethernet to the Master board to reach the web dashboard.
4. Open `Analogico/SIM_CONSUMO/consumo.opj` or `Analogico/Acondicionador/LDR.opj` in **OrCAD Capture / PSpice** to inspect the analog simulations.

## Authors

- Nizar El Azeouzi Amine
- Ignacio Sánchez Gil
- Álvaro Salvador Ruiz
- Aitor Casado de la Fuente
