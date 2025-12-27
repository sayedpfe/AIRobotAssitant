// Freenove ESP32-S3 - Direct SPI approach (no TFT_eSPI library)
// Install only: LVGL, FT6336U

#include <SPI.h>
#include <lvgl.h>
#include <Wire.h>
#include <FT6336U.h>

// Power & Backlight
#define PIN_LCD_BL 2
#define PIN_POWER_ON 46

// Display pins
#define TFT_CS   47
#define TFT_DC   13
#define TFT_RST  14
#define TFT_SCLK 21
#define TFT_MOSI 20

// Touch
#define TOUCH_SDA 38
#define TOUCH_SCL 39
#define TOUCH_INT 40

// Display settings
#define SCREEN_WIDTH 170
#define SCREEN_HEIGHT 320

SPIClass spi = SPIClass(FSPI);
FT6336U *ctp = nullptr;

static lv_disp_draw_buf_t draw_buf;
static lv_color_t buf[SCREEN_WIDTH * 10];

void lcd_cmd(uint8_t cmd) {
  digitalWrite(TFT_DC, LOW);
  digitalWrite(TFT_CS, LOW);
  spi.transfer(cmd);
  digitalWrite(TFT_CS, HIGH);
}

void lcd_data(uint8_t data) {
  digitalWrite(TFT_DC, HIGH);
  digitalWrite(TFT_CS, LOW);
  spi.transfer(data);
  digitalWrite(TFT_CS, HIGH);
}

void lcd_init() {
  // Hardware reset
  digitalWrite(TFT_RST, LOW);
  delay(100);
  digitalWrite(TFT_RST, HIGH);
  delay(200);

  // ST7789 initialization sequence
  lcd_cmd(0x11); // Sleep out
  delay(120);

  lcd_cmd(0x36); // Memory Data Access Control
  lcd_data(0x00); // RGB order, normal scan

  lcd_cmd(0x3A); // Interface Pixel Format
  lcd_data(0x55); // 16-bit color

  lcd_cmd(0xB2); // Porch Setting
  lcd_data(0x0C);
  lcd_data(0x0C);
  lcd_data(0x00);
  lcd_data(0x33);
  lcd_data(0x33);

  lcd_cmd(0xB7); // Gate Control
  lcd_data(0x35);

  lcd_cmd(0xBB); // VCOM Setting
  lcd_data(0x19);

  lcd_cmd(0xC0); // LCM Control
  lcd_data(0x2C);

  lcd_cmd(0xC2); // VDV and VRH Command Enable
  lcd_data(0x01);

  lcd_cmd(0xC3); // VRH Set
  lcd_data(0x12);

  lcd_cmd(0xC4); // VDV Set
  lcd_data(0x20);

  lcd_cmd(0xC6); // Frame Rate Control
  lcd_data(0x0F); // 60Hz

  lcd_cmd(0xD0); // Power Control 1
  lcd_data(0xA4);
  lcd_data(0xA1);

  lcd_cmd(0xE0); // Positive Voltage Gamma Control
  lcd_data(0xD0);
  lcd_data(0x04);
  lcd_data(0x0D);
  lcd_data(0x11);
  lcd_data(0x13);
  lcd_data(0x2B);
  lcd_data(0x3F);
  lcd_data(0x54);
  lcd_data(0x4C);
  lcd_data(0x18);
  lcd_data(0x0D);
  lcd_data(0x0B);
  lcd_data(0x1F);
  lcd_data(0x23);

  lcd_cmd(0xE1); // Negative Voltage Gamma Control
  lcd_data(0xD0);
  lcd_data(0x04);
  lcd_data(0x0C);
  lcd_data(0x11);
  lcd_data(0x13);
  lcd_data(0x2C);
  lcd_data(0x3F);
  lcd_data(0x44);
  lcd_data(0x51);
  lcd_data(0x2F);
  lcd_data(0x1F);
  lcd_data(0x1F);
  lcd_data(0x20);
  lcd_data(0x23);

  lcd_cmd(0x21); // Display Inversion On

  lcd_cmd(0x29); // Display ON
  delay(100);
}

void lcd_set_window(uint16_t x0, uint16_t y0, uint16_t x1, uint16_t y1) {
  lcd_cmd(0x2A); // Column Address Set
  lcd_data(x0 >> 8);
  lcd_data(x0 & 0xFF);
  lcd_data(x1 >> 8);
  lcd_data(x1 & 0xFF);

  lcd_cmd(0x2B); // Row Address Set
  lcd_data(y0 >> 8);
  lcd_data(y0 & 0xFF);
  lcd_data(y1 >> 8);
  lcd_data(y1 & 0xFF);

  lcd_cmd(0x2C); // Memory Write
}

void lcd_fill_color(uint16_t color, uint32_t count) {
  digitalWrite(TFT_DC, HIGH);
  digitalWrite(TFT_CS, LOW);
  
  uint8_t hi = color >> 8;
  uint8_t lo = color & 0xFF;
  
  for (uint32_t i = 0; i < count; i++) {
    spi.transfer(hi);
    spi.transfer(lo);
  }
  
  digitalWrite(TFT_CS, HIGH);
}

void my_disp_flush(lv_disp_drv_t *disp, const lv_area_t *area, lv_color_t *color_p) {
  uint32_t w = (area->x2 - area->x1 + 1);
  uint32_t h = (area->y2 - area->y1 + 1);
  
  lcd_set_window(area->x1, area->y1, area->x2, area->y2);
  
  digitalWrite(TFT_DC, HIGH);
  digitalWrite(TFT_CS, LOW);
  
  for (uint32_t i = 0; i < w * h; i++) {
    uint16_t color = color_p[i].full;
    spi.transfer(color >> 8);
    spi.transfer(color & 0xFF);
  }
  
  digitalWrite(TFT_CS, HIGH);
  lv_disp_flush_ready(disp);
}

