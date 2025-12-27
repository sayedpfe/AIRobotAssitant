# Quick Setup Guide: ESP32-S3 + Jetson Orin Nano

## 🔌 Hardware Wiring

```
ESP32-S3              Jetson Orin Nano (40-pin header)
--------              ---------------------------------
GPIO 43 (TX)    →     Pin 10 (UART2_RX)
GPIO 44 (RX)    ←     Pin 8  (UART2_TX)
GND             →     Pin 6  (GND)
```

**Wire Colors (Recommended):**
- TX: Yellow/Orange wire
- RX: Green wire  
- GND: Black wire

## 📋 Software Setup

### Step 1: Upload ESP32-S3 Code
1. Open `JetsonControl.ino` in Arduino IDE
2. Select board: **ESP32S3 Dev Module**
3. Select correct COM port
4. Click **Upload**

### Step 2: Copy Python Script to Jetson
Transfer `jetson_control_server.py` to your Jetson:

```bash
# On your PC (from the JetsonControl folder)
scp jetson_control_server.py <jetson-username>@<jetson-ip>:~/

# Example:
scp jetson_control_server.py nvidia@192.168.1.100:~/
```

### Step 3: Install Dependencies on Jetson
```bash
# SSH into Jetson
ssh nvidia@<jetson-ip>

# Install required Python packages
pip3 install pyserial psutil
```

### Step 4: Run Control Server on Jetson
```bash
# Make script executable
chmod +x jetson_control_server.py

# Run the server (needs sudo for shutdown/reboot commands)
sudo python3 jetson_control_server.py
```

You should see:
```
Jetson Control Server Starting...
Listening on /dev/ttyTHS1 at 115200 baud
Serial port /dev/ttyTHS1 opened successfully
```

## 🧪 Testing

### Test from ESP32 Serial Monitor:
Open Arduino Serial Monitor (115200 baud) and you'll see debug messages when you press buttons.

### Manual Command Test:
You can manually test by adding this to your loop() function temporarily:
```cpp
// In loop(), press STATUS button every 3 seconds for testing
static unsigned long lastTest = 0;
if (millis() - lastTest > 3000) {
  handleButtonPress(btnStatus);
  lastTest = millis();
}
```

## 🎯 Available Commands

| Button | Command Sent | Jetson Action |
|--------|-------------|---------------|
| PWR ON | CMD:PWR_ON | Reports "already on" |
| PWR OFF | CMD:PWR_OFF | Initiates shutdown |
| REBOOT | CMD:REBOOT | Reboots system |
| SHUTDOWN | CMD:SHUTDOWN | Clean shutdown |
| STATUS | CMD:STATUS | Returns CPU%, memory, temp |

## 🔧 Troubleshooting

### ESP32 can't communicate with Jetson:
1. Check wiring (TX→RX, RX→TX, common ground)
2. Verify serial port on Jetson:
   ```bash
   ls -l /dev/ttyTHS*
   # Try /dev/ttyUSB0 if ttyTHS1 doesn't work
   ```

### Python script errors:
```bash
# Check if serial port is available
ls -l /dev/ttyTHS1

# Add user to dialout group
sudo usermod -a -G dialout $USER
# Then logout and login again
```

### Commands not executing:
Check that Python script is running with sudo (required for shutdown/reboot).

## 🚀 Auto-Start on Boot (Optional)

Create systemd service to auto-start the control server:

```bash
# Create service file
sudo nano /etc/systemd/system/jetson-control.service
```

Paste this content:
```ini
[Unit]
Description=Jetson Control Server
After=network.target

[Service]
Type=simple
User=root
ExecStart=/usr/bin/python3 /home/nvidia/jetson_control_server.py
Restart=on-failure
RestartSec=5

[Install]
WantedBy=multi-user.target
```

Enable and start:
```bash
sudo systemctl daemon-reload
sudo systemctl enable jetson-control.service
sudo systemctl start jetson-control.service

# Check status
sudo systemctl status jetson-control.service
```

Now the control server will start automatically on boot!
