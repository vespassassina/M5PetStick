# Stickagotchi
A small creature on a pixel island, for the M5StickC Plus2.

- Test: `test/run.sh`
- Preview on the Mac: `sim/run.sh` (writes `sim/out/*.png`)
- Build: `. ~/esp/esp-idf-v6.1.1/export.sh && idf.py set-target esp32 && idf.py build`
- Once per clone: `git config core.hooksPath .githooks`

Buttons: A (front) feed, B (side) pet. Hold A+B 3 s for a new egg.
On the egg screen: B picks, A hatches.
