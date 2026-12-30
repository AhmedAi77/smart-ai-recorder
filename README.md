# Smart AI Recorder

A portable ESP32-S3 recorder prototype with two buttons, three status LEDs and an I2S microphone. The goal is to review recordings over Wi-Fi and transcribe them on a computer.

## Arduino setup

1. In Arduino IDE settings, add this URL under **Additional Boards Manager URLs**.

   ```text
   https://espressif.github.io/arduino-esp32/package_esp32_index.json
   ```

2. In Boards Manager, install **esp32 by Espressif Systems 3.3.12**.
3. Choose the matching ESP32-S3 board and USB port. Compare the GPIO assignments in the sketch with the wiring before uploading.

## Firmware progress

| Version | Scope | Status |
| --- | --- | --- |
| V1.2 | Buttons and LED indicators | Hardware checks reported working. Original sketch pending. |
| V2 | I2S microphone capture | Planned. Compare silence with spoken audio and verify playback. |

Record the change and hardware test result here with each firmware update. Keep Wi-Fi credentials in a local `secrets.h` and personal audio outside Git.
