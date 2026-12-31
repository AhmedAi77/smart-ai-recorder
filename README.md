# Smart AI Recorder

A small personal project inspired by portable AI note-taking devices. I'm building a compact recorder that captures voice notes and turns them into useful, organized information using local AI.

> Work in progress — the first recording prototype is working.

## The idea

Record meetings, lectures or personal thoughts with a pocket-sized device. Connect to its Wi-Fi from a phone to review, play or download recordings. Eventually, send recordings to a local AI server for transcription and note organization without relying on paid AI APIs.

## How it works

```mermaid
flowchart TD
    A[I2S Microphone] --> B[ESP32-S3 Super Mini]
    B --> C[Phone Web Dashboard]
    B -.-> D[MicroSD Storage]
    C -.-> E[FastAPI · Local Server]
    D -.-> E
    E -.-> F[Whisper · Transcription]
    F -.-> G[Qwen · Note Organization]
    G -.-> H[Organized Notes]
```

Solid lines represent the working prototype; dashed lines represent planned features and data flows.

## Technology

| Layer | Technology |
| --- | --- |
| Hardware | ESP32-S3 Super Mini, I2S microphone |
| Interface | Local Wi-Fi, web dashboard |
| Storage (planned) | MicroSD module |
| Backend (planned) | FastAPI |
| Local AI (planned) | Whisper and Qwen |
| Portable design (planned) | LiPo battery, 3D-printed MagSafe-compatible enclosure |

## Project progress

- [x] Audio recording and physical controls
- [x] Local Wi-Fi and phone dashboard
- [x] Audio playback and WAV download
- [ ] Persistent recording storage
- [ ] Battery-powered operation
- [ ] Local AI transcription and note organization
- [ ] Secure remote access
- [ ] Compact 3D-printed enclosure

The current prototype stores one temporary recording in RAM. The next step is making it portable and adding persistent storage.

[Explore the current V3 firmware](firmware/SmartRecorderV3/SmartRecorderV3.ino)

I'm building this project to explore how embedded systems, backend development and local AI can work together in a practical everyday device.
