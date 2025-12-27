#!/usr/bin/env python3
"""
Jetson Control Server
Listens for commands from ESP32-S3 via serial and executes them
Run on Jetson Orin Nano
"""

import serial
import time
import subprocess
import psutil
import os

# Serial port configuration
SERIAL_PORT = '/dev/ttyACM0'  # USB serial connection (may be ttyUSB0 on some systems)
BAUD_RATE = 115200

def get_system_status():
    """Get system status information"""
    try:
        cpu_percent = psutil.cpu_percent(interval=0.1)
        memory = psutil.virtual_memory()
        
        # Get CPU temperature (Jetson-specific)
        try:
            with open('/sys/devices/virtual/thermal/thermal_zone0/temp', 'r') as f:
                temp = float(f.read().strip()) / 1000.0  # Convert to Celsius
        except:
            temp = 0.0
        
        return {
            'running': True,
            'cpu': cpu_percent,
            'memory': memory.percent,
            'temp': temp
        }
    except Exception as e:
        print(f"Error getting status: {e}")
        return {'running': True, 'cpu': 0, 'memory': 0, 'temp': 0}

def execute_command(cmd):
    """Execute system command and return response"""
    response = "OK\n"
    
    if cmd == "STATUS":
        status = get_system_status()
        response = f"STATUS:RUNNING\n"
        response += f"CPU:{status['cpu']:.1f}%\n"
        response += f"MEM:{status['memory']:.1f}%\n"
        response += f"TEMP:{status['temp']:.1f}C\n"
        
    elif cmd == "SHUTDOWN":
        print("Shutdown command received")
        response = "STATUS:SHUTTING_DOWN\n"
        # Execute shutdown after sending response
        time.sleep(0.5)
        subprocess.Popen(['sudo', 'shutdown', '-h', 'now'])
        
    elif cmd == "REBOOT":
        print("Reboot command received")
        response = "STATUS:REBOOTING\n"
        # Execute reboot after sending response
        time.sleep(0.5)
        subprocess.Popen(['sudo', 'reboot'])
        
    elif cmd == "PWR_ON":
        # System is already on if receiving this
        response = "STATUS:ALREADY_ON\n"
        
    elif cmd == "PWR_OFF":
        print("Power off command received")
        response = "STATUS:POWERING_OFF\n"
        time.sleep(0.5)
        subprocess.Popen(['sudo', 'shutdown', '-h', 'now'])
    
    else:
        response = "ERROR:UNKNOWN_CMD\n"
    
    return response

def main():
    print("Jetson Control Server Starting...")
    print(f"Listening on {SERIAL_PORT} at {BAUD_RATE} baud")
    
    # Try to open serial port
    try:
        ser = serial.Serial(
            port=SERIAL_PORT,
            baudrate=BAUD_RATE,
            timeout=1.0,
            bytesize=serial.EIGHTBITS,
            parity=serial.PARITY_NONE,
            stopbits=serial.STOPBITS_ONE
        )
        print(f"Serial port {SERIAL_PORT} opened successfully")
    except Exception as e:
        print(f"Error opening serial port: {e}")
        print("Trying alternative port /dev/ttyUSB0...")
        try:
            ser = serial.Serial('/dev/ttyUSB0', BAUD_RATE, timeout=1.0)
            print("Connected via /dev/ttyUSB0")
        except:
            print("Failed to open any serial port")
            return
    
    # Send ready message
    ser.write(b"JETSON:READY\n")
    
    buffer = ""
    
    try:
        while True:
            if ser.in_waiting > 0:
                # Read incoming data
                data = ser.read(ser.in_waiting).decode('utf-8', errors='ignore')
                buffer += data
                
                # Process complete lines
                while '\n' in buffer:
                    line, buffer = buffer.split('\n', 1)
                    line = line.strip()
                    
                    if line.startswith("CMD:"):
                        cmd = line[4:]  # Remove "CMD:" prefix
                        print(f"Received command: {cmd}")
                        
                        # Execute command and get response
                        response = execute_command(cmd)
                        
                        # Send response back to ESP32
                        ser.write(response.encode('utf-8'))
                        print(f"Sent response: {response.strip()}")
            
            time.sleep(0.01)  # Small delay to prevent CPU spinning
            
    except KeyboardInterrupt:
        print("\nShutting down server...")
    except Exception as e:
        print(f"Error: {e}")
    finally:
        ser.close()
        print("Serial port closed")

if __name__ == "__main__":
    main()
