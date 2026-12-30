# 🤖 HERA – AI Powered Robotic Assistant

\<p align="center">
&#x20; \<img src="[https://capsule-render.vercel.app/api?type=waving&color=0:141E30,100:243B55&height=180&section=header&text=HERA%20AI%20ROBOT&fontSize=38&fontColor=ffffff&animation=fadeIn&desc=Intelligent%20Robotics%20%7C%20Embedded%20Systems&descAlignY=65](https://capsule-render.vercel.app/api?type=waving\&color=0:141E30,100:243B55\&height=180\&section=header\&text=HERA%20AI%20ROBOT\&fontSize=38\&fontColor=ffffff\&animation=fadeIn\&desc=Intelligent%20Robotics%20%7C%20Embedded%20Systems\&descAlignY=65)" width="100%" />
\</p>

\<p align="center">
&#x20; \<img src="[https://img.shields.io/badge/Project-Robotics-blue?style=for-the-badge](https://img.shields.io/badge/Project-Robotics-blue?style=for-the-badge)"/>
&#x20; \<img src="[https://img.shields.io/badge/Controller-ESP32--S3-red?style=for-the-badge](https://img.shields.io/badge/Controller-ESP32--S3-red?style=for-the-badge)"/>
&#x20; \<img src="[https://img.shields.io/badge/AI-Voice%20Assistant-purple?style=for-the-badge](https://img.shields.io/badge/AI-Voice%20Assistant-purple?style=for-the-badge)"/>
&#x20; \<img src="[https://img.shields.io/badge/Status-In%20Development-orange?style=for-the-badge](https://img.shields.io/badge/Status-In%20Development-orange?style=for-the-badge)"/>
\</p>

## 🚀 Project Overview

HERA is an AI-powered robotic assistant designed to combine artificial intelligence, embedded systems and robotics.

The project uses two ESP32 microcontrollers to separate AI voice-assistant functionality from robot hardware control.

The system is designed to receive voice-based commands and communicate with the robotic controller through UART.

## 🎯 Project Objectives

- Develop an intelligent voice-controlled robotic assistant.
- Integrate AI with embedded hardware.
- Establish communication between two ESP32 boards.
- Implement robotic movement and servo control.
- Integrate touchscreen interaction and sensor monitoring.
- Build an expandable robotics platform.

## 🧠 System Architecture

| Module           | Hardware               | Responsibility                   |
| ---------------- | ---------------------- | -------------------------------- |
| AI Assistant     | ESP32-WROOM-32         | Xiaozhi AI voice assistant       |
| Robot Controller | ESP32-S3-WROOM-1 N16R8 | Robot hardware management        |
| Communication    | UART                   | Transfer commands between boards |
| Display          | ST7789 TFT             | Visual interface                 |
| Touch Input      | XPT2046                | Touchscreen interaction          |
| Distance Sensing | Ultrasonic sensor      | Obstacle detection               |
| Actuation        | MG90S servos           | Robotic movement                 |

## 🔧 Hardware Components

- ESP32-WROOM-32
- ESP32-S3-WROOM-1 N16R8
- 2.8-inch ST7789 SPI TFT display
- XPT2046 touchscreen
- Ultrasonic distance sensor
- MG90S servo motors
- Power supply and connecting wires

## 💻 Technologies Used

\<p> \<img src="[https://skillicons.dev/icons?i=c,cpp,arduino,python,vscode,git,github](https://skillicons.dev/icons?i=c,cpp,arduino,python,vscode,git,github)"/> \</p>

- ESP-IDF
- Arduino Framework
- UART Communication
- SPI Communication
- Embedded C/C++
- AI Voice Assistant Integration

## 🔌 Communication Architecture

```text
       USER VOICE COMMAND
               |
               v
       ESP32-WROOM-32
        Xiaozhi AI
               |
          UART TX/RX
               |
               v
       ESP32-S3-WROOM-1
        HERA Controller
               |
       +-------+-------+
       |       |       |
      TFT   Ultrasonic Servos
    Display   Sensor   |
                      v
                 ROBOT ACTION
```

## 📂 Project Structure

```text
HERA-AI-Robot/
│
├── README.md
│
├── AI-Assistant/
│   └── Xiaozhi-Firmware/
│
├── HERA-Controller/
│   └── ESP32-S3-Firmware/
│
├── Hardware/
│   ├── Circuit-Diagram/
│   ├── Pin-Configuration/
│   └── Components/
│
├── Documentation/
│
├── Images/
│
└── Videos/
```

## ⚙️ Development Progress

- [x] ESP32 AI assistant board setup
- [x] ESP32-S3 controller initialization
- [x] TFT display initialization
- [x] Touchscreen initialization
- [x] Ultrasonic sensor initialization
- [ ] Complete UART command integration
- [ ] Complete servo PWM integration
- [ ] Full robotic movement control
- [ ] Complete AI-to-robot interaction testing

## 📸 Project Gallery

Project photographs, circuit diagrams and demonstration videos will be added here as development progresses.

## 🔮 Future Improvements

- Advanced voice-controlled movement.
- Intelligent obstacle avoidance.
- Improved human-robot interaction.
- Gesture recognition.
- Additional sensors and robotic capabilities.

## 👨‍💻 Developer

**Aswin Mankara**

Electronics & Communication Engineer

Interested in Embedded Systems, Robotics, IoT and Artificial Intelligence.

\<p> \<a href="[https://github.com/aswin-mankara](https://github.com/aswin-mankara)"> \<img src="[https://img.shields.io/badge/GitHub-Aswin--Mankara-black?style=for-the-badge&logo=github](https://img.shields.io/badge/GitHub-Aswin--Mankara-black?style=for-the-badge\&logo=github)"/> \</a> \<a href="[https://www.linkedin.com/in/aswin-mankara-334146275/](https://www.linkedin.com/in/aswin-mankara-334146275/)"> \<img src="[https://img.shields.io/badge/LinkedIn-Connect-blue?style=for-the-badge&logo=linkedin](https://img.shields.io/badge/LinkedIn-Connect-blue?style=for-the-badge\&logo=linkedin)"/> \</a> \</p>

---

\<p align="center">
&#x20; \<b>Building Intelligence Into Robotics. 🤖\</b>
\</p>

