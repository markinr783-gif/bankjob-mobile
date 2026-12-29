# Bad Thef Auto — Unreal Engine 5.9

This folder contains the **native Unreal Engine C++ project**. It is separate from the browser/WebView prototype in the repository root.

## Native UE foundation

- UE 5.9 C++ project and game/editor targets.
- Third-person ACharacter pawn with spring-arm camera and CharacterMovement collision.
- Michael and Trevor are the only possessable characters; Q switches between them.
- Collision-enabled bank shell, walls, teller counters, furniture, service door and vault blockout.
- Prologue director for Brad's hostage threat, Trevor knocking, Michael calming staff, the guard opening the service door, Trevor knocking the guard down, Michael binding him, vault, cash, Trevor rescuing Michael, Brad's rear exit, chase and Brad's ending.
- Basic HUD objective text and active hero/speed display.
- Arcade-style controllable getaway van with an independent unscaled BoxComponent collision root, swept movement, follow camera, gas/steering, boost and brake.
- Police pursuit car with a separate collision root and flashing red/blue beacons following the van during the escape.
- Police pursuit car with red/blue flashing beacons that follows the van during the escape.
- Default virtual joystick configuration for Android testing.

The bank environment is still a gameplay blockout, but a separate OBJ source kit now contains 128 grouped low-poly prop meshes (teller counter, ATM, vault door, bench, queue posts, ceiling light, cash shelf, staff door, planter and sign) with an MTL material library. Character visuals are procedural primitive blockouts with separate clothing details; final skeletal meshes, proper Animation Blueprints, sound, realistic vehicle physics and a saved UMAP still need production work. The getaway van and police pursuer are arcade-style gameplay blockouts, not simulation-grade vehicles. The native project has passed static source/asset checks, but has not yet been compiled or run inside Unreal Editor.

## Open in Unreal Engine

1. Install Unreal Engine 5.9 through the Epic Games Launcher on a Windows or Linux development machine.
2. Clone or download this repository, then open UE5/BadThefAuto.uproject.
3. Let Unreal generate project files and compile the C++ module.
4. Open the editor and press Play. The game mode creates the first bank blockout at runtime.
5. Run UE5/Content/Python/CreateBankPrologueMap.py from Tools > Execute Python Script to create /Game/Maps/BankPrologue. Set it as the Game Default Map before packaging.\n6. With BankPrologue open, run UE5/Content/Python/BuildBankPrologueProps.py. It merges the 128 source-kit parts into 10 assembled Static Mesh assets, places 17 decorative prop actors in the bank, disables their collision and shadow casting, and saves the level. The existing C++ blockout keeps responsibility for gameplay collision and hides only the duplicate visuals when the kit is present. The C++ prologue also animates the tagged vault/staff doors and hides the tagged cash pile when collected. Re-run the script safely to replace its previously generated prop actors.

## Controls

- WASD: move
- Mouse: camera
- Left Shift: sprint
- E: interact
- Q: switch Michael / Trevor
- Left mouse: Trevor's rescue action during the scripted rescue beat
- In van: left joystick/WASD = throttle and steering; Space = brake; Left Shift = boost; E = exit when stopped
- Gamepad equivalents are configured in DefaultInput.ini.
- Android virtual joysticks are enabled in DefaultEngine.ini. A native UMG touch overlay adds Interact, Trevor's action, Switch Hero, Sprint/Boost and Brake buttons.

## Android packaging

This repository folder is **not an APK**. To create one, open the project in UE 5.9, install the UE 5.9 Android toolchain (Android SDK 36 recommended, NDK r27c, Build Tools 36.0.0 and Java 21), configure Android SDK in Project Settings, then use Platforms > Android > Package Project. The project is configured for target API 36 because UE 5.9 lists SDK 36 as its recommended Android SDK. Store target-API policies can change independently and should be checked again when publishing.

The GitHub runner used for the previous browser prototype does not contain Unreal Engine 5.9 or the matching Android toolchain. A successful HTML/WebView build cannot be represented as a native Unreal APK.

## Blender Mobile asset bridge

The starter source kit is in UE5/ArtSource/BankPropsPack.obj and BankPropsPack.mtl. Run UE5/Content/Python/ImportBankProps.py to inspect the individual editable parts, or run UE5/Content/Python/BuildBankPrologueProps.py to build and place the assembled bank props used by the prologue. Blender Mobile can be used to adjust or extend static OBJ props where its importer/exporter supports the workflow. OBJ carries mesh geometry but not a rig or animation; animated characters require rigged FBX assets and animation retargeting.

## Scope

This is a native-engine playable foundation/blockout, not a finished GTA-scale game. The placeholder models are intentionally simple and must be replaced with original, properly rigged character assets before the prologue can look cinematic.
