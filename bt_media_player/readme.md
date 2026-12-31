# Bluetooth Media Player

- **Install Dependencies:** Ensure you've installed the [ESP32-A2DP](https://github.com/pschatzmann/ESP32-A2DP) library in your Arduino IDE or platform of choice.
- **Wiring:** Connect your external DAC to the appropriate ESP32 pins for I2S (as defined in pin_config). Refer to the DAC's datasheet for pin configuration.
- **Upload the Code:** Flash this code onto your ESP32. Once done, the ESP32 will appear as a Bluetooth audio device.
- **Pair & Play:** Connect your phone or Bluetooth-enabled device to the ESP32 and stream audio. The audio will be output through the DAC in high quality.

## Audio output

The ESP32's internal DAC can handle basic audio playback, but its quality is not ideal for high-fidelity music. It has a resolution of 8 bits, which can result in noticeable noise and limited dynamic range. For casual or low-quality audio applications, it might suffice, but for better sound quality, you might want to use an external DAC via the ESP32's I2S interface. External DACs can significantly improve audio clarity and reduce noise.

For Hi-Fi audio standards, pairing the ESP32 with a high-quality external DAC is a great choice. Some popular options include:

- PCM5102: This DAC is widely used for Hi-Fi audio projects. It supports up to 32-bit audio and has excellent noise reduction and dynamic range.
- ES9038Q2M: Known for its audiophile-grade performance, this DAC offers exceptional sound quality and supports high-resolution audio formats.
- WM8741: Another high-performance DAC, ideal for Hi-Fi audio applications, with advanced filtering and low distortion.

These DACs can be connected to the ESP32 via the I2S interface, which is designed for high-quality audio transmission. You can find more details about setting up Hi-Fi audio with the ESP32 here or explore a guide on building a better DAC here.
Would you like help with wiring or programming the ESP32 for Hi-Fi audio?
