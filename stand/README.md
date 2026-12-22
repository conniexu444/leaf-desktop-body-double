# Leaf stand · revision 3

**The printed three-dot test ring fit the project board.** For a straight USB-C plug, open [the full-size Leaf stand](Leaf-A1-mini.3mf). Choose [Compact Leaf](alternative/Leaf-elbow-A1-mini.3mf) only with a rear-facing elbow. Both projects use the same 39.4 mm board opening.

The previous stand let the display settle low in its opening. This version moves the round wall inward by 0.60 mm per side and adds two short guides behind the glass at the lower shoulders of the circuit board. The bottom flat stays 22.60 mm below the centre to preserve USB-C and ribbon clearance. The opening is 42.30 mm from the top to the flat, measured below the bevel. The outer dimensions, sprout, 20° tilt and concealed cable routes are unchanged.

## Check the fit

If the three-dot ring already fits, skip to the stand. For a different board or printer, the [test ring](fit-check/Leaf-fit-check-A1-mini.3mf) takes about 15 minutes and 4.5 g of PLA on an A1 mini.

1. Open the fit check as a **project** in Bambu Studio. Keep it flat, beveled side up, at **100%**. It prints without support or brim. The four small inside pads are part of the design.
2. When it cools, lift the ring off the plate. Hold the ring in the air with its **beveled side toward you** and the **three dots at the top** and the **flat end at the bottom**. The electronics need space behind it.
3. Unplug the board. Point the USB-C socket down, screen facing you. Guide it straight in, electronics first, while keeping the glass parallel with the rim. Support the board by the edges and stop at the four pads.
4. If it binds, stop before pressing on the glass. Check for a stray strand, a seam bump or debris. If it still sticks, a photo of the contact point and the printed width just below the bevel will help locate the obstruction. Keep the board disconnected until it is mounted. The gauge is only for checking fit.

The ring and stand share the front profile, bevel, lower guides and pad positions. The ring has an open back. The stand adds the rear wall and cable passage. The two parts print in different orientations, so support cleanup and surface finish can affect the final fit.

| Fit ring, flat end down | Full stand after removing supports |
|---|---|
| ![Fit ring with the four permanent seating pads](../previews/Leaf-fit-check.png) | ![Stand with the pocket and cable channel clear](../previews/Leaf-empty.png) |

## Choose one stand by plug shape

| Plug | Bambu Studio project | Width × depth × height | Material and estimated time |
|---|---|---|---|
| Straight USB-C | [Leaf](Leaf-A1-mini.3mf) | 46.8 × 65.3 × 103.8 mm | 45.1 g · 2 h 24 min |
| Right-angle USB-C pointing toward the back | [Compact Leaf](alternative/Leaf-elbow-A1-mini.3mf) | 46.8 × 53.3 × 73.8 mm | 31.2 g · 1 h 47 min |

Reopen the updated file from this folder if you already have an older plate open. The three dots identify the test ring only. The finished stand has a smooth rim. The taller version gives a straight USB-C plug room to turn toward the back. The compact version needs a rear-facing elbow.

| Straight USB-C | Right-angle USB-C |
|---|---|
| ![Straight plug stand](../previews/Leaf-stand.png) | ![Compact stand](../previews/Leaf-elbow-stand.png) |
| ![Straight plug rear](../previews/Leaf-back.png) | ![Compact rear](../previews/Leaf-elbow-back.png) |

## Print and assemble

- Open the 3MF as a **project**. Keep the supplied orientation and 100% scale. The projects use the A1 mini, Bambu PLA Basic, a 0.4 mm nozzle and a textured PEI plate. If your hardware differs, select the matching profile and re-slice.
- The stands use 0.16 mm layers, 3 walls, 5 top and 4 bottom layers, 16% gyroid infill, a 4 mm outer brim and snug normal support. Printer chime commands are omitted. Leave traditional timelapse off. Review the plate before printing.

1. With the stand empty, remove the brim and the thin ribbed support material, including the material across the centre and near the side walls. **Keep the four short solid pads** near the 2, 4, 8 and 10 o’clock positions and **the two tapered guides** on the lower diagonals. Check that the two rear button holes, centre access hole and underside tunnel are clear.
2. Disconnect the cable. Hold the board parallel to the opening with the glass outward and USB-C at the bottom. Lower the electronics into the stand from the front. Check that the PCB edge rests on the pads, the rear buttons align with the holes, and the flex and components are clear.
3. Support the board by its edges. Feed the connector up from underneath along the tilt and guide it into the socket. The elbow cord should point toward the rounded back of the base. Avoid carrying the board’s weight on its socket.
4. Lay the cord in the underside channel with a little slack and bring it out the back. Check that the stand rests flat. Reconnect power. If needed, use the phone’s connection button to adjust screen rotation.
5. To remove the board, disconnect the plug first. Support the display in your palm and gently tilt the stand forward. Keep tools away from the glass, exposed electronics and ribbon.

## Fit assumptions and verification

The target is the **bare Waveshare ESP32-S3-Touch-LCD-1.28** with the exposed blue PCB. The [front drawing](https://www.waveshare.com/img/devkit/ESP32-S3-Touch-LCD-1.28/ESP32-S3-Touch-LCD-1.28-details-size-1.jpg) shows 38.51 mm glass. The [rear drawing](https://www.waveshare.com/img/devkit/ESP32-S3-Touch-LCD-1.28/ESP32-S3-Touch-LCD-1.28-details-size-2.jpg) shows the two lower flats and USB-C socket.

The printed revision 3 ring passed its physical fit check. Both stand projects match its opening, bevel, lower guides and four pad positions. The complete stand's rear clearance and cable routing have only been checked digitally.

The complete insertion path cleared the three exported STEP solids with 0.30 mm added around the modeled board. The four stops begin 6.8 mm behind the front rim. The fit check is 8.6 mm thick. Both stand models also passed continuous digital checks for plug insertion from underneath and a 5 mm round cord. The straight plug envelope was 16 × 9 mm, extending 27.8 mm below the socket with a 14 mm cord bend radius. The elbow was 15.2 mm wide and extended 12 mm below the socket. Long strain reliefs, braided cords and sideways elbows may require different geometry.

Each folder also contains STEP and STL files. The [development notes](../DEVELOPMENT.md#printed-enclosure) cover export, clearance, slicing and independent checks of the 3MF measurements and profile.

## Credit

This model adapts the proportions of [chiptronCZ’s original 2.1-inch round stand](https://www.printables.com/model/1792969-pouzdro-pro-kulaty-waveshare-21-displej-s-esp32-s3/files). The 1.28-inch design has a new body, board seat, sprout and concealed cable path. Stand design files retain the reference’s [CC BY-NC-SA](https://creativecommons.org/licenses/by-nc-sa/4.0/) attribution and terms.
