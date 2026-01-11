# 🛩️ IoT-Based Aircraft Engine Temperature Monitoring System

## 1. Project Overview

[cite_start]This project simulates a **Full Authority Digital Engine Control (FADEC)** system used in aviation[cite: 16]. [cite_start]It monitors the temperature of an aircraft engine in real-time, wirelessly transmits the telemetry data, and autonomously triggers safety mechanisms (warnings and cooling) when overheating is detected[cite: 13, 14, 15].

### 🔍 What is FADEC?

FADEC (Full Authority Digital Engine Control) is a computerized system that automatically controls all aspects of engine operation in a modern aircraft. In real aircraft, FADEC:

- **Monitors** critical engine parameters (temperature, pressure, RPM, etc.)
- **Makes decisions** automatically without pilot intervention
- **Adjusts** fuel, cooling, and safety systems in real-time
- **Prevents** dangerous situations before they occur
- **Records** all information for later analysis

This project simulates a **mini-FADEC** focused on engine temperature, demonstrating the basic principles of critical control systems used in modern aviation.

### 📊 System Overview Diagram

```
┌─────────────────────────────────────────────────────────────────────┐
│                   AIRCRAFT ENGINE MONITORING                         │
├─────────────────────────────────────────────────────────────────────┤
│                                                                       │
│  🔴 SENSOR NODE (Micro:bit v2)          📡 BLE (Bluetooth)         │
│  ├─ Temperature Sensor                    ─────────────────>         │
│  ├─ Speaker (Audio Alarm)                                  │         │
│  └─ Sends: Temp every 1 sec              │                │         │
│                                                            v         │
│                                      🎛️  CONTROL STATION (RPi)      │
│                                      ├─ Green LED (Normal)          │
│                                      ├─ Red LED (Warning)           │
│                                      ├─ Fan Motor                   │
│                                      └─ Web Dashboard               │
│                                                                       │
└─────────────────────────────────────────────────────────────────────┘
```

### 🎯 Main Components

| Component | Hardware | Function |
|-----------|----------|----------|
| **Sensor Node** | BBC Micro:bit v2 | Reads temperature, emits audio alerts |
| **Control Station** | Raspberry Pi | Receives data, visualizes, controls actuators |
| **Communication** | Bluetooth Low Energy (BLE) | Wireless link between nodes |

---

## 2. System Architecture & Hardware

### 2.1 🔴 Sensor Node (Transmitter - Micro:bit v2)

**Where is it?** On the engine (simulated)  
**What does it do?** Reads temperature and emits alerts  
**Why is it important?** It's the "sensory heart" of the system - without it, we have no engine information.

#### Detailed Explanation:

The Micro:bit v2 acts as an **intelligent remote node** mounted on (or near) the engine. Unlike a simple passive sensor that only measures, this device:

1. **Performs measurements:** Reads internal temperature every second
2. **Processes locally:** Executes safety logic (alarm if T ≥ 30°C)
3. **Communicates actively:** Sends data without waiting to be asked
4. **Responds immediately:** Emits audio alarm without needing Pi connection

This means if the Bluetooth connection fails, the engine still has local protection via the speaker.

#### Components in Detail:

```
┌──────────────────────────────────────┐
│     BBC MICRO:BIT v2                 │
│  ┌──────────────────────────────┐   │
│  │ 🌡️  TEMPERATURE SENSOR       │   │
│  │ • Reads every 1 second       │   │
│  │ • Range: -40°C to +85°C      │   │
│  └──────────────────────────────┘   │
│                                      │
│  ┌──────────────────────────────┐   │
│  │ 📢 SPEAKER                   │   │
│  │ • Frequency: 500 Hz          │   │
│  │ • Activates if Temp ≥ 30°C   │   │
│  └──────────────────────────────┘   │
│                                      │
│  ┌──────────────────────────────┐   │
│  │ 📡 BLUETOOTH BLE             │   │
│  │ • Sends temp every second    │   │
│  │ • Range: ~100 meters         │   │
│  └──────────────────────────────┘   │
└──────────────────────────────────────┘
```

