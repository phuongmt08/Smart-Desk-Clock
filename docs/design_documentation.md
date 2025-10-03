# 1. Detailed Functional Requirements

## 1.1 Time & Date Display

| ID   | Functionality             | Note |
| ---- | ------------------------- | ---- |
| DFR1 | Display Time & Date       | Read from DS1307 RTC via I2C; display Year, Month, Day of Week, Day of Month, Hour, Minute, Second in 12h/24h format |
| DFR2 | Multiple Alarm Slots      | Support several alarms; configurable time, enable/disable per alarm |
| DFR3 | Customizable Buzzer Tones | Different buzzer melodies for each alarm; stored in MCU Flash |
| DFR4 | Alarm Notification Display| Show upcoming/active alarms on SSD1306; always-on banner with icon |

---

## 1.2 Sensor Data Display

| ID   | Functionality           | Note |
| ---- | ----------------------- | ---- |
| DFR5 | Temperature & Humidity  | Read from AHT20 sensor; display temperature in °C or °F and humidity in %RH |
| DFR6 | Air Quality (PM2.5 Dust)| Read from GP2Y1010AU0F optical dust sensor; display PM2.5 in µg/m³ |
| DFR7 | Real-time Updates       | Temp/Humidity and Dust updated every 2s (configurable) |

---

## 1.3 User Interface

| ID    | Functionality             | Note |
| ----- | ------------------------- | ---- |
| DFR8  | Capacitive Touch Input    | HW-136 module for menu navigation and settings adjustment |
| DFR9  | Graphics & Text Rendering | SSD1306 OLED renders menus, icons, and sensor data |
| DFR10 | Adjustable Brightness     | Day/Night modes for better visibility |

---

## 1.4 Historical Data Visualization

| ID     | Functionality              | Note |
| ------ | -------------------------- | ---- |
| DFR11  | Charts Menu                | Separate menu to view 24-hour history of Temperature, Humidity, or Dust |
| DFR12  | Data Aggregation & Filtering | Aggregated into 450 seconds windows, filtered with Median + Average|
| DFR13  | Data Points                | 96 points per metric per 1h-6h-12h, auto-overwrite oldest data |
| DFR14  | Flash Storage              | Store chart data in dedicated MCU Flash sector (circular log) |
| DFR15  | Chart Rendering            | Minimal line chart on OLED with auto-scaled Y-axis |
| DFR16  | Performance Optimization   | Redraw only when a new point is written |

---

## 1.5 Entertainment - Pong Game

| ID    | Functionality              | Note |
| ----- | -------------------------- | ---- |
| DFR17 | Pong Gameplay              | Classic Pong with two paddles and a ball rendered on SSD1306 OLED |
| DFR18 | Single-Player Mode         | Player controls left paddle via capacitive touch input; right paddle auto-controlled (AI) |
| DFR19 | Two-Player Mode (Optional) | If enabled, both paddles controllable using touch zones (split screen input) |
| DFR20 | Score System               | Score increases when opponent misses ball; display score on screen |
| DFR21 | Pause/Exit Control         | Long-touch gesture or menu option to pause or exit back to main screen |
| DFR22 | Resource Optimization      | Game loop runs at ~20 FPS; optimized drawing to avoid OLED flicker |


---

## 1.6 Configuration & Data Storage

| ID    | Functionality   | Note |
| ----- | --------------- | ---- |
| DFR23 | Store Settings  | Save alarm times, sampling config, and chart data in MCU Flash |
| DFR24 | Persistence     | Keep configuration after reset or power loss |
| DFR25 | Sampling Config | Period and aggregation method stored in Flash for persistence |

---

## 1.7 Firmware Update & Debugging

| ID    | Functionality        | Note |
| ----- | -------------------- | ---- |
| DFR26 | Firmware Update      | Update firmware via SWD interface |
| DFR27 | Runtime Debug Logs   | UART output for debugging and performance monitoring |

---

# 2. Non-functional Requirements

| ID   | Requirement              | Target Value / Description |
| ---- | ------------------------ | -------------------------- |
| NFR1 | Startup Time             | ≤ 3 seconds                |
| NFR2 | RTC Accuracy             | ±1 minute/month            |
| NFR3 | Temperature Accuracy     | ±0.3 °C                    |
| NFR4 | Humidity Accuracy        | ±2 %RH                     |
| NFR5 | Dust Resolution          | ±15 µg/m³ (0–500 µg/m³)    |
| NFR6 | User Interface Usability | Easy and intuitive         |
| NFR7 | System Stability         | Continuous run ≥ 1 week    |
| NFR8 | Code Maintainability     | Modular, clear, easy to extend |

---

# 3. Constraints

| Constraint  | Description                           |
| ----------- | ------------------------------------- |
| Hardware    | STM32F411VET6 MCU                     |
| Budget      | As low as possible                    |
| Development | ~3 weeks including design & testing   |
| Power Supply| 5V USB or backup battery              |

---

# 4. FSM of Project

## 4.1 General Diagram
![general](./FSM/FSM_general.drawio.png)

## 4.2 Main Screen Diagram
![main-screen](./FSM/FSM_main_screen.drawio.png)

## 4.3 Menu Screen Diagram
![menu-screen](./FSM/FSM_menu_screen.drawio.png)

## 4.4 Alarm Function Diagram
![alarm](./FSM/FSM_function_alarm.drawio.png)

## 4.5 Stopwatch Function Diagram
![stopwatch](./FSM/FSM_function_stopwatch.drawio.png)

## 4.6 Countdown Function Diagram
![countdown](./FSM/FSM_function_countdown.drawio.png)
## 4.7 Index Function Diagram
![index](./FSM/FSM_function_index.png)
## 4.8 Settting Function Diagram
![setting](./FSM/FSM_function_setting.png)
## 4.9 Pong Function Diagram
![touch](./FSM/FSM_function_pong.png)


## 4.10 Touch Event Diagram
![touch](./FSM/FSM_Touch_event_FSM.png)


# 5. Memory Layout
![memory](./FSM/memory_layout.png)
    
