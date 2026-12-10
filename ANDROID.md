# GBAemu Android

O APK usa SDL3, Gradle e Android NDK.

## Build local

1. Instale Android Studio com SDK 35 e NDK.
2. Abra a pasta `android/com.oxyun.gbaemu`.
3. Execute:

```powershell
./gradlew assembleDebug -PBUILD_WITH_CMAKE
```

O APK é gerado em `app/build/outputs/apk/debug/app-debug.apk`.

## Build automático

O GitHub Actions instala Java, Android SDK e NDK, compila com CMake e publica:

- `app-release-unsigned.apk`
- APKs de artefato da execução

## ROMs

O projeto não inclui nem distribui ROMs ou BIOS. Use apenas arquivos que você possui
ou que podem ser redistribuídos legalmente.
