# Mothfall

Take control of Nightfire in a neon survival arcade game. Dodge the swarm, rescue the Heat Seekers and build a missile arsenal before Mothman Aurelius rises at the 25-minute mark.
**New in 1.4.0** · Rescue Ember Paradox and unleash 32 Strays. Try the Queen of the Strays from **Assists → Ember Paradox → Try assist**.

[Launch through Steam](#launch-through-steam) · [Controller guide](#controllers) · [All changes](CHANGELOG.md)

**[Download for Windows 11 x64](https://github.com/LordIntellectual/mothfall/releases/download/v1.4.0/Mothfall-Setup-1.4.0-x64.exe)** · **[Download for Linux x86-64](https://github.com/LordIntellectual/mothfall/releases/download/v1.4.0/Mothfall-Player-linux-x86_64.tar.gz)** · [Release notes and checksums](https://github.com/LordIntellectual/mothfall/releases/tag/v1.4.0)

**[Download Android preview APK](https://github.com/LordIntellectual/mothfall/releases/download/v1.4.0/Mothfall-1.4.0-android.apk)** · [Android release and checksum](https://github.com/LordIntellectual/mothfall/releases/tag/v1.4.0)

![Mothfall title](docs/promo/title.png)

## Play

All editions run offline. Desktop builds need OpenGL 3.3 or newer. GitHub's automatic source archives contain code only.

**Windows** — Open the installer, choose **Install**, then **Finish**. Leave **Play Mothfall** checked to launch immediately. Reopen it from the Start menu. Setup installs for your account and keeps your progress during repairs and uninstall. This unsigned build has been tested under Wine in Windows 11 mode. Native Windows testing is pending.

**Linux** — Extract the entire player archive. Open a terminal in the extracted Mothfall directory and run `./mothfall`. You need SDL2, OpenGL, FreeType, libpng, libmpg123 and a compatible C++ runtime. The release was built on Ubuntu 24.04-compatible Linux.

**Android preview** — Open the downloaded APK to install. Requires a 64-bit ARM or x86 device running Android 8.0 or later with OpenGL ES 3.0 and multitouch. Drag on the left to move and tap **Dash** on the right while moving. Tap a card to equip an upgrade. Swap sides in **Options**. [Installation, controls and personal builds](android/README.md).

**Flashing lights and fast motion.** Reduced effects are available in the pause menu and through `--reduced-fx`. Bright flashes remain.

### Launch through Steam

You can add **Nightfire: Mothfall** to your Steam Library as a non-Steam game on Windows or Linux.

1. Install the Windows release or extract the full Linux archive to a permanent folder. Launch the game once, then close it.
2. In the Steam desktop client, open **Games → Add a Non-Steam Game to My Library**.
3. Tick **Mothfall** if listed. Otherwise choose **Browse** and select the game itself.
   - **Windows** — Paste `%LOCALAPPDATA%\Programs\Mothfall` into the file browser's address bar and choose `Mothfall.exe`. Leave the downloaded setup file alone.
   - **Linux** — Open the extracted `Mothfall` folder and select `mothfall`. If needed, run `chmod +x ./mothfall` in that folder. Keep the `assets` folder beside the executable.
4. Click **Add Selected Programs**, open **Library**, select Mothfall and press **Play**.

To rename the shortcut to **Nightfire: Mothfall**, right-click it in your Library and open **Properties**. If you move the game, update **Target** to the executable and **Start In** to its containing folder.

Steam creates a local shortcut. Get updates from [GitHub Releases](https://github.com/LordIntellectual/mothfall/releases/latest) and keep the same installation location to reuse it. [Steam's shortcut guide](https://help.steampowered.com/en/faqs/view/4B8B-9697-2338-40EC)

### Controllers

Pair a Bluetooth controller in system settings or plug it in over USB. Move the left stick or press a button to take over, even mid-run. The game uses SDL's standard gamepad mappings on Windows, Linux and Android.

| Action | Xbox | PlayStation | Switch Pro |
| --- | --- | --- | --- |
| Move at variable speed | Left stick | Left stick | Left stick |
| Dash while moving | Trigger, bumper or A | Trigger, shoulder or Cross | Trigger, shoulder or B |
| Navigate | D-pad or either stick | D-pad or either stick | D-pad or either stick |
| Confirm / back | A / B | Cross / Circle | B / A |
| Reroll available upgrades | X | Square | Y |
| Pause / resume | Start | Options | + |

The D-pad also moves Nightfire at full speed. Weapons aim and fire automatically. The right stick only navigates menus.

If your active controller disconnects, play pauses. Reconnect and resume, or switch to touch, mouse or keyboard. Button prompts depend on how your device identifies the controller.

### Keyboard and mouse

| Action | Desktop input |
| --- | --- |
| Start | Enter or click Launch Run |
| Move | WASD or arrows |
| Dash | Space while moving |
| Choose an upgrade | 1, 2, 3 or left click |
| Replace the three choices | R or click Reroll |
| Pause or change options | Esc or P |
| Fullscreen | F11 |
| Mute | M |

Weapons fire automatically. Collect blue crystals to level up. The fight pauses until you choose an upgrade. Each Heat Seeker restores up to 5 HP. Every fifth rescue calls an airstrike that drops one 16 HP pickup, clears visible moths and enemy bullets and hits each vulnerable boss for 15% of its maximum health. Bank 20, 100 and 250 Cinders for up to three rerolls per run. Completed runs earn Cinders for permanent Armory unlocks. See [the play guide](PLAY.txt) for more controls.

Follow the gold arrow to rescue a guest team. Touch the captives for 30 seconds of help and a special item that lasts for the rest of the run. Banana Juju and Hubby leave the Banana Blossom. Powdur leaves the #1 Black Vtuber Award, which fires sixteen purple shards every four seconds. Lord Rexworth fires a fan of piercing rounds between dashes. His Gentleman's Signet fires the same volley every six seconds. Ember Paradox brings 32 Strays to hunt moths and intercept enemy shots. Ember’s Rose keeps four Strays by Nightfire’s side for the rest of the run.

Open **Assists** on the title screen and use the arrows to switch guests. **Try assist** lets you practise without changing your save.

Read the [changelog](CHANGELOG.md) for changes by version.

## Build from source

The engine and game logic are open source. Character artwork, game art and music ship separately in the official game downloads. For a personal build, copy the **assets** directory from the matching installed version or extracted Linux game into the repository root. Keep `assets/art`, `assets/audio` and `assets/fonts` together.

### Android

See the [Android build instructions](android/README.md#personal-builds-on-linux).

### Linux

Install CMake, a C++20 compiler, pkg-config and development packages for the game libraries. On Ubuntu 24.04 the following builds and tests the game in a graphical session.

```sh
sudo apt install build-essential cmake pkg-config libsdl2-dev libgl-dev libfreetype6-dev libpng-dev libmpg123-dev
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel 4
ctest --test-dir build --output-on-failure
cp -R assets build/
./build/mothfall
```

### Windows x64 from Linux

With the same assets in place, use Python 3.12+, MinGW-w64 with POSIX threads, CMake, Ninja, curl, FFmpeg and NSIS with the x64 Unicode target. On Ubuntu 24.04 run

```sh
sudo apt install python3 cmake ninja-build g++-mingw-w64-x86-64-posix curl ffmpeg nsis
python3 windows/build.py
```

The script verifies pinned library downloads, builds in a temporary directory and writes the installer to `dist/`. Personal builds using the official assets are for private use.

## Code and character rights

The code is licensed under the [Mozilla Public License 2.0](LICENSE). If you distribute modified versions, make the source of the covered files available to recipients under the MPL.

Nightfire, the Heat Seekers, branding, artwork and soundtrack have [separate permissions](ASSET-LICENSE.txt). You can play, make personal builds, stream and monetise gameplay, and share complete unchanged official packages free of charge. For a public fork, use your own assets and branding unless you have separate permission. See [NOTICE](NOTICE) for credits and third-party terms.

By [Lord Intellectual](https://x.com/LordIntellectX). No support or warranty. [Forks only, no pull requests](CONTRIBUTING.md).
