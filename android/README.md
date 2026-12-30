# Mothfall for Android

[Download the Android preview](https://github.com/LordIntellectual/mothfall/releases/tag/v1.2.0)

The signed APK includes the whole game and runs offline. It targets Android 8.0 or later with a 64-bit ARM or x86 Android system, OpenGL ES 3.0 and a multitouch screen. It requests no Android permissions. Tested on an Android 15 x86-64 emulator. Physical phone and tablet testing is pending.

## Install and play

1. Download **Mothfall-1.2.0-android.apk** from the official release on your Android device. Open the downloaded file and select **Install**. Android may ask you to allow installs from the browser or file manager you used. See [Android's installation guide](https://support.google.com/android/answer/9457058).
2. Hold the device in landscape. Tap **Launch Run**. Drag anywhere on the left half to steer, then lift to stop. Tap **Dash** with a second finger while moving. The gold ring shows when you can dash again.
3. Tap one upgrade card when you level up. Tap Reroll to replace all three cards. Bank 20, 100 and 250 Cinders for one, two and three uses per run. Weapons fire automatically. Tap the pause icon or use Android Back to pause. Under **Options**, tap **Move stick** to swap sides. The same menu controls sound, lighting and performance stats.
4. A completed run saves progress in private app storage. Leaving a run early discards that run. Returning from another app pauses play while the process stays alive. Android can reclaim background apps. Install updates over the existing app to keep your campaign. Uninstalling or clearing app data removes it.

## Controllers in the 1.2.1 preview

Pair your controller in Android's Bluetooth settings or connect it over USB. Move a stick to switch the interface to controller prompts. The left stick controls speed and direction. Hold the right stick towards enemies to prioritise them while weapons fire automatically. Press a shoulder button or trigger while moving to dash. Tap the screen to restore the touch controls. Losing the active controller pauses the run.

See the [button guide](../README.md#controllers-in-the-121-preview) for menu navigation, rerolls and pause controls.

## Personal builds on Linux

Use the v1.2.0 game assets, which include artwork for Powdur, Banana Juju and their rewards. Copy the entire `assets` folder from the official Linux archive into the repository root. The [asset licence](../ASSET-LICENSE.txt) permits private builds with these files.

Use Ubuntu 24.04 with Python 3.12+, OpenJDK 17, CMake, Ninja, curl and FFmpeg. Set `ANDROID_HOME` to a local [Android SDK](https://developer.android.com/studio) with platform 35, build tools 35.0.1 and NDK 28.2.13676358. The build checks the same dependency hashes as the Windows port. It compiles the game for both architectures and builds the SDL Android launcher from the matching sources.

Create your own key once in a private directory outside the project. This example uses the same random password for the key and its PKCS12 container. Keep both files private and backed up. Choose a fresh directory and never regenerate an existing key.

```sh
umask 077
mkdir -m 700 "$HOME/mothfall-keys" && cd "$HOME/mothfall-keys" || exit 1
python3 -c 'import secrets; print(secrets.token_hex(32))' > pass
keytool -genkeypair -storetype PKCS12 -keystore game.p12 -storepass:file pass -alias game \
  -keyalg RSA -keysize 3072 -validity 12000 -dname "CN=Personal build"
cd -
```

From the repository root run

```sh
python3 android/build.py --keystore "$HOME/mothfall-keys/game.p12" \
  --password-file "$HOME/mothfall-keys/pass"
```

The build verifies the APK signature and alignment and writes the APK to `dist/`. Move the previous APK before rebuilding. A build signed with another key cannot update the official app. Use a separate emulator or change the manifest package for testing. For new releases increment `versionCode` in the manifest and the project version in CMake. Keep the same signing certificate for updates. See [Android app signing](https://developer.android.com/studio/publish/app-signing).

## Test checklist

Run the [desktop tests](../README.md#linux) to check movement, two simultaneous contacts, pause, card selection, replay and the left-handed layout. On Android, test a fresh install, cold launch, steering and dash with two fingers, a level-up, Android Back, switching apps, a completed run and updating over a saved campaign. Check both landscape orientations, audio and the position of controls on a wide screen.

### Audio continuity

The Android device callback requests as many stereo frames as the current audio route needs. The mixer works in 800-frame blocks and keeps any unused part of the last block for the next request. Rendering can stall without starving the music. Settings and effects pass to the audio thread through a settings snapshot and a bounded queue.

The player test compares callback output sample for sample with uninterrupted mixing through menu, combat, pause, boss, mute and resume. On a phone, play through a level-up and switch between speakers and Bluetooth during combat. Check for gaps on both routes and after returning from the background.
