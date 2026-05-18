# Sesame Spider — ESP32 Quadruped Robot Controller

An 8-servo quadruped (spider) robot controlled via WiFi web UI and USB Serial. Built for the Seeed XIAO ESP32C3 with a PCA9685 PWM driver board.

---

## Hardware

| Component | Details |
|---|---|
| Microcontroller | Seeed XIAO ESP32C3 |
| Servo driver | PCA9685 (I2C, address 0x40) |
| Servos | 8× MG90S |
| Power | Servo power separate from MCU (3.3 V logic) |

### Leg Layout

```
  Front
L1 ── R1
|      |
L2 ── R2
  Back
```

Each leg has two joints:
- **Body joint** (Lx/Rx): swings the leg forward/back (horizontal axis)
- **Foot joint** (L3/L4/R3/R4): lifts/pushes the leg up/down (vertical axis)

### Default Channel Mapping

| Joint | Role | Channel |
|---|---|---|
| R1 | Front-right body | 6 |
| R2 | Back-right body | 3 |
| L1 | Front-left body | 0 |
| L2 | Back-left body | 4 |
| R3 | Back-right foot | 1 |
| R4 | Front-right foot | 2 |
| L3 | Back-left foot | 5 |
| L4 | Front-left foot | 7 |

> Channel mappings are saved to ESP32 flash (Preferences) and survive power cycles.

### Hardware Inversion

Some servos are physically mounted in the opposite orientation. The firmware automatically inverts the angle for: **R2, L1, R4, L3** — so `90°` always means "centred" for every joint regardless of mounting direction.

---

## Getting Started

### Prerequisites

- [PlatformIO](https://platformio.org/) (VS Code extension or CLI)
- USB cable (USB-C for XIAO)

### Build & Flash

```bash
pio run --target upload
```

### Open Serial Monitor

```bash
pio device monitor
# baud rate: 115200
```

### WiFi

The robot connects to `Makerspace` (password: `testbricks`).  
If the network is unreachable it falls back to AP mode:

| Mode | SSID | Password |
|---|---|---|
| Station | Makerspace | testbricks |
| Access Point (fallback) | SesameBot | sesame123 |

Open the IP address shown in the Serial Monitor in a browser to use the web UI.

---

## Serial Commands

All commands are typed into the Serial Monitor at **115200 baud** and terminated with Enter.

### Wiggle (test a servo)

Type one or more joint names to wiggle them ±20° in sequence:

```
r4              → wiggle r4 only
l4 r4           → wiggle l4, then r4
r1 r2 l1 l2     → wiggle all four body joints in sequence
```

### Move a joint to an angle

```
r4 to 90        → move r4 to 90°
r2 to 45        → move r2 to 45°
l1 to 0         → move l1 to 0°
```

### Move a raw PCA9685 channel to an angle

Bypasses joint mapping and hardware inversion entirely:

```
ch 0 to 90      → set PCA9685 channel 0 to 90°
ch 7 to 45      → set PCA9685 channel 7 to 45°
```

### Move multiple raw channels at once

```
2 90            → channel 2 → 90°
2 90 5 45       → channel 2 → 90°, channel 5 → 45°
```

### Remap a joint to a different channel

Reassigns a joint to a new PCA9685 channel. If another joint is already on that channel, the two channels are **swapped**. The new mapping is saved to flash and survives reboots.

```
r4 ch 5         → move r4 to channel 5 (swaps with whatever was on 5)
l1 ch 0         → move l1 to channel 0
```

### Built-in commands

| Command | Effect |
|---|---|
| `home` | All joints to 90° (flat X pose) |
| `x` | Same as `home` |
| `stop` | Stop any running animation or loop |
| `disengage` | Cut PWM — servos go limp (useful for manual positioning) |
| `angles` | Print current angle of all 8 joints |
| `help` | Print full command reference |

### Animations

| Command | Effect |
|---|---|
| `dance` | 3-frame dip-and-spring routine |
| `walk` | Diagonal trot gait, 10 cycles, then returns home |

---

## Web UI

Open the robot's IP address in a browser. The UI provides:

- **Sliders** — real-time control of all 8 joints
- **Home / Stop** buttons
- **JSON frame playback** — paste a frame array and hit Play or Loop

### Web API

| Endpoint | Method | Description |
|---|---|---|
| `/status` | GET | JSON: `{busy, status, last, angles}` |
| `/servo?i=<idx>&a=<angle>` | GET | Move joint `idx` (0–7) to `angle` |
| `/cmd?c=<cmd>` | GET | Run any serial command remotely |
| `/stop` | GET | Stop immediately (always accepted) |
| `/play` | POST | Body: JSON frame array — play once |
| `/loop` | POST | Body: JSON frame array — loop forever |

### JSON Frame Format

```json
[
  [90, 90, 90, 90,  90, 90, 90, 90,  500],
  [70, 110, 110, 70,  120, 90, 90, 120,  220]
]
```

Each frame: `[R1, R2, L1, L2, R3, R4, L3, L4, delayMs]`

---

## Adding Custom Animations

1. Open `src/custom_animations.h`
2. Define a frame array:

```cpp
const int my_wave[][9] = {
    // { R1,  R2,  L1,  L2,  R3,  R4,  L3,  L4,  delay_ms }
    {  90,  90,  90,  90, 120,  90,  90,  90,  300 },
    {  90,  90,  90,  90,  60,  90,  90,  90,  300 },
    {  90,  90,  90,  90,  90,  90,  90,  90,  400 },
};
```

3. Register it in `playHardcodedAnimation()`:

```cpp
else if (cmd == "wave") {
    Serial.println("Waving!");
    runAnimation(my_wave);
}
```

4. Flash and type `wave` in Serial Monitor (or `GET /cmd?c=wave`).

---

## Project Structure

```
Sesame-code/
├── src/
│   ├── main.cpp                  — serial parser, command executor, Arduino loop
│   ├── custom_animations.h       — user-defined animation arrays
│   └── core/
│       ├── robot.h / robot.cpp   — servo control, channel mapping, wiggle
│       ├── webui.h               — WiFi setup, async HTTP API
│       ├── storage.h             — JSON frame playback
│       └── index_html.h          — minimal embedded fallback page
├── website/
│   ├── index.html                — browser UI
│   ├── app.js                    — controller logic
│   └── style.css                 — styling
└── platformio.ini                — build configuration
```

---

## Tuning the Walk Gait

Edit the macros at the top of the `walk_trot` section in `custom_animations.h`:

```cpp
#define BODY_FWD 70    // body joints "forward" angle
#define BODY_BCK 110   // body joints "backward" angle
#define FOOT_UP  120   // foot lift height
#define FOOT_DN  90    // foot resting position
```

If legs swing the wrong direction, swap `BODY_FWD` and `BODY_BCK`.  
If legs don't lift, try changing `FOOT_UP` to `60`.

---

## License

MIT — built at Makerspace, YSP Sesame project.
