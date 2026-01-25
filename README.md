# STM32 Smart Lock (RTOS)

A smart lock system based on **STM32** using **FreeRTOS**, integrating multiple authentication methods (RFID card, fingerprint) and servo control, with event-driven task management. This project demonstrates a **multi-task RTOS embedded system** for secure access control.

---

## 📖 Introduction

This project implements a **Smart Lock** system using an STM32 microcontroller and FreeRTOS.  
It supports multiple authentication methods: 

- **RFID card verification** using RC522  
- **Fingerprint verification** using AS608 sensor  

Once authentication succeeds, the servo motor automatically opens the lock.  
The system is designed with **event groups** in FreeRTOS for task synchronization and can handle multiple tasks concurrently, including servo control and authentication.

---

## ✨ Features

- Multi-task management with FreeRTOS  
- RFID card authentication  
- Fingerprint authentication  
- Servo motor lock control  
- Event-driven task synchronization  
- Error handling and task suspension  
- UART serial debugging and status logs  

---

## 🧠 System Functions

### 🔑 Authentication Tasks

1. **RC522_task**  
   - Detects and verifies RFID cards  
   - Sets event flag if authentication succeeds  

2. **AS608_task**  
   - Scans and verifies fingerprint  
   - Sets event flag if authentication succeeds  

3. **SERVO_task**  
   - Waits for authentication event flags  
   - Opens the servo (lock) when either authentication succeeds  
   - Returns to initial position after delay  
   - Suspends itself if multiple authentication errors occur  

### ⚙️ Error Handling

- Tracks failed authentication attempts  
- Suspends servo task if error count exceeds threshold  
- Stops PWM output on error  

### 🖥 Serial Output

- Debugging and status messages printed via UART  
- Real-time feedback of authentication and servo status  

---

## 🛠 Hardware Components

- **MCU**: STM32F103 series  
- **RFID Reader**: RC522  
- **Fingerprint Sensor**: AS608  
- **Servo Motor**: SG90  
- **Buzzer**: for alarms  
- **UART**: Serial debugging  

---

## 💻 Software Architecture

- **Programming Language**: C  
- **RTOS**: FreeRTOS  
- **IDE**: Keil MDK / STM32CubeIDE  
- **Task Management**: EventGroup for task synchronization  

### 📂 Project Structure
STM32_Smart_Lock
├── Hardware
│ ├── SG90.h
│ ├── key.h
│ ├── Delay.h
│ ├── OLED.h
│ ├── RC522.h
│ ├── RC522_Ins.h
│ ├── AS608.h
│ ├── spi.h
│ ├── Serial.h
│ ├── usart2.h
│ └── ESP8266.h
├── RTOS
│ ├── main.c
│ ├── FreeRTOS.h
│ ├── task.h
│ └── event_groups.h


---

## 🔄 System Workflow

1. System powers on and initializes peripherals  
2. Initializes UART, SPI, PWM, RFID, and fingerprint sensors  
3. Creates FreeRTOS tasks:  
   - Start task (creates other tasks)  
   - RC522 task (card authentication)  
   - AS608 task (fingerprint authentication)  
   - Servo task (lock control)  
4. Start task exits after creating all tasks  
5. RC522_task and AS608_task continuously verify authentication  
6. SERVO_task waits for event flags from authentication tasks  
7. On successful authentication, servo unlocks for a set duration  
8. On multiple failed attempts, servo task suspends and PWM is disabled  

---

## 🚀 Future Improvements

- Add **ESP8266 network module** for remote control  
- Add **mobile app** for status monitoring  
- Expand authentication methods (face recognition, keypad)  
- Implement **secure logging** of access events  

---

## ❤️ Motivation

This project demonstrates how **FreeRTOS multitasking and event-driven design** can be applied in an embedded access control system.  
It showcases **secure authentication**, task synchronization, and hardware control in a real-time embedded environment.

---

## 👤 Author
Russell Luo

