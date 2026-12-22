# Build Leaf

A round touchscreen desk pet that follows your local day. This guide covers the **bare Waveshare ESP32-S3-Touch-LCD-1.28**, the one-piece revision 3 stand and the Mac companion. The phone controller works in a browser.

[Kit contents](FILES.md) · [Print the illustrated guide](Leaf-Build-Guide.pdf)

**Already have Leaf running?** Go straight to [printing](#4-print-one-stand) or [pairing](#6-pair-a-phone). To switch from a fixed-city version to local time, update the firmware and Mac companion together.

**Starting fresh?** Unzip **Leaf-Build-Kit.zip** on your Mac. Run all commands below inside the extracted **Leaf-Kit** folder, which contains `leaf.sh`. The kit lets you choose your USB port. If you share Leaf, send the original ZIP. Keep your own build folder, QR codes, flash backups and calendar screenshots private.

![Spring, summer, autumn and winter](previews/Leaf-seasons.png)

## 1. Gather supplies

| Qty | Item | What to check |
| --- | --- | --- |
| 1 | [Waveshare ESP32-S3-Touch-LCD-1.28](https://www.waveshare.com/product/esp32-s3-touch-lcd-1.28.htm) | [SKU 25098 and specifications](https://docs.waveshare.com/ESP32-S3-Touch-LCD-1.28). Exposed blue PCB, USB-C at bottom, round 240 × 240 touch LCD, 16 MB flash, 2 MB PSRAM. Avoid the cased B model, non-touch model and 2.1-inch board. |
| 1 | Flexible USB **data and power** cable | USB-C device end. Pick the computer end to match your Mac or add a data-capable adapter. Choose a straight plug for the tall stand. See [plug clearances](#4-print-one-stand) before buying. |
| 1 | Mac with a free USB connection | This path uses macOS 14 or later, current Apple command line tools and Python 3.10+. The development setup used Apple silicon and macOS 26. Keep the Mac awake and online for live sync. |
| 1 | Phone for remote control | iPhone or Android with a camera and browser. Use the same trusted local Wi-Fi as the Mac. Native apps and widgets are optional. |
| 1 | Optional print setup | Bambu Lab A1 mini, 0.4 mm nozzle, textured PEI plate, [Bambu Studio](https://github.com/bambulab/BambuStudio/releases), Bambu PLA Basic. Allow about **60 g** for the ring and one tall stand with margin. A print service can use the same files. |
| 1 each | Optional cleanup supplies | Small flush cutters or needle-nose pliers for thin supports, eye protection and a soft work mat. Calipers help diagnose a tight opening. |
| 1 | Optional USB wall supply | For standalone use after flashing. Direct phone mode has no live Mac calendar feed. |

The board includes the display, touch sensor, USB interface and processor. Assembly needs no soldering, jumper wires, separate display, battery, adhesive or mounting screws. The printed stand is optional.

## 2. Set up the Mac and identify the board

1. Use a local folder, such as Downloads. If you use the default location, run `cd "$HOME/Downloads/Leaf-Kit"`. Otherwise type `cd ` in Terminal, drag in the **extracted folder** and press Return. Keep this Terminal tab open through setup.
2. Run `xcode-select -p`. If missing, run `xcode-select --install` and finish the [Apple tools installation](https://developer.apple.com/documentation/xcode/installing-the-command-line-tools/) before continuing. Check `python3 --version` and install [Python for macOS](https://www.python.org/downloads/macos/) if needed. Python 3.12 works for this guide.
3. Run these from the kit folder. Stop on errors. Verify before editing or regenerating any files. The virtual environment keeps [esptool](https://docs.espressif.com/projects/esptool/en/latest/esp32s3/installation.html) local to the kit.

```zsh
zsh leaf.sh verify
python3 -m venv .venv
.venv/bin/python -m pip install 'esptool>=5,<6'
```

4. Quit Leaf Desk via the menu-bar leaf and close all serial monitors. Run `zsh leaf.sh ports` **with the board unplugged**, then again **with it connected**. The new line is the board. If uncertain, disconnect it and check which line disappears. Do not guess. The list command only displays names.
5. In the same Terminal tab, run the next line, **paste that entire new path when prompted** and press Return. It usually starts with `/dev/cu.usbmodem` or `/dev/cu.wch`.

```zsh
read -r "PORT?Paste the new USB path and press Return > "
```

Check it with `echo "$PORT"`. Repeat the read step after opening a new Terminal tab. Keep the device out of the stand for the first test.

## 3. Install Leaf and test it on the desk

**For a new board or deliberate firmware update only.** Flashing replaces the bootloader, partition table, boot selection and app, restarts the board and may affect saved data. The installer makes no full-chip erase. Verify the exact board first. Back up anything you want to keep. Never flash a board with unknown security settings or a different model using these images.

1. To save the current flash, run `zsh leaf.sh backup "$PORT"`. This reads the connected board and can restart it. The helper prints a private folder under your home directory and checks that `board.bin` is 16,777,216 bytes. Keep that file private and separate from this kit. Stop if the backup fails or the size differs.
2. Use the supplied firmware with the following command. Read the displayed target. Type **FLASH** only for the intended board or press Return to cancel.

```zsh
zsh leaf.sh flash "$PORT"
```

3. Wait for esptool to verify the written data and return without error. Keep USB connected throughout. Leaf should appear on the round display. If needed, tap RESET once. Tap Leaf for a hop. Swipe either way to the timer, then continue in the same direction to the clock and home.
4. For live weather, calendar and normal phone pairing, build and launch the companion on this Mac. If the board already runs Leaf and only the Mac is new, you can skip the flash and start here after selecting the port.

```zsh
zsh leaf.sh desk "$PORT"
open "Leaf Desk.app"
```

5. Allow Local Network access if asked. The menu-bar leaf should say **Leaf is connected**. Select **Open Leaf** or open [the controller on this Mac](http://127.0.0.1:8787/). Tap **Pet**. The board should hop. The Mac app includes the website. You do not need separate hosting.

The companion stores its selected port in the locally built app bundle. Rebuild that app if the port changes. Quit the running copy first. Only one copy should use the USB port and TCP port 8787. After restarting the Mac, reopen Leaf Desk.

## 4. Print one stand

The **39.4 mm** opening fits the bare board design. Both stands have a sprout, a 20° tilt and a concealed cable path. The ring checks fit only. It does not become part of the stand.

| Project | When to use it | Estimated PLA / time | Size in mm, width × depth × height |
| --- | --- | --- | --- |
| [Three-dot gauge](stand/fit-check/Leaf-fit-check-A1-mini.3mf) | First print for a new board or printer | 4.5 g / 15 min | 8.6 thick |
| [Tall stand](stand/Leaf-A1-mini.3mf) | Standard straight USB-C plug | 45.1 g / about 2 h 24 min | 46.8 × 65.3 × 103.8 |
| [Compact stand](stand/alternative/Leaf-elbow-A1-mini.3mf) | Right-angle USB-C plug exiting toward the **back** | 31.2 g / about 1 h 47 min | 46.8 × 53.3 × 73.8 |

**Plug clearances.** Models were checked digitally with a 5 mm round cord. The straight plug was 16 × 9 mm, projecting 27.8 mm below the socket with a 14 mm bend radius. The elbow was 15.2 mm wide and projected 12 mm. Check stiff strain reliefs, braided cables and elbow direction. The complete stand and cable still need a physical fit check.

**In Bambu Studio**, open each 3MF as a **project**. Keep its orientation and **100% scale**. Confirm the printer, nozzle, plate and PLA Basic. Re-slice, inspect the preview and leave traditional timelapse off. Time and material vary by profile. Use the operating instructions for your own printer.

1. Print the ring flat, bevel up, without supports or brim. Let it cool, lift it off the plate and hold it in the air with three dots up, bevel toward you and flat edge down.
2. With USB **disconnected**, hold the board by its edges, screen facing you and socket down. Slide the electronics straight in from the front. The rim and glass stay parallel. Stop at the four pads. If it binds, stop and check for a seam, debris or the wrong part. Never force the glass. Remove the board after testing.
3. Print only the matching full stand. Use 0.16 mm layers, 3 walls, 5 top and 4 bottom layers, 16% gyroid infill, a 4 mm outer brim and normal snug supports. The finished stand has a smooth rim. Its design has no three dots.

## 5. Seat the board and hide the cable

[See the illustrated assembly and model credits](stand/README.md) · [Empty seat](previews/Leaf-empty.png) · [Rear exit](previews/Leaf-back.png)

1. Let the print cool. With the board out, remove the brim and thin ribbed support material. Keep the **four solid stops** at roughly 2, 4, 8 and 10 o’clock and the two lower tapered guides. Clear the rear button holes, center opening and underside tunnel.
2. Unplug the board. Insert from the front as in the ring test. Confirm the PCB rests evenly, the ribbon is free and the buttons line up with the holes.
3. Support the board by its edges. Feed the USB-C plug up from underneath along the tilt. Insert it gently. Lay the cord in the base channel with slack, exiting the rounded rear. Keep the weight off the USB socket. The base should sit flat without a pinch.
4. Connect power. Recheck touch. Adjust **Paired → Rotation** if needed. To remove, disconnect the plug first, support the display in your palm and gently tilt the stand forward. Keep tools away from the glass and ribbon.

## 6. Pair a phone

**With the Mac.** Keep USB connected. On the same trusted Wi-Fi, choose **Pair a phone** from the Mac menu or hold the round screen about two seconds. Scan the QR with the phone camera to open the website, or choose **Scan code** in an installed Leaf app. The on-board QR closes after a minute or a tap. Confirm **Paired**, then tap **Pet** to check the real display.

The loopback address `127.0.0.1` works on the Mac only. The QR supplies the controller address and a private pairing key. Pairing uses local HTTP. Keep the link and QR private. Use **Forget paired phones** in the Mac menu to revoke existing links. If the Mac address changes, pair again.

**Without the Mac.** Supply USB power. After about 20 seconds without Mac sync, hold the display. Scan the first code with the phone camera to join Leaf’s Wi-Fi. Stay connected even if the phone reports no internet. Scan the second code for controls. **Direct** uses your phone’s clock. Weather is optional and needs an internet connection. This session ends after five minutes without controller requests or when Mac clock sync resumes. Return to home Wi-Fi and rescan the Mac code to switch back.

**Optional phone builds.** [Mobile source and build instructions](mobile/README.md) cover the iOS 17+ Xcode project, Android 8+ Studio project, local test APK and square widgets. A physical iPhone needs signing for both targets with a common App Group. Use Xcode Simulator to test locally. The browser works without signing. Widgets require the installed native app.

## 7. Set up the day and check your build

### Local clock and optional weather

The kit has no preset city. The clock, reminders and calendar use your Mac’s time zone. In Direct mode the phone supplies local time. Leaf starts in daylight until the first clock sync. Power loss clears the running timer and loaded schedule. Reconnect to reload the day.

**Keep weather off** to use a sample sky with daylight from 6 AM to 6 PM. The clock, timer, reminders and calendar work without a weather location. The tree uses a fixed seasonal art cycle with spring in March, summer in June, autumn in September and winter in December.

**For a local forecast**

1. Open the [controller on the Mac](http://127.0.0.1:8787/) and choose **Paired → Weather area**. With no Mac, use **Direct → Weather area** on your phone.
2. Choose a nearby town in your time zone. Use a public town center on a map. Enter its latitude and longitude in decimal degrees, with negative values for south or west. Skip your home address and precise location.
3. Choose **Use weather**. Leaf rounds the coordinates to one decimal place and sends them to [Open-Meteo](https://open-meteo.com/en/docs) for weather, sunrise and sunset. No GPS permission is needed. Updates run about every 15 minutes. Reopen settings to check the forecast.
4. The Mac saves the rounded area in local preferences. Direct mode remembers it only for the session. Choose **Weather area → Turn off weather** to clear it. When sharing, use the unopened ZIP so your own local settings stay separate.

### First checks

- **Timer.** Set 00 hours, 00 minutes, 10 seconds on the phone. Tap **Start timer**, pause and resume by tapping the countdown, then watch the silent finish. **Garden** adds a flower for each completed timer. **Breathe** starts a one-minute animation.
- **Water and breaks.** In **Drink**, choose **Remind me now**. After drinking, tap the question on the display or choose **I drank**. It waits for confirmation. Set the interval and daily hours, then save. **Water** showers Leaf. **Breaks** has a separate schedule and a 15-second preview.
- **Meetings.** First check your calendars appear in Apple Calendar on the Mac. Open [Calendar settings on this Mac](http://127.0.0.1:8787/#calendar), choose **Connect Apple Calendar** and allow Full Access. Leaf Desk only reads calendars. Select calendars under **Meeting alerts**, choose 1, 5, 10, 15 or 30 minutes and choose **Save calendar**. Use **Preview alert** to test the sign without a real event. Verify actual sync with a timed event today under **Show clock**. Tap a segment on the board for details. Tap empty space to change half-days.
- **Tasks.** Choose a calendar under **Follow my day**. Leave it unchecked under **Meeting alerts** for quiet activities, then save. Try a timed event named `Work #work` or `Gym #gym`. Check **Preview activities → Try on Leaf** on an idle board. See [all ten activities](README.md#follow-my-day). A preview checks graphics only. Real events require the selected calendar.
- **Limits.** Up to 32 timed events load for the current local day. All-day, declined and canceled events are skipped. The Mac sends title artwork over USB. Paired phones can see selected calendar names and timing. The Mac needs to be awake to send edits, tomorrow’s events and fresh weather. Already loaded reminders can run while the board stays powered.

## Troubleshooting

| Symptom | Check first |
| --- | --- |
| No new port | Try a known data cable directly into the Mac. Check the exact model and the [Waveshare CH343 and download-mode notes](https://docs.waveshare.com/ESP32-S3-Touch-LCD-1.28). |
| Upload will not connect | Quit Leaf Desk and any monitor. Recheck the port. Hold BOOT, press and release RESET, then release BOOT. Recheck the port and retry with `LEAF_BAUD=115200 zsh leaf.sh flash "$PORT"`. Reset once after completion. |
| Blank display or no touch | Confirm the 1.28-inch touch board, 16 MB firmware, brightness and power. Test outside the stand. Check the ribbon is unobstructed. |
| Waiting for USB | Confirm the board port still matches. Quit other readers. Rebuild the companion for the current port and reopen it. |
| Phone offline | Rejoin the same private Wi-Fi, avoid guest isolation, check Local Network permission and scan a fresh code. Close any duplicate app using port 8787. |
| Empty clock | Check System Settings → Privacy & Security → Calendars → Leaf Desk. Verify a timed event today, the selected calendar and the displayed half-day. Allow about a minute for sync. |
| Tight opening or rocking base | Stop. Check revision 3, scale, support residue and plug direction. Try the fit ring. A thicker cable can lift the base. Leave the four pads intact. |

## Files and rebuilding

The kit includes a printable guide, `FILES.md`, `SHA256SUMS`, the four firmware images, source, web assets, Mac app builder, phone projects, stand CAD, print projects and previews. The [development notes](DEVELOPMENT.md) cover custom builds.

