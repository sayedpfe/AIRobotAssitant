// ===================================================================
// TFT_eSPI Setup for Freenove ESP32-S3 Development Board
// Based on actual board pinout
// ===================================================================

#define USER_SETUP_INFO "Freenove_ESP32_S3"

// Display driver - ST7789 170x320
#define ST7789_DRIVER

// Display size
#define TFT_WIDTH  170
#define TFT_HEIGHT 320

// ESP32-S3 pins (from board schematic)
#define TFT_MOSI 20  // GPIO20 = TFT-MOSI
#define TFT_SCLK 21  // GPIO21 = TFT-SCK
#define TFT_CS   47  // GPIO47 = TFT-CS
#define TFT_DC   13  // GPIO13 = TFT-DC
#define TFT_RST  14  // GPIO14 = IIS-BCK (also RST)
#define TFT_BL    2  // Backlight

// Use HSPI
#define USE_HSPI_PORT

// Load fonts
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
#define SPI_READ_FREQUENCY  16000000
