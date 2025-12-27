// User_Setup.h for Freenove ESP32-S3 Development Kit
// 2.8" 170x320 ST7789 Display - CFG2 Configuration

#define USER_SETUP_INFO "Freenove_ESP32S3_CFG2"

// Driver
#define ST7789_DRIVER

// Display size
#define TFT_WIDTH  170
#define TFT_HEIGHT 320

// Color order
#define TFT_RGB_ORDER TFT_RGB

// Inversion
#define TFT_INVERSION_ON

// ESP32-S3 Pin Configuration (CFG2 - VERIFIED FROM BOARD PHOTOS)
#define TFT_MOSI 20  // SPI MOSI
#define TFT_SCLK 21  // SPI SCLK
#define TFT_CS   47  // Chip select
#define TFT_DC   13  // Data/Command
#define TFT_RST  14  // Reset
#define TFT_BL   2   // Backlight (PWM capable)

// Use HSPI port on ESP32-S3
#define USE_HSPI_PORT

// SPI Frequency
#define SPI_FREQUENCY  80000000

// Font loading
#define LOAD_GLCD
#define LOAD_FONT2
#define LOAD_FONT4
#define LOAD_FONT6
#define LOAD_FONT7
#define LOAD_FONT8

// Support transactions for compatibility
#define SUPPORT_TRANSACTIONS
