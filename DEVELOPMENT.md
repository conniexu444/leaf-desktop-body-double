# Building from source

For the first build, follow [BUILD-LEAF.md](BUILD-LEAF.md). The four supplied files in `firmware/` let you skip Arduino entirely. Run `zsh leaf.sh verify` on a fresh copy. File checksums refer to the original kit. Keep a second clean copy if you plan to modify it.

## Firmware

Use the versions used for the kit. Install [Arduino CLI](https://docs.arduino.cc/arduino-cli/installation/) (tested with 1.5.1). If you already use Homebrew, run `brew install arduino-cli`. Install the pinned board core and display library with the [Espressif stable index](https://docs.espressif.com/projects/arduino-esp32/en/latest/installing.html). These commands change your Arduino installation. Use an isolated Arduino configuration if other projects need different versions.

```zsh
INDEX=https://espressif.github.io/arduino-esp32/package_esp32_index.json
arduino-cli core update-index --additional-urls "$INDEX"
arduino-cli core install esp32:esp32@2.0.12 --additional-urls "$INDEX"
arduino-cli lib update-index
arduino-cli lib install "TFT_eSPI@2.5.34"
zsh tools/board.sh
```

The last step regenerates `Leaf/Site.h` from `web/` and compiles into `build/leaf-board/`. It never uploads. It uses the ESP32-S3 Dev Module, 16 MB flash, QSPI PSRAM and `app3M_fat9M_16MB`. The core provides `qrcode.h`. The GC9A01 display build flags are per-project. Leave your global TFT configuration alone. The integrated display uses MOSI 11, MISO 12, SCLK 10, CS 9, DC 8, reset 14 and backlight 2. Touch uses SDA 6, SCL 7, reset 13 and I2C address 0x15. Check the [board pinout](https://docs.waveshare.com/ESP32-S3-Touch-LCD-1.28). No hand wiring is required.

Only after reviewing the backup and upload steps in [the guide](BUILD-LEAF.md#3-install-leaf-and-test-it-on-the-desk), select your port, close Leaf Desk and run `zsh leaf.sh flash "$PORT" built` for your **new** binaries. Without `built` the helper always uses the supplied kit binaries. Both paths use the supplied `boot_app0.bin` for ESP32 core 2.0.12.

## Renderer, controller and Mac app

Changes to `Leaf/Scene.cpp`, `Leaf/Scene.h`, `Leaf/ActivityArt.h` or `tools/canvas.cpp` require rebuilding `web/leaf.wasm`. The kit includes a compiled copy. For changes, install Zig locally and run the bridge.

```zsh
python3 -m pip install --target build/wasm-tools ziglang==0.14.1
zsh tools/web.sh
```

After a web or renderer change, run the next steps with a port selected as in the guide. Quit any running copy of Leaf Desk before rebuilding. The commands compile and package locally. They do not install on the board or phone.

```zsh
python3 tools/pack_apps.py
zsh tools/board.sh
zsh leaf.sh desk "$PORT"
```

The Mac helper embeds your port in `Leaf Desk.app/Contents/Info.plist` during the local Swift build. It uses ad hoc signing. A Mac privacy prompt may recur. Follow [the mobile notes](mobile/README.md#rebuild) for optional native app builds. Both mobile projects contain the offline web UI and matching widget catalog. `tools/package_phones.sh` expects your own compiled app outputs and a locally built Mac app for its tests.

## Local checks

These checks need neither a board nor calendar access.

```zsh
mkdir -p build/checks
clang++ -std=c++17 -O2 tests/logic.cpp Leaf/Scene.cpp -o build/checks/logic
clang++ -std=c++17 -O2 tests/routines.cpp -o build/checks/routines
clang++ -std=c++17 -O2 tests/motion.cpp -o build/checks/motion
build/checks/logic
build/checks/routines
build/checks/motion
python3 tests/check_plate.py
```

## Printed enclosure

The three print projects are ready for Bambu Studio. [Assembly, fit and credit](stand/README.md) cover the revision 3 opening. Editing the CAD is optional. To regenerate, use a separate copy and Python 3.12 in an isolated environment. These commands overwrite the working copy’s stand outputs. The slice script expects Bambu Studio in /Applications. Inspect your new plate before printing. The original test ring in `tests/fixtures` preserves the reference geometry.

```zsh
python3 -m venv .cad
source .cad/bin/activate
python3 -m pip install cadquery==2.6.1 trimesh==5.2.5 numpy
python3 stand/stand.py
python3 stand/fit.py
zsh tools/slice.sh
python3 tests/check_plate.py
python3 tests/stand_geometry.py
```

For optional product renders, install `mitsuba==3.9.1` in the CAD environment and run `python3 tools/stand_render.py 950 136` after exporting. `python3 tools/pack_stand.py` creates a separate stand-only ZIP. Specific cable and board tolerances still need a physical check.
