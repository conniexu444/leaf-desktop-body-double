# Leaf

**Building Leaf?** [Step-by-step guide and supplies](BUILD-LEAF.md) · [Printable guide](Leaf-Build-Guide.pdf) · [File inventory](FILES.md)

A pixel desk pet for the Waveshare ESP32-S3-Touch-LCD-1.28. Leaf moves through a small garden on the round 240 × 240 display. The iPhone app, Android app and mobile website share the board's renderer. Leaf Desk, the Mac menu-bar app, sends optional weather and selected Apple Calendar events over USB.

[Open on this Mac](http://127.0.0.1:8787/) · [Pair a phone](http://127.0.0.1:8787/#pair) · [Phone apps](mobile/README.md) · [Square widgets](mobile/README.md#square-home-screen-widgets) · [Watch the demo](previews/Leaf.mp4) · [Print the stand](stand/README.md)

![Spring blossoms, summer leaves, autumn colors and a winter cardinal](previews/Leaf-seasons.png)

The firmware lives in the ESP32's flash. The board draws the garden, reads touch, runs timers and follows the schedule already loaded into memory. As long as the board has power, these keep working when the Mac sleeps. Leaf Desk sends small updates over USB for weather, local time and calendar edits. The current schedule needs to reload after a power cycle.

## Pair in a minute

1. Connect the board by USB. Open **Leaf Desk.app** in this folder if the leaf icon is missing from the Mac menu bar. Keep the Mac awake and allow local network access if prompted.
2. Join the same Wi-Fi as the Mac. Choose **Pair a phone** from the menu-bar leaf, or hold the round touchscreen for about two seconds. Scan the QR with the phone camera to open the website, or use **Scan code** inside the [Leaf apps](mobile/README.md). The board QR closes after a minute or a tap.
3. Tap Leaf, try Water or Breeze, or start a timer. **Paired** shows the brightness, rotation and sunrise and sunset when weather is active. If the Mac changes address, scan again.

The paired controller runs on your local network over HTTP. Use trusted Wi-Fi. Anyone with a working pairing link can control Leaf. **Forget paired phones** in the menu-bar app changes the key. The key is kept in Mac preferences and the paired browser. It is never sent to the forecast service.

## Touch and swipe

| Gesture | Result |
| --- | --- |
| Tap Leaf | A little hop and floating hearts, wake from a nap or end an activity preview |
| Swipe left **or** right from Leaf | Show the timer |
| Keep swiping in the same direction | Schedule clock, then home |
| Reverse direction | Back one page |
| Tap the timer | Start, pause or resume. First use is 25 minutes. After that it remembers the last duration until power is lost |
| Tap a colored event | Show its title and start time on the physical display |
| Tap empty clock space, sun or moon | Switch between the morning and afternoon halves of the day |
| Tap a meeting sign | Dismiss it |
| Tap the water question after drinking | Confirm the drink and return to the previous screen |
| Tap during Breathe or Garden | Return to Leaf |
| Hold the round screen | Pair a phone |

You can also swipe across the scene on the phone. Use **Timer** to enter hours, minutes and seconds, from one second through 24 hours. Leaf shrinks to 54% of normal size so the countdown stays easy to read. The countdown continues while you browse the clock, close the site or disconnect the Mac, provided the board keeps power. The alarm is a silent celebration. Ambient scenes have no captions.

## Daily routines

- **Drink** opens water reminders. The default is every hour from 9 AM until 8 PM local time. Choose 15, 30, 45, 60, 90 or 120 minutes, your own hours, or Off. Try **Remind me now** to see the question. After a drink, tap **Did you drink water?** on the board or paired scene, or choose **Drink → I drank**. Leaf relies on your confirmation. The next interval starts then. Unanswered questions survive swipes, taps outside the box, closing time and board restarts. Turning future reminders off leaves an existing question in place. A running timer continues underneath. A due meeting can briefly show below the question.
- **Breaks** sets a separate interval and daily window in local time. Choose **30 min**, **9 AM** to **8 PM**, then **Save** for half-hour reminders. Choose **Off** to stop them. With **Try on Leaf** you can [preview the hop](previews/Leaf-break.mp4) without changing the next reminder. Leaf jumps under “Hey, take a break!” for 15 seconds. Tap to dismiss early. A countdown keeps its place, and an unanswered water question comes back after the break.
- **Breathe** starts a one-minute animation. Follow the expanding ring for four seconds and the contracting ring for six. Tap to end early.
- **Garden** grows one flower per completed countdown. Up to twelve blooms appear on the board. The phone shows the day's count. It resets at local midnight.

The **Water** watering can showers Leaf. **Drink** is for you.

![Water prompt during the day and night](previews/Water.png)

## Apple Calendar

1. In Calendar on the Mac, check that the calendars you want are synced. Open [Calendar settings](http://127.0.0.1:8787/#calendar) and choose **Connect Apple Calendar**. Approve the macOS calendar prompt. If access was denied, use System Settings → Privacy & Security → Calendars → Leaf Desk. A new local build may need permission again. Existing calendar selections stay saved.
2. Choose calendars and a lead time of 1, 5, 10, 15 or 30 minutes. Save. Uncheck all calendars to stop reminders. **Preview alert** sends a sample without any access to real events.
3. **Show clock** opens today’s schedule. The sun is midnight through noon and the moon is noon through midnight. The hands show current time on the current half only. A segment covers the event’s duration. Overlaps use concentric bands, up to three at a time. On the board, [Gaegu labels follow each slice](previews/Leaf-clock.png). Long titles may be shortened and narrow slices can omit a title. Tap a slice to see the larger event card.

Leaf uses [Apple EventKit](https://developer.apple.com/documentation/eventkit/accessing-calendar-using-eventkit-and-eventkitui). macOS calls the read permission Full Access. This app only reads. There is no public calendar link or Apple password. Selected event times appear on paired phone clocks. Titles are rendered into small bitmaps on the Mac and sent over USB. No event titles are included in the phone API or logs.

The app syncs changes and checks about once a minute. It skips all-day, canceled and declined events. The board holds up to 32 timed events for the current local day, prioritizing current and upcoming events. Each sign appears for up to 30 seconds, or until the event starts. Previously loaded reminders still work through a Mac sleep if the board retains power. Live updates, calendar changes and tomorrow’s events need the companion again.

## Follow my day

Open [Calendar on the Mac](http://127.0.0.1:8787/#calendar) or **Calendar** on a paired phone. Under **Follow my day** choose your task calendar, then **Save calendar**. Leave the task calendar unchecked under **Meeting alerts** for a quiet day. You can also use all checked calendars as the source, or switch activities off independently. Follow my day starts off.

Add timed events to the chosen Apple Calendar. Titles like *Work*, *Gym* and *Lunch* are enough. A tag overrides other words, so “Gym website #work” brings out the laptop. Tags work in any capitalization. Tasks also appear on the schedule clock. Only the selected alert calendars trigger a sign before an event.

| Event examples | Optional tag | What Leaf does |
| --- | --- | --- |
| Work, coding, focus | `#work` | Focuses on a laptop and smiles when a checkmark appears |
| Gym, workout, lifting | `#gym` | Does squats with a barbell across its back |
| Study, class, reading | `#study` or `#read` | Wears round glasses and follows the lines as the pages turn |
| Breakfast, lunch, dinner | `#meal` or `#lunch` | Dips down, slurps noodles from a bowl and chews |
| Coffee, tea, café | `#coffee` | Leans in for a sip through a striped straw |
| Walk, run, hike | `#walk` | Puts on sneakers and a backpack |
| Yoga, meditation, stretch | `#yoga` | Settles onto a purple mat with a lotus |
| Nap, bedtime | `#sleep` | Curls up beneath a quilt |
| Cooking, meal prep | `#cook` | Wears a chef’s hat and watches soup bubble on the stove |
| Painting, drawing, sketch | `#art` | Paints at an easel with a brush held in its mouth |

The latest starting recognized activity wins. If two start together the shorter one wins. Leaf resumes a longer task when an overlapping activity ends. Unrecognized titles and `#idle` leave the event out of activity matching. During a manual action, a meeting sign, a timer view or an unanswered water question, the activity waits until Leaf is back in the garden. Day plans and meeting alerts use the same 32-event limit.

Expand **Preview activities** in Calendar to watch any scene on your phone. **Try on Leaf** plays it on an idle display for 12 seconds. Tap the board to end the preview early. No calendar edits are required.

[Lunch, work, gym and study](previews/Leaf-routine.mp4) · [Watch all ten activities](previews/Leaf-activities.mp4) · [See the calendar controls](previews/Follow-my-day.png) · [Phone and widget guide](mobile/README.md#square-home-screen-widgets)

![Ten activity scenes on the round display](previews/Leaf-activities.png)

## Sky and direct connection

The [day preview](previews/Leaf-day.mp4) compresses a clear winter day into 26 seconds. Dawn starts 49 minutes before sunrise. Afternoon colors warm before sunset, the sun dips behind the rooftops, windows light up and the moon rises. Weather changes the light, cloud cover and wind. Leaf stretches at sunrise, follows a butterfly or firefly, walks into the distance and takes longer naps at night. Each sleep bubble grows with an exhale, drifts up and bursts.

The tree follows a fixed seasonal art cycle. Blossoms arrive in March, green leaves in June, autumn colors in September and a bare tree with a cardinal in December. Snow settles on the branches when the forecast calls for snow.

![Daylight transitions in winter](previews/Leaf-day.png)

Leaf uses the Mac’s local time or the phone’s clock in Direct mode. Weather starts off. Choose **Paired → Weather area** on the Mac, or **Direct → Weather area** on the phone, to enable an optional forecast. [Local clock and optional weather](BUILD-LEAF.md#local-clock-and-optional-weather) explains the settings. Leaf sends rounded town coordinates to [Open-Meteo](https://open-meteo.com/en/docs) about every 15 minutes when enabled. An older reading is marked with a tilde on the phone. After three hours without a fresh forecast the companion uses a time-based sky and omits the temperature.

When running from a wall plug, or after the Mac has been unavailable for about 20 seconds, hold Leaf to start a temporary password-protected Wi-Fi network. Use the phone camera to scan the **first** code to join Leaf’s Wi-Fi. Stay connected even if there is no internet. Scan the **second** code in the app or camera for the controller. Direct mode supports the timer, clock, routines and play. The phone supplies time and can fetch optional weather if mobile data is available. Direct mode ends after five minutes without controller requests or when Mac clock sync resumes. Rejoin normal Wi-Fi and scan the Mac code again to resume the Mac connection. After a cold boot without either source Leaf starts with a daytime sky. Scheduled water and break reminders need an initial clock sync.

## Files and verification

- [Firmware](Leaf/Leaf.ino), [scene engine](Leaf/Scene.cpp), [gesture recognizer](Leaf/Gesture.h), [timer and navigation](Leaf/Pet.h)
- [Phone site](web/index.html), [app builds and source](mobile/README.md), [Mac companion](companion/main.swift), [development notes](DEVELOPMENT.md)
- [Leaf icon](web/icon.png), [phone preview](previews/Leaf-phone.png), [countdown](previews/Countdown.png)
- [Full-size Leaf stand, 39.4 mm opening](stand/Leaf-A1-mini.3mf) · [Three-dot fit test](stand/fit-check/Leaf-fit-check-A1-mini.3mf) · [Revised one-piece stands and assembly](stand/README.md)

![Sample states and calendar](previews/Leaf-scenes.png)

The portable kit was built and tested locally with sample data. The printed revision 3 fit ring accepted the board. Physical phone cameras, touchscreen feel and the assembled stand's cable fit still need hands-on checks. Leaf Desk does not install a login service. Reopen it after restarting the Mac.
