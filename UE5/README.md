# BAD THEFT AUTO — Unreal Engine 5.9

This folder is the **main native game project**. It is not a WebView wrapper and does not embed the browser prototype.

## Native gameplay foundation

- UE 5.9 C++ project with game/editor targets.
- Third-person ACharacter pawn with CharacterMovement and spring-arm camera.
- Michael and Trevor are the only playable/possessable characters; Q switches between them. Brad is a story NPC.
- Runtime bank blockout with collision-enabled walls, teller counters, furniture, service door and vault.
- Prologue director for the hostage threat, Trevor's door knock, Michael calming staff, the guard encounter, vault/cash interaction, rescue beat, rear exit, getaway and police chase.
- Objective HUD and active hero/speed display.
- Mobile touch buttons and Android virtual joystick configuration.
- Arcade-style getaway van with a swept collision root and a following police vehicle with flashing beacons.
- Separate OBJ/MTL bank prop source kit with 128 grouped low-poly objects.

The current visuals are an intentional gameplay blockout. Characters and vehicles use procedural primitive meshes; a complete production pass still needs rigged character meshes, Animation Blueprints, polished vehicle physics, sound, cinematic camera work, and a larger mission/world system. The native project has static source/asset checks, but must still be compiled and played in Unreal Editor before it can be called a tested build.

## Open and run

1. Install Unreal Engine 5.9.
2. Open `BadThefAuto.uproject` and compile the C++ module when prompted.
3. Run `Content/Python/CreateBankPrologueMap.py` using **Tools → Execute Python Script**. It creates `/Game/Maps/BankPrologue`.
4. Press Play.

The C++ GameMode creates the blockout and actors at runtime. The generated map is saved as a project asset and is the configured game default map.

## Controls

- WASD: move
- Mouse: camera
- Left Shift: sprint
- E: interact
- Q: switch between Michael and Trevor
- Left mouse: Trevor's rescue action during the scripted rescue beat
- In van: WASD/left stick for throttle and steering; Space for brake; Shift for boost; E to exit while stopped
- Gamepad mappings are in `Config/DefaultInput.ini`.
- Android virtual joystick and native UMG touch buttons are configured in the project.

## Android packaging

See the repository's [ANDROID_BUILD.md](../ANDROID_BUILD.md). The helper scripts under `Scripts` call Unreal Automation Tool and require a locally installed UE 5.9 Android toolchain. The old Gradle/WebView APK path is removed.

## Bank prop import

- Source: `ArtSource/BankPropsPack.obj` and `ArtSource/BankPropsPack.mtl`.
- Import script: `Content/Python/ImportBankProps.py`.
- The script splits grouped OBJ meshes into centered per-prop import tasks under `/Game/Environment/BankProps`.

OBJ is for static geometry; it does not carry a character rig or skeletal animation. Use properly rigged FBX assets for animated characters.
