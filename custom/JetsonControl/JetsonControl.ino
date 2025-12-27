// Jetson Control UI using Adafruit ST7789
// Hardware verified pinout for Freenove ESP32-S3 dev kit

#include <Arduino.h>
#include <SPI.h>
#include <Adafruit_GFX.h>
#include <Adafruit_ST7789.h>
#include <driver/i2s.h>
#include <Wire.h>
#include <FT6336U.h>
#include "welcome_audio.h"

// Power control pins
static const int PIN_POWER_ON = 46; // power enable for peripherals
// Note: TFT_BL removed - conflicts with TOUCH_SDA. Backlight is always on via hardware.

// Display pins (HARDWARE VERIFIED from board silkscreen)
static const int TFT_CS  = 47;      // Chip select (GPIO47 per board label)
static const int TFT_DC  = 0;       // Data/command (GPIO0 per board label)
static const int TFT_RST = 14;      // Reset (typical for this board)
static const int TFT_MOSI = 20;     // SPI MOSI (GPIO20 per board label)
static const int TFT_SCLK = 21;     // SPI SCLK (GPIO21 per board label)

// I2S Audio pins (from Freenove official documentation)
static const int I2S_BCLK = 42;     // Bit clock
static const int I2S_LRC  = 14;     // Left/Right clock
static const int I2S_DOUT = 41;     // Data out

// Touch screen pins (from Freenove official documentation)
#define TOUCH_SDA 2
#define TOUCH_SCL 1
#define TOUCH_RST -1
#define TOUCH_INT -1

// Jetson Communication via USB-C (Serial)
// No additional pins needed - using USB serial

// Jetson status
String jetsonStatus = "UNKNOWN";
float jetsonCPU = 0;
float jetsonTemp = 0;

// Touch controller
FT6336U *ctp = nullptr;

// Use HSPI and map to the board's pins
SPIClass hspi(HSPI);
Adafruit_ST7789 tft = Adafruit_ST7789(&hspi, TFT_CS, TFT_DC, TFT_RST);

// UI Colors - 16-bit RGB565 format
#define COLOR_BG        0x1082  // Dark gray background
#define COLOR_TITLE     0xFFE0  // Yellow title
#define COLOR_BTN_ON    0x07E0  // Green button (ON state)
#define COLOR_BTN_OFF   0xF800  // Red button (OFF state)
#define COLOR_BTN_ACTION 0x051D // Blue button (Action)
#define COLOR_TEXT      0xFFFF  // White text
#define COLOR_BTN_BORDER 0x7BEF // Light gray border

// Button structure
struct Button {
  int16_t x, y, w, h;
  const char* label;
  uint16_t color;
};

// Define buttons for Jetson control (adjusted for 240px width)
Button btnPowerOn   = {15, 80, 100, 50, "PWR ON", COLOR_BTN_ON};
Button btnPowerOff  = {125, 80, 100, 50, "PWR OFF", COLOR_BTN_OFF};
Button btnReboot    = {15, 145, 210, 50, "REBOOT", COLOR_BTN_ACTION};
Button btnShutdown  = {15, 210, 210, 50, "SHUTDOWN", COLOR_BTN_ACTION};
Button btnStatus    = {15, 275, 210, 50, "STATUS", COLOR_BTN_ACTION};

// Touch helper function
bool isTouched(Button &btn, FT6336U_TouchPointType &tp) {
  if (tp.touch_count == 0) return false;
  
  uint16_t x = tp.tp[0].x;
  uint16_t y = tp.tp[0].y;
  
  // Account for display rotation (rotation=2 means 180 degree rotation)
  // For rotation=2, coordinates need to be inverted
  x = 240 - x;
  y = 320 - y;
  
  bool hit = (x >= btn.x && x <= btn.x + btn.w && 
              y >= btn.y && y <= btn.y + btn.h);
              
  if (hit) {
    Serial.print("Touch detected at (");
    Serial.print(x);
    Serial.print(", ");
    Serial.print(y);
    Serial.print(") - Button: ");
    Serial.println(btn.label);
  }
  
  return hit;
}

