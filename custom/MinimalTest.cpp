// Minimal test - no libraries
#define PIN_LCD_BL 2
#define PIN_POWER_ON 46
#define BUZZER_PIN 42
#define LED_BUILTIN 21  // Freenove onboard LED

void setup() {
  // Use both USB Serial and UART Serial
  Serial.begin(115200);
  Serial.setDebugOutput(true);
  
  delay(2000);  // Longer delay for USB to stabilize
  
  Serial.println("\n\n=============================");
  Serial.println("Freenove ESP32-S3 Minimal Test");
  Serial.println("=============================");
  
  pinMode(LED_BUILTIN, OUTPUT);
  
  pinMode(PIN_POWER_ON, OUTPUT);
  digitalWrite(PIN_POWER_ON, HIGH);
  Serial.println("Power ON");
  
  pinMode(PIN_LCD_BL, OUTPUT);
  digitalWrite(PIN_LCD_BL, HIGH);
  Serial.println("Backlight ON - Screen should light up");
  
  pinMode(BUZZER_PIN, OUTPUT);
  digitalWrite(BUZZER_PIN, LOW);
  Serial.println("Buzzer OFF");
  
  Serial.println("\nTest complete! If you see this, the board works.");
  Serial.println("LED will blink...");
}

void loop() {
  static int count = 0;
  Serial.print("Loop: ");
  Serial.println(count++);
  
  // Blink LED so you know code is running
  digitalWrite(LED_BUILTIN, HIGH);
  delay(500);
  digitalWrite(LED_BUILTIN, LOW);
  delay(500);
}
