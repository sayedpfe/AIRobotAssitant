// Simple Touch Bridge for Freenove ESP32-S3
// Runs alongside original firmware - reports touch events via Serial
// This is a minimal sketch that works with basic display libraries

#include <Wire.h>
#include <FT6336U.h>

// Touch pins
#define TOUCH_SDA 38
#define TOUCH_SCL 39
#define TOUCH_INT 40

// Power
#define PIN_POWER_ON 46
#define PIN_LCD_BL 2
#define BUZZER_PIN 42

FT6336U *ctp = nullptr;

// Button areas (x, y, width, height)
struct TouchArea {
  int x, y, w, h;
  const char* name;
};

// Define button positions matching your UI
TouchArea btn_start = {15, 80, 140, 50, "START"};
TouchArea btn_stop = {15, 150, 140, 50, "STOP"};

bool isTouched(TouchArea &area) {
  if (ctp->read_touch_number() == 0) return false;
  
  uint16_t x = ctp->read_touch1_x();
  uint16_t y = ctp->read_touch1_y();
  
  return (x >= area.x && x <= area.x + area.w && 
          y >= area.y && y <= area.y + area.h);
}

void setup() {
  Serial.begin(115200);
  delay(1000);
  Serial.println("Touch Bridge Ready");

  // Power
  pinMode(PIN_POWER_ON, OUTPUT);
  digitalWrite(PIN_POWER_ON, HIGH);
  pinMode(PIN_LCD_BL, OUTPUT);
  digitalWrite(PIN_LCD_BL, HIGH);
  pinMode(BUZZER_PIN, OUTPUT);
  digitalWrite(BUZZER_PIN, LOW);

  // Initialize touch
  ctp = new FT6336U(TOUCH_SDA, TOUCH_SCL, -1, TOUCH_INT);
  Wire.begin(TOUCH_SDA, TOUCH_SCL);
  ctp->begin();
  
  Serial.println("Touch initialized");
  Serial.println("Monitoring touch events...");
}

void loop() {
  // Check for serial commands from Python
  if (Serial.available()) {
    String cmd = Serial.readStringUntil('\n');
    cmd.trim();
    
    if (cmd == "GET:TOUCH") {
      if (ctp->read_touch_number() > 0) {
        Serial.print("TOUCH:");
        Serial.print(ctp->read_touch1_x());
        Serial.print(",");
        Serial.println(ctp->read_touch1_y());
      }
    }
    else if (cmd == "BUZZER:ON") {
      digitalWrite(BUZZER_PIN, HIGH);
    }
    else if (cmd == "BUZZER:OFF") {
      digitalWrite(BUZZER_PIN, LOW);
    }
  }
  
  // Check for button touches
  static bool start_was_pressed = false;
  static bool stop_was_pressed = false;
  
  bool start_pressed = isTouched(btn_start);
  bool stop_pressed = isTouched(btn_stop);
  
  // Detect button press (edge detection)
  if (start_pressed && !start_was_pressed) {
    Serial.println("BUTTON:START");
    digitalWrite(BUZZER_PIN, HIGH);
    delay(100);
    digitalWrite(BUZZER_PIN, LOW);
  }
  
  if (stop_pressed && !stop_was_pressed) {
    Serial.println("BUTTON:STOP");
    digitalWrite(BUZZER_PIN, HIGH);
    delay(50);
    digitalWrite(BUZZER_PIN, LOW);
    delay(50);
    digitalWrite(BUZZER_PIN, HIGH);
    delay(50);
    digitalWrite(BUZZER_PIN, LOW);
  }
  
  start_was_pressed = start_pressed;
  stop_was_pressed = stop_pressed;
  
  delay(50);  // Debounce
}
