"""
Jetson Control GUI - PC-based interface for ESP32-S3 Freenove kit
Works with original firmware, provides START/STOP buttons on PC
"""

import tkinter as tk
from tkinter import ttk, scrolledtext
import serial
import serial.tools.list_ports
import threading
import time
from datetime import datetime

class JetsonControlGUI:
    def __init__(self, root):
        self.root = root
        self.root.title("Jetson Controller - Freenove ESP32-S3")
        self.root.geometry("600x500")
        self.root.configure(bg='#2b2b2b')
        
        self.serial_port = None
        self.running = False
        self.monitor_thread = None
        
        self.setup_ui()
        
    def setup_ui(self):
        # Header
        header = tk.Frame(self.root, bg='#1e1e1e', height=60)
        header.pack(fill=tk.X, padx=10, pady=10)
        
        title = tk.Label(header, text="🤖 Jetson Control Center", 
                        font=('Arial', 20, 'bold'), bg='#1e1e1e', fg='white')
        title.pack(pady=10)
        
        # Connection Frame
        conn_frame = tk.LabelFrame(self.root, text="Connection", 
                                   font=('Arial', 10, 'bold'), 
                                   bg='#2b2b2b', fg='white')
        conn_frame.pack(fill=tk.X, padx=10, pady=5)
        
        # Port selection
        port_frame = tk.Frame(conn_frame, bg='#2b2b2b')
        port_frame.pack(fill=tk.X, padx=10, pady=5)
        
        tk.Label(port_frame, text="Port:", bg='#2b2b2b', fg='white').pack(side=tk.LEFT, padx=5)
        
        self.port_var = tk.StringVar(value='COM11')
        self.port_combo = ttk.Combobox(port_frame, textvariable=self.port_var, width=15)
        self.port_combo['values'] = self.get_serial_ports()
        self.port_combo.pack(side=tk.LEFT, padx=5)
        
        self.connect_btn = tk.Button(port_frame, text="Connect", 
                                     command=self.toggle_connection,
                                     bg='#4CAF50', fg='white', font=('Arial', 10, 'bold'))
        self.connect_btn.pack(side=tk.LEFT, padx=10)
        
        self.status_label = tk.Label(port_frame, text="● Disconnected", 
                                     bg='#2b2b2b', fg='#ff5252', font=('Arial', 10))
        self.status_label.pack(side=tk.LEFT, padx=10)
        
        # Control Buttons Frame
        control_frame = tk.LabelFrame(self.root, text="Jetson Control", 
                                      font=('Arial', 12, 'bold'),
                                      bg='#2b2b2b', fg='white')
        control_frame.pack(fill=tk.BOTH, expand=True, padx=10, pady=10)
        
        # Large START button
        self.start_btn = tk.Button(control_frame, text="▶ START", 
                                   command=self.on_start,
                                   bg='#4CAF50', fg='white', 
                                   font=('Arial', 24, 'bold'),
                                   height=3, width=15,
                                   state=tk.DISABLED)
        self.start_btn.pack(pady=20)
        
        # Large STOP button
        self.stop_btn = tk.Button(control_frame, text="⏹ STOP", 
                                  command=self.on_stop,
                                  bg='#f44336', fg='white', 
                                  font=('Arial', 24, 'bold'),
                                  height=3, width=15,
                                  state=tk.DISABLED)
        self.stop_btn.pack(pady=20)
        
        # Status indicator
        self.process_status = tk.Label(control_frame, 
                                       text="Status: STOPPED",
                                       bg='#2b2b2b', fg='#ff9800',
                                       font=('Arial', 14, 'bold'))
        self.process_status.pack(pady=10)
        
        # Log Frame
        log_frame = tk.LabelFrame(self.root, text="Activity Log", 
                                 font=('Arial', 10, 'bold'),
                                 bg='#2b2b2b', fg='white')
        log_frame.pack(fill=tk.BOTH, expand=True, padx=10, pady=5)
        
        self.log_text = scrolledtext.ScrolledText(log_frame, 
                                                  height=8,
                                                  bg='#1e1e1e', fg='#b0b0b0',
                                                  font=('Consolas', 9))
        self.log_text.pack(fill=tk.BOTH, expand=True, padx=5, pady=5)
        
        self.log("Application started")
        
    def get_serial_ports(self):
        """Get list of available serial ports"""
        ports = serial.tools.list_ports.comports()
        return [port.device for port in ports]
    
    def toggle_connection(self):
        """Connect/disconnect to serial port"""
        if self.serial_port and self.serial_port.is_open:
            self.disconnect()
        else:
            self.connect()
    
    def connect(self):
        """Connect to ESP32"""
        try:
            port = self.port_var.get()
            self.serial_port = serial.Serial(port, 115200, timeout=1)
            time.sleep(2)  # Wait for connection
            
            self.status_label.config(text="● Connected", fg='#4CAF50')
            self.connect_btn.config(text="Disconnect", bg='#f44336')
            self.start_btn.config(state=tk.NORMAL)
            self.stop_btn.config(state=tk.NORMAL)
            
            self.log(f"Connected to {port}")
            
            # Start monitoring thread
            self.monitor_thread = threading.Thread(target=self.monitor_serial, daemon=True)
            self.monitor_thread.start()
            
        except Exception as e:
            self.log(f"Connection failed: {e}", level='ERROR')
            self.status_label.config(text="● Connection Failed", fg='#ff5252')
    
    def disconnect(self):
        """Disconnect from ESP32"""
        if self.serial_port and self.serial_port.is_open:
            self.serial_port.close()
            
        self.status_label.config(text="● Disconnected", fg='#ff5252')
        self.connect_btn.config(text="Connect", bg='#4CAF50')
        self.start_btn.config(state=tk.DISABLED)
        self.stop_btn.config(state=tk.DISABLED)
        
        self.log("Disconnected")
    
    def monitor_serial(self):
        """Monitor serial port for messages from ESP32"""
        while self.serial_port and self.serial_port.is_open:
            try:
                if self.serial_port.in_waiting:
                    line = self.serial_port.readline().decode().strip()
                    if line:
                        self.log(f"[ESP32] {line}")
            except Exception as e:
                self.log(f"Serial error: {e}", level='ERROR')
                break
            time.sleep(0.1)
    
    def on_start(self):
        """Handle START button click"""
        self.log("🟢 START button pressed", level='ACTION')
        self.process_status.config(text="Status: RUNNING", fg='#4CAF50')
        self.running = True
        
        # ADD YOUR CUSTOM START ACTION HERE
        # Example: SSH to Jetson and start a script
        # subprocess.Popen(['ssh', 'jetson@192.168.1.100', 'python3', '/home/jetson/start.py'])
        
        self.log("→ Jetson process started")
        
        # Optional: Send command to ESP32
        if self.serial_port and self.serial_port.is_open:
            self.serial_port.write(b"START\n")
    
    def on_stop(self):
        """Handle STOP button click"""
        self.log("🔴 STOP button pressed", level='ACTION')
        self.process_status.config(text="Status: STOPPED", fg='#ff9800')
        self.running = False
        
        # ADD YOUR CUSTOM STOP ACTION HERE
        # Example: SSH to Jetson and stop the script
        # subprocess.Popen(['ssh', 'jetson@192.168.1.100', 'pkill', '-f', 'start.py'])
        
        self.log("→ Jetson process stopped")
        
        # Optional: Send command to ESP32
        if self.serial_port and self.serial_port.is_open:
            self.serial_port.write(b"STOP\n")
    
    def log(self, message, level='INFO'):
        """Add message to log"""
        timestamp = datetime.now().strftime("%H:%M:%S")
        
        # Color coding
        if level == 'ERROR':
            tag = 'error'
        elif level == 'ACTION':
            tag = 'action'
        else:
            tag = 'info'
        
        self.log_text.insert(tk.END, f"[{timestamp}] {message}\n", tag)
        self.log_text.see(tk.END)
        
        # Configure tags
        self.log_text.tag_config('error', foreground='#ff5252')
        self.log_text.tag_config('action', foreground='#4CAF50', font=('Consolas', 9, 'bold'))
        self.log_text.tag_config('info', foreground='#b0b0b0')

def main():
    root = tk.Tk()
    app = JetsonControlGUI(root)
    root.mainloop()

if __name__ == "__main__":
    main()
