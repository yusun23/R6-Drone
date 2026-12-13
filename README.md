# R6 Drone — Wi-Fi Scouting Drone with Live Video

A two-wheeled scouting drone modelled on the recon drone from *Rainbow Six Siege*. It hosts its own Wi-Fi network and a browser-based control panel, so you can **drive it from your phone while watching live video from its onboard camera**, with no app to install.

**Solo project:** I did the custom PCB (Altium Designer), the frame (Fusion 360) and the firmware for the ESP32-CAM.

<p align="center">
  <img src="images/R6Drone.jpg" width="70%" alt="Two R6 drone builds">
</p>

## Features

- **Live video:** the ESP32-CAM streams MJPEG video to the browser.
- **Phone control with no app:** the drone runs its own Wi-Fi access point and serves the control UI at a fixed IP address. Connect to its network and open the page in any browser.
- **Virtual joystick:** a touch/mouse joystick on the page sends X/Y commands to the drone in real time.
- **Differential steering:** two high-torque geared motors, one per wheel. Turning comes from spinning one wheel faster than the other, as on the in-game drone.
- **LED lights:** toggled from the UI.

## How it works

```
Phone browser ──Wi-Fi (drone's own AP)──► ESP32-CAM
   │  GET  /          → control page (video + joystick + LED button)
   │  GET  :81/stream → live MJPEG camera feed
   │  POST /joystick  → {"x": -100..100, "y": -100..100}
   │  GET  /led       → toggle lights
   ▼
ESP32 mixes X/Y into left/right wheel speeds → motor driver → 2 geared motors
```

### Firmware ([`firmware/`](firmware/))

| File | Purpose |
|---|---|
| `Interface.cpp` / `Interface.h` | The control web page (HTML/CSS/JS served from flash) and the HTTP handlers for joystick and LED commands. The joystick sends JSON, which is parsed with ArduinoJson. |
| `app_httpd.cpp` | Camera web server: MJPEG stream, still capture, and camera settings endpoints |
| `board_config.h`, `camera_pins.h` | Selects the AI-Thinker ESP32-CAM board and its camera pin mapping |
| `camera_index.h` | Compressed camera web assets |

The joystick page normalizes the stick position to a circle, scales it to ±100 and posts each move to the drone. Letting go snaps it back to center and sends a stop command.

## Hardware and CAD

| Folder | Contents |
|---|---|
| [`hardware/`](hardware/) | Altium project (`R6 Drone.PrjPcb`): schematic, PCB layout, BOM, libraries |
| [`cad/`](cad/) | Fusion 360 frame (`R6 Drone Frame.f3d`) |
| [`images/`](images/) | Build photos |

## Skills demonstrated

ESP32 / ESP-IDF HTTP server · embedded web UI (HTML/JS) · Wi-Fi access point networking · live camera streaming · differential-drive motor control · PCB design (Altium) · mechanical CAD (Fusion 360) and 3D printing

---
*Fan-made project inspired by Rainbow Six Siege. Not affiliated with Ubisoft.*
