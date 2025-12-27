// Freenove ESP32-S3 - No library modifications needed
// Install only: "GFX Library for Arduino" by moononournation

#include <Arduino_GFX_Library.h>
#include <Wire.h>
#include <FT6336U.h>

// Colors
#define BLACK   0x0000
#define WHITE   0xFFFF
#define RED     0xF800
#define GREEN   0x07E0
#define CYAN    0x07FF

// Power & Backlight
#define PIN_LCD_BL 2
#define PIN_POWER_ON 46
#define BUZZER_PIN 42

// Display pins (from your board photos)
#define TFT_CS   47
#define TFT_DC   13
#define TFT_RST  14
#define TFT_SCLK 21
#define TFT_MOSI 20

// Touch
#define TOUCH_SDA 38
#define TOUCH_SCL 39
#define TOUCH_RST -1
#define TOUCH_INT 40

// UI
#define BTN_W 140
#define BTN_H 50

Arduino_DataBus *bus = nullptr;
Arduino_GFX *tft = nullptr;
FT6336U *ctp = nullptr;

struct Button {
  int x, y, w, h;
  const char* label;
  uint16_t color;
};

Button btn_start = {15, 80, BTN_W, BTN_H, "START", GREEN};
Button btn_stop = {15, 150, BTN_W, BTN_H, "STOP", RED};

void drawButton(Button &btn) {
  tft->fillRect(btn.x, btn.y, btn.w, btn.h, btn.color);
  tft->drawRect(btn.x, btn.y, btn.w, btn.h, WHITE);
  tft->setTextColor(WHITE);
  tft->setTextSize(2);
  int textX = btn.x + (btn.w / 2) - (strlen(btn.label) * 6);
  int textY = btn.y + (btn.h / 2) - 8;
  tft->setCursor(textX, textY);
  tft->println(btn.label);
}

bool isTouched(Button &btn) {
  if (ctp->read_touch_number() == 0) return false;
  
  uint16_t x = ctp->read_touch1_x();
  uint16_t y = ctp->read_touch1_y();
  
  // Adjust for rotation if needed
  return (x > btn.x && x < btn.x + btn.w && 
          y > btn.y && y < btn.y + btn.h);
}

void setup() {
  Serial.begin(115200);
  delay(2000);
  Serial.println("\n=== Freenove ESP32-S3 ===");
  Serial.flush();

  // Power
  Serial.println("Step 1: Power setup");
  Serial.flush();
  pinMode(PIN_POWER_ON, OUTPUT);
  digitalWrite(PIN_POWER_ON, HIGH);
  pinMode(PIN_LCD_BL, OUTPUT);
  digitalWrite(PIN_LCD_BL, HIGH);
  pinMode(BUZZER_PIN, OUTPUT);
  digitalWrite(BUZZER_PIN, LOW);
  Serial.println("Power ON");
  Serial.flush();
  delay(500);

  // Try SPI2 (FSPI) instead of SPI3
  Serial.println("Step 2: Create bus (SPI2/FSPI)");
  Serial.flush();
  bus = new Arduino_ESP32SPI(TFT_DC, TFT_CS, TFT_SCLK, TFT_MOSI, -1, SPI2_HOST);
  Serial.println("Bus created");
  Serial.flush();
  
  Serial.println("Step 3: Create display object");
  Serial.flush();
  tft = new Arduino_ST7789(bus, TFT_RST, 0, true, 170, 320, 0, 0);
  Serial.println("Display object created");
  Serial.flush();
  
  Serial.println("Step 4: Calling begin()...");
  Serial.flush();
  tft->begin(20000000);  // Try slower 20MHz instead of 40MHz
  Serial.println("Begin() completed!");
  Serial.flush();
  delay(500);
  
  Serial.println("Step 5: Test RED");
  Serial.flush();
  tft->fillScreen(RED);
  delay(1000);
  
  Serial.println("Display working!");
  Serial.flush();

  // Skip touch and UI for now - just test display
  Serial.println("Setup complete - display test only");
  Serial.flush();
}

void loop() {
  if (isTouched(btn_start)) {
    Serial.println("BTN_START");
    tft->fillRect(btn_start.x, btn_start.y, btn_start.w, btn_start.h, 0x07E0);  // Flash
    delay(100);
    drawButton(btn_start);
    delay(200);
  }

  if (isTouched(btn_stop)) {
    Serial.println("BTN_STOP");
    tft->fillRect(btn_stop.x, btn_stop.y, btn_stop.w, btn_stop.h, 0xF800);  // Flash
    delay(100);
    drawButton(btn_stop);
    delay(200);
  }
  
  delay(10);
}