// Send command to Jetson via USB serial
void sendJetsonCommand(const char* cmd) {
  if (cmd == NULL) {
    Serial.println("ERROR: NULL command");
    return;
  }
  Serial.print("CMD:");
  Serial.println(cmd);
  Serial.flush(); // Ensure data is sent
  delay(10); // Brief delay for stability
}

// Process response from Jetson
void processJetsonResponse() {
  while (Serial.available()) {
    String line = Serial.readStringUntil('\n');
    line.trim();
    
    Serial.print("Jetson says: ");
    Serial.println(line);
    
    if (line.startsWith("STATUS:")) {
      jetsonStatus = line.substring(7);
    }
    else if (line.startsWith("CPU:")) {
      jetsonCPU = line.substring(4).toFloat();
    }
    else if (line.startsWith("TEMP:")) {
      jetsonTemp = line.substring(5).toFloat();
    }
  }
}

// Initialize I2S audio
void setupAudio() {
  i2s_config_t i2s_config = {
    .mode = (i2s_mode_t)(I2S_MODE_MASTER | I2S_MODE_TX),
    .sample_rate = AUDIO_SAMPLE_RATE,
    .bits_per_sample = I2S_BITS_PER_SAMPLE_16BIT,
    .channel_format = I2S_CHANNEL_FMT_RIGHT_LEFT,
    .communication_format = I2S_COMM_FORMAT_STAND_I2S,
    .intr_alloc_flags = ESP_INTR_FLAG_LEVEL1,
    .dma_buf_count = 8,
    .dma_buf_len = 64,
    .use_apll = false,
    .tx_desc_auto_clear = true,
    .fixed_mclk = 0
  };
  
  i2s_pin_config_t pin_config = {
    .bck_io_num = I2S_BCLK,
    .ws_io_num = I2S_LRC,
    .data_out_num = I2S_DOUT,
    .data_in_num = I2S_PIN_NO_CHANGE
  };
  
  i2s_driver_install(I2S_NUM_0, &i2s_config, 0, NULL);
  i2s_set_pin(I2S_NUM_0, &pin_config);
  i2s_set_clk(I2S_NUM_0, AUDIO_SAMPLE_RATE, I2S_BITS_PER_SAMPLE_16BIT, I2S_CHANNEL_STEREO);
}

// Play welcome audio message
void playWelcomeAudio() {
  size_t bytes_written;
  int16_t stereo_sample[2];
  
  Serial.println("Playing: 'Welcome Sayed, I am your assistant.'");
  
  // Play all samples from PROGMEM
  for (unsigned int i = 0; i < AUDIO_SAMPLES; i++) {
    int16_t sample = pgm_read_word(&WELCOME_AUDIO[i]);
    
    // Convert mono to stereo (duplicate to both channels)
    stereo_sample[0] = sample;
    stereo_sample[1] = sample;
    
    i2s_write(I2S_NUM_0, stereo_sample, sizeof(stereo_sample), &bytes_written, portMAX_DELAY);
  }
  
  Serial.println("Welcome audio complete!");
}

void drawButton(Button &btn, bool pressed = false) {
  // Draw button background
  uint16_t bgColor = pressed ? 0x7BEF : btn.color; // Lighter when pressed
  tft.fillRoundRect(btn.x, btn.y, btn.w, btn.h, 8, bgColor);
  
  // Draw button border (thicker for better visibility)
  tft.drawRoundRect(btn.x, btn.y, btn.w, btn.h, 8, COLOR_BTN_BORDER);
  tft.drawRoundRect(btn.x+1, btn.y+1, btn.w-2, btn.h-2, 7, COLOR_BTN_BORDER);
  
  // Draw button label
  tft.setTextColor(COLOR_TEXT);
  tft.setTextSize(2);
  
  // Center text on button
  int16_t x1, y1;
  uint16_t w, h;
  tft.getTextBounds(btn.label, 0, 0, &x1, &y1, &w, &h);
  
  int16_t textX = btn.x + (btn.w - w) / 2;
  int16_t textY = btn.y + (btn.h - h) / 2;
  
  tft.setCursor(textX, textY);
  tft.print(btn.label);
}