**Specifications:**
- **OS:** Zephyr RTOS - Real-time operating system for embedded devices
- **Connectivity:** Bluetooth Low Energy (BLE) - Low-power wireless communication protocol
- **Power:** USB AA Battery (typically) - Enables portable operation

**Why Zephyr RTOS?**

Zephyr is an RTOS (Real-Time Operating System) designed specifically for IoT and embedded devices. It provides:
- Multitasking: Multiple tasks running simultaneously
- Determinism: Critical tasks execute at predictable times
- Low power: Ideal for battery-powered devices
- BLE Support: Built-in Bluetooth drivers

This is crucial because the system needs:
✓ Read temperature every 1 second (periodic task)
✓ Monitor buttons/events simultaneously
✓ Communicate via BLE without blocking other operations
✓ Keep alarm active at all times

---

### 2.2 🎛️ Control Station (Receiver - Raspberry Pi)

**Where is it?** In the control cabin (operation center)  
**What does it do?** Receives data, visualizes it, and controls cooling systems  
**Why is it important?** It's the "brain" of the system - makes decisions and acts based on received data.

#### Detailed Explanation:

The Raspberry Pi is a **general-purpose computer** that acts as the central control station. Unlike the Micro:bit (specialized), the Pi:

1. **Stores data:** Saves historical data in CSV for analysis
2. **Visualizes information:** Provides real-time web dashboard
3. **Acts physically:** Controls LEDs and DC motor via GPIO
4. **Communicates with users:** Web server accessible from browser
5. **Coordinates systems:** Executes complex control logic

The Pi receives data from the Micro:bit and decides what to do (turn on LED, activate fan, update web).

#### Components in Detail:

```
┌──────────────────────────────────────────────┐
│     RASPBERRY PI (Control Station)           │
├──────────────────────────────────────────────┤
│                                              │
│  📡 BLE RECEIVER                             │
│  └─> Receives temperature every second      │
│                                              │
│  ⚙️  PROCESSING (Python + Bleak)             │
│  └─> Processes data in real-time            │
│                                              │
│  🔋 GPIO PINS CONTROL:                       │
│  ├─ 🟢 GPIO 17: Green LED (Normal)           │
│  ├─ 🔴 GPIO 27: Red LED (Alert)              │
│  └─ 🌀 GPIO 22: DC Motor Fan (Cooling)      │
│                                              │
│  🌐 WEB SERVER (Flask)                       │
│  └─> Web server: localhost:5000              │
│                                              │
│  📊 DATA LOGGING                             │
│  └─> engine_log.csv (historical)             │
│                                              │
└──────────────────────────────────────────────┘
```

**Specifications:**
- **Software:** Python 3.x - Interpreted language, easy to write and maintain
- **Libraries:** Bleak (BLE), Flask (Web), RPi.GPIO
- **Peripherals:**
  - [cite_start]**DC Fan:** Simulates the engine cooling system[cite: 10, 25].
  - [cite_start]**RGB LED:** Visual status indicator[cite: 12, 21].
  - [cite_start]**Web Interface:** Remote control panel[cite: 28].

**Why these libraries?**

| Library | Function | Why |
|---------|----------|-----|
| **Bleak** | Connect and receive Bluetooth data | Standard library for BLE in Python |
| **Flask** | Create web server | Lightweight, perfect for small IoT projects |
| **RPi.GPIO** | Control GPIO pins (LED, Fan) | Direct access to Raspberry Pi hardware |

**GPIO Ports Used:**
- **GPIO 17:** Controls Green LED (normal status)
- **GPIO 27:** Controls Red LED (alert status)
- **GPIO 22:** Controls DC Motor Fan (cooling)

These ports are digital outputs: can be ON (3.3V) or OFF (0V).

---

## 3. Implemented Functionalities

### 📡 Milestone 1: BLE Telemetry (Communication)
**Objective:** Establish continuous data flow from engine to control station

#### 🔄 Data Flow:

```
MICRO:BIT (Every 1 second)       RASPBERRY PI
│                                 │
├─ Reads temperature ────────────→ ├─ Receives BLE notification
├─ Updates GATT Char ──────────→   ├─ Parses temperature
└─ Sends notification ────────────→ └─ Processes data
                                     │
                                    (Repeats every second)
```

#### How does it work?

