# ESP32-S3 to Jetson Orin Nano Connection Guide

## Hardware Connections

### Simple USB-C Connection:

**Connect ESP32-S3 to Jetson Orin Nano using a single USB-C cable:**
- ESP32-S3 USB-C port → Any USB port on Jetson Orin Nano
- This provides both power and serial communication
- No additional wiring needed!

### Connection Details:
- The ESP32 will appear as `/dev/ttyACM0` or `/dev/ttyUSB0` on the Jetson
- ESP32 is powered by the Jetson through USB (no separate power supply needed)
- Serial communication uses USB CDC (115200 baud)

### Voltage Levels:
- USB CDC serial - no voltage level concerns
- ✅ Plug and play!

## Software Architecture

### ESP32-S3 Side:
- Display UI with buttons
- Send commands via USB Serial
- Commands format: `CMD:PWR_ON\n`
- Parse responses from Jetson
- Update UI based on status

### Jetson Side:
- Python script listening on /dev/ttyTHS1 (or ttyUSB0)
- Execute system commands (shutdown, reboot)
- Send status updates back to ESP32

## Command Protocol

**ESP32 → Jetson:**
- `CMD:PWR_ON\n`
- `CMD:PWR_OFF\n`
- `CMD:SHUTDOWN\n`
- `CMD:REBOOT\n`
- `CMD:STATUS\n`

**Jetson → ESP32:**
- `STATUS:RUNNING\n`
- `STATUS:SHUTTING_DOWN\n`
- `CPU:45%\n`
- `TEMP:55C\n`
- `OK\n`

## Setup Instructions

### 1. ESP32-S3 Setup
Upload the updated JetsonControl.ino sketch (includes serial communication)

### 2. Jetson Setup
Copy jetson_control_server.py to your Jetson and run:
```bash
python3 jetson_control_server.py
```

### 3. Auto-start on Boot (Optional)
Create systemd service to auto-start the control server on Jetson boot.
