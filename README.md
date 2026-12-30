# Smart AI Recorder

A portable ESP32-S3 recorder prototype with two buttons, three status LEDs and an I2S microphone. The goal is to review recordings over Wi-Fi and transcribe them on a computer.

## Arduino setup

1. In Arduino IDE settings, add this URL under **Additional Boards Manager URLs**.

   ```text
   https://espressif.github.io/arduino-esp32/package_esp32_index.json
   ```

2. In Boards Manager, install **esp32 by Espressif Systems 3.3.12**.
3. Choose the matching ESP32-S3 board and USB port. Compare the GPIO assignments in the sketch with the wiring before uploading.

## V1.1 · Control prototype

Open [SmartAIRecorder.ino](firmware/SmartAIRecorder/SmartAIRecorder.ino) in Arduino IDE and set Serial Monitor to 115200 baud. This snapshot uses Wokwi-GUEST on channel 6 with an empty password. It tests HTTP connectivity after connecting. Keep real credentials out of Git.

| Control | Action |
| --- | --- |
| GPIO 5 | Tap to start or stop simulated recording. Hold for at least 5 seconds and release to sleep from ready or wake. |
| GPIO 15 | While approval is pending, tap to approve or hold for at least 2 seconds and release to cancel. |

Red (GPIO 4) indicates recording. Green (GPIO 6) is steady when ready and blinks while waiting for approval. Blue (GPIO 7) is steady when connected to Wi-Fi and blinks otherwise.

Recording, sleep and upload are simulated. No audio is captured or sent.

## V2 · Microphone test (uncompiled, hardware test pending)

Open [SmartRecorderV2.ino](firmware/SmartRecorderV2/SmartRecorderV2.ino) with Arduino ESP32 3.3.12. With power disconnected, check SPH0645 wiring. Use 3.3 V, common GND, SEL to GND, BCLK to GPIO 12, LRCLK to GPIO 11 and DOUT to GPIO 10. These are proposed pins. Edit the constants if needed.

1. Upload and open Serial Monitor at 115200. Send `?` for the current Wi-Fi password, address and recording limit. PSRAM allows up to 30 seconds, internal RAM up to 3.
2. Tap GPIO 5 to record, speak, then tap again to stop. A blinking green LED means pending approval. Tap GPIO 15 to approve or hold it for two seconds to discard.
3. Join SmartRecorder from your Mac. Blue indicates a connected client. Open the printed HTTP address and refresh to play or download. Anyone connected can access the approved clip. Save it before starting another or resetting.
4. Compare quiet and spoken samples. A silent file can indicate a wiring or channel mismatch. Sleep is simulated and pauses web service. No cloud upload or SD storage.