**Key concepts you need to understand:**

**1. GATT Service (Generic Attribute Profile):**

GATT is the "language" that Bluetooth devices speak. It's like a dictionary of information:

```
GATT Service (UUID: 0000180A-0000-1000-8000-00805F9B34FB)
├─ Characteristic: "Temperature" (UUID: 0000181A-0000-1000-8000-00805F9B34FB)
│  ├─ Property: NOTIFY ← Allows sending automatic changes
│  ├─ Current value: 28.5°C
│  └─ Range: -40°C to +85°C
```

When the Micro:bit defines this service, it's saying:
"I offer a service that has temperature, and I will notify you when it changes"

**2. Temperature Reading (Micro:bit):**

The Micro:bit has a **temperature sensor built into its processor**. Every 1 second:

```
⏱️  Timer fires
    ↓
📊 Reads internal sensor
    ↓
💾 Updates BLE characteristic
    ↓
📧 Sends notification (if devices are subscribed)
    ↓
⏱️  Waits 1 second, repeats
```

The range -40°C to +85°C is sufficient for a simulated engine.

**3. Push Notifications (Micro:bit → Raspberry Pi):**

There are two communication models:

**PULL Model (Traditional):**
```
Pi: "Micro:bit, what's the temperature?"
    ↓
Micro:bit: "It's 28.5°C"
    ↓
Pi: "Thanks, I'll ask you again in 1 second"

⚠️ PROBLEM: Pi and Micro:bit must synchronize constantly
```

**PUSH Model (This project):**
```
Micro:bit: "Pi, subscribe to my changes"
Pi: "Okay, send me notifications"
    ↓
Micro:bit (after reading): "New temperature: 28.5°C!"
    ↓
Pi (receives automatically): "Thanks, updating my systems"

✅ ADVANTAGE: Faster, less power, efficient communication
```

[cite_start]The Micro:bit **pushes** values automatically without the Pi having to ask[cite: 19], which is more efficient especially important for battery-powered devices.

---

### ⚠️ Milestone 2: Automated Warning Logic (Alert System)
**Objective:** Implement autonomous safety logic on both nodes

#### 🎯 Alert Criteria:
```
Temperature ≥ 30°C = ⚠️ ALERT ACTIVATED
Temperature < 30°C  = ✅ NORMAL
```

#### 📢 Stage 1: Local Audio Alarm (Micro:bit)

```
MICRO:BIT FIRMWARE
│
├─ Reads temperature
│
└─ Is Temp ≥ 30°C?
   │
   ├─ YES ──→ 📢 Speaker active (500 Hz)
   │          Sounds continuously
   │
   └─ NO ──→ 🔇 Speaker silenced
```

**Why a local alarm?**

This is a critical safety feature. Imagine a real airplane:
- The wireless connection to the cabin can fail
- But the engine must alert the pilot of a problem
- That's why the sensor has its own alarm

This alarm works **even without Bluetooth connection**, providing an additional safety layer.

**Technical Details:**

**What is PWM (Pulse Width Modulation)?**

PWM is a technique for controlling power/intensity by turning ON and OFF rapidly:

```
Frequency 500 Hz means 500 cycles per second:

Typical cycle (2 ms = 1/500 Hz):

┌─────────────┐
│        │ ON (1 ms)  
│        │             
└─┐      ┌─────────────────────  OFF (1 ms)
  │      │
  └──────┘

The speaker vibrates 500 times per second
→ Produces a 500 Hz tone (audible to human ear)
```

**Implementation in code:**

```c
// Pseudo code of Micro:bit
while(true) {
    temp = read_temperature();  // Read sensor
    
    if (temp >= 30) {
        pwm_start(GPIO_SPEAKER, 500);  // Start 500 Hz tone
    } else {
        pwm_stop(GPIO_SPEAKER);         // Stop speaker
    }
    
    sleep(1000);  // Wait 1 second
}
```

**Key characteristics:**
- [cite_start]Uses PWM (Pulse Width Modulation) at 500 Hz[cite: 27]
- Compares continuously without depending on external connection
- Is autonomous: works even without BLE connection
- Constant sound: audible even in noisy environment

#### 🚨 Stage 2: Remote Actuation (Raspberry Pi)

