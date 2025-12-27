// Freenove ESP32-S3 with LVGL (like the original firmware)
// Install these libraries from Arduino Library Manager:
// 1. "lvgl" by kisvegabor
// 2. "TFT_eSPI" library

#include <lvgl.h>
#include <TFT_eSPI.h>
#include <Wire.h>
#include <FT6336U.h>

// ===== POWER & BACKLIGHT =====
#define PIN_LCD_BL 2
#define PIN_POWER_ON 46
#define BUZZER_PIN 42

// ===== TOUCH =====
#define TOUCH_SDA 38
#define TOUCH_SCL 39
#define TOUCH_RST -1
#define TOUCH_INT 40

FT6336U *ctp = nullptr;

// Display
TFT_eSPI tft = TFT_eSPI();

// LVGL display buffer
static const uint16_t screenWidth  = 170;
static const uint16_t screenHeight = 320;
static lv_disp_draw_buf_t draw_buf;
static lv_color_t buf[screenWidth * 10];

// Buttons
lv_obj_t *btn_start;
lv_obj_t *btn_stop;
lv_obj_t *label_title;

// Display flushing
void my_disp_flush(lv_disp_drv_t *disp, const lv_area_t *area, lv_color_t *color_p) {
  uint32_t w = (area->x2 - area->x1 + 1);
  uint32_t h = (area->y2 - area->y1 + 1);

  tft.startWrite();
  tft.setAddrWindow(area->x1, area->y1, w, h);
  tft.pushColors((uint16_t *)&color_p->full, w * h, true);
  tft.endWrite();

  lv_disp_flush_ready(disp);
}

// Touchscreen reading
void my_touchpad_read(lv_indev_drv_t *indev_driver, lv_indev_data_t *data) {
  if (ctp->read_touch_number() > 0) {
    data->state = LV_INDEV_STATE_PR;
    data->point.x = ctp->read_touch1_x();
    data->point.y = ctp->read_touch1_y();
  } else {
    data->state = LV_INDEV_STATE_REL;
  }
}

// Button callbacks
void btn_start_clicked(lv_event_t *e) {
  Serial.println("BTN_START");
}

void btn_stop_clicked(lv_event_t *e) {
  Serial.println("BTN_STOP");
}

void setup() {
  Serial.begin(115200);
  Serial.setDebugOutput(true);
  delay(2000);
  
  Serial.println("\n=== Freenove ESP32-S3 LVGL ===");

  // Power on
  pinMode(PIN_POWER_ON, OUTPUT);
  digitalWrite(PIN_POWER_ON, HIGH);
  pinMode(PIN_LCD_BL, OUTPUT);
  digitalWrite(PIN_LCD_BL, HIGH);
  pinMode(BUZZER_PIN, OUTPUT);
  digitalWrite(BUZZER_PIN, LOW);
  
  Serial.println("Power initialized");

  // Initialize TFT
  tft.begin();
  tft.setRotation(1);
  tft.fillScreen(TFT_BLACK);
  Serial.println("TFT initialized");

  // Initialize LVGL
  lv_init();
  lv_disp_draw_buf_init(&draw_buf, buf, NULL, screenWidth * 10);

  // Initialize display driver
  static lv_disp_drv_t disp_drv;
  lv_disp_drv_init(&disp_drv);
  disp_drv.hor_res = screenWidth;
  disp_drv.ver_res = screenHeight;
  disp_drv.flush_cb = my_disp_flush;
  disp_drv.draw_buf = &draw_buf;
  lv_disp_drv_register(&disp_drv);

  // Initialize touch
  ctp = new FT6336U(TOUCH_SDA, TOUCH_SCL, TOUCH_RST, TOUCH_INT);
  Wire.begin(TOUCH_SDA, TOUCH_SCL);
  ctp->begin();
  
  static lv_indev_drv_t indev_drv;
  lv_indev_drv_init(&indev_drv);
  indev_drv.type = LV_INDEV_TYPE_POINTER;
  indev_drv.read_cb = my_touchpad_read;
  lv_indev_drv_register(&indev_drv);
  
  Serial.println("Touch initialized");

  // Create UI
  label_title = lv_label_create(lv_scr_act());
  lv_label_set_text(label_title, "Jetson Control");
  lv_obj_set_style_text_font(label_title, &lv_font_montserrat_20, 0);
  lv_obj_set_style_text_color(label_title, lv_color_hex(0x00FFFF), 0);
  lv_obj_align(label_title, LV_ALIGN_TOP_MID, 0, 10);

  // START button
  btn_start = lv_btn_create(lv_scr_act());
  lv_obj_set_size(btn_start, 140, 50);
  lv_obj_align(btn_start, LV_ALIGN_CENTER, 0, -40);
  lv_obj_set_style_bg_color(btn_start, lv_color_hex(0x00FF00), 0);
  lv_obj_add_event_cb(btn_start, btn_start_clicked, LV_EVENT_CLICKED, NULL);
  
  lv_obj_t *label_start = lv_label_create(btn_start);
  lv_label_set_text(label_start, "START");
  lv_obj_center(label_start);

  // STOP button
  btn_stop = lv_btn_create(lv_scr_act());
  lv_obj_set_size(btn_stop, 140, 50);
  lv_obj_align(btn_stop, LV_ALIGN_CENTER, 0, 40);
  lv_obj_set_style_bg_color(btn_stop, lv_color_hex(0xFF0000), 0);
  lv_obj_add_event_cb(btn_stop, btn_stop_clicked, LV_EVENT_CLICKED, NULL);
  
  lv_obj_t *label_stop = lv_label_create(btn_stop);
  lv_label_set_text(label_stop, "STOP");
  lv_obj_center(label_stop);

  Serial.println("Setup complete!");
}

void loop() {
  lv_timer_handler();
  delay(5);
}
