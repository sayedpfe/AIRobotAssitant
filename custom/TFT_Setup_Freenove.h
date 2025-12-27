// TFT_eSPI User Setup for Freenove ESP32-S3
// Place this in: Arduino/libraries/TFT_eSPI/User_Setup.h
// Or create User_Setup_Select.h override

#define USER_SETUP_INFO "Freenove_ESP32_S3"

// Driver
#define ST7789_DRIVER
#define TFT_RGB_ORDER TFT_BGR

// Display size
#define TFT_WIDTH  170
#define TFT_HEIGHT 320

// Pin definitions - from your board
#define TFT_MOSI 20
#define TFT_SCLK 21
#define TFT_CS   47
#define TFT_DC   13
#define TFT_RST  14
#define TFT_BL   2

// Backlight control
#define TFT_BACKLIGHT_ON HIGH

// SPI settings for ESP32-S3
#define LOAD_GLCD
#define LOAD_FONT2
#define LOAD_FONT4
#define LOAD_FONT6
#define LOAD_FONT7
#define LOAD_FONT8
#define LOAD_GFXFF

#define SMOOTH_FONT

// SPI frequency
#define SPI_FREQUENCY  40000000
#define SPI_READ_FREQUENCY  20000000
#define SPI_TOUCH_FREQUENCY  2500000
