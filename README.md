# Hover Run: a hand-wave cave flyer on an ESP32

![License: MIT](https://img.shields.io/badge/license-MIT-blue.svg)
![ESP32](https://img.shields.io/badge/board-ESP32%20DevKit%20V1-E7352C)
![ESP-IDF](https://img.shields.io/badge/ESP--IDF-v5.4-blue)
![Screen](https://img.shields.io/badge/screen-ST7789%20240%C3%97240-0A7E8C)
![Tests](https://img.shields.io/badge/host%20tests-447%20checks-brightgreen)

![Hover Run: the cave, the crystal mine and the lava tubes, flown by the autopilot](docs/media/hover-run.gif)

*Three moments from one autopilot flight (cave entrance, crystal mine, lava tubes), then a
crash. The GIF comes from the laptop renderer, which runs the same code the ESP32 draws with.*

**No buttons: you fly with your hand.** Hold one hand over an ultrasonic sensor and the
little drone on screen rises and falls with it. Flick your other hand over a light sensor to
fire a shield that smashes crystals. A motion sensor wakes the game when you walk up to it.
The cave scrolls by itself, gets faster and narrower, and changes zone as you go deeper.

It's an original game written for this board: original rules, pixel art and sounds. It runs
60 Hz logic at 30 fps on a cheap 240×240 IPS screen. Best score, top 5, settings and your
hand calibration are saved on the board.

> **Status:** builds without warnings on ESP-IDF 5.4.4 (with every sensor, and with the
> optional ones turned off). All 447 host-test checks and 17 Python tests pass, and the
> autopilot (with simulated sensor lag and jitter) reaches 2,000 m on all 200 test caves, so
> the cave is always flyable. Not yet tried on a real board:
> [VERIFY_ON_HARDWARE.md](VERIFY_ON_HARDWARE.md) lists what to check.

---

## Contents

1. [Parts and prices](#1-parts-and-prices)
2. [Wiring](#2-wiring)
3. [Quick start](#3-quick-start)
4. [How to play](#4-how-to-play)
5. [How it works](#5-how-it-works)
6. [Project layout](#6-project-layout)
7. [Play it on the laptop (no board)](#7-play-it-on-the-laptop-no-board)
8. [Tests and CI](#8-tests-and-ci)
9. [Limits](#9-limits)
10. [More guides](#10-more-guides)

---

## 1. Parts and prices

Typical Indian online prices (late 2026); they vary by seller.

| Part | Search for | Approx. price |
|---|---|---|
| ESP32 board | "ESP32 DevKit V1 38-pin" (ESP32-WROOM-32) | ₹350–500 |
| Screen | "1.3 inch 240×240 IPS ST7789 SPI" (1.54" 240×240 ST7789 also works) | ₹250–400 |
| Ultrasonic sensor | "HC-SR04" | ₹60–100 |
| Light sensor | "LDR 5 mm" (photoresistor, GL5528 or similar) | ₹5–10 |
| Motion sensor *(optional)* | "HC-SR501 PIR" | ₹80–120 |
| Passive buzzer | "passive buzzer" or a piezo disc (**passive**, not active) | ₹20–40 |
| Resistors | 1 kΩ, 2 kΩ (or 2 × 1 kΩ), 10 kΩ, 100 Ω | ₹5–20 |
| Breadboard + jumpers | 830-point breadboard, male-male and male-female wires | ₹150–250 |

**Total:** about ₹950–1,450 from nothing, or ₹170–300 more if you already built
[Gravity Courier](https://github.com/varunramraj007-create/esp32-gravity-courier) (same
board, screen and buzzer). Power comes from the USB cable or a USB power bank.

**Buy a 240×240 screen.** 240×320 and 135×240 ST7789 screens won't fit the game's screen.
The cheap 7-pin version has **no CS pin**: set CS to `-1` in `menuconfig`.

## 2. Wiring

| Part | Pin | ESP32 GPIO |
|---|---|---|
| ST7789 | SCL / SCK | 18 |
| | SDA / MOSI | 23 |
| | RES | 17 |
| | DC | 16 |
| | CS (if your module has it) | 5 |
| | BLK (backlight) | 4 |
| | VCC / GND | 3V3 / GND |
| HC-SR04 | VCC | **VIN (5 V)** |
| | TRIG | 21 |
| | ECHO | 35 **through the divider below** |
| | GND | GND |
| LDR | one leg to 3V3, other leg to | 34, plus 10 kΩ from 34 to GND |
| HC-SR501 PIR | VCC / OUT / GND | VIN (5 V) / 39 / GND |
| Passive buzzer | + | 22 (through 100 Ω for a piezo) |
| BOOT button | already on the board | 0 |

**The HC-SR04's ECHO pin outputs 5 V, which can damage the ESP32.** Wire it like this so
GPIO 35 sees about 3.3 V:

```
 HC-SR04 ECHO ──[ 1 kΩ ]──┬── GPIO 35
                          │
                       [ 2 kΩ ]       (two 1 kΩ in series also work)
                          │
                         GND
```

The PIR's output is already 3.3 V and needs no divider. Every pin can be changed in
`idf.py menuconfig` → **Hover Run**; set the LDR or PIR pin to `-1` if you don't have one.
The LDR must be on an **ADC1** pin (GPIO 32–39). There's a full diagram and the sensor
layout in the [hardware guide](HARDWARE_AND_RUN_GUIDE.md).

**Sensor layout:** the HC-SR04 lies flat, facing **up**. The LDR sits **15–20 cm to the
side**, so your steering hand's shadow doesn't fall on it. The PIR faces you.

## 3. Quick start

Open the **ESP-IDF 5.4 PowerShell** shortcut from the desktop, then get the code:

```powershell
git clone https://github.com/varunramraj007-create/esp32-hover-run.git
```

```powershell
cd esp32-hover-run
```

```powershell
idf.py menuconfig
```

Under **Hover Run → Screen**, set CS to `-1` if your screen has no CS pin. Under
**Sensors**, set the LDR or PIR pin to `-1` if you left one out. Save with `S`, quit with
`Q`. With the board plugged in (check the COM port in Device Manager):

```powershell
idf.py -p COM5 flash monitor
```

The boot screen shows, then the title. Every 5 seconds the monitor prints the frame rate,
how many sonar readings arrived and the hand distance it sees, which is handy for checking
the sensor. Leave the monitor with `Ctrl+]`. Then do **Menu → Calibrate** once for your
hand. If the screen looks wrong or the drone won't respond, see
[troubleshooting](HARDWARE_AND_RUN_GUIDE.md#troubleshooting).

## 4. How to play

| You do | In a run | In menus |
|---|---|---|
| Hand higher / lower over the sonar | drone up / down | move the highlight |
| Rest your hand still for a moment | — | pick the highlighted item (bar fills) |
| Quick swipe over the LDR | shield | pick the highlighted item at once |
| Walk up to it (PIR) | — | wakes the demo screen |
| BOOT button | pause | back |

- **Start:** on the title, raise your hand over the sonar and hold it for a moment (or pick
  PLAY in the menu). A 3-2-1 countdown follows, with the drone already following your hand,
  so you can line it up with the gap before the cave moves.
- **Steer:** the drone follows your hand's height, limited to a top speed so sensor jitter
  doesn't shake it. Touching the cave wall or a crystal ends the run.
- **Shield:** a swipe lights the shield for 1.5 s. Crystals and lava bubbles break against
  it, and you can scrape along the walls. It then recharges for 6 s (the bar in the top right).
- **Batteries** float in the cave: each is worth 25 points.
- **Score** = metres flown + 25 per battery. The best score and the top 5 are saved.
- **Hand gone?** If the sensor loses your hand mid-run, the game freezes and says "Show
  your hand". Bring it back and a 3-2-1 countdown restarts the run. After 30 s it gives up and
  shows your score.
- **Settings:** sound, the engine hum (off by default; its pitch follows the drone's
  height), and brightness in 5 steps.
- **Idle:** after 90 s with nobody there, the autopilot flies a dimmed demo until a hand,
  BOOT or the PIR wakes it.

| Zone | Distance | What's new |
|---|---|---|
| Cave entrance | 0–300 m | open cave, brown rock |
| Crystal Mine | 300–700 m | crystal pillars from the floor and ceiling |
| Lava Tubes | 700 m + | glowing lava bubbles that bob up and down |

The cave speeds up over the first 1,000 m and the gap narrows from about 150 px to 90 px.

## 5. How it works

```
 HC-SR04 ─► sonar.c (timer + echo ISR) ─┐
 LDR     ─► light.c (ADC1)             ─┼─► sense_t ─► game_tick()  60 Hz ─► buzzer.c
 PIR/BOOT─► motion.c                   ─┘                  │
                                                           ▼
                   render_strip(y, 24 lines) ─► DMA buffer A ─► SPI ─► ST7789
                   render_strip(next strip)  ─► DMA buffer B ─┘   (drawn while A sends)
```

- **A pure C core** (`components/hover_core`, no ESP-IDF headers) holds the hand filter,
  swipe detector, cave generator, flight, menus, sound, save format and renderer. The same
  code builds on the laptop for tests and for the playable window.
- **The hand filter** keeps the median of the last three good readings and ignores anything
  outside 2–60 cm. Your calibration maps your own low and high to the bottom and top of the screen.
- **The swipe detector** follows the room's light slowly and fires on a quick dip and recovery
  relative to it. Turning the lights off or on doesn't fire a shield, and in a dark room
  swipes switch off (you can still pick menu items by resting your hand).
- **The cave is fair by construction.** The flight path never moves faster than 60% of the
  drone's top speed, and the narrowest gap always leaves room around a crystal. A test flies
  200 random caves with an autopilot that has the real sensor's lag and jitter.
- **No frame buffer.** The renderer draws 24-line strips into two DMA buffers and draws one
  while the other is sent, so a frame needs 23 KB instead of 115 KB.
- **Saves are checked:** a magic number, a version and a CRC32. Blank or damaged flash loads
  the defaults, and a bad calibration falls back to 5–35 cm.

## 6. Project layout

```
components/hover_core/   pure C game: hand, swipe, cave, run, autopilot, game (menus),
  include/ src/ assets/    sound, save, draw, render; generated sprites
main/                    ESP32 layer: display (ST7789 DMA), sonar, light, motion,
                           buzzer, storage (NVS), main loop, Kconfig.projbuild
sprites/                 palette, drone, cave, items, font as text art
tools/                   spritec.py (+ its tests)
host/                    laptop window (hover.py + libhover.so) and player (GIF / PNG)
tests/                   host unit tests, golden frame hashes
docs/                    design, plan, showcase GIF
```

## 7. Play it on the laptop (no board)

On Ubuntu or WSL (Windows 11's WSL shows the window by itself):

```powershell
wsl make -C host
```

```powershell
wsl python3 host/hover.py
```

The mouse is your hand: move it up and down over the window. Click or press Space to swipe,
`M` for the motion sensor and `Esc` for BOOT. There's no sound on the laptop. Scores are kept
in `~/.hover_run_save`.

`host/player` plays without a window and writes GIFs and screenshots:
`./player --autopilot --metres 500` flies to 500 m (exit code 0 if it got there),
`--script FILE` replays a hand script such as `scripts/tour.txt`, and
`make -C host previews` writes PNGs of every screen plus the showcase GIF into `host/out/`.

## 8. Tests and CI

```powershell
wsl make -C tests
```

The command runs 12 test programs (447 checks) covering:
- the hand filter (median, out-of-range readings, losing the hand) and calibration checks
- the swipe detector: quick dips fire, slow dimming, lights off and a dark room don't
- the cave generator over 300 seeds, and the flight and shield rules
- **fairness:** the lagging, jittery autopilot reaches 2,000 m on 200 caves
- the menus driven by a simulated hand, sound priorities, and the save format
- drawing, and rendering: strip heights give identical frames, plus golden hashes

`python3 -m unittest discover -s tools` and `-s host` run the Python tests.

GitHub Actions ([ci.yml](.github/workflows/ci.yml)) runs all of that, checks the generated
sprites are fresh, flies the autopilot to 300 m through the player, and builds the firmware
with ESP-IDF v5.4.4 (the `.bin` files are uploaded as an artifact).

## 9. Limits

- **Not yet run on hardware.** Sonar feel, swipe sensitivity in your room, PIR range, screen
  colours and buzzer volume need a bench check ([VERIFY_ON_HARDWARE.md](VERIFY_ON_HARDWARE.md)).
- **Steering lag:** the HC-SR04 reads about 33 times a second, and the filter adds a little
  more. Expect about 0.1 s from hand to drone. The cave is designed around it.
- **Soft surfaces** (a woolly sleeve) reflect sound poorly. A bare palm, flat and level, works best.
- **No background music**, only effects and an optional engine hum (one buzzer, one note).
- The laptop window has no sound.

## 10. More guides

- [HARDWARE_AND_RUN_GUIDE.md](HARDWARE_AND_RUN_GUIDE.md): wiring diagram, sensor layout,
  flashing, troubleshooting.
- [VERIFY_ON_HARDWARE.md](VERIFY_ON_HARDWARE.md): the bench checklist.
- [CONTRIBUTING.md](CONTRIBUTING.md) and [docs/design.md](docs/design.md).

MIT licensed. See [LICENSE](LICENSE).