// Handle button press with Jetson commands
void handleButtonPress(Button &btn) {
  Serial.print("Button press handler started for: ");
  Serial.println(btn.label);
  
  // Check power pin state before any action
  Serial.print("PIN_POWER_ON state before: ");
  Serial.println(digitalRead(PIN_POWER_ON));
  
  // Visual feedback - draw pressed state
  Serial.println("Drawing pressed state...");
  drawButton(btn, true);
  delay(200);
  
  Serial.println("Drawing normal state...");
  drawButton(btn, false);
  
  // Check power pin state after drawing
  Serial.print("PIN_POWER_ON state after drawing: ");
  Serial.println(digitalRead(PIN_POWER_ON));
  
  Serial.println("Sending command...");
  
  // Send command based on button
  if (strcmp(btn.label, "PWR ON") == 0) {
    Serial.println("PWR ON button detected - sending command");
    sendJetsonCommand("PWR_ON");
    Serial.print("PIN_POWER_ON state after command: ");
    Serial.println(digitalRead(PIN_POWER_ON));
  }
  else if (strcmp(btn.label, "PWR OFF") == 0) {
    sendJetsonCommand("PWR_OFF");
  }
  else if (strcmp(btn.label, "REBOOT") == 0) {
    sendJetsonCommand("REBOOT");
  }
  else if (strcmp(btn.label, "SHUTDOWN") == 0) {
    sendJetsonCommand("SHUTDOWN");
  }
  else if (strcmp(btn.label, "STATUS") == 0) {
    sendJetsonCommand("STATUS");
    
    // Wait for response and display
    delay(500);
    
    // Show status on screen
    tft.fillRect(0, 60, 240, 15, COLOR_BG);
    tft.setTextSize(1);
    tft.setTextColor(COLOR_TITLE);
    tft.setCursor(5, 62);
    tft.print("Status:");
    tft.print(jetsonStatus);
    tft.print(" CPU:");
    tft.print(jetsonCPU, 1);
    tft.print("%");
  }
  
  Serial.println("Button press handler complete");
}

void drawUI() {
  // Clear entire screen first
  tft.fillScreen(COLOR_BG);
  delay(50); // Brief delay to ensure clean refresh
  
  // Draw title bar background
  tft.fillRect(0, 0, 240, 60, 0x0014); // Dark blue title bar
  
  // Draw title text
  tft.setTextColor(COLOR_TITLE);
  tft.setTextSize(3);
  tft.setCursor(50, 20);
  tft.print("JETSON");
  
  // Draw subtitle
  tft.setTextSize(1);
  tft.setCursor(60, 45);
  tft.setTextColor(0xCE59); // Light gray
  tft.print("Control Panel");
  
  // Draw all buttons
  drawButton(btnPowerOn);
  drawButton(btnPowerOff);
  drawButton(btnReboot);
  drawButton(btnShutdown);
  drawButton(btnStatus);
  
  Serial.println("UI drawn successfully");
}

void setup() {
  Serial.begin(115200);
  delay(100);

  // Power control
  pinMode(PIN_POWER_ON, OUTPUT);
  digitalWrite(PIN_POWER_ON, HIGH);
  // Note: Backlight is always on via hardware - no software control needed

  // Hardware reset pulse
  Serial.println("Resetting display...");
  pinMode(TFT_RST, OUTPUT);
  digitalWrite(TFT_RST, HIGH);
  delay(10);
  digitalWrite(TFT_RST, LOW);
  delay(20);
  digitalWrite(TFT_RST, HIGH);
  delay(150);

  // Init HSPI with explicit pins
  Serial.println("Initializing SPI...");
  hspi.begin(TFT_SCLK, -1, TFT_MOSI, TFT_CS);

  // Init TFT: 240x320 for Freenove 2.8" panel (full resolution)
  Serial.println("Initializing display...");
  tft.init(240, 320);
  tft.setRotation(2); // portrait, rotated 180 degrees
  tft.setSPISpeed(40000000); // 40MHz for reliability
  tft.invertDisplay(true);
  
  // Clear screen completely before drawing UI
  Serial.println("Clearing screen...");
  tft.fillScreen(0x0000);
  delay(100);
  
  // Test if display is working - draw a test rectangle
  Serial.println("Drawing test pattern...");
  tft.fillRect(50, 100, 140, 120, 0xF800); // Red rectangle
  delay(2000); // Wait 2 seconds so you can see it
  
  // Draw UI first
  Serial.println("Drawing UI...");
  drawUI();
  
  // Initialize audio
  Serial.println("Initializing audio...");
  setupAudio();
  delay(100);
  
  // Play welcome audio message
  Serial.println("Playing welcome audio...");
  playWelcomeAudio();
  
  // Initialize touch screen
  Serial.println("Initializing touch screen...");
  ctp = new FT6336U(TOUCH_SDA, TOUCH_SCL, TOUCH_RST, TOUCH_INT);
  ctp->begin();
  Serial.print("Touch Firmware Version: ");
  Serial.println(ctp->read_firmware_id());
  Serial.println("Touch screen ready");
  
  // USB Serial already initialized for Jetson communication
  Serial.println("Jetson Control UI ready");
  Serial.println("USB-C connected to Jetson for control");
  Serial.println("Touch buttons to control Jetson!");
}