```
RASPBERRY PI
│
├─ Receives temperature via BLE
│
└─ Is Temp ≥ 30°C?
   │
   ├─ YES ──→ ALERT MODE:
   │          ├─ 🟢 Green LED: OFF
   │          ├─ 🔴 Red LED:   ON
   │          └─ 🌀 DC Fan:    ACTIVATED (GPIO 22)
   │
   └─ NO ──→ NORMAL MODE:
             ├─ 🟢 Green LED: ON
             ├─ 🔴 Red LED:   OFF
             └─ 🌀 DC Fan:    DEACTIVATED
```

**Specific Actions:**

When Raspberry Pi receives a temperature ≥ 30°C, it activates a **cascade of responses**:

```
┌────────────────────────────────────────────────────────────────────────────┐
│ EVENT: Temperature ≥ 30°C received by Pi                                   │
└────────────────────────────────────────────────────────────────────────────┘
            │
            ↓
    Python code executes:
    ├─ GPIO.output(GPIO_RED, HIGH)      # Turn on Red LED
    ├─ GPIO.output(GPIO_GREEN, LOW)     # Turn off Green LED
    └─ GPIO.output(GPIO_FAN, HIGH)      # Activate Motor Fan
            │
            ↓
    Immediate changes:
    ├─ 🔴 Red LED starts to glow
    ├─ 🟢 Green LED turns off
    └─ 🌀 Motor Fan starts spinning
            │
            ↓
    Web Dashboard updates:
    └─ Status: ⚠️ ALERT (red)
```

- [cite_start]**Visual Normal:** Green ON, Red OFF[cite: 22] - System is in control, everything is fine
- [cite_start]**Visual Alert:** Green OFF, Red ON[cite: 23] - Attention: engine is hot
- [cite_start]**Cooling:** Fan GPIO activated[cite: 25] - Air flow starts to cool

**Control Logic:**

```python
# Pseudo code of control in Python
while True:
    temp = receive_bluetooth_temperature()  # Receive from Micro:bit
    
    if temp >= 30:
        # ALERT MODE
        GPIO.output(17, False)   # Green LED OFF
        GPIO.output(27, True)    # Red LED ON
        GPIO.output(22, True)    # Motor ON
        log_to_csv(temp, "ALERT")
    else:
        # NORMAL MODE
        GPIO.output(17, True)    # Green LED ON
        GPIO.output(27, False)   # Red LED OFF
        GPIO.output(22, False)   # Motor OFF
        log_to_csv(temp, "NORMAL")
    
    time.sleep(0.1)  # Check every 100ms
```

Note: Python on the Pi runs faster than the 1 second from Micro:bit, allowing more frequent dashboard updates.

---

### 📊 Milestone 3: Visualization & Integration (Visualization)
**Objective:** Provide readable interface for flight engineers

#### 🌐 Web Dashboard (Flask)

```
┌────────────────────────────────────────┐
│   🌐 FLASK WEB SERVER (port 5000)     │
├────────────────────────────────────────┤
│                                        │
│  📈 LIVE GRAPH                         │
│  ┌──────────────────────────────────┐ │
│  │   Temp (°C)                      │ │
│  │   40 ┤                      ╱    │ │
│  │   30 ┤  ╱╲     ╱╲      ╱╲  ╱     │ │
│  │   20 ┤_╱  ╲___╱  ╲____╱  ╲╱     │ │
│  │      ├──────────────────────────│ │
│  │      │ 14:00  14:15  14:30     │ │
│  └──────────────────────────────────┘ │
│                                        │
│  📊 CURRENT VALUES                     │
│  • Temperature: 28°C ✅                │
│  • Status: NORMAL                      │
│  • Fan: OFF                            │
│  • LED Status: Green                   │
│                                        │
│  💾 HISTORICAL DATA                    │
│  • CSV exported: engine_log.csv        │
│  • Records: 3450                       │
│                                        │
└────────────────────────────────────────┘
```

**What is Flask and why use it here?**

Flask is a **minimalist framework** for creating web applications. In this project:

