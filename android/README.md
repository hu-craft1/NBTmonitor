<!-- SPDX-License-Identifier: GPL-3.0-only -->
# NBTmonitor for Android

The installer on a phone: the same four steps and the same page as the PC installer, without a laptop. It puts on the
head unit the files that are packed inside the app.

## What you need

- An Android phone (Android 11 or newer) with USB-C.
- A USB-C to Ethernet adapter and the ENET cable.
- A first-generation NBT with root SSH access.

## Connecting

The car gives the phone no address. In the phone's settings open **Connections → More connection settings →
Ethernet** and set a static one: IP `169.254.10.10`, mask `255.255.0.0`, gateway `169.254.10.1`, DNS `8.8.8.8`.
Switch mobile data and Wi-Fi off while you install.

## Building the app

With the Android SDK installed (Android Studio brings it) and the car files built in `build/payload/`:

```bash
cd android
```

```bash
gradlew.bat assembleDebug
```

(`./gradlew assembleDebug` on Linux and macOS; or open the `android` folder in Android Studio and press Run.)

The app is `android/app/build/outputs/apk/debug/app-debug.apk`.

## Tests

`tests/` gives the phone's program side and the PC installer the same requests against the pretend head unit of the
installer's tests, and compares every command, file and answer. It needs a JDK, `npm ci` in the repository root and
`jsch.jar` and `json.jar` in `tests/libs/`.

```bash
node --test android/tests/*.test.js
```
