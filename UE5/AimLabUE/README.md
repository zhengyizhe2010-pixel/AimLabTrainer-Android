# AimLab Trainer — UE5 Android Prototype

This is a **source scaffold**, not a packaged APK yet. It is deliberately separate from the existing Android/WebView app in the repository.

## Prototype scope
- Landscape first-person indoor training room.
- Character movement and camera control through Unreal input axes.
- Abstract luminous marker targets that disappear when tapped.
- No weapon models, firearm operation, ballistic simulation, or real-world weapon training.
- Designed for later UMG touch controls and saved custom HUD layouts.

## Engine and Android toolchain
The project descriptor currently targets Unreal Engine 5.8. Follow Epic's current Android requirements for the matching SDK/NDK/JDK versions. Android packaging must be performed by Unreal Editor/BuildCookRun on a machine with the Unreal Engine Android toolchain installed.

## Open
1. Install the matching Unreal Engine version and Android platform components.
2. Open `AimLabUE.uproject` in Unreal Editor.
3. Allow the IDE/project files to be generated and compile the C++ module.
4. Set up mobile touch interface controls in Project Settings / Touch Interface.
5. Package for Android ARM64 and test on a physical device.

## Known prototype limitations
- Uses Unreal Engine built-in primitive meshes as placeholders.
- Touch target selection is implemented, but a polished UMG HUD, configurable touch-layout editor, quality menu, and performance presets are still future tasks.
- This repository does not contain Unreal Engine binaries or cooked content, so an APK cannot be produced from GitHub Actions alone.
