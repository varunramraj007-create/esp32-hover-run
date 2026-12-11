# Hover Run: design

Project 7 of the owner's ESP32 screen-game series (project 6 is Gravity Courier).

## 1. Intent and why

An **original hand-wave game** for an ESP32 with a 240×240 colour screen: you steer a small
drone through an endless cave by **raising and lowering your hand** above an ultrasonic
sensor. A quick **swipe over a light sensor** fires a shield, and a **motion sensor** wakes the
game when someone walks up. There are no game buttons: the board's own BOOT button is the only
button, used for pause and back.

The owner already has the HC-SR04, LDR and PIR sensors and the parts from project 6, and is
building a portfolio of ESP-IDF projects. The point of this one is a **game you control with
your body**, using cheap sensors, that still feels fair and responsive. The owner is away from
the hardware and tests everything later at the bench, so the code must be right by
construction, proven on the laptop, and come with a clear checklist for the bench.

## 2. The game

You fly **Hover**, a little courier drone, to the right through an endless cave. The screen
scrolls by itself. **Your hand's height above the sensor is the drone's height on screen:**
hand low = drone low, hand high = drone high. Touch a wall or an obstacle and you crash.

### Controls

| Input | In a run | In menus |
|---|---|---|
| Hand height (HC-SR04) | drone height | moves the highlight up / down the list |
| Swipe over the LDR (a quick shadow) | shield | select |
| Hold the hand still on an item ~1.2 s ("dwell") | — | select (a ring fills around the item) |
| BOOT button (on the board) | pause | back |
| PIR motion | — | wakes the game from its demo screen |

