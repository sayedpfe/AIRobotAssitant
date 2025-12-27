"""
Jetson Controller - Extends Freenove firmware with custom START/STOP actions
Works with the original Freenove firmware running on ESP32-S3
"""

import serial
import serial.tools.list_ports
import time
import sys

class JetsonController:
    def __init__(self, port=None, baudrate=115200):
        """Initialize controller and connect to ESP32-S3"""
        if port is None:
            port = self.find_esp32_port()
        
        print(f"Connecting to {port}...")
        self.ser = serial.Serial(port, baudrate, timeout=1)
        time.sleep(2)  # Wait for connection
        print("Connected!")
        
        self.running = False
        
    def find_esp32_port(self):
        """Auto-detect ESP32-S3 COM port"""
        ports = serial.tools.list_ports.comports()
        for port in ports:
            if "USB" in port.description or "Serial" in port.description:
                return port.device
        raise Exception("ESP32-S3 not found. Please specify COM port manually.")
    
    def send_command(self, command):
        """Send command to ESP32-S3"""
        self.ser.write(f"{command}\n".encode())
        time.sleep(0.1)
        
    def read_response(self):
        """Read response from ESP32-S3"""
        if self.ser.in_waiting:
            return self.ser.readline().decode().strip()
        return None
    
    def start_action(self):
        """Your custom START action"""
        print("\n🟢 START BUTTON PRESSED!")
        print("   → Starting Jetson process...")
        self.running = True
        
        # Add your actual start logic here
        # Example: SSH to Jetson and start a script
        # os.system("ssh jetson@192.168.1.100 'python3 /home/jetson/start_script.py'")
        
        print("   ✓ Process started")
        
    def stop_action(self):
        """Your custom STOP action"""
        print("\n🔴 STOP BUTTON PRESSED!")
        print("   → Stopping Jetson process...")
        self.running = False
        
        # Add your actual stop logic here
        # Example: SSH to Jetson and stop the script
        # os.system("ssh jetson@192.168.1.100 'pkill -f start_script.py'")
        
        print("   ✓ Process stopped")
    
    def monitor(self):
        """Monitor touch events from Freenove firmware"""
        print("\n=== Jetson Controller Active ===")
        print("Touch the START/STOP buttons on the ESP32-S3 screen")
        print("Press Ctrl+C to exit\n")
        
        # Clear any startup messages
        time.sleep(1)
        while self.ser.in_waiting:
            self.ser.readline()
        
        last_state = {}
        
        try:
            while True:
                # The original firmware might send touch coordinates or other data
                # We'll monitor serial output for patterns
                
                line = self.read_response()
                if line:
                    print(f"[ESP32] {line}")
                    
                    # Check for button-like patterns in the output
                    # Adjust these based on what the actual firmware sends
                    if "touch" in line.lower() or "button" in line.lower():
                        # You can analyze coordinates or other indicators here
                        pass
                
                # Status indicator
                if self.running:
                    sys.stdout.write("\r[RUNNING]  ")
                else:
                    sys.stdout.write("\r[STOPPED]  ")
                sys.stdout.flush()
                
                time.sleep(0.1)
                
        except KeyboardInterrupt:
            print("\n\nShutting down...")
            self.ser.close()

def main():
    """Main entry point"""
    import argparse
    
    parser = argparse.ArgumentParser(description='Jetson Controller via Freenove ESP32-S3')
    parser.add_argument('--port', type=str, help='Serial port (e.g., COM11)', default='COM11')
    parser.add_argument('--baud', type=int, help='Baud rate', default=115200)
    
    args = parser.parse_args()
    
    try:
        controller = JetsonController(port=args.port, baudrate=args.baud)
        controller.monitor()
    except Exception as e:
        print(f"Error: {e}")
        sys.exit(1)

if __name__ == "__main__":
    main()
