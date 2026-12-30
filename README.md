# GTA 6 UDI Wheel Mod v0.9.1
Developed by UDI Gaming & Simulation.

This repository contains the C++ source snapshot for v0.9.1, including the native-clutch revision. This is an unofficial independent modification.

## What's new since v0.9.0
- Adaptive steering geometry for normal and high-lock drift setups, with progressive drift anti-lock force correction.
- Real Automatic HUD displays the actual gear in Drive and Sport (D1, D2, S1, S2).
- Adjustable progressive clutch bite point, engagement range and curve.
- Native clutch capacity and slip control on supported gearbox layouts.
- Verified zero-torque behavior enables free-rev in neutral or with the clutch fully depressed, even while rolling; unverified layouts retain fallback protection.
- Native clutch telemetry and separate fallback clutch assist.
- Updated force feedback presets; personal hardware identifiers and calibrations are excluded.

## Known limitations
**Adjustable cockpit camera is experimental and does not work reliably yet.** Occasional low RPM or slower acceleration can occur with partial clutch engagement. Real Automatic neutral and broader vehicle/hardware compatibility require more testing.

## Building
- Windows x64, Visual Studio C++ Build Tools, Windows SDK; use the x64 Native Tools Command Prompt.
- Obtain the compatible ViceHook 0.35.0 developer SDK from the official project (https://github.com/0x000NULL/vicehook/releases/tag/v0.35.0). The SDK is not redistributed here because its redistribution terms have not been verified. Place ViceHook.def and the inc/ headers under Dependencies/ViceHookSDK/.
- From src, run Build091.bat. Build artifacts remain in src and Dependencies/AudioHook27.
- The build script is adapted to build the camera helper from its included source instead of copying a prebuilt executable from a parent directory.
- The original release build log recorded successful regression tests. This source export has not been rebuilt or tested again.
- The released reader binary came from the earlier v0.9.1 staging build; its C++ and resource files are byte-identical to the files in the native-clutch staging folder. The released mod and camera helper match the native-clutch staging binaries by SHA-256. See docs/SHA256SUMS.txt for the release hashes.

See docs/README_EN.txt and docs/README_RO.txt for installation, config/ for the distributed generic settings, and THIRD_PARTY for third-party license notices. NOTICE_UDI.txt contains proposed terms for the original UDI contributions; approval by their rights holder is required before publication. No game files or proprietary runtime binaries are included.