**Two hands** *(owner's choice)*: one hand steers above the sonar, the other flicks over the
LDR, which sits about **15–20 cm to the side** of the sonar so the steering hand's shadow
never reaches it. Menus can also be used one-handed with dwell select, which also lets the
game be played without the LDR wired.

### Rules

- **Steering is smoothed, not instant.** The drone moves toward the hand's height with a
  capped vertical speed, which filters out sensor jitter. The hand reading itself is filtered
  (median of the last 3 readings, single wild readings rejected). The aim is that the drone
  goes where your hand is, without twitching.
- **Hand lost:** if no valid reading arrives for about 1.5 s during a run (hand pulled away,
  out of range), the game **pauses itself** and shows "Show your hand". When the hand comes
  back it counts 3-2-1 and continues. Short dropouts (under 1.5 s) just hold the last height.
- **Shield:** a swipe makes the drone glow for **1.5 s**. Hitting an obstacle while shielded
  destroys the obstacle instead of the drone; the cave walls still stop the drone (it bounces
  along them without dying while shielded). Recharge takes **6 s**, shown as a meter in the HUD.
- **Batteries** float in the cave: flying through one adds to the score.
- **Score** = distance in metres (1 m = 16 px of scrolling) + **25 per battery**. The
  **best score** and a **top-5** list (scores only, no names) are saved on the board.
- **Difficulty rises with distance:** scroll speed goes from about **90 px/s to 180 px/s**
  over the first ~2 minutes and the gap narrows from about **150 px to a minimum of 90 px**,
  then stays there.
- **Zones** change the colour theme and add one obstacle type:
  - **Cave** (0–300 m): walls only, gentle slopes.
  - **Crystal Mine** (300–700 m): adds crystal pillars rising from the floor or hanging from
    the ceiling.
  - **Lava Core** (700 m and on): faster, adds slow-moving lava bubbles that drift up and down.

### Fairness *(a hard requirement)*

The cave generator must never produce something the drone can't fly through **given the real
sensor lag** (a reading every ~30 ms, plus filtering: assume up to ~100 ms from hand to drone).
Concretely: the gap never drops below the minimum, and walls and obstacles never need a
vertical move faster than about **60%** of the drone's maximum vertical speed. This is proven
by an automated test (section 7): an **autopilot that sees the cave through the same lag and
filtering** survives a long distance on hundreds of random seeds.

### Screens

Boot (about 1.5 s, logo) → **title** → **run** (HUD: distance, battery count, shield meter) →
**pause** (Resume / Quit) → **crash results** (distance, batteries, score, NEW BEST if so).

- **Title:** "Raise your hand to play · swipe for menu". Holding a hand in range for **1 s
  starts a run** (the quick way in). A **swipe or BOOT opens the menu** (Play / Calibrate /
  Scores / Settings / Back).
- **A hand already present doesn't count on a new screen** *(builder call)*: when a screen
  opens, dwell select is disarmed until the highlighted item changes or the hand leaves and
  comes back. So arriving in a menu with your hand up never picks an item by itself, the same
  way project 6 ignores buttons held across a screen change.
- **Results** stay up for at least 2 s, then a swipe, BOOT, or taking the hand away and
  bringing it back returns to the title. After 10 s with no input it returns by itself.

- **Calibrate:** a live bar shows the current distance. "Hold your hand LOW" waits for a
  steady reading for 1.5 s and records it, then "Hold your hand HIGH" does the same. The two
  must be at least 10 cm apart, or it asks again. Defaults: **5 cm and 35 cm**. Saved.
- **Settings:** sound on/off, engine hum on/off (a soft tone whose pitch follows the drone's
  height; default off), brightness (5 steps).
- **Demo / sleep:** after **90 s** in the title or menu with no hand, the screen dims and an
  autopilot plays the cave as an attract demo. PIR motion, a hand, or BOOT wakes it to the
  title. With the PIR not wired (pin set to -1), a hand or BOOT wakes it.

### Look and sound

- **Original pixel art** in a fixed 16-colour palette, written as text-art sprites like
  project 6 (drone, shield glow, battery, crystals, lava bubbles, cave wall tiles per zone,
  font, logo). Each zone swaps the cave palette.
- **Sound** from the passive buzzer: shield on, shield ready, battery pickup, crash, new best,
  menu move, select. Optional engine hum. No music.

## 3. Goals, non-goals, anti-goals

**Goals**
1. Hover Run fully playable on the ESP32 + ST7789 + HC-SR04 + LDR + PIR + buzzer, with no game
   buttons.
2. **Feels like the hand is in control:** steady 30 fps on the device, 60 Hz fixed-step logic,
   smoothed but responsive steering, and no deaths caused by the sensor rather than the player.
3. **Playable on the laptop** in a window (mouse height = hand), using the same game code, with
   nothing to install. Also scripted replays to GIF/PNG for tests and previews, like project 6.
4. **Fairness proven** by an automated test (section 7).
5. Builds cleanly with ESP-IDF 5.4.4; host tests and the firmware build run in CI.
6. Beginner-friendly docs: README (with parts and wiring), hardware guide, and a
   VERIFY_ON_HARDWARE checklist.

**Non-goals (this round)**
- No Wi-Fi, online scores or player names.
- No gestures beyond height and swipe (no left/right waves, no PIR-based control).
- No background music, no battery power, no case design.

**Anti-goals (a failure even if it technically works)**
- **Deaths from jitter or lag:** the drone twitching, or a wall the player couldn't react to.
- **Needing buttons to play.** Everything except pause must work by hand.
- Copying an existing game's name, art or characters. (The genre, "fly through a cave", is
  fine; the name, rules, art and sounds are our own.)
- Any claim that something was verified on hardware when it wasn't.
- Unreadable "clever" code. The owner must be able to debug it at the bench.

## 4. Constraints

- **ESP-IDF 5.4.4**, target `esp32`, **ESP32 DevKit V1** (ESP32-WROOM-32, 4 MB flash, no PSRAM).
- **Same screen, buzzer and wiring as project 6** so one breadboard serves both. All pins are
  `menuconfig` settings; sensors can be disabled with `-1` (except the HC-SR04, which the game
  needs).