1. **Runs on Raspberry Pi** - Transforms Pi into a web server
2. **Remote access** - View status from any browser on the network
3. **Lightweight** - Low resource consumption (perfect for Pi)
4. **Real-time** - Updates data as it receives it

**How it works technically:**

```
User opens browser
        ↓
   http://raspberrypi:5000
        ↓
Flask receives request
        ↓
Reads latest data from:
├─ Current temperature (variable in memory)
├─ Graph (last 100 readings)
└─ Status (CSV)
        ↓
Generates HTML/CSS with data
        ↓
Sends page to browser
        ↓
Browser displays graph and values
        ↓
JavaScript refreshes every second (AJAX)
```

**Dashboard Components:**

| Component | Function | Update |
|-----------|----------|--------|
| **Graph** | Shows historical trend | Each new data point |
| **Current Values** | Temp, status, fan | Every second |
| **Color Indicator** | Green/Red by status | Immediate |
| **CSV Data** | Download historical data | Always available |

#### 💾 Data Logging

```
FILE: engine_log.csv

timestamp             | temperature | status
──────────────────────┼─────────────┼─────────────
2024-01-09 14:00:15  | 22.5        | NORMAL
2024-01-09 14:00:16  | 22.8        | NORMAL
2024-01-09 14:00:17  | 23.1        | NORMAL
...
2024-01-09 14:05:42  | 30.2        | ⚠️ ALERT
2024-01-09 14:05:43  | 31.5        | ⚠️ ALERT
2024-01-09 14:05:44  | 30.8        | ⚠️ ALERT
...
```

[cite_start]- Timestamped data saved to CSV for post-flight analysis[cite: 30]
- Useful for reviewing what happened during operation

**Why save to CSV?**

CSV (Comma-Separated Values) is a simple but powerful format:

```
Advantages:
✓ Universally compatible (opens in Excel, Python, etc.)
✓ Human-readable (you can view it in any text editor)
✓ Easy to analyze (tools like Pandas love it)
✓ Small file size (takes up little disk space)
```

**Posterior Analysis:**

With this data you can:
- Detect temperature patterns
- Calculate averages and maximums
- See how long it was on alert
- Generate reports for pilots/engineers
- Train prediction models

#### 🎬 Demo Sequence (Complete Cycle)

```
⏱️  TYPICAL TIMELINE:

00s ──────────────────────────────────────────────────────
    ✅ SYSTEM STARTS
    • Micro:bit connected
    • Dashboard visible
    • Temperature: 22°C

30s ──────────────────────────────────────────────────────
    📈 TEMPERATURE RISES
    • Value: 28°C
    • Status: NORMAL
    • 🟢 Green LED active

45s ──────────────────────────────────────────────────────
    ⚠️ ALERT ACTIVATED (Temp ≥ 30°C)
    • Value: 31°C
    • 📢 Speaker emits tone (Micro:bit)
    • 🔴 Red LED turns on (Pi)
    • 🌀 Fan Motor activates (Pi)

60s ──────────────────────────────────────────────────────
    🌀 COOLING IN PROGRESS
    • Value: 30°C
    • Fan running
    • Red LED blinking

90s ──────────────────────────────────────────────────────
    ✅ SYSTEM NORMALIZED
    • Value: 25°C
    • 🟢 Green LED active again
    • 🌀 Fan deactivated
    • 📢 Speaker off
```

---

## 4. Technical Specifications

| Parameter | Value | Notes |
|-----------|-------|-------|
| **Communication Protocol** | Bluetooth Low Energy (BLE) | Energy-efficient |
| **Data Rate** | 1 Hz (1 reading/second) | Updates every second |
| [cite_start]**Alert Threshold** | 30°C (Configurable) | [cite: 24] Can be modified in code |
| **PWM Frequency (Audio)** | 500 Hz | Perceptible alert tone |
| **BLE Range** | ~100 meters | Depends on environment |
| **Storage** | CSV + Pi Memory | Complete telemetry history |

---

## 5. How Components Interact?

### 🔗 Complete Flow Diagram

