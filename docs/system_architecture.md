
# 2. Hardware Pinout & Configuration

## 2.1 Clock Configuration

* External high-speed oscillator at **96 MHz**
* System clock generated through **HSE + PLL**
* Provides sufficient performance for UI rendering, sensor sampling, and task scheduling

## 2.2 Bus Summary

| Bus / Interface    | Speed / Mode     | Purpose                   | Pins                     |
| ------------------ | ---------------- | ------------------------- | ------------------------ |
| **I2C1**           | 400 kHz          | SSD1306 OLED display      | PB6 = SCL, PB7 = SDA     |
| **I2C2**           | 100 kHz          | DS1307 RTC + AHT20 sensor | PB10 = SCL, PB9 = SDA    |
| **Touch (HW-136)** | 2-wire + EXTI    | Capacitive touch input    | PB4 = CLK, PB5 = SDO/INT |
| **USART2**         | 115200 baud, 8N1 | Debug console / logging   | PD5 = TX, PD6 = RX       |
| **ADC1**           | —                | Dust analog measurement   | PB0 = ADC1\_IN8          |
| **TIM5\_CH3**      | PWM              | Buzzer drive              | PA2                      |


## 2.3 Pin Mapping

| Pin  | Function                    | Module / Purpose          |
| ---- | --------------------------- | ------------------------- |
| PB0  | ADC1\_IN8                   | GP2Y1010AU0F dust sensor  |
| PB1  | GPIO OUT                    | GP2Y1010AU0F LED drive    |
| PB4  | TOUCH\_CLK (GPIO OUT)       | HW-136 capacitive touch   |
| PB5  | TOUCH\_SDO / EXTI (GPIO IN) | HW-136 capacitive touch   |
| PB6  | I2C1\_SCL (400 kHz)         | SSD1306 OLED              |
| PB7  | I2C1\_SDA (400 kHz)         | SSD1306 OLED              |
| PB10 | I2C2\_SCL (100 kHz)         | DS1307 RTC + AHT20 sensor |
| PB9  | I2C2\_SDA (100 kHz)         | DS1307 RTC + AHT20 sensor |
| PA2  | TIM5\_CH3 (PWM)             | Buzzer                    |
| PD5  | USART2\_TX                  | UART debug                |
| PD6  | USART2\_RX                  | UART debug                |
| PA13 | SWDIO                       | Programming/debug         |
| PA14 | SWCLK                       | Programming/debug         |

## 2.4 Timer Allocation

* **TIM5\_CH3 (PA2)**: PWM generation for buzzer
* **TIM3**: System task scheduler
* **TIM9**: Delay service (µs/ms timing)

## 2.5 Memory & Storage

* Internal Flash used for both application and persistent data.
* **Sectors 0–5**: Firmware code and static assets
* **Sectors 6 & 7**: Reserved for **user configuration and history logs**

  * Dual-sector scheme (active + standby) ensures reliability
  * Data is preserved after reset or power loss

## 2.6 Power Supply

* **Primary power**: 5V USB
* **Backup power**: Coin cell for RTC
* Optimized for continuous 24/7 operation with stable power rails

---

# 3. Hardware Block Diagram

![hardware-block](./DIAGRAM/Diagram_Block.png)

---

# 4. Layered Architecture

![layered-architecture](./DIAGRAM/Layered_Architectures.png)

