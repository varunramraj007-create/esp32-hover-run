# Verify on hardware

Everything that can be tested without a board already is (447 host checks, a fairness test
over 200 caves, the laptop window, a clean firmware build). These are the things only the
real parts can show. Tick them off at the bench and note the values that worked.

## Sonar (HC-SR04)

- [ ] **Divider fitted** (1 kΩ + 2 kΩ) before ECHO touches GPIO 35. Measured on GPIO 35 with
      ECHO high: ______ V (should be 3.0–3.4 V).
- [ ] Log shows `sonar` about 33/s with the sensor facing the ceiling. Value: ______ /s
- [ ] **Unplug ECHO:** the log drops to `sonar 0/s`. Plug it back in.
- [ ] No hand at the default 30 ms period: `hand -1` and no phantom readings. If there are,
      period that fixed it: ______ ms
- [ ] Log `hand` follows a flat palm: 5 cm ≈ ______ mm, 20 cm ≈ ______ mm, 35 cm ≈ ______ mm
      (within about 1 cm).
- [ ] No hand → `hand -1` within about 1.5 s, and the run shows "Show your hand".
- [ ] **Steering feel:** the drone follows the hand smoothly, with lag you can live with
      (design target: about 0.1 s). Too jumpy / too slow / fine
- [ ] A ceiling, shelf or lamp above the sensor doesn't count as a hand.
- [ ] Calibrate: low and high are saved and survive a power cycle. Values: ______ / ______ mm

## Light sensor (LDR)

- [ ] Room light level from the log (`light`): ______ (0–4095; swipes need above ~200)
- [ ] A quick swipe 3–5 cm over the LDR fires the shield, 10 times out of 10: ______ / 10
- [ ] The steering hand moving around never fires a shield (LDR 15–20 cm away).
- [ ] **Lights off, then on:** no shield fires either way.
- [ ] Slowly covering the LDR (a hand drifting down over 2 s) doesn't fire a shield.
- [ ] In a very dark room, swipes do nothing and menus still work by resting the hand.
- [ ] With the LDR pin set to `-1`: menus work by resting the hand; no shields at all.

## Motion sensor (PIR)

- [ ] After 90 s idle the dimmed demo starts.
- [ ] Walking up to it wakes the title within ______ s.
- [ ] With the PIR pin set to `-1`: a hand over the sonar or BOOT wakes the demo.

## Screen

- [ ] Colours are right (title text yellow on a dark cave). Invert setting that worked: ______
- [ ] No offset: the HUD is flush at the top. X/Y offset that worked: ______
- [ ] CS / SPI mode: module has CS? yes / no. CS pin = ______, SPI mode = ______
- [ ] Frame rate from the log: at 40 MHz ______ fps, at 80 MHz ______ fps. Target 30.
      Stack free: ______ bytes.
- [ ] Tearing while the cave scrolls: none / faint / obvious.
- [ ] Settings → Brightness: 5 visibly different steps, none fully dark.

## Game

- [ ] Title: raising and holding a hand starts a run; a swipe opens the menu.
- [ ] Menu: the highlight follows the hand without flickering between two items; resting
      picks; BOOT goes back.
- [ ] Shield lasts about 1.5 s, recharge about 6 s; a crystal breaks against the shield.
- [ ] Reaching 300 m switches to the Crystal Mine, 700 m to the Lava Tubes.
- [ ] Hand away mid-run → "Show your hand" → hand back → 3-2-1 → the run continues.
- [ ] BOOT pauses; Resume and Quit both work. A swipe during the countdown does nothing.
- [ ] Crash → results with the score; a new best says NEW BEST and survives a power cycle.

## Sound

- [ ] Buzzer type: piezo / passive module / coil + transistor
- [ ] Shield, shield ready, battery, smash, crash and new-best sounds are audible and different.
- [ ] Settings → Hum on: an engine note that rises as the cave speeds up. Off by default.
- [ ] Settings → Sound off silences everything.

## Power

- [ ] Current draw from USB: menus ______ mA, playing ______ mA. Expect roughly 120–200 mA.
- [ ] Runs for 10 minutes without a reset or watchdog message in the log.