void my_touchpad_read(lv_indev_drv_t *indev_driver, lv_indev_data_t *data) {
  if (ctp->read_touch_number() > 0) {
    data->state = LV_INDEV_STATE_PR;
    data->point.x = ctp->read_touch1_x();
    data->point.y = ctp->read_touch1_y();
  } else {
    data->state = LV_INDEV_STATE_REL;
  }
}

void setup() {
  Serial.begin(115200);
  delay(1000);
  Serial.println("=== Freenove ESP32-S3 Direct SPI ===");

  // Power
  pinMode(PIN_POWER_ON, OUTPUT);
  digitalWrite(PIN_POWER_ON, HIGH);
  pinMode(PIN_LCD_BL, OUTPUT);
  digitalWrite(PIN_LCD_BL, HIGH);

  // SPI pins - set as outputs FIRST
  pinMode(TFT_CS, OUTPUT);
  pinMode(TFT_DC, OUTPUT);
  pinMode(TFT_RST, OUTPUT);
  pinMode(TFT_SCLK, OUTPUT);
  pinMode(TFT_MOSI, OUTPUT);
  
  digitalWrite(TFT_CS, HIGH);
  digitalWrite(TFT_DC, HIGH);
  digitalWrite(TFT_RST, HIGH);

  // Initialize SPI on FSPI bus - don't pass CS pin!
  spi.begin(TFT_SCLK, -1, TFT_MOSI, -1);
  spi.setFrequency(20000000);  // Start slower
  spi.setDataMode(SPI_MODE0);
  spi.setBitOrder(MSBFIRST);
  Serial.println("SPI initialized");

  // Initialize display
  lcd_init();
  Serial.println("Display initialized");

  // Test colors
  Serial.println("Testing RED");
  lcd_set_window(0, 0, SCREEN_WIDTH-1, SCREEN_HEIGHT-1);
  lcd_fill_color(0xF800, SCREEN_WIDTH * SCREEN_HEIGHT);
  delay(1000);

  Serial.println("Testing GREEN");
  lcd_set_window(0, 0, SCREEN_WIDTH-1, SCREEN_HEIGHT-1);
  lcd_fill_color(0x07E0, SCREEN_WIDTH * SCREEN_HEIGHT);
  delay(1000);

  Serial.println("Testing BLUE");
  lcd_set_window(0, 0, SCREEN_WIDTH-1, SCREEN_HEIGHT-1);
  lcd_fill_color(0x001F, SCREEN_WIDTH * SCREEN_HEIGHT);
  delay(1000);

  lcd_set_window(0, 0, SCREEN_WIDTH-1, SCREEN_HEIGHT-1);
  lcd_fill_color(0x0000, SCREEN_WIDTH * SCREEN_HEIGHT);
  Serial.println("Color test complete");

  // Initialize touch
  ctp = new FT6336U(TOUCH_SDA, TOUCH_SCL, -1, TOUCH_INT);
  Wire.begin(TOUCH_SDA, TOUCH_SCL);
  ctp->begin();
  Serial.println("Touch initialized");

  // Initialize LVGL
  lv_init();
  lv_disp_draw_buf_init(&draw_buf, buf, NULL, SCREEN_WIDTH * 10);

  static lv_disp_drv_t disp_drv;
  lv_disp_drv_init(&disp_drv);
  disp_drv.hor_res = SCREEN_WIDTH;
  disp_drv.ver_res = SCREEN_HEIGHT;
  disp_drv.flush_cb = my_disp_flush;
  disp_drv.draw_buf = &draw_buf;
  lv_disp_drv_register(&disp_drv);

  static lv_indev_drv_t indev_drv;
  lv_indev_drv_init(&indev_drv);
  indev_drv.type = LV_INDEV_TYPE_POINTER;
  indev_drv.read_cb = my_touchpad_read;
  lv_indev_drv_register(&indev_drv);

  Serial.println("LVGL initialized");

  // Create UI
  lv_obj_t *label = lv_label_create(lv_scr_act());
  lv_label_set_text(label, "Jetson Control");
  lv_obj_set_style_text_color(label, lv_color_hex(0x00FFFF), 0);
  lv_obj_align(label, LV_ALIGN_TOP_MID, 0, 10);

  lv_obj_t *btn_start = lv_btn_create(lv_scr_act());
  lv_obj_set_size(btn_start, 140, 50);
  lv_obj_align(btn_start, LV_ALIGN_CENTER, 0, -40);
  lv_obj_set_style_bg_color(btn_start, lv_color_hex(0x00FF00), 0);
  
  lv_obj_t *label_start = lv_label_create(btn_start);
  lv_label_set_text(label_start, "START");
  lv_obj_center(label_start);

  lv_obj_t *btn_stop = lv_btn_create(lv_scr_act());
  lv_obj_set_size(btn_stop, 140, 50);
  lv_obj_align(btn_stop, LV_ALIGN_CENTER, 0, 40);
  lv_obj_set_style_bg_color(btn_stop, lv_color_hex(0xFF0000), 0);
  
  lv_obj_t *label_stop = lv_label_create(btn_stop);
  lv_label_set_text(label_stop, "STOP");
  lv_obj_center(label_stop);

  Serial.println("Ready!");
}

void loop() {
  lv_timer_handler();
  delay(5);
}
