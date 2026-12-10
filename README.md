# openGBA

Open-source Game Boy Advance emulator for Windows and Android, written in C++20
with SDL3.

## Platforms

- Windows desktop build
- Android APK build through Gradle and the Android NDK

Only use ROMs you own or redistribution-permitted files. This project does not
include commercial ROMs or a GBA BIOS.

## Desktop build

```powershell
cmake -S . -B build
cmake --build build --config Release
```

Run the emulator with a `.gba` file:

```powershell
./build/gbaemu.exe game.gba
```

## Android build

The GitHub Actions workflow in
`.github/workflows/android.yml` builds an unsigned release APK automatically.
The local Android project is in `android/com.oxyun.gbaemu`.

## Controls

| GBA | Keyboard |
|---|---|
| A | Z |
| B | X |
| Start | Enter |
| Select | Backspace |
| D-pad | Arrow keys |
| L | A |
| R | S |
