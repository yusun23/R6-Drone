# R6 Drone — Wi-Fi Scouting Drone with Live Video

A two-wheeled scouting drone modelled on the recon drone from *Rainbow Six Siege*. It hosts its own Wi-Fi network and a browser-based control panel, so you can **drive it from your phone while watching live video from its onboard camera**, with no app to install.

**Solo project:** I did the custom PCB (Altium Designer), the frame (Fusion 360) and the firmware for the ESP32-CAM.

<p align="center">
  <img src="images/R6Drone.jpg" width="70%" alt="Two R6 drone builds">
</p>

## Features

- **Live video:** the ESP32-CAM streams MJPEG video to the browser.
- **Phone control with no app:** the drone runs its own Wi-Fi access point (`Siege Drone`) and serves the control UI at `http://192.168.4.1:8080`. Connect to its network and open the page in any browser.
- **Virtual joystick:** a touch/mouse joystick on the page sends X/Y commands to the drone in real time.
- **Differential steering:** two high-torque geared motors, one per wheel. Turning comes from spinning one wheel faster than the other, as on the in-game drone.
- **LED lights:** toggled from the UI.

## How it works

```
Phone browser ──Wi-Fi (drone's own AP, 192.168.4.1)──► ESP32-CAM
   │  GET  :8080/          → control page (video + joystick + LED button)
   │  GET  :81/stream      → live MJPEG camera feed
   │  POST :8080/joystick  → {"x": -100..100, "y": -100..100}
   │  GET  :8080/led       → toggle lights
   ▼
ESP32 mixes X/Y into left/right wheel speeds → 15 kHz PWM → H-bridge → 2 geared motors
```

The firmware runs as **FreeRTOS tasks pinned to the ESP32's two cores**. The camera and video stream run on core 0, and motor control and the LEDs run on core 1, so streaming video doesn't stall the driving.

**Motor mixing:** the joystick X/Y values go through a dead zone, then arcade-style mixing (left = Y + X, right = Y − X) turns them into a power level for each wheel. Pushing the stick close to the edge snaps to full-speed straight driving or spinning in place. Each wheel is driven by two 8-bit, 15 kHz PWM channels, one for each direction.

### Firmware ([`firmware/R6DroneWifiPer/`](firmware/R6DroneWifiPer/))

Arduino sketch folder: open `R6DroneWifiPer.ino` in the Arduino IDE with the ESP32 board package and the ArduinoJson library installed.

| File | Purpose |
|---|---|
| `R6DroneWifiPer.ino` | Main program: Wi-Fi access point, web server, and the FreeRTOS motor, LED and camera tasks |
| `Interface.cpp` / `Interface.h` | The control web page (HTML/CSS/JS served from flash) and the HTTP handlers for joystick and LED commands. The joystick sends JSON, which is parsed with ArduinoJson. |
| `app_httpd.cpp` | Camera web server: MJPEG stream, still capture, and camera settings endpoints |
| `board_config.h`, `camera_pins.h` | Selects the AI-Thinker ESP32-CAM board and its camera pin mapping |
| `camera_index.h` | Compressed camera web assets |

The joystick page normalizes the stick position to a circle, scales it to ±100 and posts each move to the drone. Letting go snaps it back to center and sends a stop command.

## Hardware and CAD

| Folder | Contents |
|---|---|
| [`firmware/`](firmware/) | ESP32-CAM Arduino sketch |
| [`hardware/`](hardware/) | Altium project (`R6 Drone.PrjPcb`): schematic, PCB layout, BOM, libraries |
| [`cad/`](cad/) | Fusion 360 frame (`R6 Drone Frame.f3d`) |
| [`images/`](images/) | Build photos |

## Skills demonstrated

ESP32 / ESP-IDF HTTP server · FreeRTOS multi-core tasks · embedded web UI (HTML/JS) · Wi-Fi access point networking · live camera streaming · differential-drive motor control · PCB design (Altium) · mechanical CAD (Fusion 360) and 3D printing

---
*Fan-made project inspired by Rainbow Six Siege. Not affiliated with Ubisoft.*
