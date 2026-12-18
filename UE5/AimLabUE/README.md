# AimLab Trainer 2.0 — UE5 Android Prototype

**Project version:** 2.0.0  
**Android package ID:** `com.aimlab.trainer.ue5`  
**Android version display:** `2.0`  
**Android version code:** `200`  
**Engine target:** Unreal Engine 5.8  
**Target:** Android ARM64, landscape

This UE5 project is a separate major-version prototype. It does not replace the existing 1.x Android app or its package ID.

## Implemented in this source milestone
- UE5 C++ project scaffold and Android landscape configuration.
- First-person character with camera attached to the player.
- Indoor training-room blockout and abstract marker targets.
- Basic touch movement: first active touch on the left half acts as a virtual movement stick; first active touch on the right half controls camera look.
- Tap-to-clear abstract training markers.
- Android app identity set to version 2.0 with a separate package name so it can coexist with the 1.x app.

## Planned next milestones
1. UMG touch-layout editor: drag, resize, opacity, hide/show, save multiple layouts.
2. Polished indoor environment, lighting, materials, audio and target animations.
3. Training modes, score report and local settings persistence.
4. Graphics presets, resolution scale and device-tested frame-rate options.
5. Android packaging, install testing and performance profiling on the target phone.

## Open and build
1. Install Unreal Engine 5.8 with Android platform support.
2. Install the Android SDK/NDK/JDK versions required by Epic for that exact UE release.
3. Open `AimLabUE.uproject` in Unreal Editor and compile the C++ module.
4. Set up a playable default map and configure mobile UI assets in the editor.
5. Package for Android ARM64 and test on a physical device.

## Important status
This repository contains **source code only**, not an APK. The project has not yet been compiled by Unreal Build Tool or tested on an Android device. Unreal Engine binaries and the licensed engine build environment are not available in ordinary GitHub Actions runners, so a successful APK build cannot be claimed here.

The project is a fictional spatial-reaction training game. It does not implement real firearm operation or real-world ballistic simulation.
