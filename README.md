# ESP32-CAM Face Recognition Door Lock

A facial recognition door lock system built with an ESP32-CAM microcontroller. When the correct face is detected, a servo unlocks the door. An ultrasonic sensor then detects a hand wave to automatically swing the door open — no physical contact required.

Built as the major project for **VCE Unit 3/4 Systems Engineering** (2023), completed a year early through academic acceleration in Year 11.

---

## Demo

> Recognition speed: **avg. 0.96s** in natural light | **avg. 1.54s** with built-in flash  
> Door open time: **avg. 3.1s** vs **avg. 7.1s** for a traditional key lock

---

## How It Works

1. ESP32-CAM continuously scans for a face
2. If a recognised face is detected, the lock servo rotates to the open position and the built-in LED flashes
3. The user waves their hand in front of the ultrasonic sensor
4. A second servo swings the door open 90 degrees
5. After 15 seconds the lock automatically re-engages and the door closes

---

## Components

| Component | Purpose |
|---|---|
| ESP32-CAM (AI Thinker) | Face detection and recognition |
| Arduino Uno | Controls door-opening servo via ultrasonic sensor |
| Servo Motor x2 | Door swing + locking mechanism |
| Ultrasonic Sensor (HC-SR04) | Detects hand wave to trigger door open |
| Push Button | Toggles built-in flash for low-light use |
| 3D Printed Parts (PLA) | Door, walls, gear mounts, ESP32 enclosure |

**Total build cost: ~$50 AUD**

---

## Wiring

### Arduino (Door Opening)
| Component | Arduino Pin |
|---|---|
| Ultrasonic TRIG | Pin 6 |
| Ultrasonic ECHO | Pin 7 |
| Door Servo | Pin 9 |

### ESP32-CAM (Lock)
| Component | ESP32 Pin |
|---|---|
| Lock Servo (PWM) | GPIO 2 |
| Flash Button | GPIO 16 |
| Built-in LED | GPIO 4 |

---

## Code Structure

```
├── open_door/
│   └── open_door.ino        # Arduino: ultrasonic sensor triggers door servo
├── register_face/
│   └── register_face.ino    # ESP32: hosts web server to enroll and save faces to flash
├── open_lock/
│   └── open_lock.ino        # ESP32: runs face recognition and controls lock servo
└── delete_faces/
    └── delete_faces.ino     # ESP32: wipes all enrolled faces from flash memory
```

---

## Setup & Usage

### 1. Register a Face
1. Flash `register_face.ino` to the ESP32-CAM
2. Open `register_face.ino` and replace `YOUR_SSID` and `YOUR_PASSWORD` with your WiFi credentials
3. Open Serial Monitor at 115200 baud — the ESP32's local IP address will be printed
4. Navigate to that IP in a browser
5. Enable **Face Detection** and **Face Recognition**
6. Click **Enroll Face** — face data is saved permanently to flash memory
7. Repeat for additional faces (up to 7 supported)

### 2. Run the Lock
1. Flash `open_lock.ino` to the ESP32-CAM
2. The system will load enrolled faces from flash on boot and begin scanning

### 3. Run the Door Opener
1. Upload `open_door.ino` to the Arduino Uno
2. Wire up the ultrasonic sensor and servo as per the wiring table above

### 4. Delete All Faces
1. Flash `delete_faces.ino` to the ESP32-CAM
2. Open Serial Monitor — all stored faces will be wiped from flash

---

## Key Engineering Challenges

**Servo + Camera conflict**  
Using `Servo.h` alongside the ESP32 camera caused the board to crash with `Camera Capture Failed / Timeout waiting for VSYNC`. Solved by bypassing the servo library entirely and directly writing PWM duty cycles using `ledcWrite`, translating degrees to frequency manually.

**Face data lost on power cycle**  
By default the ESP32 example code stores face data in RAM, which is wiped on reboot. Solved by writing face IDs to the ESP32's onboard flash memory using `fr_flash.h`, making enrolled faces persistent across power cycles.

---

## Known Limitations

- **Photo spoofing:** The OV2640 camera cannot distinguish a 2D photo from a real face, meaning a printed or screen-displayed photo of an enrolled user will unlock the door. A depth-sensing camera (e.g. structured light module) would fix this.
- **Face management UX:** Adding or removing faces requires reflashing the board. A future improvement would be a small display and button interface for managing enrolled faces directly on the device.
- **Weather resistance:** Gaps in the 3D printed enclosure allow some water ingress. Rubber sealing strips would improve this.

---

## Built With

- [ESP32-CAM AI Thinker](https://github.com/espressif/esp32-camera)
- Arduino IDE
- ESP32 Face Recognition libraries (`fd_forward`, `fr_forward`, `fr_flash`)
- [Random Nerd Tutorials — ESP32-CAM Face Recognition](https://randomnerdtutorials.com/esp32-cam-video-streaming-face-recognition-arduino-ide/)

---

## License

MIT
