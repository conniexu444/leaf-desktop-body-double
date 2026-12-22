# Leaf on your phone

The iPhone app, Android app and [mobile website](http://127.0.0.1:8787/) use the same animated garden, timer, clock, water question and controls. The phone and Mac communicate over local Wi-Fi. The ESP32 stays plugged into the Mac by USB.

## Pair

1. Start **Leaf Desk.app** on the Mac. Keep it awake, connect the phone to the same trusted Wi-Fi and open [Pair a phone](http://127.0.0.1:8787/#pair) on the Mac. You can also hold Leaf’s round screen for two seconds.
2. Open Leaf and tap **Scan code**. Allow camera and local network access when prompted. Or choose **Copy pairing link** on the Mac and **Use pairing link** in Leaf. The pairing link is private.
3. When the top-right button reads **Paired**, tap **Pet** for a hop. Swipe left or right across Leaf for the timer. Continue in that direction for the clock.

For the browser version, scan with the phone camera. For direct Wi-Fi without a Mac, [follow the two-code instructions](../README.md#sky-and-direct-connection). Apple Calendar syncing requires the Mac app and permission in [Calendar settings](http://127.0.0.1:8787/#calendar).

![Website running on the local network](../previews/Leaf-phone.png)

## Square Home Screen widgets

Both phone apps include a square Leaf widget. It fills the tile with the garden, without buttons or written captions. Tap it to open Leaf. The website can control the board, and the widget comes with the installed app.

- **iPhone** — Open Leaf once. Touch and hold an empty area of your Home Screen, choose **Edit → Add Widget**, find **Leaf** and add the small square. On the tested iPhone simulator, holding the app icon and choosing the small widget also worked.
- **Android** — Open Leaf once. Touch and hold an empty area on the Home Screen. Choose **Widgets → Leaf** and place the **2 × 2** tile. The launcher decides the final footprint.

The widget uses the phone’s local time and sample daylight hours until it receives a forecast. Open the paired app for the latest weather and daily plan. In **Calendar → Follow my day**, select a task calendar and save. Check calendars under **Meeting alerts** independently. See [activity titles and tags](../README.md#follow-my-day).

Widgets show stills of the same pixel art as the display. They can move through already synced tasks while the app is closed. Open the paired app after changing the calendar and at the start of a new day to bring over the latest plan. Fresh weather ages out within three hours. Both platforms control refresh timing, so an activity change may appear a little later on the widget. The ESP32 runs its own clock for exact start and stop times.

Only numeric activity times, activity types and sky data are cached for the widget. The app clears the snapshot when you forget Leaf. Event titles and the pairing secret stay out of the widget. Screen readers describe the scene.

| iPhone widget artwork | Android widget |
| --- | --- |
| [![Leaf doing squats in the iPhone widget](../previews/Leaf-iPhone-gym-art.png)](../previews/Leaf-iPhone-widget.png) | ![Laptop and tea on the Android widget](../previews/Leaf-Android-widget.png) |

## Local builds

| Platform | Files | Checks on the original apps |
| --- | --- | --- |
| iPhone, iOS 17 or later | [Xcode project](iOS/Leaf.xcodeproj) | Unsigned device compile, local simulator, Home Screen placement, sample task refresh, tap-to-open and clearing the cached scene |
| Android 8 or later | [Android APK](builds/Leaf-Android.apk) · [Android Studio project](Android) | APK signature and contents, Java QR decoding and actual controller request, packaged interface in Chromium and native widget rendering, accessibility and tap-to-open in Robolectric |

Use the Xcode project to build for the simulator locally. The source folders are included directly. A physical iPhone needs signing for both the app and the widget extension, with the same App Group on both targets. This project uses `group.studio.leafdesk.pocket`. No identifiers were registered. The included APK uses a separate local test certificate. A device with a differently signed build may require a fresh installation. Use the mobile website if you want to keep an existing app unchanged. No store upload, real phone registration or physical phone installation was performed. The Android widget ran under the local Android 15 Robolectric framework. Actual launcher placement on Android still needs device or emulator verification. Physical camera scanning remains untested on both platforms.

## Privacy and reconnection

- The apps keep the pairing secret in the iOS Keychain or encrypted with an Android Keystore key. The QR decoder runs locally. Camera frames stay on the phone.
- The Mac pairing link uses local HTTP and acts as a key. Use trusted Wi-Fi. The apps accept only private IPv4 controller addresses on port 8787 or Leaf’s direct address. The Mac sends calendar titles to the board over USB. Paired clients can see selected calendar names in settings and meeting intervals on the clock.
- To remove the saved link on one phone, choose **Paired → Forget this Leaf**. To revoke all current Mac links, choose **Forget paired phones** in the Mac menu bar. If the Wi-Fi address changes, open **Offline** and scan a fresh code.

## Rebuild

Run from the project root. After editing the scene engine, rebuild WebAssembly first using the steps in [Development](../DEVELOPMENT.md). The packaged HTML contains the current renderer and all controller assets.

```sh
python3 tools/pack_apps.py
xcodebuild -project mobile/iOS/Leaf.xcodeproj -scheme Leaf -configuration Release \
  -destination 'generic/platform=iOS Simulator' -derivedDataPath build/ios build
xcodebuild -project mobile/iOS/Leaf.xcodeproj -scheme Leaf -configuration Release \
  -destination 'generic/platform=iOS' -derivedDataPath build/ios-device \
  CODE_SIGNING_ALLOWED=NO CODE_SIGNING_REQUIRED=NO build
```

The iOS widget target is **LeafWidget**. Its timeline and the app use the same [WidgetDay](iOS/Shared/WidgetDay.swift) type. The Android provider is [LeafWidget](Android/app/src/main/java/studio/leafdesk/pocket/LeafWidget.java). Android requests a regular 30-minute update and an inexact alarm at the next activity boundary. On iOS, WidgetKit gets a rolling timeline of scene changes. Neither widget requests independent calendar or network permissions. See [WidgetKit refresh behavior](https://developer.apple.com/documentation/widgetkit/keeping-a-widget-up-to-date) and [Android widget updates](https://developer.android.com/develop/ui/views/appwidgets).

The Xcode project is included. If you change its structure, regenerate it with `cd mobile/iOS && xcodegen generate`. The Android Studio project uses Java 17, compile SDK 35, Android Gradle plugin 8.7.3 and ZXing Core 3.5.3. Open `mobile/Android` in Android Studio or use a compatible Gradle installation with `gradle -p mobile/Android :app:assembleDebug`.

The local command-line build in `tools/android.sh` also works without a system-wide Android SDK. It expects `LEAF_ANDROID_TOOLS` to name a directory containing `aapt2`, `android.jar`, `zxing.jar`, `r8.jar` and `apksig.jar`. This build used AAPT2 and apksig 8.7.3, D8 from R8 8.7.18, Android 15 framework classes, ZXing Core 3.5.3 and OpenJDK 21. Keep the local key in `build/leaf-android/keys` private. None of the project or app archives need it.

Run the embedded Android widget test with `gradle -p mobile/Android :app:testDebugUnitTest` in an Android Studio development environment. For the command-line builds, run `zsh tools/package_phones.sh` from the root after compiling both apps. It verifies the shared artwork and packages the two source projects and iOS Simulator app alongside the APK.
