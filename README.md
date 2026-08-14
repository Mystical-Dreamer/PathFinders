# PathFinders

PathFinders is an AI-assisted smart blind stick prototype that uses an ESP32-CAM, Gemini vision, and local text-to-speech to help visually impaired users understand their surroundings after a physical button press.

<p align="center">
  <img src="docs/assets/prototype-expo.jpeg" alt="PathFinders prototype shown with its supporting laptop setup" width="600">
</p>

## Overview

The project combines an AI Thinker ESP32-CAM, a physical capture button, and a local Python service. The camera and laptop communicate over the same local network; the laptop sends each captured image to Gemini 2.5 Flash and plays the returned description locally.

This repository documents a working prototype, not a production-ready assistive device.

## System workflow

```mermaid
flowchart LR
    A[Physical button] --> B[ESP32-CAM]
    B --> C[Flask trigger server]
    C --> D[ESP32-CAM image capture]
    D --> E[Gemini 2.5 Flash]
    E --> F[Local text-to-speech]
```

1. The user presses the button connected to GPIO 13.
2. The ESP32-CAM sends a `GET /trigger` request to the laptop's Flask server.
3. Flask starts the Python processing pipeline in a background thread.
4. Python requests a JPEG from the ESP32-CAM's `/capture` endpoint.
5. Gemini 2.5 Flash returns a concise scene description with object locations and readable text when available.
6. `pyttsx3` speaks that description through the laptop's local audio output.

## Key features

- Physical, button-initiated image-description workflow
- ESP32-CAM image capture over the local network
- Gemini-powered scene descriptions tailored for a blind user
- Local text-to-speech playback
- Built-in ESP32 camera endpoints for capture, streaming, and camera controls

## Hardware

- AI Thinker ESP32-CAM
- Momentary push button connected to GPIO 13
- Laptop or desktop computer with audio output
- Shared Wi-Fi network or laptop hotspot

<p align="center">
  <img src="docs/assets/3d-printed-components.jpeg" alt="3D-printed PathFinders prototype components" width="420">
</p>

## Tech stack

- **Firmware:** Arduino C++ with the ESP32 camera, Wi-Fi, and HTTP client/server libraries
- **Local service:** Python and Flask
- **Image processing:** Pillow and `requests`
- **AI:** Google Gen AI SDK with Gemini 2.5 Flash
- **Speech:** `pyttsx3`

## Project structure

```text
.
├── CameraWebServer/
│   ├── CameraWebServer.ino  # ESP32-CAM setup, Wi-Fi, button, and trigger request
│   ├── app_httpd.cpp        # Camera HTTP endpoints and streaming server
│   ├── board_config.h       # Selected camera-board configuration
│   ├── camera_pins.h        # Pin maps for supported camera boards
│   └── camera_index.h       # Embedded CameraWebServer control page
├── docs/assets/             # README photos and supplemental project media
├── server_trigger.py        # Flask trigger endpoint
└── vision_stick1.py         # Capture → Gemini → speech pipeline
```

## Setup

### Prerequisites

- An ESP32 Arduino development environment with ESP32-CAM support
- Python 3
- A Gemini API key
- ESP32-CAM and laptop connected to the same Wi-Fi network or laptop hotspot

### 1. Configure the ESP32-CAM

Open `CameraWebServer/CameraWebServer.ino` in the Arduino environment. Before uploading, replace the safe placeholders with your local network values:

```cpp
const char *ssid = "YOUR_WIFI_NAME";
const char *password = "YOUR_WIFI_PASSWORD";
const char* SERVER_IP = "LAPTOP_IP";
```

Select the AI Thinker ESP32-CAM configuration, upload the firmware, and open the Serial Monitor. Note the ESP32-CAM's local IP address after it connects.

> Keep local credentials out of commits. The repository intentionally contains placeholders only.

### 2. Configure Python

Create and activate a virtual environment, then install the packages imported by the local service:

```bash
python3 -m venv .venv
source .venv/bin/activate
python3 -m pip install flask requests pillow pyttsx3 google-genai
```

Provide the Gemini key through the environment:

```bash
export GOOGLE_API_KEY="YOUR_GOOGLE_API_KEY"
```

Point the Python pipeline at the ESP32-CAM using its IP address:

```bash
export ESP32_CAM_URL="http://ESP32_IP/capture"
```

`ESP32_CAM_URL` overrides the default camera URL in `vision_stick1.py` without requiring a source change.

### 3. Start the trigger server

On the laptop, start Flask on the same machine whose address was assigned to `SERVER_IP` in the firmware:

```bash
python3 server_trigger.py
```

The service listens on port `5000`. Make sure the laptop firewall permits the ESP32-CAM to reach that port on the local network.

## Usage

1. Power the ESP32-CAM and confirm that it joins the shared network.
2. Start `server_trigger.py` on the laptop.
3. Press the physical button.
4. Wait for the image description to be spoken through the laptop.

For manual testing, run `python3 vision_stick1.py` and press Enter when prompted to execute the same capture → describe → speak pipeline.

## Prototype notes

- The system depends on local-network reachability between the ESP32-CAM and laptop.
- Image analysis requires internet access and a valid Gemini API key.
- Speech is produced by the laptop, not by the ESP32-CAM itself.
- Captured images are written as `esp32_<timestamp>.jpg` in the current working directory; these runtime files are ignored by Git.
- The ESP32 camera server has no application-level authentication, so use it only on a trusted local network.

## Demo media

The repository includes prototype photos under `docs/assets/`. The original high-resolution demo videos are kept locally and excluded from normal Git tracking because they exceed GitHub's regular per-file size limit. Publish them separately or add them through Git LFS if you want to include them in a public showcase.
