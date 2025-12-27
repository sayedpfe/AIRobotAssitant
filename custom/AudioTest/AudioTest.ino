// Simple Audio Test for Freenove ESP32-S3
// This will help identify if audio hardware is working

#include <Arduino.h>
#include <driver/i2s.h>

// I2S pins for Freenove ESP32-S3 Development Kit
// Official configuration from Freenove documentation:
// https://docs.freenove.com/projects/fnk0086/en/latest/

#define I2S_BCLK  42  // Bit clock (BCK)
#define I2S_LRCK  14  // Left/Right clock (LRC)
#define I2S_DOUT  41  // Data out (DIN)

// ===== CONFIGURATION 3 (Less common, but possible) =====
// Uncomment below and comment out Config 1 to try this
// #define I2S_BCLK  36
// #define I2S_LRCK  37
// #define I2S_DOUT  35

void setupI2S() {
  i2s_config_t i2s_config = {
    .mode = (i2s_mode_t)(I2S_MODE_MASTER | I2S_MODE_TX),
    .sample_rate = 44100,
    .bits_per_sample = I2S_BITS_PER_SAMPLE_16BIT,
    .channel_format = I2S_CHANNEL_FMT_RIGHT_LEFT,
    .communication_format = I2S_COMM_FORMAT_STAND_I2S,
    .intr_alloc_flags = ESP_INTR_FLAG_LEVEL1,
    .dma_buf_count = 8,
    .dma_buf_len = 64,
    .use_apll = false,
    .tx_desc_auto_clear = true,
    .fixed_mclk = 0
  };
  
  i2s_pin_config_t pin_config = {
    .bck_io_num = I2S_BCLK,
    .ws_io_num = I2S_LRCK,
    .data_out_num = I2S_DOUT,
    .data_in_num = I2S_PIN_NO_CHANGE
  };
  
  i2s_driver_install(I2S_NUM_0, &i2s_config, 0, NULL);
  i2s_set_pin(I2S_NUM_0, &pin_config);
  i2s_set_clk(I2S_NUM_0, 44100, I2S_BITS_PER_SAMPLE_16BIT, I2S_CHANNEL_STEREO);
}

// Generate a simple test tone (440Hz - A note)
void playTestTone(int duration_ms) {
  const int sampleRate = 44100;
  const int frequency = 440; // A note
  const int samples = (sampleRate * duration_ms) / 1000;
  
  int16_t sample_data[2]; // Left and right channel
  
  for (int i = 0; i < samples; i++) {
    // Generate sine wave
    float t = (float)i / (float)sampleRate;
    int16_t value = (int16_t)(sin(2.0 * PI * frequency * t) * 16000);
    
    sample_data[0] = value; // Left
    sample_data[1] = value; // Right
    
    size_t bytes_written;
    i2s_write(I2S_NUM_0, sample_data, sizeof(sample_data), &bytes_written, portMAX_DELAY);
  }
}

void setup() {
  Serial.begin(115200);
  delay(1000);
  
  Serial.println("ESP32-S3 Audio Test");
  Serial.println("===================");
  Serial.println("Attempting to initialize I2S audio...");
  
  setupI2S();
  
  Serial.println("I2S initialized!");
  Serial.println("Playing test tone (440Hz for 1 second)...");
  
  delay(500);
  playTestTone(1000);
  
  Serial.println("Test tone complete!");
  Serial.println("\nIf you heard a beep, audio is working!");
  Serial.println("If no sound: Check I2S pin numbers and connections");
}

void loop() {
  // Play tone every 5 seconds
  delay(5000);
  Serial.println("Playing test tone...");
  playTestTone(500);
}
