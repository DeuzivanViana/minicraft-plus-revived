# Minicraft+ (C++ and SDL3)

![Minicraft+](https://user-images.githubusercontent.com/37084190/138313821-75ac3112-7044-45c1-bdbb-d89f2333c2c0.png)

Minicraft+ is an overhaul mod of Minicraft, a game made by Markus "Notch" Persson in the Ludum Dare 22 contest.
This repository is a port of [Minicraft+ Revived](https://github.com/MinicraftPlus/minicraft-plus-revived) from Java to C++20 and
SDL3. It does not need Java. Worlds saved by the Java version open in this version, and the other way round.

It runs on Linux and on Android phones (arm64). Windows is planned.

## Major features

* Four new gamemodes
    * Creative
    * Hardcore
    * Score
    * Survival
* Saving and loading
* More mobs
* Personal crafting menu
* Beds
* Mob spawners with loot
* Ruined structures with loot
* An expanded storyline
* Key binding customization
* Tutorials
* Achievements
* Resource packs
* Better rendering
* Skins
* Quests
* Support for several languages
* Multiplayer in the local network
* Mods in a folder: new content without programming, creatures and bosses with small scripts
* and many, many more!

## Running

### PC

Keep the `data` folder beside the executable, then start `./minicraft-plus`. Worlds and preferences are stored in
`~/.playminicraft/mods/Minicraft_Plus`, the same folder that the Java version uses. Options:

- `--savedir <folder>`: stores the game in another folder
- `--fullscreen`: starts in full screen
- `--touch`: shows the controls of the phone version, used with the mouse

### Android

Install the APK. The game is played in landscape with buttons drawn in its own style. Options > Screen changes between panels at
the sides, which never cover the game, and full screen, where the buttons are over the world. Options > Button margin moves the buttons
away from the edges. The game saves and pauses when another app is opened. Keyboards and controllers work too.

### Playing together

All devices have to be in the same network, for example the same Wi-Fi.

1. In a world, open the pause menu and choose "Open to local network". The screen shows an address and a code.
2. On the other devices, choose "Multiplayer" in the title screen and type both.

The connection is encrypted, and the code changes each time. The host needs the mods of the world, the others do not. Score mode is only for
one player. On a phone, leaving the app of the host ends the game for the others.

## Building

| Version | Command | Result |
| --- | --- | --- |
| PC | `platforms/desktop/package.sh minicraft-plus-linux-x86_64` | `build/minicraft-plus-linux-x86_64.tar.gz` |
| Android | `cd platforms/android && ./gradlew assembleRelease` | `platforms/android/app/build/outputs/apk/release/app-release.apk` |

[platforms/README.md](platforms/README.md) has the requirements of Android and how to sign the APK.

The PC version requires CMake 3.24, Ninja, **clang** 18 or newer, and the development packages of X11, Wayland, ALSA, PulseAudio and
udev. The [build workflow](.github/workflows/build.yml) lists the packages for Debian and Ubuntu.
SDL, the Boehm garbage collector, Mbed TLS, zstd and Luau are downloaded by CMake. To build without packaging:

    cmake -S . -B build -G Ninja -DCMAKE_C_COMPILER=clang -DCMAKE_CXX_COMPILER=clang++
    cmake --build build

The PC version contains the [Developer Mode](mods/dev/README.md), an editor to test the game and mods. Turn it on in Options, Mods, and open it
with F10. Add `-DMINICRAFT_DEV_MOD=OFF` to the first command to leave it out.

Add `-DMINICRAFT_TESTS=ON` to build the tests, and run them with `ctest --test-dir build --output-on-failure -j 4`.

Other compilers are refused, because the order in which they evaluate arguments changes the worlds that a seed creates.

## Layout

| Folder | Contents |
| --- | --- |
| `src/minicraft` | The game, with the same packages and classes as the Java version |
| `src/minicraft/touch` | The controls of the phone version |
| `src/runtime` | Strings, collections, JSON, files, logging and memory management |
| `src/platform` | Window, graphics, sound, controllers and network, on top of SDL3 |
| `platforms` | Packages for PC and Android |
| `tests` | Automated tests and the reference data that proves that worlds stay the same |
| `mods/dev` | The optional developer mod, made with Dear ImGui |
| `data` | Textures, sounds, translations, books and structures |
| `third_party` | stb_image, to read and write PNG files |

[AGENTS.md](AGENTS.md) has the rules and traps for everyone who changes the code, people or AI models. [docs/architecture.md](docs/architecture.md)
explains how the parts work together, and [docs/modding.md](docs/modding.md) the plans for mods.

Objects are created with `new` and freed by the garbage collector, so there is no `delete`. Threads must be started through
`runtime::Thread`, which registers them with the collector.

## Ideas

See the [ideas](ideas/) folder.

## License

GPLv3, like the original game. See [LICENSE](LICENSE) and [Credits.md](Credits.md).
