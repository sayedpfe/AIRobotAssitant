"""
Custom Control Script for Freenove ESP32-S3
Communicates with the original Freenove firmware via Serial
Adds START/STOP functionality without modifying firmware
"""

import serial
import serial.tools.list_ports
import time
import threading

class FreenoveController:
    def __init__(self, port=None, baudrate=115200):
        """Initialize connection to Freenove ESP32-S3"""
        if port is None:
            port = self.find_esp32_port()
        
        self.ser = serial.Serial(port, baudrate, timeout=1)
        time.sleep(2)  # Wait for connection
        print(f"Connected to {port}")
        
        self.running = False
        self.listener_thread = None
        
    def find_esp32_port(self):
        """Auto-detect ESP32 COM port"""
        ports = serial.tools.list_ports.comports()
        for port in ports:
            if 'USB' in port.description or 'Serial' in port.description:
                print(f"Found device: {port.device} - {port.description}")
                return port.device
        
        # Fallback to manual selection
        print("Available ports:")
        for i, port in enumerate(ports):
            print(f"{i}: {port.device} - {port.description}")
        
        choice = int(input("Select port number: "))
        return ports[choice].device
    
    def send_command(self, command):
        """Send command to ESP32"""
        self.ser.write(f"{command}\n".encode())
        print(f"Sent: {command}")
    
    def start_listening(self):
        """Start listening for responses from ESP32"""
        self.running = True
        self.listener_thread = threading.Thread(target=self._listen)
        self.listener_thread.daemon = True
        self.listener_thread.start()
    
    def _listen(self):
        """Listen for incoming data from ESP32"""
        while self.running:
            if self.ser.in_waiting:
                response = self.ser.readline().decode('utf-8', errors='ignore').strip()
                if response:
                    print(f"Received: {response}")
                    self.handle_response(response)
    
    def handle_response(self, response):
        """Handle responses from ESP32"""
        # Parse touch events or other data
        if "TOUCH" in response:
            print(f"Touch detected: {response}")
        elif "BUTTON" in response:
            print(f"Button event: {response}")
    
    def on_start_button(self):
        """Handle START button press"""
        print("\n=== START BUTTON PRESSED ===")
        # Add your custom logic here
        # For example:
        # - Start a process
        # - Send commands to Jetson Nano
        # - Log data
        # - Control GPIO pins
        print("Executing START action...")
        
        # Example: You could control the board's buzzer
        self.send_command("BUZZER:ON")
        time.sleep(0.2)
        self.send_command("BUZZER:OFF")
    
    def on_stop_button(self):
        """Handle STOP button press"""
        print("\n=== STOP BUTTON PRESSED ===")
        # Add your custom logic here
        print("Executing STOP action...")
        
        # Example: Stop a running process
        self.send_command("BUZZER:ON")
        time.sleep(0.1)
        self.send_command("BUZZER:OFF")
        time.sleep(0.1)
        self.send_command("BUZZER:ON")
        time.sleep(0.1)
        self.send_command("BUZZER:OFF")
    
    def monitor_touch(self):
        """Monitor for touch events"""
        print("\nMonitoring touch events...")
        print("Touch the screen to see coordinates")
        print("Press Ctrl+C to exit\n")
        
        while True:
            try:
                # Request touch data
                self.send_command("GET:TOUCH")
                time.sleep(0.1)
            except KeyboardInterrupt:
                print("\nExiting...")
                break
    
    def close(self):
        """Close serial connection"""
        self.running = False
        if self.listener_thread:
            self.listener_thread.join(timeout=1)
        self.ser.close()
        print("Connection closed")


def demo_interactive_control():
    """Interactive demo - control via keyboard"""
    print("=== Freenove ESP32-S3 Custom Controller ===\n")
    
    controller = FreenoveController()
    controller.start_listening()
    
    print("\nCommands:")
    print("  1 - Simulate START button")
    print("  2 - Simulate STOP button")
    print("  t - Monitor touch events")
    print("  q - Quit\n")
    
    try:
        while True:
            cmd = input("Enter command: ").strip().lower()
            
            if cmd == '1':
                controller.on_start_button()
            elif cmd == '2':
                controller.on_stop_button()
            elif cmd == 't':
                controller.monitor_touch()
            elif cmd == 'q':
                break
            else:
                print("Invalid command")
    
    except KeyboardInterrupt:
        print("\nInterrupted")
    
    finally:
        controller.close()


def demo_automated_control():
    """Demo - automated control"""
    print("=== Automated Control Demo ===\n")
    
    controller = FreenoveController()
    controller.start_listening()
    
    try:
        # Example automated sequence
        print("Starting automated sequence...")
        
        time.sleep(2)
        controller.on_start_button()
        
        time.sleep(5)
        print("Running for 5 seconds...")
        
        controller.on_stop_button()
        
        time.sleep(2)
        print("Sequence complete")
        
    except KeyboardInterrupt:
        print("\nInterrupted")
    
    finally:
        controller.close()


if __name__ == "__main__":
    # Choose mode
    print("Select mode:")
    print("  1 - Interactive control (keyboard)")
    print("  2 - Automated demo")
    
    mode = input("Enter mode (1 or 2): ").strip()
    
    if mode == '1':
        demo_interactive_control()
    elif mode == '2':
        demo_automated_control()
    else:
        print("Invalid mode")
