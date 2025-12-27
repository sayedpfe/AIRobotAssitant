// Simple Freenove ESP32-S3 Display Test
// This board is designed for LVGL, try using LVGL library instead

#define PIN_LCD_BL 2
#define PIN_POWER_ON 46

void setup() {
  Serial.begin(115200);
  delay(1000);
  Serial.println("\n\n=== Freenove ESP32-S3 Test ===");
  
  // Power on
  pinMode(PIN_POWER_ON, OUTPUT);
  digitalWrite(PIN_POWER_ON, HIGH);
  Serial.println("Power ON");
  delay(200);
  
  // Backlight test - should make screen light up
  pinMode(PIN_LCD_BL, OUTPUT);
  Serial.println("Testing backlight...");
  
  // Blink backlight
  for(int i = 0; i < 5; i++) {
    digitalWrite(PIN_LCD_BL, HIGH);
    Serial.println("Backlight HIGH");
    delay(500);
    digitalWrite(PIN_LCD_BL, LOW);
    Serial.println("Backlight LOW");
    delay(500);
  }
  
  digitalWrite(PIN_LCD_BL, HIGH);
  Serial.println("Backlight ON permanently");
  Serial.println("\nIf you see the backlight blinking, the hardware works!");
  Serial.println("This board needs LVGL library for proper display control.");
  Serial.println("Install: LovyanGFX or LVGL for ESP32-S3");
}

void loop() {
  delay(1000);
}