void loop() {
  // Check for touch input using official Freenove scan method
  FT6336U_TouchPointType tp = ctp->scan();
  static bool lastTouchState = false;
  bool touchNow = (tp.touch_count > 0);
  
  // Only process on new touch (not held)
  if (touchNow && !lastTouchState) {
    // Check which button was touched
    if (isTouched(btnPowerOn, tp)) {
      handleButtonPress(btnPowerOn);
    }
    else if (isTouched(btnPowerOff, tp)) {
      handleButtonPress(btnPowerOff);
    }
    else if (isTouched(btnReboot, tp)) {
      handleButtonPress(btnReboot);
    }
    else if (isTouched(btnShutdown, tp)) {
      handleButtonPress(btnShutdown);
    }
    else if (isTouched(btnStatus, tp)) {
      handleButtonPress(btnStatus);
    }
    
    delay(50); // Debounce
  }
  lastTouchState = touchNow;
  
  // Check for serial commands (both from PC test and Jetson responses)
  if (Serial.available()) {
    String cmd = Serial.readStringUntil('\n');
    cmd.trim();
    
    // Check if this is a response from Jetson (starts with STATUS:, CPU:, TEMP:)
    if (cmd.startsWith("STATUS:") || cmd.startsWith("CPU:") || cmd.startsWith("TEMP:")) {
      // This is a Jetson response
      Serial.print("Jetson says: ");
      Serial.println(cmd);
      
      if (cmd.startsWith("STATUS:")) {
        jetsonStatus = cmd.substring(7);
      }
      else if (cmd.startsWith("CPU:")) {
        jetsonCPU = cmd.substring(4).toFloat();
      }
      else if (cmd.startsWith("TEMP:")) {
        jetsonTemp = cmd.substring(5).toFloat();
      }
    }
    // Check if this is a test command from PC
    else if (cmd == "1") {
      Serial.println("Testing: PWR ON button");
      handleButtonPress(btnPowerOn);
    }
    else if (cmd == "2") {
      Serial.println("Testing: PWR OFF button");
      handleButtonPress(btnPowerOff);
    }
    else if (cmd == "3") {
      Serial.println("Testing: REBOOT button");
      handleButtonPress(btnReboot);
    }
    else if (cmd == "4") {
      Serial.println("Testing: SHUTDOWN button");
      handleButtonPress(btnShutdown);
    }
    else if (cmd == "5") {
      Serial.println("Testing: STATUS button");
      handleButtonPress(btnStatus);
    }
    else if (cmd == "help") {
      Serial.println("\n=== Jetson Control Commands ===");
      Serial.println("1 = PWR ON");
      Serial.println("2 = PWR OFF");
      Serial.println("3 = REBOOT");
      Serial.println("4 = SHUTDOWN");
      Serial.println("5 = STATUS");
      Serial.println("help = Show this menu");
    }
    else {
      // Unknown command
      Serial.print("Unknown: ");
      Serial.println(cmd);
    }
  }
  
  delay(100);
}