```
┌──────────────────────────────────────────────────────────────────────┐
│                    COMPLETE OPERATIONAL CYCLE                         │
└──────────────────────────────────────────────────────────────────────┘

[1] MICRO:BIT (Sensor Node)
    ├─ Reads internal temperature
    └─ Updates BLE characteristic

            ║
            ║ (Bluetooth Low Energy)
            ║ AUTOMATIC NOTIFICATION
            ║
            ▼

[2] RASPBERRY PI (Control Station)
    ├─ Receives notification
    ├─ Parses temperature
    ├─ Records in CSV
    └─ Updates control logic

            ║
            ║ Is Temperature ≥ 30°C?
            ║
    ┌───────┴────────┐
    │                │
    ▼ (YES)         ▼ (NO)
  ALERT          NORMAL

[3a] ALERT MODE
    ├─ 🔴 Red LED on
    ├─ 🟢 Green LED off
    ├─ 🌀 Motor Fan activated
    └─ 📈 Dashboard shows ⚠️

[3b] NORMAL MODE
    ├─ 🟢 Green LED on
    ├─ 🔴 Red LED off
    ├─ 🌀 Motor Fan deactivated
    └─ 📈 Dashboard shows ✅

            ║
            ║ (Repeat every second)
            ║
            └──── Return to [1]
```

---

## 6. Quick Start Guide for Users

### 🚀 Quick Start

```
1️⃣  PREPARATION
    ├─ Connect Micro:bit with USB cable to Raspberry Pi or adapter
    ├─ Verify Raspberry Pi is powered on
    ├─ Verify LED and Motor connected to correct GPIO ports
    └─ Wait ~5 seconds for Micro:bit to initialize

2️⃣  BLUETOOTH CONNECTION
    ├─ Open terminal on Raspberry Pi
    ├─ Execute: python3 main.py
    ├─ Script automatically searches for Micro:bit
    ├─ You'll see: "Connected to Micro:bit" in console
    └─ Connection established in ~2-3 seconds

3️⃣  MONITORING
    ├─ Open browser on Pi: http://localhost:5000
    ├─ You should see:
    │  ├─ 📈 Graph starting to show data
    │  ├─ 🌡️ Current temperature (probably 20-25°C)
    │  ├─ 🟢 Green LED on screen (NORMAL status)
    │  └─ 📊 Table of latest records
    └─ Page updates automatically every second

4️⃣  TRIGGER ALERT (for demonstration)
    ├─ Locate Micro:bit (it's scanning)
    ├─ Cover it completely with your hand
    ├─ Keep covered for 30-45 seconds
    ├─ Expected observations:
    │  ├─ 📈 Graph rises in dashboard
    │  ├─ 🔴 Red LED on screen turns on
    │  ├─ 📢 You'll hear 500 Hz tone on Micro:bit
    │  └─ 🌀 Motor fan starts spinning
    └─ When you release Micro:bit, it normalizes in ~30 seconds
```

**Important notes during execution:**

- **Python Console:** Will display lines like:
  ```
  [14:23:45] Temperature received: 24.3°C - NORMAL
  [14:23:46] Temperature received: 24.5°C - NORMAL
  [14:23:47] Temperature received: 31.2°C - ⚠️ ALERT
  ```
  
- **Latency:** There's a small delay (1-2 seconds) between reading on Micro:bit and seeing on dashboard

- **Connection Lost:** If BLE connection is lost, Micro:bit will attempt to reconnect automatically

### 🔍 What to Observe?

```
✅ NORMAL OPERATION:
   • Green LED on
   • Temperature 20-25°C
   • Fan inactive
   • No sound
   • Stable graph

⚠️  ALERT ACTIVE:
   • Red LED on
   • Temperature ≥ 30°C
   • Fan spinning
   • 500 Hz tone audible on Micro:bit
   • Graph rises in real time

❌ COMMON PROBLEMS:
   • No BLE connection → Check Micro:bit USB
   • LED not responding → Check Pi GPIO
   • Fan doesn't spin → Check motor connection
   • No sound → Check speaker connection
```

# Micro:bit v2 – Zephyr Project Source Code Documentation

This document describes the purpose and usage of all `.c` and `.h` files located
in the `app/src` and `app/include` directories.

The project follows a modular architecture where application logic, Bluetooth
communication, and hardware drivers are clearly separated.

---

## Directory Overview

