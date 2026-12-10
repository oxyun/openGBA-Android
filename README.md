<<<<<<< HEAD
# GBAemu

GBAemu is an experimental, open-source Game Boy Advance emulator written in
C++20 with SDL3.

## Platforms

- Desktop build with CMake and SDL3
- Android APK build through Gradle, SDL3 and the Android NDK

Android builds are produced automatically in [.github/workflows/android.yml](.github/workflows/android.yml).

## Status

This repository starts the emulator at a runnable GBA core/desktop-shell stage.
It is not yet a compatible commercial emulator. Intended milestones are:

- [ ] ARM7TDMI ARM/Thumb interpreter and pipeline
- [ ] GBA memory map, ROM loading and cartridge saves
- [ ] LCD modes, sprites and interrupts
- [ ] APU, timers, DMA and serial devices
- [ ] Automated CPU, memory and software-rendering tests

Only use ROMs you own or files for which redistribution is permitted. GBAemu
does not include any ROM or copyrighted BIOS.

## Build

Requires CMake 3.20+, a C++20 compiler, and internet access for the first
SDL3 configure because SDL is fetched automatically.

```powershell
cmake -S . -B build
cmake --build build --config Release
```

Run with a ROM:

```powershell
./build/Release/gbaemu.exe my-game.gba
```

The emulator also accepts ROMs dropped into the SDL window.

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
=======
# openGBA
Game Boy Advance Emulator written in C/C++
>>>>>>> origin/main
