# Platforms

The game itself is in `src` and is the same everywhere. This folder has what each platform needs to turn it into a package.

## desktop

    platforms/desktop/package.sh minicraft-plus-linux-x86_64

creates `build/minicraft-plus-linux-x86_64.tar.gz`. The arguments after the name are given to CMake, for example
`-DMINICRAFT_DEV_MOD=OFF` for a version without the Developer Mode.

## android

Requirements: JDK 17 or newer and the Android SDK with NDK 28.2.13676358 and CMake 3.31.6 (`ANDROID_HOME` has to point to it).
Gradle and SDL are downloaded.

    cd platforms/android
    ./gradlew assembleRelease

creates `app/build/outputs/apk/release/app-release.apk` for arm64 phones with Android 7 or newer. `-Pabi=x86_64` builds for the
emulator instead.

`MinicraftActivity` unpacks the `data` folder at the first start and gives control to SDL, which calls `src/main.cpp`.
The app only has the permission for the network, to play with other devices of the same network. It does not look for new versions.

### Signing

Android only installs an update that was signed with the same key as the installed app. Without more options, the key that the Android
SDK creates for tests on each computer is used. To use your own key, create a file outside of the repository:

    storeFile=my-key.jks
    storePassword=...
    keyAlias=...
    keyPassword=...

and build with `-Psigning=/path/to/that/file` or the environment variable `MINICRAFT_SIGNING`. `storeFile` is relative to that file.
Never add a key to the repository. Increase `versionCode` in `app/build.gradle` with each release.
