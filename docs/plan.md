# Hover Run Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development (recommended) or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** An original hand-wave cave-flying game for ESP32 + ST7789 + HC-SR04 + LDR + PIR + buzzer, also playable on the laptop in a Tk window, with fairness proven by test.

**Architecture:** Pure C11 game core (`components/hover_core`, no ESP-IDF headers) holding sensor filtering, cave generation, the run, menus, sound, save and strip rendering; an ESP-IDF platform layer in `main/`; a laptop layer in `host/` (shared library + Python Tk window, and a scripted player that writes GIF/PNG). Project 6 ([esp32-gravity-courier](https://github.com/varunramraj007-create/esp32-gravity-courier), abbreviated **P6** below) supplies code that is copied and adapted.

**Tech Stack:** C11, ESP-IDF 5.4.4 (`esp_lcd`, LEDC, `adc_oneshot`, GPIO ISR, `esp_timer`, NVS), gcc + make on WSL Ubuntu 24.04, Python 3 (stdlib only: tkinter, ctypes, unittest).

**Spec:** `docs/design.md`

## Global Constraints

- ESP-IDF **5.4.4**, target **esp32** (ESP32-WROOM-32, 4 MB flash, no PSRAM). Local firmware build: `idf.py build` from the ESP-IDF 5.4 PowerShell shortcut (from the Claude session: the `idf54.ps1` wrapper run through the PowerShell tool, not Git Bash).
- Host tests: `MSYS_NO_PATHCONV=1 wsl -d Ubuntu-24.04 -- make -C /mnt/d/Linux/project7/hover-run/tests`.
- `components/hover_core` includes no `esp_*`, FreeRTOS or float maths; integer fixed point, 1 unit = 1/16 px (`fx.h` from P6).
- C11, `-Wall -Wextra -Werror`, files under 800 lines, functions under about 50 lines, P6's `CHECK` / `CHECK_INT` test style.
- Nothing to install on the laptop: gcc, make, Python 3 with Tk, WSLg.
- Screen 240×240, HUD 16 px on top, play area y 16..239 (224 px). 60 Hz logic, 30 fps drawing.
- Pins (menuconfig defaults): ST7789 18/23/17/16/5/4, buzzer 22, BOOT 0, TRIG 21, ECHO 35 (through a 1k/2k divider), LDR 34 (ADC1), PIR 39. LDR and PIR may be `-1`.
- Original name, art, rules and sounds. No claim of hardware verification.
- Conventional Commits; push to GitHub only with the owner's OK.

## Review Focus

1. **Out-of-range readings** (0–19 mm, over 600 mm, a ceiling echo at 2 m) mean "no hand", never a hand at the bottom or top (Task 2).
2. **Bad calibration** (near ≥ far, or under 100 mm apart) from flash or the calibrate screen never divides by zero or inverts steering; it falls back to defaults (Tasks 2 and 7).
3. **Dark or saturated room light** (constant 0, constant 4095, either with ±30 noise) never produces a swipe (Task 3).
4. **A swipe during shield recharge or a countdown** does nothing and is not queued for later (Tasks 5 and 9).
5. **Hand lost while crashing or in the demo:** no "Show your hand" screen over the results, and the demo never auto-pauses (Task 9).

## Tuning values (`components/hover_core/include/tuning.h`, created in Task 1, grown by later tasks)

| Name | Value | Meaning |
|---|---|---|
| `PLAY_TOP`, `PLAY_H` | 16, 224 | play area in screen px |
| `COL_W`, `CAVE_COLS` | 8, 64 | cave column width (px), ring size |
| `SPEED_START`, `SPEED_MAX`, `RAMP_M` | 24, 48 (fx/tick), 1000 | 90 → 180 px/s over the first 1000 m |
| `GAP_START`, `GAP_MIN` | 150, 90 | wall gap (px) narrows over `RAMP_M` |
| `PATH_STEP_MAX` | 5 | max change of the safe path centre per column (px) |
| `PASS_HALF` | 28 | crystals and bubbles never enter path centre ± this |
| `DRONE_X`, `DRONE_W`, `DRONE_H` | 48, 16, 10 | drone screen x and size |
| `DRONE_VMAX` | 64 (fx/tick) | 4 px/tick vertical cap; steering vy = (target − y) / 4, capped |
| `SHIELD_TICKS`, `SHIELD_RECHARGE` | 90, 360 | 1.5 s on, 6 s recharge |
| `PX_PER_M`, `BATTERY_POINTS` | 16, 25 | score = metres + 25 × batteries |
| `ZONE_CRYSTAL_M`, `ZONE_LAVA_M` | 300, 700 | zone starts |
| `HAND_MIN_MM`, `HAND_MAX_MM` | 20, 600 | valid sonar range |
| `HAND_LOST_TICKS` | 90 | 1.5 s without a valid reading |
| `CAL_NEAR_MM`, `CAL_FAR_MM`, `CAL_MIN_SPAN` | 50, 350, 100 | default calibration, min span |
| `TITLE_HOLD`, `DWELL_TICKS` | 60, 72 | 1 s hold to start, 1.2 s dwell select |
| `RESULTS_MIN`, `RESULTS_TIMEOUT` | 120, 600 | results stay ≥ 2 s, auto-return at 10 s |
| `DEMO_IDLE`, `COUNTDOWN_TICKS`, `HAND_BACK_TICKS` | 5400, 180, 10 | 90 s idle → demo; 3-2-1; hand steady before countdown |
| `SWIPE_ARM_PCT`, `SWIPE_DROP_PCT`, `SWIPE_RECOVER_PCT` | 90, 70, 85 | % of baseline |
| `SWIPE_FAST`, `SWIPE_RECOVER_MAX`, `SWIPE_COOLDOWN`, `SWIPE_MIN_BASE` | 12, 45, 20, 200 | ticks, ticks, ticks, raw ADC |

**Fairness by construction (Task 4):** the generator first draws a **safe path** (centre line, change ≤ `PATH_STEP_MAX` per column), puts the walls at path ± gap/2 (gap ≥ `GAP_MIN`), and only places crystals and bubbles outside path ± `PASS_HALF`. At top speed (3 px/tick), following the path needs at most 5/8 × 3 ≈ 1.9 px/tick, under 60% of `DRONE_VMAX` (2.4 px/tick).

---

### Task 1: Repo skeleton, test harness, fixed point, PRNG

**Files:**
- Create: `.gitignore`, `.gitattributes`, `LICENSE`, `CMakeLists.txt` (project `hover_run`), `main/CMakeLists.txt`, `main/main.c` (empty `app_main`), `components/hover_core/CMakeLists.txt` (glob `src/*.c assets/*.c`), `components/hover_core/include/{fx.h,rng.h,tuning.h}`, `components/hover_core/src/rng.c`, `tests/{Makefile,test_util.h,test_rng.c}`
- Copy/adapt from P6: `.gitignore`, `.gitattributes`, `LICENSE`, `fx.h`, `tests/test_util.h`, `tests/Makefile` (CORE = `../components/hover_core`).

**Interfaces:**
- Produces: `typedef struct { uint32_t s; } rng_t; void rng_seed(rng_t*, uint32_t seed); uint32_t rng_next(rng_t*); int rng_range(rng_t*, int lo, int hi);` (inclusive; seed 0 is replaced by a fixed non-zero constant; xorshift32).

- [ ] **Step 1: Write `tests/test_rng.c`:** same seed → same first 100 values; seed 0 doesn't stick at 0; `rng_range(r, -3, 3)` over 10,000 draws stays in [-3, 3] and hits both ends.
- [ ] **Step 2: Run the host tests.** Expected: FAIL (link error: `rng_seed` undefined).
- [ ] **Step 3: Implement `rng.c`.**
- [ ] **Step 4: Run the host tests.** Expected: `ALL HOST TESTS PASSED`.
- [ ] **Step 5: Commit** `chore: project skeleton, test harness, fixed point and PRNG`.

### Task 2: Hand filter and calibration mapping

**Files:** Create `include/sense.h`, `include/hand.h`, `src/hand.c`, `tests/test_hand.c`.

**Interfaces:**
- Produces: `typedef struct { int16_t dist_mm; uint8_t fresh; uint16_t light; uint8_t motion; uint8_t boot; } sense_t;` (`dist_mm` −1 = no echo; `fresh` = a new sonar reading this tick).
- `typedef struct { int16_t near_mm, far_mm; } calib_t; int calib_valid(calib_t c); calib_t calib_or_default(calib_t c);`
- `typedef struct { ... } hand_t; void hand_init(hand_t*); void hand_update(hand_t*, const sense_t*);` `int hand_present(const hand_t*)` (a valid reading within `HAND_LOST_TICKS`); `int hand_mm(const hand_t*)` (median of the last 3 valid readings); `int hand_steady_ticks(const hand_t*)` (ticks the hand has been continuously present); `int hand_lost_ticks(const hand_t*)`.
- `fx_t hand_target_y(const hand_t*, calib_t)`: near → bottom of the play area for the drone (`PLAY_TOP + PLAY_H - DRONE_H`), far → `PLAY_TOP`, clamped, in fx.

- [ ] **Step 1: Write `test_hand.c`:** steady 200 mm → `hand_mm` 200; a single 900 mm spike between 200s doesn't move it; jitter ±5 mm keeps it within ±5; **readings 0, 10, 19, 601, 2000 mm are invalid** (Review Focus 1: hand absent after `HAND_LOST_TICKS` of only those); a gap of 80 ticks keeps `hand_present`, 90 drops it; `hand_target_y` at near = bottom, at far = top, midway = middle ±1 px, beyond far = top; `calib_valid({300,200})`, `({100,150})` false and `calib_or_default` returns 50/350 (Review Focus 2).
- [ ] **Step 2: Run tests.** Expected: FAIL (undefined `hand_init`).
- [ ] **Step 3: Implement `hand.c`** (stale readings: `fresh == 0` ticks only age the lost counter).
- [ ] **Step 4: Run tests.** Expected: PASS.
- [ ] **Step 5: Commit** `feat: hand filter and calibration mapping`.

### Task 3: Swipe detector

**Files:** Create `include/swipe.h`, `src/swipe.c`, `tests/test_swipe.c`.

**Interfaces:**
- `typedef struct { ... } swipe_t; void swipe_init(swipe_t*); int swipe_update(swipe_t*, uint16_t light);` returns 1 on the tick a swipe completes.
- Algorithm: baseline = slow average (1/64 per tick, frozen while light < `SWIPE_RECOVER_PCT`% of it). A **swipe** = light falls from ≥ `SWIPE_ARM_PCT`% to < `SWIPE_DROP_PCT`% of baseline within `SWIPE_FAST` ticks, then recovers to ≥ `SWIPE_RECOVER_PCT`% within `SWIPE_RECOVER_MAX` ticks of the drop; it fires on recovery. Then a `SWIPE_COOLDOWN`. Baseline < `SWIPE_MIN_BASE` disables detection. A dip that never recovers (a lamp turning off) is not a swipe, and the baseline re-adapts after `SWIPE_RECOVER_MAX`.

- [ ] **Step 1: Write `test_swipe.c`:** after 200 ticks at 3000, a dip to 1200 for 8 ticks fires exactly once, on recovery; a ramp from 3000 to 1000 over 300 ticks fires never; a step 3000 → 800 that stays fires never, and a swipe 200 ticks later (from the new baseline) fires; two dips 10 ticks apart fire once (cooldown); **constant 0 ± 30, constant 4095 ± 30 never fire** (Review Focus 3); a dip that recovers after 60 ticks fires never.
- [ ] **Step 2–4:** run (FAIL: undefined), implement, run (PASS).
- [ ] **Step 5: Commit** `feat: LDR swipe detector`.

### Task 4: Cave generator with built-in fairness

**Files:** Create `include/cave.h`, `src/cave.c`, `tests/test_cave.c`.

**Interfaces:**
- `typedef struct { int16_t ceil, floor, path; } column_t;` (play-area px: ceiling bottom edge, floor top edge, safe path centre).
- `typedef enum { OB_CRYSTAL_UP, OB_CRYSTAL_DOWN, OB_BUBBLE } ob_kind_t; typedef struct { uint8_t kind, alive; int32_t col; int16_t y0, y1; uint8_t phase; } obstacle_t;` (crystals: fixed y range; bubbles: 10×10 moving between y0 and y1 with a 120-tick period).
- `typedef struct { int32_t col; int16_t y; uint8_t taken; } battery_t;`
- `typedef struct { column_t cols[CAVE_COLS]; obstacle_t obs[16]; battery_t bats[8]; int32_t next_col; rng_t rng; ... } cave_t;`
- `void cave_init(cave_t*, uint32_t seed); void cave_fill(cave_t*, int32_t upto_col);` (generates columns up to `upto_col`, recycling ring slots); `const column_t *cave_col(const cave_t*, int32_t col);` `int cave_zone(int32_t col)` (0/1/2 from `ZONE_CRYSTAL_M`, `ZONE_LAVA_M`); `int cave_gap_at(int32_t col)` (`GAP_START` → `GAP_MIN` over `RAMP_M`); `int cave_bubble_y(const obstacle_t*, uint32_t tick)`.
- Zone 0: walls only. Zone 1 adds crystals (one per 6–12 columns). Zone 2 adds bubbles too. Batteries: one per 20–40 columns, on the path ±10 px.

- [ ] **Step 1: Write `test_cave.c`** over **300 seeds × 2500 columns**: `floor − ceil ≥ GAP_MIN`; `|path[i] − path[i−1]| ≤ PATH_STEP_MAX`; `ceil < path − PASS_HALF` and `floor > path + PASS_HALF`; every crystal and every bubble position over a full period keeps out of `path ± PASS_HALF` in each column it covers; no crystals before column 300 × 16 / 8; same seed → identical columns; ring reuse returns the right column after 10,000 columns.
- [ ] **Step 2–4:** run (FAIL), implement, run (PASS).
- [ ] **Step 5: Commit** `feat: cave generator with a guaranteed safe path`.

### Task 5: The run (drone, scrolling, collisions, shield, score)

**Files:** Create `include/run.h`, `src/run.c`, `tests/test_run.c`; extend `tuning.h`.

**Interfaces:**
- Consumes: Tasks 2–4.
- `typedef struct { cave_t cave; fx_t scroll; fx_t y, vy; uint16_t shield, recharge; uint16_t batteries; uint32_t tick; uint8_t crashed; } run_t;`
- `void run_init(run_t*, uint32_t seed); uint16_t run_step(run_t*, fx_t target_y, int shield_pressed);` returns events `EV_BATTERY 1, EV_SHIELD 2, EV_READY 4, EV_CRASH 8, EV_SMASH 16`.
- `int run_metres(const run_t*); uint32_t run_score(const run_t*); fx_t run_speed(const run_t*);` (`SPEED_START` → `SPEED_MAX` over `RAMP_M`).
- Walls: touching with the shield up clamps the drone inside the gap (no crash); without it, crash. Obstacles: shield destroys (`EV_SMASH`), else crash. A shield press while `recharge > 0` or shield active is ignored, not queued.

- [ ] **Step 1: Write `test_run.c`:** steering moves at most 4 px/tick and settles on the target; speed at 0 m = 24 fx, at 1000 m and 3000 m = 48; flying the path (target = path centre) for 3000 columns never crashes; target at the very top crashes into the ceiling within 200 ticks unless shielded; shield lasts 90 ticks, recharge 360, `EV_READY` fires once; **a press during recharge does nothing and nothing fires when recharge ends** (Review Focus 4); a battery on the path is collected once (+25 score); score = metres + 25 × batteries.
- [ ] **Step 2–4:** run (FAIL), implement, run (PASS).
- [ ] **Step 5: Commit** `feat: the run: drone steering, scrolling, collisions, shield`.

### Task 6: Autopilot and the fairness proof

**Files:** Create `include/autopilot.h`, `src/autopilot.c`, `tests/test_fairness.c`.

**Interfaces:**
- `typedef struct { rng_t rng; int16_t queue[4]; ... } autopilot_t; void autopilot_init(autopilot_t*, uint32_t seed); void autopilot_sense(autopilot_t*, const run_t*, calib_t, sense_t *out);` — aims at the path centre 6 ticks ahead of the drone, converts it to millimetres through the calibration, adds ±4 mm jitter, produces a reading every 2 ticks (`fresh` alternates), delayed by 3 ticks. Light constant 3000, no motion, no boot.
- Used by: the demo (Task 9), the player (Task 11) and this test.

- [ ] **Step 1: Write `test_fairness.c`:** for seeds 1..200: `hand_t` + `run_t` driven only by `autopilot_sense → hand_update → hand_target_y → run_step` (no shield), each run reaches **2000 m** without `crashed`; print the slowest margin found (closest approach to a wall or obstacle, px).
- [ ] **Step 2–4:** run (FAIL: undefined `autopilot_init`), implement, run (PASS). If a seed fails, fix the generator or steering, never the test.
- [ ] **Step 5: Commit** `feat: autopilot and fairness proof over 200 seeds`.

### Task 7: Sound and save data

**Files:** Copy/adapt P6 `sound.h/.c`, `save.h/.c`; tests `test_sound.c`, `test_save.c`.

**Interfaces:**
- `typedef void (*tone_fn)(void *ctx, uint16_t hz);` `sfx_t`: `SFX_NONE, SFX_BOOT, SFX_MOVE, SFX_SELECT, SFX_SHIELD, SFX_READY, SFX_BATTERY, SFX_CRASH, SFX_BEST, SFX_COUNT`. `sound_init/play/tick/set_muted/length` as P6, plus `void sound_set_hum(sound_t*, uint16_t hz)` (0 = off; effects take priority, the hum resumes after).
- Save: magic `"HRSV"`, version 1, `best` u32, `top[5]` u32 (descending), `sound_on`, `hum_on`, `brightness` (0–4), `calib_t calib`, CRC32. `SAVE_BYTES`; `save_defaults`, `save_encode`, `save_decode` (1 = ok; on anything invalid: defaults; an invalid calibration alone is replaced by the default, Review Focus 2; top-5 re-sorted), `int save_record(save_t*, uint32_t score)` returns the rank 0–4 or −1 and updates `best`; `save_crc32`.

- [ ] **Step 1: Write tests:** each effect has notes and a length; muted plays nothing; hum plays between effects; save round-trips; blank, all-0xFF, foreign magic, version 2, truncated, bad CRC → defaults; calibration {300,200} in an otherwise valid save → default calibration, rest kept; `save_record` ranks and drops the 6th score.
- [ ] **Step 2–4:** run (FAIL), implement, run (PASS).
- [ ] **Step 5: Commit** `feat: sound effects with engine hum, and checked save data`.

### Task 8: Sprites, sprite compiler and drawing

**Files:** Copy P6 `tools/spritec.py`, `tools/test_spritec.py`, `include/{sprite.h,draw.h}`, `src/draw.c`, `tests/test_draw.c`, `sprites/font.txt`; create `sprites/{palette.txt,drone.txt,cave.txt,items.txt}`; generate `assets/sprites_gen.c`, `include/sprites.h`.

**Interfaces:**
- Palette (16): transparent, black, white, grey, dark grey, navy, yellow, orange, red, brown, tan, cyan, blue, lime, magenta, steel (P6's set).
- Sprites: `DRONE0`, `DRONE1` (16×10, propellers), `SHIELD` (22×16 ring), `BOOM0–2` (16×16), `BATTERY` (8×10), `CRYSTAL_TIP_UP`, `CRYSTAL_TIP_DOWN`, `CRYSTAL_BODY` (12×8), `BUBBLE` (10×10), `WALL_CAVE`, `WALL_MINE`, `WALL_LAVA` (8×8 tiles), `LOGO` (32×32), `HAND` (16×16 icon for prompts).
- `draw_fill`, `draw_sprite`, `draw_text`, `draw_text_width`, `rgb565`, `strip_t` as P6.

- [ ] **Step 1:** copy the tests (`test_draw.c`, `test_spritec.py`), adjust includes; run them. Expected: FAIL (no sprites yet / spritec path).
- [ ] **Step 2:** write the sprite text files, run `python3 tools/spritec.py sprites components/hover_core/assets/sprites_gen.c components/hover_core/include/sprites.h`, copy `draw.c`.
- [ ] **Step 3:** run host tests and `python3 -m unittest discover -s tools`, plus `spritec.py ... --check`. Expected: all pass, `--check` OK.
- [ ] **Step 4: Commit** `feat: sprites, sprite compiler and strip drawing`.

### Task 9: Game state machine and menus

**Files:** Create `include/game.h`, `src/game.c` (boot, title, run, pause, hand-lost, countdown, results, demo), `src/game_menus.c` (menu, calibrate, scores, settings), `src/game_internal.h`, `tests/test_game.c`.

**Interfaces:**
- `typedef enum { SCR_BOOT, SCR_TITLE, SCR_MENU, SCR_CALIBRATE, SCR_SCORES, SCR_SETTINGS, SCR_RUN, SCR_PAUSE, SCR_HAND_LOST, SCR_COUNTDOWN, SCR_RESULTS, SCR_DEMO } screen_t;`
- `typedef struct { screen_t scr; uint32_t scr_ticks; int8_t cursor; uint16_t dwell; uint8_t armed; hand_t hand; swipe_t swipe; run_t run; autopilot_t pilot; sound_t sound; save_t save; uint8_t save_dirty; uint32_t idle_ticks; rng_t seeds; int8_t last_rank; uint8_t cal_step; int16_t cal_near; uint8_t boot_prev; } game_t;`
- `void game_init(game_t*, const save_t *loaded, uint32_t seed); void game_tick(game_t*, const sense_t*, tone_fn, void *ctx); void game_start_run(game_t*); uint8_t game_brightness_pct(const game_t*);` (20 × (b+1); 10 in the demo). `int game_menu_item_at(const game_t*, int n_items)` (hand height → item, top item = hand high).
- Rules from the design: title hold 1 s → run, swipe/BOOT → menu; menu items Play / Calibrate / Scores / Settings / Back; dwell is armed only after the highlighted item changes or the hand leaves and returns; swipe selects; BOOT backs out; run → `SCR_HAND_LOST` after `HAND_LOST_TICKS`, hand steady `HAND_BACK_TICKS` → `SCR_COUNTDOWN` (180 ticks, a beep per number) → run; BOOT in a run → pause (Resume / Quit); crash → results (≥ 120 ticks, then swipe / BOOT / hand away-and-back → title; 600 → title); 5400 idle ticks in title/menu → demo (autopilot runs, new seed after a crash); motion / hand / BOOT / swipe → title. Calibrate: steady (±10 mm) 90 ticks records LOW then HIGH; span < 100 → retry; saves.

- [ ] **Step 1: Write `test_game.c`** (drive `game_tick` with built `sense_t` sequences): boot → title after the boot time; hand held 60 ticks → `SCR_RUN`; swipe on title → menu; **entering the menu with the hand up and still never selects** (dwell disarmed) but moving to another item and holding 72 ticks does; swipe selects; BOOT backs out; hand gone 90 ticks in a run → `SCR_HAND_LOST`, back 10 ticks → countdown → run after 180; **a swipe during the countdown does not fire a shield once the run resumes** (Review Focus 4); BOOT pauses; crash → results; **no hand during results or the demo never shows `SCR_HAND_LOST`** (Review Focus 5); results with the hand still up stays put until it leaves and returns; 5400 idle ticks → demo, motion → title; calibrate stores 80/320 from steady readings and rejects 150/200; a new best sets `save_dirty`; settings toggle sound / hum / brightness and set `save_dirty`.
- [ ] **Step 2–4:** run (FAIL), implement, run (PASS).
- [ ] **Step 5: Commit** `feat: game state machine, hand-driven menus, calibration, demo`.

### Task 10: Rendering

**Files:** Create `include/render.h`, `src/render.c` (HUD, cave, obstacles, drone, shield, boom), `src/render_menus.c`, `src/render_internal.h`, `tests/test_render.c`, `tests/golden.txt`.

**Interfaces:**
- `void render_strip(const game_t*, int y0, int h, uint16_t *out); uint32_t render_frame_hash(const game_t*);` (FNV-1a over a full frame, as P6).
- HUD: metres (left), battery icon + count (middle), shield meter (right: full bar = ready, draining while on, refilling while recharging). Zone palette swap for walls and background. Dwell: a bar under the highlighted item fills over `DWELL_TICKS`. Calibrate shows a live distance bar and the prompt with the `HAND` icon. Hand-lost and countdown draw over the frozen run.
- Test (P6 pattern): a frame rendered with strip heights 1, 7, 24 and 240 is identical; title, menu, run (each zone), results and calibrate frames differ; 300 ticks are deterministic; goldens for 6 scenes (`--update-golden` regenerates, only after looking at PNGs in Task 11).

- [ ] **Step 1–4:** write the test, run (FAIL), implement, run (PASS; goldens written).
- [ ] **Step 5: Commit** `feat: strip renderer for HUD, cave, menus`.

### Task 11: Laptop: scripted player, shared library, Tk window, previews

**Files:** Copy/adapt P6 `host/{gif,png,script}.{c,h}`; create `host/player.c`, `host/hover_api.c`, `host/hover.py`, `host/hover_input.py`, `host/test_hover.py`, `host/Makefile`, `tests/test_script.c`; create `docs/media/hover-run.gif`.

**Interfaces:**
- Script lines: `ticks hand` with `hand` = millimetres or `-` (none), optional flags `S` (swipe: a light dip on those ticks), `M` (motion), `B` (BOOT). `#` comments.
- `player [--seed N] [--script F | --autopilot --metres M] [--gif F] [--gif-step K] [--png-at T --out DIR] [--hash] [--trace]`; exit 0 = alive at the end (or reached `--metres`), 2 = crashed, 1 = error. `--autopilot` starts a run directly.
- `hover_api.c` → `libhover.so`: `int hv_init(const char *save_path, uint32_t seed); void hv_tick(int dist_mm, int fresh, int light, int motion, int boot); int hv_frame_ppm(uint8_t *out); int hv_brightness(void);` (saves to `save_path` when `save_dirty`).
- `hover_input.py` (pure, testable): `mouse_to_mm(y, height, calib=(50, 350))`, `class SensorSim` (sonar every 2 ticks with ±3 mm jitter; `None` when the pointer is outside the window; swipe = light 3000 → 1200 for 8 ticks; motion 30 ticks; BOOT 3 ticks).
- `hover.py`: Tk window 480×480 (frame zoomed 2×), 60 Hz ticks from a time accumulator (max 4 per redraw), 30 fps redraw, click / Space = swipe, M = motion, Esc = BOOT, save in `~/.hover_run_save`. Laptop sound is out of scope (stated in the README).

- [ ] **Step 1:** write `tests/test_script.c` (parse flags, `-`, comments, errors with line numbers) and `host/test_hover.py` (mapping ends and middle, outside window → `None`, sample cadence, swipe dip shape; a ctypes smoke test loads `libhover.so`, ticks 600 times and gets a 172,815-byte PPM). Run: FAIL.
- [ ] **Step 2:** implement; `make -C host` builds `player` and `libhover.so`.
- [ ] **Step 3:** run all host tests and `python3 -m unittest discover -s host`. Expected: PASS.
- [ ] **Step 4:** PNGs of title, menu, run in each zone, results, calibrate; look at them; regenerate goldens. `player --autopilot --seed 7 --metres 900 --gif docs/media/hover-run.gif --gif-step 3` (under 2 MB, crosses all three zones). Send previews to the owner.
- [ ] **Step 5: Commit** `feat: laptop player, Tk window and previews`.

### Task 12: ESP32 platform layer

**Files:** Copy/adapt P6 `main/{display,buzzer,storage}.{c,h}` (with its review fixes); create `main/{sonar,light,motion}.{c,h}`, `main/Kconfig.projbuild`, `sdkconfig.defaults`; modify `main/main.c`, `main/CMakeLists.txt`.

**Interfaces:**
- `esp_err_t sonar_init(void); void sonar_latest(int16_t *mm, uint8_t *fresh);` — `esp_timer` every 30 ms: if a measurement is still open, report no echo; send a 10 µs TRIG pulse. ECHO GPIO interrupt on both edges stores `esp_timer_get_time()`; width > 25 ms = no echo; mm = width_us × 343 / 2000. Shared state behind a `portMUX` spinlock. `fresh` is 1 once per new result.
- `esp_err_t light_init(void); uint16_t light_read(void);` (adc_oneshot, ADC1, 12 dB attenuation; 3000 constant when the pin is −1).
- `esp_err_t motion_init(void); uint8_t motion_read(void);` (0 when −1). BOOT on GPIO 0 with pull-up, active low.
- Kconfig menu "Hover Run": P6's screen options (Auto SPI mode, invert, offsets, refresh, strip lines, fps, SPI clock), `HR_PIN_TRIG 21`, `HR_PIN_ECHO 35`, `HR_PIN_LDR 34`, `HR_PIN_PIR 39`, `HR_PIN_BOOT 0`, `HR_PIN_BUZZER 22`.
- `main.c`: as P6 (60 Hz loop on core 1, catch-up ≤ 4, 30 fps, saves when `save_dirty`, brightness follows `game_brightness_pct`, log every 5 s with fps / frame / draw / spi wait / stack free / sonar readings per second), seeded from `esp_random()`.

- [ ] **Step 1:** firmware build. Expected: `Project build complete`, no `warning:`.
- [ ] **Step 2:** build again with LDR = −1, PIR = −1, invert off, CS = −1. Expected: clean.
- [ ] **Step 3:** `idf.py size`: app fits the 1 MB partition; ≥ 60 KB DRAM free. `grep -rE "esp_|freertos" components/hover_core` finds nothing.
- [ ] **Step 4: Commit** `feat: ESP32 platform with sonar, LDR, PIR, ST7789 and NVS`.

### Task 13: Docs, CI, final checks

**Files:** Create `README.md` (showcase GIF, parts and prices, wiring with the divider, quick start, how to play, laptop window, tests, limits), `HARDWARE_AND_RUN_GUIDE.md` (wiring diagram, sensor placement: sonar facing up, LDR 15–20 cm to the side, PIR facing the player; flashing; troubleshooting: no hand detected, jumpy drone, false shields, PIR too slow, screen issues from P6), `VERIFY_ON_HARDWARE.md`, `CONTRIBUTING.md`, `.github/workflows/ci.yml` (P6's, with `make -C host`, the Python tests and an autopilot replay to 300 m; firmware artifact `hover_run.bin`).

- [ ] **Step 1:** run everything: host tests, Python tests, `--check`, host build and the autopilot replay, firmware build. Expected: all pass, no warnings.
- [ ] **Step 2: Commit** `docs: README, hardware guide, verification checklist and CI`.
- [ ] **Step 3: Final review** by a fresh reviewer against `docs/design.md`; fix Critical and Important findings test-first; commit `fix: review findings`.
