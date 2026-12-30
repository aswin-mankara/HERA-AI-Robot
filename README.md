# 🤖 HERA – AI Powered Robotic Assistant

\<p align="center">   \<b>Intelligent Robotics | Embedded Systems | Artificial Intelligence\</b> \</p>

HERA is an AI-powered robotic assistant developed using ESP32 microcontrollers, embedded systems and intelligent voice interaction. The project combines robotics, facial expressions, touchscreen interaction and AI-based communication to create an interactive robotic platform.

## 🚀 Project Overview

HERA uses two ESP32-based controllers:

- **HERA Controller:** ESP32-S3 responsible for robot control, display, touchscreen, sensors and facial expressions.
- **Xiaozhi AI Controller:** ESP32-WROOM-32 running the Xiaozhi AI firmware, providing AI assistant functionality.

The two controllers are designed to communicate through UART.

## 🧠 System Architecture

```text
          User Voice / Interaction
                    |
                    v
          +-------------------+
          |  Xiaozhi AI Board |
          |  ESP32-WROOM-32   |
          |  AI Assistant     |
          +-------------------+
                    |
                 UART
                    |
                    v
          +-------------------+
          |  HERA Controller  |
          |  ESP32-S3         |
          +-------------------+
                    |
          +---------+---------+
          |         |         |
          v         v         v
        TFT      Servos    Sensors
      Display   Facial    Ultrasonic
     Touchscreen Motion
```

## 🔧 Hardware Components

| Component       | Description                     |
| --------------- | ------------------------------- |
| Main controller | ESP32-S3-WROOM-1                |
| AI controller   | ESP32-WROOM-32                  |
| Display         | 2.8-inch ST7789 SPI TFT         |
| Touchscreen     | XPT2046                         |
| Servos          | MG90S                           |
| Distance sensor | Ultrasonic sensor               |
| Communication   | UART                            |
| Power           | Regulated external servo supply |

## ✨ Project Features

- AI-powered voice assistant integration.
- Interactive robotic facial expressions.
- TFT display interface.
- Touchscreen interaction.
- Servo-based facial movements.
- Ultrasonic distance sensing.
- UART communication between ESP32 controllers.
- Expandable embedded robotics architecture.

## 📂 Repository Structure

```text
HERA-AI-Robot/
│
├── facial_express/
│   └── facial_express/
│       └── facial_express.ino
│
├── xiaozhi-esp32-main/
│   └── Xiaozhi AI firmware source
│
├── HERA_UART_INTEGRATION.md
│
└── README.md
```

## 🔌 UART Communication

The Xiaozhi AI board and HERA controller are designed to communicate using UART at 115200 baud.

| Xiaozhi AI Board | HERA Controller |
| ---------------- | --------------- |
| GPIO21 (TX)      | GPIO15 (RX)     |
| GPIO22 (RX)      | GPIO16 (TX)     |
| GND              | GND             |

Communication uses 3.3V UART logic.

See [HERA UART Integration](HERA_UART_INTEGRATION.md) for integration details.

**Note:** The current facial-expression sketch and the Xiaozhi UART integration are maintained as separate firmware components. The UART receiver still needs to be incorporated into the controller sketch before the two uploaded sketches can be treated as one fully integrated firmware build.

## 💻 Software and Development Tools

- Arduino IDE
- ESP-IDF 6.1
- C / C++
- ESP32 Arduino Framework
- Git and GitHub

## 🛠️ Development Status

- [x] HERA facial-expression controller source uploaded.
- [x] Xiaozhi AI firmware source uploaded.
- [x] UART integration patch uploaded.
- [ ] Complete UART receiver integration in HERA controller.
- [ ] Full system testing.
- [ ] Project demonstration video.
- [ ] Hardware wiring documentation and photographs.

## 🎯 Future Improvements

- Advanced AI-based conversations.
- More expressive facial animations.
- Autonomous movement.
- Improved sensor integration.
- Expanded robotic interaction capabilities.

## 👨‍💻 Developer

**Aswin Mankara**

Electronics and Communication Engineer
Interested in Embedded Systems, Robotics, IoT and Artificial Intelligence.

- GitHub: [@aswin-mankara](https://github.com/aswin-mankara)
- LinkedIn: [Aswin Mankara](https://www.linkedin.com/in/aswin-mankara-334146275/)

---

\<p align="center">
&#x20; \<b>HERA – Building Intelligent Hardware Solutions 🚀\</b>
\</p>