- **HC-SR04 is a 5V part:** power from the DevKit's VIN (5V from USB), and its ECHO output must
  go through a voltage divider before the ESP32 pin. The LDR must be on an **ADC1** pin.
- **Nothing to install on the laptop:** WSL Ubuntu 24.04 already has gcc, make, Python 3 with
  Tk, and WSLg for windows. No SDL2 headers (installing them needs the owner's password).
- **Same repo layout and style as project 6:** pure C11 game core in `components/hover_core`
  with no ESP-IDF headers; `main/` holds only platform code; host tests in `tests/` with the
  same `CHECK` style; `-Wall -Wextra -Werror`; files under 800 lines; functions under about 50
  lines. Code that both projects need (fixed point, strip drawing, font/sprite tool, sound
  sequencer, save CRC, GIF/PNG writers, test harness) is **copied and adapted** from project 6;
  the two repos stay independent.
- MIT licence. Local folder `D:\Linux\project7\hover-run`. GitHub repo (proposed
  `esp32-hover-run`) created and pushed only with the owner's OK.

## 5. Approaches considered

1. **⭐ Chosen: the project 6 architecture plus a Python Tk laptop window.** The pure C core is
   built as a shared library on the laptop; a small Python Tk program loads it, feeds it the
   mouse as the hand, and shows its frames. Nothing to install. Scripted replays to GIF/PNG
   (as in project 6) cover tests and CI previews.
2. **A native SDL2 window.** Smoother, all C, but needs `libsdl2-dev`, which needs the
   owner's password, so the laptop version would wait until they're home.
3. **No laptop window, GIFs only** (like project 6). Least work, but drops "play it on the
   laptop first".

The owner picked option 1 after seeing all three ("Go with option 1, write the design").

## 6. Architecture (decided parts)

```
components/hover_core/        pure C11, builds on ESP32 and laptop, fully unit-tested
   fx, rng            fixed point (1/16 px), xorshift32 PRNG (seeded per run)
   hand               hand filter: median-3, spike rejection, range gating, hand-present
                      state, mapping calibrated mm -> target height
   swipe              LDR swipe detector: slow-moving ambient baseline, a fast relative
                      drop = swipe, with a cooldown; slow light changes are not swipes
   cave               generator: ring buffer of columns (ceiling, floor), obstacles,
                      batteries; difficulty by distance; fairness limits built in
   drone              capped-speed steering toward the target, collisions, shield
   autopilot          plays through the same lag and filter model (demo + fairness test)
   game               state machine: boot, title, menu, calibrate, scores, settings, run,
                      paused, hand-lost countdown, results, demo
   sound              sound events -> non-blocking tone sequencer -> tone callback
   save               magic + version + CRC32: best, top-5, settings, calibration
   draw / render      render_strip(y0, h, rgb565_out), shared by both platforms
main/                         ESP32 platform only
   display.c  buzzer.c  storage.c   (from project 6, with its review fixes)
   sonar.c    HC-SR04: trigger every ~30 ms from a timer, echo timed by a GPIO interrupt
              on both edges (esp_timer timestamps), 25 ms timeout = no echo
   light.c    LDR via adc_oneshot on ADC1, read every tick
   motion.c   PIR digital input
   main.c     fixed 60 Hz loop on core 1, 30 fps drawing, NVS saves, perf log over UART
host/
   libhover.so + hover.py     Tk window: 2× scaled 480×480, mouse Y = hand (leaving the
                              window = no hand), click or Space = swipe, M = motion,
                              Esc = BOOT
   player                     scripted runs -> GIF / PNG / frame hash (like project 6)
tools/spritec.py              text-art sprites -> C (from project 6)
tests/                        host unit tests + goldens
```

- **The core takes raw-ish sensor values every tick:** the latest distance in millimetres
  (or "no echo"), whether it is a new reading, the raw light level (0–4095), the motion flag
  and the BOOT button. All filtering and detection live in the core, so they are unit-tested
  and behave the same on the laptop and the device.
- **The Tk window simulates sensor behaviour,** not perfect input: mouse readings are sampled
  at the sonar's ~30 ms rate with small added jitter, so the laptop feel matches the device.
  A swipe is simulated as a short light dip.
- **Integer fixed-point maths everywhere,** so laptop runs and device runs are identical and
  scripted replays are exact.

### Proposed wiring (all pins also set in `menuconfig`)

| Part | Pin | ESP32 |
|---|---|---|
| ST7789 | SCL / SDA / RES / DC / CS / BLK | 18 / 23 / 17 / 16 / 5 / 4 (as project 6) |
| Passive buzzer | + | 22 (as project 6) |
| BOOT button | — | GPIO 0 (on the board, nothing to wire) |
| HC-SR04 | VCC / GND | VIN (5V) / GND |
| | TRIG | 21 |
| | ECHO | → 1 kΩ → **GPIO 35**, and GPIO 35 → 2 kΩ → GND (5V → 3.3V divider) |
| LDR | one leg / other leg | 3V3 / **GPIO 34**, plus 10 kΩ from GPIO 34 to GND; placed 15–20 cm to the side of the sonar, facing up |
| PIR (HC-SR501) | VCC / OUT / GND | VIN (5V) / **GPIO 39** / GND (jumper on "repeat", time knob at minimum) |

GPIO 34, 35 and 39 are input-only pins, which suits sensors, and none of these clash with
project 6's button pins, which can stay wired (unused). The HC-SR04 points **up**, with the
hand held above it.

### Performance budget

- Rendering and SPI as in project 6 (24-line strips, two DMA buffers, 40 MHz default, 80 MHz
  on the default pins): 30 fps target.
- Sonar: one measurement in flight at a time, about 33 readings per second. The echo
  interrupt only stores timestamps; the game task reads the latest result each tick.

## 7. How it's proven without hardware

- **Unit tests** (host, CI):
  - hand filter: steady hand, jitter, single spikes, dropouts under and over 1.5 s,
    calibration mapping and its limits;
  - swipe: a fast shadow is a swipe, a slow dimming (clouds, a lamp turning off) is not, and
    the cooldown works;
  - cave: gap never under the minimum, slopes and obstacles within the fairness limit, for
    hundreds of seeds;
  - drone: capped speed, collisions, shield destroying obstacles but not passing walls;
  - game: every screen transition, dwell select, auto-pause and countdown, demo and wake;
  - save: blank, all-0xFF, foreign, truncated and bad-CRC data load as defaults; top-5 order;
  - render: strip-height equivalence, determinism, golden frame hashes.
- **Fairness test:** the autopilot, seeing the cave through the modelled sensor lag and the
  real filter, survives at least **2,000 m** on each of **200 seeds**.
- **The laptop window** lets the owner play the real game code at home before wiring.
- **GIF previews** of autopilot runs (one per zone) for the README and the owner's phone.
- **VERIFY_ON_HARDWARE.md** lists what only the bench can check: sonar range and jitter at
  real distances, wall and ceiling echoes, LDR thresholds in real room light, PIR wake delay,
  frame rate, buzzer, saves surviving power-off.

## 8. Left to the builder

Physics and difficulty constants within the numbers above, exact generator rules, art,
sounds, the swipe thresholds (tuned by test, then at the bench), file splits, and doc wording.

**Builder calls the owner can veto:** BOOT as the only button; auto-pause when the hand is
lost; dwell select; the three zones; engine hum off by default; the 2,000 m × 200 seed proof.

## 9. Repo and delivery

- Local repo: `D:\Linux\project7\hover-run` (`main` branch). Conventional Commits, like the
  earlier repos. CI like project 6 (host tests + tool checks + an autopilot replay, then the
  ESP-IDF build with the firmware uploaded).
- GitHub `esp32-hover-run`, created and pushed only with the owner's OK.
