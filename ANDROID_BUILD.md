# BAD THEFT AUTO — Native Android build (Unreal Engine 5.9)

The Android target is built by **Unreal Engine**, not by Android WebView or a Gradle wrapper. The old browser/WebView APK pipeline has been retired.

## Required toolchain

Use the versions listed in the [official Unreal Engine 5.9 Android requirements](https://dev.epicgames.com/documentation/unreal-engine/unreal-engine-5-9-release-notes?application_version=5.9):

- Unreal Engine 5.9 with Android platform support.
- Android SDK 36 (recommended by UE 5.9; SDK 34 is the minimum for compiling UE).
- Android NDK r27c.
- Android Build-tools 36.0.0.
- OpenJDK 21.
- ARM64 target; this project disables ARMv7.

The easiest supported setup is Unreal Editor → **Platforms → SDK Management → Android → Install SDK** (Turnkey). Confirm that Android SDK settings are valid in Project Settings before packaging.

## Prepare the game map

1. Open `UE5/BadThefAuto.uproject` in Unreal Engine 5.9 and allow the C++ module to compile.
2. Run `UE5/Content/Python/CreateBankPrologueMap.py` with **Tools → Execute Python Script**. It creates and saves `/Game/Maps/BankPrologue`, the configured Game Default Map. The Android build scripts now stop with a clear error if `UE5/Content/Maps/BankPrologue.umap` is missing, preventing an accidental package with no playable start map.
3. Optional: run `UE5/Content/Python/ImportBankProps.py` to import the separate grouped OBJ bank props into the Content Browser.

## Build a development APK

- Windows: run `UE5/Scripts/BuildAndroid.bat`.
- Linux: run `bash UE5/Scripts/BuildAndroid.sh`.

If the engine is not in its standard install location, set `UE_5_9_ROOT` to the Unreal Engine 5.9 installation directory. The scripts call Unreal Automation Tool (BuildCookRun), compile and cook the project, stage Android assets, and archive an ASTC Android build under `UE5/Build/Android`.

This is a **Development** build for device testing. A Play Store release additionally needs Android signing/keystore configuration and a Shipping build. Never commit signing keys or passwords to the repository.

## CI status

GitHub Actions validates Unreal source/configuration, checks the OBJ source kit and packages the Unreal project source archive. GitHub-hosted runners do not have this project's licensed Unreal Engine installation, so CI does not claim to compile Unreal C++ or generate an APK. A successful source-validation run is not a substitute for opening the project in UE 5.9 and testing it on an Android device.