app/
├── include/
│   ├── ble_transport.h
│   ├── button_driver.h
│   ├── led_matrix_driver.h
│   ├── random_offset.h
│   ├── speaker_driver.h
│   └── temperature_sensor.h
│
└── src/
    ├── ble_transport.c
    ├── button_driver.c
    ├── led_matrix_driver.c
    ├── main.c
    ├── random_offset.c
    ├── speaker_driver.c
    └── temperature_sensor.c

---

## main.c

Purpose:
Main application entry point and system orchestrator.

Responsibilities:
- Initializes all required modules (BLE, sensor, display, buttons, speaker).
- Runs the main application loop.
- Reads temperature values (real or simulated).
- Applies random offsets when enabled.
- Sends telemetry data via BLE.
- Triggers UI feedback (LED matrix, speaker).

---

## ble_transport.h

Purpose:
Public interface for the Bluetooth Low Energy transport layer.

Exposed API:
- ble_transport_init()
- ble_transport_send(const void *data, uint16_t len)

Usage:
Included by main.c to send data without accessing Zephyr BLE internals.

---

## ble_transport.c

Purpose:
Encapsulates all Bluetooth Low Energy functionality.

Responsibilities:
- Enable Bluetooth stack.
- Configure and start advertising.
- Define custom GATT service and characteristic.
- Handle connection and disconnection events.
- Send data using GATT notifications.

Design rule:
This module is data-agnostic. It only transmits raw bytes.

---

## button_driver.h

Purpose:
Public interface for micro:bit button handling.

Provides:
- Button initialization.
- Callback registration for button press events.

Usage:
Allows main.c to react to Button A / Button B presses without dealing with GPIO interrupts.

---

## button_driver.c

Purpose:
Implements GPIO interrupt-based button handling.

Responsibilities:
- Configure Button A and Button B using DeviceTree aliases.
- Handle interrupts with minimal ISR logic.
- Debounce button presses.
- Trigger user callbacks on press events only.

---

## led_matrix_driver.h

Purpose:
Public API for controlling the micro:bit 5x5 LED matrix.

Provides:
- Initialization
- Brightness control
- Clear display
- Show 5x5 patterns

Patterns are provided as simple 5x5 arrays by the application.

---

## led_matrix_driver.c

Purpose:
Implements LED matrix control using Zephyr Display API.

Responsibilities:
- Obtain display device from DeviceTree.
- Set correct pixel format and brightness.
- Convert 5x5 patterns into hardware-compatible buffers.
- Write data to the display.

All display-specific formatting is hidden from main.c.

---

## random_offset.h

Purpose:
Public API for generating random offsets for sensor simulation.

Provides:
- random_offset_mdegC(max_offset)

Used to simulate changing temperature values for testing.

---

## random_offset.c

Purpose:
Implements random or pseudo-random offset generation.

Responsibilities:
- Use Zephyr random/entropy services if available.
- Provide stable random values for testing logic.
- Keep randomness logic out of main.c.

---

## speaker_driver.h

Purpose:
Public API for speaker/buzzer control via PWM.

Provides:
- Initialization
- Play tone (frequency + duration)
- Stop output

---

## speaker_driver.c

Purpose:
Implements speaker control using Zephyr PWM API.

Responsibilities:
- Configure PWM device from DeviceTree.
- Convert frequency to PWM period.
- Generate tones with 50% duty cycle.
- Stop PWM output when needed.

---

## temperature_sensor.h

Purpose:
Public interface for temperature sensor access.

Provides:
- Initialization
- Read temperature in milli-degrees Celsius (m°C)

Using integer m°C avoids floating-point BLE payloads.

---

## temperature_sensor.c

Purpose:
Implements temperature reading using Zephyr Sensor API.

Responsibilities:
- Access internal nRF temperature sensor via DeviceTree.
- Fetch sensor samples.
- Convert sensor_value to milli-degrees Celsius.
- Return stable integer values to the application.

---

## Module Interaction Summary

Typical data flow:
- temperature_sensor.c reads temperature
- random_offset.c modifies value (optional)
- main.c processes logic
- ble_transport.c sends data over BLE

UI flow:
- button_driver.c detects press
- main.c decides action
- led_matrix_driver.c or speaker_driver.c provides feedback