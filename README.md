 # IoT Smart Multimeter & Overload Protection System
An IoT-based energy monitoring and automatic power cut-off safety system designed using **ESP32**, **ZMPT101B Voltage Sensor**, and **SCT-013 Current Sensor**. It sends real-time telemetry to the **Blynk IoT Cloud** while displaying statistics locally on a **0.96" I2C OLED display**.
## Features
- **Live Energy Tracking:** Real-time RMS Voltage (V), Current (A), and Power (W) calculations.
- **IoT Dashboard:** Remote monitoring from anywhere via the Blynk mobile application.
- **Smart Protection Circuit:** Automatically trips the Relay module during over-voltage (>250V), under-voltage (<180V), or over-current (>15A) conditions to safeguard appliances.
- **Local Display UI:** Displays critical values locally or shows a flashing alert screen when the circuit is tripped.
## Hardware Connections Table

| Component | ESP32 Pin | Purpose |
| :--- | :--- | :--- |
| **ZMPT101B (Voltage)** | GPIO 34 (Analog) | AC Voltage Waveform Input |
| **SCT-013 (Current)** | GPIO 35 (Analog) | AC Current Waveform Input (via conditioning circuit) |
| **5V Relay Module** | GPIO 25 (Digital) | Safety Circuit Breaker |
| **Green LED** | GPIO 18 (Digital) | Safe Mode Status Indicator |
| **Red LED** | GPIO 19 (Digital) | Overload Trip Warning Light |
| **Buzzer** | GPIO 21 (Digital) | Audio Alarm Alert |
| **OLED (SDA)** | GPIO 21 (I2C) | Data line for 0.96" Display |
| **OLED (SCL)** | GPIO 22 (I2C) | Clock line for 0.96" Display |

## Software Setup
1. Install **EmonLib**, **Blynk**, and **U8g2** libraries in Arduino IDE.
2. Replace WiFi credentials (`ssid`, `pass`) and `BLYNK_AUTH_TOKEN` in your main `.ino` code file.
3. Flash the code to your ESP32 board.
