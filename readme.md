<p align="center">
  <img src="docs/IMG/title.jpg" alt="Project Image" width="500" height="auto">
</p>

<p align="center">
<a href="./LICENSE"><img src="https://img.shields.io/badge/license-Fiot-green.svg"></a>
  <a href="https://github.com/vyluu-itr/07-2025-itr-intern-group-3/releases"><img src="https://img.shields.io/badge/release-v1.2.0-blue"></a>
  <a href="#"><img src="https://img.shields.io/badge/language-C/C++-orange.svg"></a>
  <a href="https://www.st.com/en/development-tools/stm32cubeide.html"><img src="https://img.shields.io/badge/IDE-STM32CubeIDE-lightgrey.svg"></a>
  <a href="https://itrvn.com/"><img src="https://img.shields.io/badge/source-ITR%20VN-red.svg"></a>
</p>

The **Smart Desk Clock** is an embedded project developed by **ITR VN**, built on the **STM32F411VET6** microcontroller.
It combines reliable timekeeping, alarms, sensor integration, data logging, and a touch-based OLED UI into a single compact device.

---

## Table of Contents

* [Overview](#overview)
* [Key Features](#key-features)
* [Technologies](#technologies)
* [System Documentation](#system-documentation)
* [Development Environment](#development-environment)
* [Repository Layout](#repository-layout)
* [Usage](#usage)
* [Contributing](#contributing)
* [License](#license)
* [Demo](#demo)

---

## Overview

<p align="center">
  <img src="docs/IMG/intro.gif" alt="Project Image" width="500" height="auto">
</p>

This project extends the role of a traditional desk clock by integrating:

1. **Time Management** – Digital/analog clock display, multiple alarms with configurable tones.
2. **Environmental Awareness** – Continuous monitoring of temperature, humidity, and PM2.5 dust.
3. **User Experience** – Capacitive touch control, OLED graphics, history charts, notifications and recreation.

Designed for both **personal productivity** and **embedded system education**.

---

## Key Features

- **Clock Display:** Digital and analog modes with 12/24-hour formats.
- **Alarms:** Multiple slots with per-alarm enable, snooze and dismiss actions; tones stored in Flash.
- **Sensors:** AHT20 temperature and humidity, GP2Y1010AU0F PM2.5 dust using an LED sampling window on ADC.
- **User Interface:** 128×64 SSD1306 OLED and HW-136 capacitive touch with interrupt-driven input.
- **History & Filtering:** 1 h, 6 h, and 12 h charts with median and average smoothing plus a Flash-backed circular log.
- **Configurable Settings:** Snooze time, sensor sampling interval, filter sensitivity, display brightness, and clock style (digital/analog, 12/24 h).
- **Entertainment:** Pong game for single player or multiplayer
- **Debug & Update:** UART logging on USART2 and SWD-based firmware updates.
---

## Technologies

* **MCU**: STM32F411VET6, 96 MHz external oscillator
* **IDE & Toolchain**: STM32CubeIDE with HAL/LL libraries
* **Protocols**: UART, I2C (100 kHz & 400 kHz), EXTI (touch module)
* **Peripherals**: DS1307 RTC, SSD1306 OLED, HW-136 touch, AHT20 sensor, GP2Y1010AU0F dust, buzzer

---

## System Documentation

* [System Architecture](./docs/system_architecture.md) – block diagrams, layered architecture, pin mapping, buses, timers.
* [Design Documentation](./docs/design_documentation.md) – FSM diagrams (menu, alarm, stopwatch, countdown, touch), requirements, and data flow.

---

## Release Notes

See [release\_note.md](./docs/release_note.md) for the full changelog.

---

## Development Environment

* **IDE**: STM32CubeIDE (≥ v1.14) with integrated debugger.
* **Flashing/Debugging Tools**: ST-Link V2, CubeProgrammer (DFU/UART).
* **Debug Console**: USART2 on **PD5/PD6**, 115200 baud.
* **Clock & Timers**: HSE+PLL @ 96 MHz, TIM3 (scheduler), TIM9 (delay), TIM5\_CH3 (buzzer).
* **Details**: Full bus and pin configuration available in [System Architecture](./docs/system_architecture.md).

---

## Repository Layout

```text
Smart_Desk_Clock/
├── App/              # Application logic 
│   ├── Inc/
│   └── Src/
├── BSP/              # Board Support Package (on-board hardware drivers)
│   ├── Inc/
│   └── Src/
├── Core/             # CubeMX generated initialization (startup, clocks, HAL init)
│   ├── Inc/
│   └── Src/
├── Drivers/          # Vendor + off-board device drivers
│   ├── CMSIS/
│   ├── STM32F4xx_HAL_Driver/
│   └── DeviceDrivers/    DS1307, SSD1306, AHT20, GPY1014AU, HW136 
│       ├── Inc/
│       └── Src/
├── Middlewares/      # Optional stacks (melody, frame, font, circular buffer, filter)
│   ├── Inc/
│   └── Src/
├── Services/         # Software services (scheduler, storage, graphics, logging)
│   ├── Inc/
│   └── Src/
├── docs/             # system_architecture.md, design_documentation.md, diagrams
├── Debug/            # Build output (ELF, BIN, MAP…)
├── Smart_Desk_Clock.ioc   # CubeMX configuration
├── .clang-format     # Coding style rules
├── .gitignore
└── README.md
```

---

## Usage

1. **Clone this repository** to your local machine.
2. **Open in STM32CubeIDE**, ensure STM32F4 device support is installed.
3. **Connect hardware** (RTC, OLED, touch, sensors, buzzer) following [System Architecture](./docs/system_architecture.md).
4. **Build and flash** the firmware using ST-Link, DFU, or UART bootloader.
5. **Monitor debug output** via USART2 (PD5/PD6, 115200 baud).

---

## Contributing

We welcome contributions to improve features, stability, and documentation.

1. Fork the repo and create a feature branch.
2. Implement your changes and commit with clear messages.
3. Open a Pull Request describing the modification.
4. Address review comments and get merged.

See [Issues](./docs/issues.md) for open tasks or contact [ITR VN](https://itrvn.com/).

---

## License

This project is licensed under the **ITR License**.
See [LICENSE](./LICENSE) for details.

---

## Demo

Demo video: [YouTube](https://youtu.be/4ngbqq1IbXQ)
