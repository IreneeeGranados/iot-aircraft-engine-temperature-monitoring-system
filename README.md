# 🛩️ Aircraft Engine Monitor (micro:bit v2)

Welcome to the **IoT Aircraft Engine Monitor**! This system turns your micro:bit into a powerful engine flight controller (FADEC). It simulates the temperature of a real jet engine and sends that data wirelessly to your phone or computer.

---

## 🕹️ How to use the Controller

You control the engine using the three main button configurations on your micro:bit.

| Button | What it does | Result |
| :--- | :--- | :--- |
| **Button A** | 🔑 **Master Switch** | Toggles the engine **ON** or **OFF** |
| **Button B** | ✈️ **Cruise** | Sets the engine to stable flight mode |
| **Button A+B** | ⚠️ **Emergency** | Triggers an engine overheat (Danger!) |
| **Button A** | 🆘 **Recovery** | *Special:* When in Emergency, press this to safely cool down |

---

## 🌡️ Engine Status Guide

Watch the **LED Screen** on your micro:bit to see what's happening.

### 1. ❄️ IDLE Mode (`I`)
- **What:** The engine is off.
- **Temp:** Naturally cools down to room temperature (**25°C**).
- **LED:** Shows an **"I"**.

### 2. 🔥 STARTUP Mode (`S`)
- **What:** The engine is starting up.
- **Temp:** Rises quickly from **25°C to 650°C**.
- **LED:** Shows an **"S"**.

### 3. ✅ CRUISE Mode (`C`)
- **What:** Normal, stable flight.
- **Temp:** Stays safe between **550°C and 620°C**.
- **LED:** Shows a **"C"**.

### 4. 🚨 EMERGENCY Mode (`!`)
- **What:** The engine is overheating!
- **Temp:** Skyrockets up to **950°C**.
- **Alarm:** A loud **beep** starts when you hit **800°C**.
- **LED:** Shows an **"!"**.

---

## 🖥️ Ground Control (Raspberry Pi)

All the information sent by the micro:bit is received by a **Raspberry Pi** acting as a ground station.

### 🌈 Visual & Physical Feedback
The Pi monitors the temperature and automatically controls hardware based on the engine state:
- **RGB LED:** Changes color to reflect the engine's health (Green for normal, Yellow for startup, Red for danger).
- **Cooling Fan:** Automatically turns **ON** when the engine gets too hot and **OFF** once it cools down.

### 🌐 Web Dashboard
You can monitor everything from a web browser! The **Web User Interface** shows:
- **Real-time Temperature** graphs.
- **Current Flight Mode**.
- **Fan RPM:** See exactly how fast the cooling fan is spinning in real-time.

---

## 🆘 How to Save the Engine

If you trigger an **Emergency** and the alarm starts beeping:
1. **Don't panic!**
2. **Press Button A.** 
3. The engine will start **Rapid Cooling** (dropping 20°C every second).
4. As soon as it's safe (below 620°C), it will **automatically switch back to Cruise** mode.

---

## 📡 Wireless Telemetry (Phone/PC)

The system sends a **3-byte message** every second via Bluetooth:

1. **Byte 0 & 1:** Current Temperature (Little-Endian).
2. **Byte 2:** Current Mode (0=Idle, 1=Startup, 2=Cruise, 3=Emergency).

### How to see the data:
- **Phone:** Use the **nRF Connect** app. Connect to **"JET_ENGINE_SENSOR"** and enable notifications (the blue bell/line icon).
- **PC:** Run the included `test_ble_receiver.py` script to see a color-coded live feed.

---

## 🏗️ Project Structure

- **`main.c`**: The "brain" that runs the simulation logic.
- **`speaker_driver.c`**: Makes the alarm sound.
- **`led_matrix_driver.c`**: Shows the symbols on the screen.
- **`ble_transport.c`**: Sends the data through the air.

---

## ⚡ Build & Play

If you want to modify or flash the code:
```bash
west build -b bbc_microbit_v2
west flash
```