<!-- SPDX-License-Identifier: GPL-3.0-only -->
# HUCraft for Android

The HUCraft scripts for BMW NBT on a phone, without a laptop. The app opens on the list of scripts
(`app/src/main/assets/phone/catalog.json`). Today the list has one, NBTmonitor, with the same four steps and the
same page as its PC installer. It puts on the head unit the files that are packed inside the app.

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

## Updates

The front page has **Check for update**. It looks in this repository's GitHub releases for two kinds of files, each
newer than what the phone has. Drafts and pre-releases are ignored, and the repository has to be public.

- `HUCraft-1.2.0-release.apk`: the app itself. It is downloaded and handed to Android, which asks before installing.
- `NBTmonitor-1.0.1.jar`: the files that go on the head unit. The app keeps them and uses them instead of the ones
  packed inside it. No new app is needed.

Both are signed with your own key, the same one for both: Android installs an app update only when it is signed like the
app it replaces, and the app takes a script update only when it is signed like the app. Keep the key and its password
safe; without them no update is possible.

To publish a new app: raise `appVersion` in `app/build.gradle`, then in Android Studio **Build → Generate Signed App
Bundle or APK → APK**, with your key and build type `release`, and attach the `.apk` to a new GitHub release.

To publish a new NBTmonitor: raise `version` in `package.json`, build the car files (`python tools/build/build.py`),
run `python tools/release/pack_script.py <your keystore> <key alias>` and attach the `.jar` it makes to a release.

## Tests

`tests/` gives the phone's program side and the PC installer the same requests against the pretend head unit of the
installer's tests, and compares every command, file and answer. It needs a JDK, `npm ci` in the repository root and
`jsch.jar` and `json.jar` in `tests/libs/`.

```bash
node --test android/tests/*.test.js
```
