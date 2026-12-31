#include "BluetoothA2DPSink.h"

// Create an A2DP sink instance
BluetoothA2DPSink a2dp_sink;

// I2S configuration for the external DAC
i2s_config_t i2s_config = {
    .mode = (i2s_mode_t)(I2S_MODE_MASTER | I2S_MODE_TX),
    .sample_rate = 44100,  // Standard CD quality
    .bits_per_sample = I2S_BITS_PER_SAMPLE_16BIT,
    .channel_format = I2S_CHANNEL_FMT_RIGHT_LEFT,
    .communication_format = I2S_COMM_FORMAT_I2S,
    .intr_alloc_flags = ESP_INTR_FLAG_LEVEL1,
    .dma_buf_count = 8,
    .dma_buf_len = 64,
    .use_apll = false
};

// Pin mapping for the I2S interface
i2s_pin_config_t pin_config = {
    .bck_io_num = 26,   // I2S BCK pin
    .ws_io_num = 25,    // I2S LRCK (word select) pin
    .data_out_num = 22, // I2S data output pin
    .data_in_num = I2S_PIN_NO_CHANGE
};

void setup() {
    // Set up I2S with custom configuration
    a2dp_sink.set_i2s_config(i2s_config);
    a2dp_sink.set_pin_config(pin_config);
    
    // Start the Bluetooth A2DP sink with a friendly device name
    a2dp_sink.start("ESP32_HiFi_Receiver");

    // Set initial volume (0-100)
    a2dp_sink.set_volume(50); // 50% volume

}

void loop() {
    // Nothing needed in the loop; audio playback is handled by the library
}