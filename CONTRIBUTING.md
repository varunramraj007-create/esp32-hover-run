# Contributing

1. **Run the host tests first:** `make -C tests` (Ubuntu or WSL). They need no board, and
   they include the fairness flight over 200 caves.
2. **Keep the game core hardware-free.** Hand filtering, swipes, the cave, flight, menus,
   sound, save data and drawing go in `components/hover_core/` (pure C11, no `esp_` or
   FreeRTOS headers), with a test in `tests/`. Write the test first. Only pins, timers, the
   ADC, SPI, LEDC and NVS belong in `main/`.
3. **Tuning lives in one place:** `components/hover_core/include/tuning.h`. Its static
   asserts stop the cave from being made unfair (path speed against drone speed, gap against
   crystal size). If you change speeds or gaps, `test_fairness` must still pass.
4. **Never trust sensor values.** Distances outside 20–600 mm mean "no hand"; a dark or
   saturated light sensor must never produce a swipe. Add a test for any new sensor input.
5. **Build without warnings:** `idf.py build` must not print any `warning:` lines, also with
   the LDR and PIR pins set to `-1`.
6. **Changing art?** Edit `sprites/*.txt` and run `tools/spritec.py` (CI checks the generated
   files are fresh). If a frame changes on purpose, look at the PNGs from
   `make -C host previews`, then run `tests/bin/test_render --update-golden`.
7. **Keep the art original.** No sprites, names or music copied from other games.
8. **If you change a pin, a gesture, a menu or a setting, update `README.md`** and the
   hardware guide in the same pull request.
9. **Never trust stored data:** anything read from NVS goes through `save_decode`, which
   checks the magic number, version and CRC, and replaces a bad calibration with the default.
10. Commit messages: `feat: ...`, `fix: ...`, `docs: ...`, `test: ...`, `ci: ...`.
