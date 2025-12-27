"""
Upload JetsonControl sketch to Freenove ESP32-S3
Requires: Compiled .bin file from Arduino IDE
"""

import subprocess
import sys
import os

def find_bin_file(sketch_folder):
    """Find the compiled .bin file"""
    # Arduino IDE creates .bin with board name
    bin_files = []
    for file in os.listdir(sketch_folder):
        if file.endswith('.bin') and 'esp32s3' in file.lower():
            bin_files.append(os.path.join(sketch_folder, file))
    
    if not bin_files:
        print("ERROR: No compiled .bin file found!")
        print("Please compile in Arduino IDE first:")
        print("  Sketch → Export Compiled Binary")
        return None
    
    # Use the most recent one
    bin_files.sort(key=os.path.getmtime, reverse=True)
    return bin_files[0]

def upload_sketch(bin_file, port='COM11'):
    """Upload the compiled sketch to ESP32-S3"""
    
    if not os.path.exists(bin_file):
        print(f"ERROR: Binary file not found: {bin_file}")
        return False
    
    print(f"Uploading: {bin_file}")
    print(f"Port: {port}")
    
    # ESP32-S3 upload command
    command = [
        sys.executable, "-m", "esptool",
        "--chip", "esp32s3",
        "--port", port,
        "--baud", "921600",
        "--before", "default_reset",
        "--after", "hard_reset",
        "write_flash",
        "-z",
        "--flash_mode", "dio",
        "--flash_freq", "80m",
        "--flash_size", "8MB",
        "0x10000", bin_file  # App partition starts at 0x10000
    ]
    
    try:
        print("\nUploading...")
        subprocess.check_call(command)
        print("\n✓ Upload successful!")
        print("Reset your board if it doesn't start automatically.")
        return True
    except subprocess.CalledProcessError as e:
        print(f"\n✗ Upload failed: {e}")
        return False

def main():
    import argparse
    
    parser = argparse.ArgumentParser(description='Upload JetsonControl to ESP32-S3')
    parser.add_argument('--port', type=str, default='COM11', help='Serial port')
    parser.add_argument('--bin', type=str, help='Path to .bin file (auto-detect if not specified)')
    parser.add_argument('--sketch', type=str, 
                       default=r'd:\OneDrive\OneDrive - Microsoft\Documents\Learning Projects\ioT\Freenove_Development_Kit_for_ESP32_S3-main\Software\custom\JetsonControl',
                       help='Sketch folder path')
    
    args = parser.parse_args()
    
    # Find or use specified bin file
    if args.bin:
        bin_file = args.bin
    else:
        print("Searching for compiled binary...")
        bin_file = find_bin_file(args.sketch)
        if not bin_file:
            sys.exit(1)
    
    print(f"\nFound: {os.path.basename(bin_file)}")
    
    # Upload
    success = upload_sketch(bin_file, args.port)
    sys.exit(0 if success else 1)

if __name__ == "__main__":
    main()
