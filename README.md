# Smart AI Recorder

A portable ESP32-S3 recorder prototype with two buttons, three status LEDs and an I2S microphone. The goal is to review recordings over Wi-Fi and transcribe them on a computer.

## Arduino setup

1. In Arduino IDE settings, add this URL under **Additional Boards Manager URLs**.

   ```text
   https://espressif.github.io/arduino-esp32/package_esp32_index.json
   ```

2. In Boards Manager, install **esp32 by Espressif Systems 3.3.12**.
3. Choose the matching ESP32-S3 board and USB port. Compare the GPIO assignments in the sketch with the wiring before uploading.

## V2.1 · First successful voice playback

On 30 December 2026, Ahmed recorded speech, approved the clip and heard his voice on an iPhone over local Wi-Fi. The device reported a three-second limit. This test used a local fixed password. The optional password header in the repository still needs a build test.

Open [SmartRecorderV2.ino](firmware/SmartRecorderV2/SmartRecorderV2.ino). Choose ESP32S3 Dev Module and enable USB CDC On Boot. Use Serial Monitor at 115200 baud.

| Part | Wiring |
|---|---|
| SPH0645 power | 3V to 3.3 V, GND and SEL to ground |
| Microphone signals | BCLK 9, LRCLK 10, DOUT 11, left channel 0 |
| Buttons to ground | Record 5, approve 8 |
| LEDs | Red 4, green 6, blue 7 |

1. Tap record to start. Tap again to stop or wait for the limit. Red indicates recording.
2. When green blinks, tap approve to share locally or hold it for at least two seconds to discard.
3. Send `?` in Serial Monitor for connection details. Join SmartRecorder and open the printed HTTP address. Blue means a client is connected. Refresh after approval to play or download the WAV.
4. Save the clip before recording again or restarting. Only one clip lives in RAM. Anyone on the device network can access the approved clip.

For a fixed password, create an untracked `arduino_secrets.h` beside the sketch and define `RECORDER_AP_PASSWORD` as a quoted string of 8–63 ASCII characters. Otherwise the sketch generates a fresh password at boot.

Mono 16 kHz, 16-bit WAV uses 32,000 bytes per second plus a 44-byte header. The sketch tries up to 30 seconds in PSRAM, then up to 3 seconds in internal RAM. Longer sessions will need a larger buffer or streaming storage.

## V1.1 · Control prototype

Open [SmartAIRecorder.ino](firmware/SmartAIRecorder/SmartAIRecorder.ino) in Arduino IDE and set Serial Monitor to 115200 baud. This snapshot uses Wokwi-GUEST on channel 6 with an empty password. It tests HTTP connectivity after connecting. Keep real credentials out of Git.

| Control | Action |
| --- | --- |
| GPIO 5 | Tap to start or stop simulated recording. Hold for at least 5 seconds and release to sleep from ready or wake. |
| GPIO 15 | While approval is pending, tap to approve or hold for at least 2 seconds and release to cancel. |

Red (GPIO 4) indicates recording. Green (GPIO 6) is steady when ready and blinks while waiting for approval. Blue (GPIO 7) is steady when connected to Wi-Fi and blinks otherwise.

Recording, sleep and upload are simulated. No audio is captured or sent.

