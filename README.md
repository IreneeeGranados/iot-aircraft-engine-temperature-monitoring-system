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


### Hardware
- **BBC micro:bit v2**
  - Runs Zephyr RTOS
  - Simulates engine ITT and flight modes
  - Sends telemetry via BLE
- **Raspberry Pi**
  - Receives BLE data
  - Controls:
    - Fan (PWM via pigpio)
    - RGB LED
  - Hosts a Flask web dashboard

### Software Stack
- Zephyr RTOS
- BLE (GATT notifications)
- Python 3
- Flask
- HTML / CSS / JavaScript
- pigpio

---

### Flight Modes

| Mode | Color | Description |
|----|----|----|
| IDLE | Blue | Engine OFF, natural cooling |
| STARTUP | Yellow | Engine ignition, temperature ramp-up |
| CRUISE | Green | Stable operation (550–620 °C) |
| EMERGENCY | Red | Thermal runaway |
| ALARM | Red | ITT ≥ 800 °C |

Hot start probability in STARTUP mode: **15%**

---

### BLE Payload Format

3-byte payload sent every second:

- Byte 0–1: int16 ITT temperature (little-endian)
- Byte 2: flight mode enum

```
0 = IDLE
1 = STARTUP
2 = CRUISE
3 = EMERGENCY
```

---

### Fan Control Logic

| Condition | Fan Target |
|--------|------------|
| IDLE | 0% |
| STARTUP | 100% |
| CRUISE | 75% |
| ITT ≥ 800 °C | Ramp down |
| ITT ≥ 950 °C | 0% |

Fan speed changes are **always ramped** (no instant jumps).

---

### LED Logic

| State | Color |
|----|----|
| IDLE | Blue |
| STARTUP | Yellow |
| CRUISE | Green |
| ALARM / EMERGENCY | Red |

Temperature alarm overrides flight mode color.

---

### Installation (Raspberry Pi)

Enable pigpio:
```bash
sudo systemctl enable pigpiod
sudo systemctl start pigpiod
```

Create virtual environment:
```bash
python3 -m venv .venv
source .venv/bin/activate
```

Install dependencies:
```bash
pip install -r requirements.txt
```

---

### Running

```bash
python server.py
```

Open browser:
```
http://<raspberry-pi-ip>:5000
```

---

### Safe Shutdown

Ctrl+C safely stops:
- Flask server
- BLE loop
- Fan PWM
- RGB LED

No hardware remains active.

---

### File Structure

```
project/
├──scripts/ 
        ├── server.py
        ├── fan_control.py
        ├── rgb_led.py
        ├── ble_client.py
        ├── templates/
        │   └── dashboard.html
```

---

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