# What is in the Leaf kit?

Open [the illustrated guide](Leaf-Build-Guide.pdf) or [the copyable commands](BUILD-LEAF.md) first. Paths are relative to this folder.

| Item | Purpose |
| --- | --- |
| `leaf.sh` | Mac helper for checksums, USB port listing, backup, explicit firmware upload and a local companion build. Run `zsh leaf.sh help`. |
| `firmware/` | Ready-to-use output for the **bare Waveshare ESP32-S3-Touch-LCD-1.28** with 16 MB flash. Use the four parts together. |
| `Leaf/` | Arduino sketch, gesture logic, display renderer, activities, reminders, direct Wi-Fi and generated website header. |
| `companion/` | Swift source, Info.plist and bundled font for Leaf Desk. The helper adds your USB port to the built app. |
| `web/` | HTML, CSS, JS, icons and WebAssembly for the browser. Leaf Desk or the board serves these. |
| `mobile/iOS/` | Xcode project for iPhone and WidgetKit. Local signing is needed for a physical phone. |
| `mobile/Android/` | Android Studio project and app widget. `mobile/builds/Leaf-Android.apk` is a local test build. |
| `mobile/shared/` | Native browser bridge shared by both mobile projects. See [phone builds](mobile/README.md). |
| `stand/fit-check/` | Three-dot gauge for a low-cost fit check. |
| `stand/` and `stand/alternative/` | One tall stand for straight USB-C or one compact stand for a rear-facing elbow. Use 3MF for Bambu Studio, STEP for CAD, STL for a mesh. See [assembly](stand/README.md). |
| `stand/*.py` | Parametric models and fit analysis. |
| `web/icon.png` | Leaf app icon. All graphics required for the build are included. |
| `previews/` | [Offline gallery](previews/Leaf-gallery.html), scene stills, sample videos and stand renders. Keep the folder layout for gallery links. |
| `tools/` and `tests/` | Packaging, web, print and compile scripts plus local checks. `tests/fixtures/` contains the reference fit ring for comparisons. Print from `stand/`. |
| `README.md` and `DEVELOPMENT.md` | Controls and day-to-day use, plus [rebuilding from source](DEVELOPMENT.md). |
| `SHA256SUMS` | SHA-256 inventory of every supplied file other than the manifest itself. Run `zsh leaf.sh verify` before editing. |

## Firmware layout

The setup helper supplies these offsets automatically. See the [esptool command reference](https://docs.espressif.com/projects/esptool/en/latest/esp32s3/esptool/basic-commands.html).

| File in firmware/ | Flash address | Source |
| --- | --- | --- |
| `Leaf.ino.bootloader.bin` | `0x0` | Arduino ESP32 2.0.12 bootloader |
| `Leaf.ino.partitions.bin` | `0x8000` | app3M_fat9M_16MB partition table |
| `boot_app0.bin` | `0xe000` | ESP32 2.0.12 boot selection data |
| `Leaf.ino.bin` | `0x10000` | Leaf firmware and direct-mode site |

The software toolchains, printer software and device-specific credentials are separate. The app is built locally. The kit contains no personal flash backup, saved calendar events, pairing secrets, private signing keys or pre-signed iPhone installation. The optional Android test APK uses the local test certificate. Install dependencies using the linked instructions.

## Credits

- The stand derives from [chiptronCZ’s 2.1-inch design](https://www.printables.com/model/1792969-pouzdro-pro-kulaty-waveshare-21-displej-s-esp32-s3/files). The Leaf revision uses a new seat, sprout, body and cable channel. The stand files retain [CC BY-NC-SA 4.0](https://creativecommons.org/licenses/by-nc-sa/4.0/).
- [Open-Meteo](https://open-meteo.com/) supplies the optional forecast for a user-selected area. [Arduino-ESP32 2.0.12](https://github.com/espressif/arduino-esp32/tree/2.0.12) and [TFT_eSPI](https://github.com/Bodmer/TFT_eSPI) support the hardware. See [the TFT_eSPI license](licenses/TFT_eSPI.txt).
- [Gaegu Bold license](companion/Fonts/OFL.txt) and [Android QR decoder notice](mobile/Android/app/src/main/assets/THIRD-PARTY.txt) are included with their assets.
