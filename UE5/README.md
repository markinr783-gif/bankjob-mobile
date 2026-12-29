# Bad Thef Auto — Unreal Engine 5.9

This folder contains the **native Unreal Engine C++ project**. It is separate from the browser/WebView prototype in the repository root.

## Native UE foundation

- UE 5.9 C++ project and game/editor targets.
- Third-person ACharacter pawn with spring-arm camera and CharacterMovement collision.
- Michael and Trevor are the only possessable characters; Q switches between them.
- Collision-enabled bank shell, walls, teller counters, furniture, service door and vault blockout.
- Prologue director for Brad's hostage threat, Trevor knocking, Michael calming staff, the guard opening the service door, Trevor knocking the guard down, Michael binding him, vault, cash, Trevor rescuing Michael, Brad's rear exit, chase and Brad's ending.
- Basic HUD objective text.
- Default virtual joystick configuration for Android testing.

Character visuals and the bank environment are temporary engine-primitive blockouts. Final skeletal meshes, animation blueprints, materials, sound, touch action buttons, vehicle physics and a saved UMAP still need production work.

## Open in Unreal Engine

1. Install Unreal Engine 5.9 through the Epic Games Launcher on a Windows or Linux development machine.
2. Clone or download this repository, then open UE5/BadThefAuto.uproject.
3. Let Unreal generate project files and compile the C++ module.
4. Open the editor and press Play. The game mode creates the first bank blockout at runtime.
5. The included Python script can create and save /Game/Maps/BankPrologue from inside the editor. After it runs, set this map as the Game Default Map before packaging.

## Controls

- WASD: move
- Mouse: camera
- Left Shift: sprint
- E: interact
- Q: switch Michael / Trevor
- Left mouse: Trevor's rescue action during the scripted rescue beat
- Gamepad equivalents are configured in DefaultInput.ini.
- Android virtual joysticks are enabled in DefaultEngine.ini. A native UMG touch overlay adds Interact, Trevor's action, Switch Hero and Sprint buttons.

## Android packaging

This repository folder is **not an APK**. To create one, open the project in UE 5.9, install the UE 5.9 Android toolchain (Android SDK 36 recommended, NDK r27c, Build Tools 36.0.0 and Java 21), configure Android SDK in Project Settings, then use Platforms > Android > Package Project. The project is set to target API 36 for current Google Play new-app/update requirements.

The GitHub runner used for the previous browser prototype does not contain Unreal Engine 5.9 or the matching Android toolchain. A successful HTML/WebView build cannot be represented as a native Unreal APK.

## Blender Mobile asset bridge

Use Blender Mobile to create and export OBJ props for the bank, then import them into Unreal's Content Browser under Content/Environment. Replace the primitive blockout meshes with these assets. OBJ carries mesh geometry but not a rig or animation; character animation requires rigged FBX assets and animation retargeting.

## Scope

This is a native-engine playable foundation/blockout, not a finished GTA-scale game. The placeholder models are intentionally simple and must be replaced with original, properly rigged character assets before the prologue can look cinematic.
