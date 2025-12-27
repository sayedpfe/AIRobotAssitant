// Freenove ESP32-S3 Display with Arduino_GFX
// Install: "GFX Library for Arduino" by moononournation from Library Manager

#include <Arduino_GFX_Library.h>
#include <Wire.h>
#include <FT6336U.h>

// Color definitions (RGB565 format)
#define BLACK   0x0000
#define WHITE   0xFFFF
#define RED     0xF800
#define GREEN   0x07E0
#define CYAN    0x07FF
#define YELLOW  0xFFE0
#define MAGENTA 0xF81F

// Display pins - CORRECTED from board labels
#define TFT_CS   47  // GPIO47 = TFT-CS
#define TFT_DC   13  // GPIO13 = TFT-DC
#define TFT_RST  14  // GPIO14 = TFT-RST (or IIS-BCK based on label)
#define TFT_SCLK 21  // GPIO21 = TFT-SCK
#define TFT_MOSI 20  // GPIO20 = TFT-MOSI

// Display objects - will be initialized in setup()
Arduino_DataBus *bus = nullptr;
Arduino_GFX *tft = nullptr;

// ===== POWER & BACKLIGHT =====
#define PIN_LCD_BL 2    // Backlight control
#define PIN_POWER_ON 46 // Power control

// ===== BUZZER =====
#define BUZZER_PIN 42   // Freenove default buzzer pin

// ===== TOUCH (FT6336U) =====
#define TOUCH_SDA 38
#define TOUCH_SCL 39
#define TOUCH_RST -1  // Reset pin (not used)
#define TOUCH_INT 40  // Interrupt pin

FT6336U *ctp = nullptr;

// ===== UI =====
#define BTN_W 160
#define BTN_H 60

#define START_X 40
#define START_Y 60

#define STOP_X  40
#define STOP_Y  150

// ===== DRAW BUTTON =====
void drawButton(int x, int y, const char* label, uint16_t color) {
  tft->fillRect(x, y, BTN_W, BTN_H, color);
  tft->drawRect(x, y, BTN_W, BTN_H, WHITE);
  tft->setTextColor(WHITE);
  tft->setTextSize(2);
  tft->setCursor(x + 40, y + 20);
  tft->println(label);
}

// ===== TOUCH CHECK =====
bool isTouched(int x, int y) {
  if (ctp->read_touch_number() == 0) return false;

  uint16_t touch_x = ctp->read_touch1_x();
  uint16_t touch_y = ctp->read_touch1_y();

  return (touch_x > x && touch_x < x + BTN_W &&
          touch_y > y && touch_y < y + BTN_H);
}

void setup() {
  Serial.begin(115200);
  Serial.setDebugOutput(true);
  delay(2000);
  
  Serial.println("\n=== Starting Freenove ESP32-S3 ===");

  // Power on peripherals
  pinMode(PIN_POWER_ON, OUTPUT);
  digitalWrite(PIN_POWER_ON, HIGH);
  Serial.println("Power ON");
  
  // Enable backlight
  pinMode(PIN_LCD_BL, OUTPUT);
  digitalWrite(PIN_LCD_BL, HIGH);
  Serial.println("Backlight ON");
  
  // Silence buzzer
  pinMode(BUZZER_PIN, OUTPUT);
  digitalWrite(BUZZER_PIN, LOW);

  delay(500);
  
  // Create display objects
  Serial.println("Creating display objects...");
  bus = new Arduino_ESP32SPI(TFT_DC, TFT_CS, TFT_SCLK, TFT_MOSI, -1, HSPI);
  
  // Try rotation 1 (landscape) with offset
  tft = new Arduino_ST7789(bus, TFT_RST, 1 /* rotation 1 landscape */, true /* IPS */, 170, 320, 35, 0);
  
  // Initialize display
  Serial.println("Initializing display...");
  tft->begin();
  Serial.println("Display begin() complete");
  
  // Test with solid colors first
  Serial.println("Testing RED screen...");
  tft->fillScreen(RED);
  delay(1000);
  
  Serial.println("Testing GREEN screen...");
  tft->fillScreen(GREEN);
  delay(1000);
  
  Serial.println("Testing BLUE screen...");
  tft->fillScreen(0x001F);  // BLUE
  delay(1000);
  
  Serial.println("Testing WHITE screen...");
  tft->fillScreen(WHITE);
  delay(1000);
  
  tft->fillScreen(BLACK);
  Serial.println("Screen cleared to BLACK");
  
  delay(500);

  // Touch init
  Serial.println("Creating touch object...");
  ctp = new FT6336U(TOUCH_SDA, TOUCH_SCL, TOUCH_RST, TOUCH_INT);
  
  Wire.begin(TOUCH_SDA, TOUCH_SCL);
  ctp->begin();
  Serial.println("Touch initialized");

  // Draw UI
  Serial.println("Drawing UI...");
  
  tft->setTextColor(CYAN);
  tft->setTextSize(3);
  tft->setCursor(10, 10);
  tft->println("Jetson Control");
  Serial.println("Title drawn");

  drawButton(START_X, START_Y, "START", GREEN);
  Serial.println("START button drawn");
  
  drawButton(STOP_X, STOP_Y, "STOP", RED);
  Serial.println("STOP button drawn");
  
  Serial.println("Setup complete!");
}

void loop() {
  if (isTouched(START_X, START_Y)) {
    Serial.println("BTN_START");
    delay(300);
  }

  if (isTouched(STOP_X, STOP_Y)) {
    Serial.println("BTN_STOP");
    delay(300);
  }
}
