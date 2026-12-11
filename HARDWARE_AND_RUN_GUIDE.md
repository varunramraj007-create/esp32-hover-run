# Hardware and run guide

Everything needed to wire Hover Run, flash it and get the sensors behaving. The short
version is in the [README](README.md#2-wiring).

## Parts

ESP32 DevKit V1 (38 pin), 240×240 ST7789 IPS screen, HC-SR04 ultrasonic sensor, an LDR with
a 10 kΩ resistor, an HC-SR501 PIR *(optional)*, a passive buzzer (100 Ω for a piezo), a 1 kΩ
and a 2 kΩ resistor for the ECHO divider, a breadboard and jumpers. Prices are in the
[README](README.md#1-parts-and-prices).

## Wiring

| Part | Pin | ESP32 |
|---|---|---|
| ST7789 | SCL/SCK, SDA/MOSI, RES, DC, CS, BLK | 18, 23, 17, 16, 5 (or none), 4 |
| | VCC, GND | 3V3, GND |
| HC-SR04 | VCC, GND | VIN (5 V), GND |
| | TRIG | 21 |
| | ECHO | 35 through 1 kΩ, with 2 kΩ from 35 to GND |
| LDR | leg 1 / leg 2 | 3V3 / 34, with 10 kΩ from 34 to GND |
| HC-SR501 | VCC, OUT, GND | VIN (5 V), 39, GND |
| Buzzer | + / − | 22 (via 100 Ω for a piezo) / GND |

### Wiring diagram

```
                    ESP32 DevKit V1
                 ┌──────────────────┐
   ST7789 VCC ───┤ 3V3          VIN ├─── HC-SR04 VCC, PIR VCC   (5 V from USB)
   all GNDs  ────┤ GND          GND ├─── all GNDs
                 │                  │
   ST7789 SCK ───┤ 18            34 ├──┬── LDR ── 3V3
   ST7789 MOSI ──┤ 23               │  └── 10 kΩ ── GND
   ST7789 RES ───┤ 17            35 ├──┬── 1 kΩ ── HC-SR04 ECHO
   ST7789 DC ────┤ 16               │  └── 2 kΩ ── GND
   ST7789 CS ────┤ 5             39 ├───── PIR OUT
   ST7789 BLK ───┤ 4             21 ├───── HC-SR04 TRIG
                 │               22 ├── 100 Ω ── buzzer + (buzzer − to GND)
                 │       [BOOT] = 0 │
                 └──────────────────┘
```

**Why the divider:** the HC-SR04 runs on 5 V and its ECHO output swings to 5 V. ESP32 pins
take at most 3.6 V. 1 kΩ on top and 2 kΩ to ground make 5 V × 2/3 ≈ 3.3 V. Without it the pin
may work for a while and then die. TRIG is fine straight from the ESP32: 3.3 V is enough to
trigger the sensor.

**Why GPIO 34, 35 and 39:** these pins are input-only, which suits sensors, and 34 is on ADC1.
The LDR must be on **ADC1 (GPIO 32–39)**: ADC2 pins don't work alongside some other
features, and the firmware then logs a warning and runs with swipes off.

### The buzzer

It must be a **passive** buzzer: the game plays notes at different pitches. An active
buzzer only beeps at one pitch, and will just click or whine.

- **Bare piezo disc or small passive piezo:** GPIO 22 → 100 Ω → buzzer + ; buzzer − → GND.
- **Passive buzzer module** (3 pins: VCC, I/O, GND): I/O → GPIO 22, VCC → 3V3, GND → GND.
- **Magnetic (coil) passive buzzer:** drive it with an NPN transistor (BC547 or 2N2222):
  GPIO 22 → 1 kΩ → base; emitter → GND; buzzer between 3V3 and the collector, with a diode
  (1N4148) across the buzzer.

## Sensor layout

```
     side view                                top view
                                        ┌─────────────────────────────┐
        ✋  steering hand                │  [HC-SR04]       ( LDR )    │
        ↕   5–35 cm                     │   ◎  ◎     15–20 cm  ○      │
   ═══[◎ ◎]═══        ( ○ ) ← other     │                             │
     HC-SR04 facing up    LDR   hand    │       [ screen ]   [PIR]→ you│
                                        └─────────────────────────────┘
```

- **HC-SR04 flat on the table, facing straight up.** Keep the space above it clear: a
  shelf, a lamp or the screen leaning over it gives false echoes. Hold your palm flat and
  level above it. 5–35 cm works by default; Calibrate sets your own range.
- **LDR 15–20 cm to the side**, facing up, so the steering hand's shadow doesn't reach it.
  A swipe is a quick pass of the other hand a few centimetres above it. Under a ceiling
  light works best. Keep it out of direct sunlight, which can drown out the shadow.
- **PIR facing where you'll stand.** It only wakes the demo screen, so its position isn't
  critical. On the HC-SR501, turn the **time** potentiometer fully anticlockwise (shortest
  hold) and set the jumper to **repeat** (H) if your board has one.

## Screen module variants

| Your module | Set in menuconfig |
|---|---|
| **7 pins, no CS** (the common cheap one) | CS pin = `-1`. SPI mode "Auto" (the default) then uses mode 3 |
| 8 pins with CS | defaults are fine (CS 5, SPI mode Auto → mode 0) |
| colours look like a photo negative | turn **Invert colours** off (or on) |
| picture shifted, garbage stripe at one edge | set **X/Y offset**, try `0` and `80` |
| has a TE pin | wire it to GPIO 19 and set TE pin = `19` |

## Flashing

1. Install the **CP210x** or **CH340** USB driver if Windows doesn't show a COM port when
   the board is plugged in (Device Manager → Ports).
2. Open the **ESP-IDF 5.4 PowerShell** shortcut from the desktop.
3. Get the code and go into it:

```powershell
git clone https://github.com/varunramraj007-create/esp32-hover-run.git
```

```powershell
cd esp32-hover-run
```

4. Set your screen variant and any sensors you left out (`-1`):

```powershell
idf.py menuconfig
```

5. Build, flash and watch the log (replace COM5 with your port):

```powershell
idf.py -p COM5 flash monitor
```

If flashing stalls at `Connecting....`, hold the board's **BOOT** button until it starts
writing. Leave the monitor with `Ctrl+]`.

Every 5 seconds the log prints a line like this (your numbers will differ):

```
I (5420) hover: fps 30  frame 24.8 ms  draw 6.4 ms  spi wait 17.6 ms  sonar 33/s  hand 182 mm  light 2900  stack free 5000
```

- `sonar` counts echoes that came back, about 33 a second when anything (even the ceiling)
  is within 4 m above the sensor. 0 means TRIG, ECHO or the divider isn't connected.
- `hand` is the filtered distance in mm, or `-1` with no hand. Move your hand and watch it
  follow. It's the quickest way to check the sonar and the divider.
- `light` is the LDR level (0–4095). It should dip sharply when you swipe; swipes need
  a room level above about 200.
- `spi wait` is time spent waiting for the screen bus; `stack free` should stay above ~1000.

6. In the game, open **Menu → Calibrate**: hold your hand low (about 5 cm) until the bar
   fills, then high (about 35 cm). The two must be at least 10 cm apart. It's saved.

## Troubleshooting

| You see | Try |
|---|---|
| **"Show your hand" all the time**, log says `sonar 0/s` (no echoes at all) | TRIG/ECHO swapped or loose; HC-SR04 VCC must be on **VIN (5 V)**, not 3V3 |
| `sonar 33/s` but `hand -1` | echoes arrive but none from a hand: nothing is between 2 and 60 cm above the sensor. Try a flat palm 15 cm up, held level |
| **Drone jumpy** | a ceiling fan, a sleeve or a tilted hand scatter the echo: palm flat and level, sleeve back. Re-run Calibrate. If it twitches with no hand near, try a longer sonar period in menuconfig (50–60 ms): old echoes may be arriving late |
| **Drone only reaches part of the screen** | re-run Calibrate with your real low and high |
| **Shields fire by themselves** | the steering hand's shadow reaches the LDR: move it farther away (20+ cm). Flickering lights can do it too |
| **Swipes do nothing** | the room is too dark (swipes switch off when the light is low; rest your hand to pick menu items instead), or the LDR is on a non-ADC1 pin (the log says so). Swipe closer and quicker: about a quarter of a second |
| **PIR wakes it too slowly / never** | turn the PIR's time pot to minimum and wait ~60 s after power-up for it to settle. A hand over the sonar or BOOT also wakes the demo |
| **White screen**, backlight on | reset or DC wire wrong or loose. On a no-CS module, set CS to `-1` with SPI mode Auto (or force mode 3) |
| **Black screen** | check VCC/GND and BLK. Set BLK to `-1` and wire BLK to 3V3 to rule out the backlight |
| **Wrong colours** (the title's yellow looks blue) | flip **Invert colours** |
| **Image shifted**, noise along one edge | set **X/Y offset** (0 or 80 on most 240×240 panels) |
| **Diagonal tear** while flying | set SPI clock to 80 MHz (needs SCK/MOSI/CS on 18/23/5), or wire TE if your module has it |
| Silent buzzer | it may be an active buzzer, or sound is off in Settings |
| Board resets when the screen or sonar starts | weak USB port or cable: use a powered hub or a different cable |
| Scores lost after power-off | the log says `save missing or damaged`. Send that log line in an issue |

To start over with fresh saves and calibration: `idf.py -p COM5 erase-flash`, then flash again.
