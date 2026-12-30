GTA 6 UDI WHEEL MOD - v0.9.1
UDI Gaming & Simulation
Installation and user guide | EN

Hi everyone!

I developed this mod for players who want to drive in GTA 6 using a
steering wheel, pedals and shifter, with a more simulation-like feel.

I used a Thrustmaster TX to develop, calibrate and test the mod.
I also tested an earlier version with a Logitech G29 on another PC, where the wheel worked. I tested
it on standalone Vodka and on Vodka Continued through Americas Launcher,
using ViceHook 0.35.0 and game build 1.0.2.1 (1794606036). I included my
own force feedback settings, which you can adjust to suit your wheel.
This is a work-in-progress release; I have not verified every wheel model
or launcher.

I made this mod for offline/single-player use. You need Windows, a
DirectInput-compatible wheel, pedals, a launcher that supports ViceHook
and a compatible game version. A shifter and head tracking are optional.
I have not included the game, launcher or ViceHook in my archive.

============================================================
1. DOWNLOAD VICEHOOK
============================================================

ViceHook is required to load my mod into the game. Simply copying the
wheel mod will not work if ViceHook is not installed.

Official ViceHook releases:
https://github.com/0x000NULL/vicehook/releases

I recommend version 0.35.0, which I used for testing:
https://github.com/0x000NULL/vicehook/releases/tag/v0.35.0

1. Open the 0.35.0 release page.
2. Scroll down to Assets (expand the list if necessary).
3. Download ViceHook-0.35.0-windows-x64.zip.
   Do not download the Source code archive: it does not contain the
   ready-to-install binaries.
4. Right-click the downloaded ZIP and select Extract All.
5. Open the extracted folder. It contains a folder named bin.

If ViceHook 0.35.0 is already working in your active launcher, you
can skip to section 3. If you are changing ViceHook versions, back up
the old files outside the mods folder first.

============================================================
2. INSTALL VICEHOOK MANUALLY
============================================================

Close the game and launcher completely before installing anything.

A. Find your launcher's active mods folder.

   - Standalone Vodka:
     Open the folder where you installed VODKA, then open mods.
     Example: D:\Games\VODKA\mods
     Your drive letter and installation location may be different.

   - Americas Launcher with Vodka Continued:
     Press Win + R, enter %LOCALAPPDATA%\vodka-continued\mods
     and press Enter. This is the location I used for my test.

   - Americas Launcher with classic Vodka:
     Check the active runner's mods directory. Depending on the
     installation, it may be:
     %LOCALAPPDATA%\vodka\mods
     or
     %LOCALAPPDATA%\AmericasLauncher\sources\vodka\target\release\mods
     I have not tested this variant separately. Do not copy the files
     into random folders; use the one your active runner loads.

   - Other launchers:
     Check whether your launcher supports ViceHook and where it loads
     mods. See the ViceHook project's launcher guide:
     https://github.com/0x000NULL/vicehook/blob/main/docs/wiki/launchers.md
     I cannot guarantee compatibility with untested launchers.

B. Open the bin folder from the extracted ViceHook archive.

   For the standard manual installation, copy these files:
     ViceHook.dll
     ViceLua.asi
     ViceLuau.asi
     ViceJS.asi
     ViceModSdk.asi
     ViceMenu.asi (optional, if you want the ViceMenu trainer)

C. Paste the files directly into the mods folder from step A.
   DO NOT copy the entire bin folder. The DLL and ASI files must be
   directly inside mods, not inside mods\bin.

   If you already have a working trainer, ViceMenu.asi is not required
   by my wheel mod. Do not install two copies of ViceHook or overwrite
   unrelated mods without a backup.

   The official ViceHook package also includes install.bat as an
   alternative. I recommend the manual steps above if you want to
   choose your exact launcher folder. You do not need to run install.bat
   if you have correctly copied the binaries from bin.

============================================================
3. INSTALL GTA 6 UDI WHEEL MOD
============================================================

1. Extract GTA_6_UDI_Wheel_Mod_v0.9.1.zip.
2. Open the mods folder inside my extracted archive.
3. You will find the file UDI_WheelMod.asi and the folder UDI_WheelMod.
4. Select BOTH the file and the folder, press Ctrl + C, then paste with
   Ctrl + V into the SAME mods folder where you installed ViceHook.
5. Leave the contents of UDI_WheelMod intact on a fresh install.
   Do not move its executables or INI files out of the folder.

Your final folder structure should look like this:

mods\
    ViceHook.dll
    ViceLua.asi
    ViceLuau.asi
    ViceJS.asi
    ViceModSdk.asi
    ViceMenu.asi          (optional)
    UDI_WheelMod.asi
    UDI_WheelMod\
        UDI_WheelReader.exe
        UDI_CameraMouse23.exe
        WheelHardware.ini
        WheelTuning.ini

IMPORTANT: UDI_WheelMod.asi must be next to ViceHook.dll, and the
UDI_WheelMod folder must be in the same location. Do not create mods\mods.

If you have an older UDI version, back it up outside mods first.
Do not leave two active UDI plugins (for example,
UDI_ManualTransmission.asi and UDI_WheelMod.asi).

============================================================
4. SET UP YOUR WHEEL IN THE GAME
============================================================

1. Connect your wheel, pedals and shifter (if you have one). Make sure
   the manufacturer's software detects them and force feedback is ON.
2. Start the game normally through your launcher. Do not manually
   launch UDI_WheelReader.exe, UDI_CameraMouse23.exe or a BAT file.
3. Enter the game and press Ctrl + U to open GTA 6 UDI Wheel Mod.
4. Hardware setup opens automatically on a fresh installation. If you
   want to repeat it later, select Hardware setup (wheel / pedals).
   Perform setup with the vehicle stationary.
5. Follow the instructions on the screen:
   - Center the wheel, release all pedals and put the shifter in N.
     Then press Enter.
   - Turn fully left and right when prompted.
   - Release and fully press each pedal as instructed.
   - Hold each requested gear and press Enter to map it.
   - Press S to skip an optional clutch, shifter or unavailable gear
     when the skip option is shown.
   - Press Enter at the end to save. Esc cancels the setup.
6. Wait for the reader to connect (it starts automatically), then
   choose START wheel control. Check steering and pedals while stopped.
7. Choose your vehicle and transmission mode, then test at low speed.

Navigation: Up/Down to select, Left/Right to adjust values, Enter to
confirm and Esc/Backspace to return. The default menu shortcut is
Ctrl + U. You can change shortcuts in Keyboard shortcuts. To stop
the mod, choose STOP wheel control; Ctrl + Alt + K is the emergency
stop. Ctrl + Shift + U is the menu recovery shortcut.

============================================================
5. REAL AUTOMATIC - MANUAL PADDLE MODE (M)
============================================================

Choose Real Automatic in Transmission & clutch. I have preset the
selector positions to use the H-pattern shifter as an automatic selector:

   H1 = P (Parking)
   H2 = D (Drive)
   H3 = S (Sport)
   H4 = M (Manual, paddle shifts)
   R  = Reverse
   No gear selected = N (Neutral)

These are the default settings included in the distribution. You can
change the positions in Transmission & clutch using the Real auto P,
D, R, N, S and M slot settings. Select a free slot to avoid conflicts.
Existing saved custom positions are respected on updates unless you
change them yourself. The separate Sport and Manual toggle buttons
are no longer used: select S or M directly with your shifter.

Open Controls / button mapping. Choose Paddle shift up (+), press Enter
then pull the upshift paddle. Choose Paddle shift down (-), press Enter
then pull the downshift paddle. You can also bind keyboard keys.
Select H4 (or your configured M slot) to shift manually with the paddles.

In M the current forward gear is retained on entry while driving.
The HUD shows M1, M2, M3, etc. Each paddle press shifts one gear.
The gearbox blocks unsafe downshifts, never shifts above the available
gears, and returns to M1 when stopped. There is no automatic upshift
in M. D and S retain their existing behavior.

The wheel status in the menu now shows the product name reported by
DirectInput for the calibrated wheel, rather than a fixed TX label.
If the name cannot be read, it shows a generic connected status.

============================================================
v0.9.1 - DRIFT GEOMETRY AND PROGRESSIVE CLUTCH
============================================================

In Force feedback & assists / Tyre & steering geometry:
- Adaptive drift geometry: ON by default. I use the vehicle's verified
  native road-wheel lock when available. Verified wide-lock setups are
  not reduced by the normal handling lock percentage.
- Unreported drift lock: 60 degrees (adjustable). If the game cannot
  provide the lock and sustained high-angle sliding is observed, I use
  this estimate for that vehicle until native geometry becomes available
  or the driver changes vehicle. It is not a measurement.
- Drift anti-lock force: 100%. The correction fades excessive outward
  force near the end of physical wheel travel during a slide; normal
  steering and inward countersteer are preserved. Start with low motor
  intensity if using a powerful wheel.

In Transmission & clutch:
- Clutch bite point: 55%, engagement range: 70%, engagement curve: 100%.
- Clutch torque assist: 100%. I use this assist only as a fallback
  approximation when native clutch coupling cannot be confirmed.
  It adds no throttle.
- I improved native clutch control, including progressive slip.
  In neutral or with the clutch fully depressed, you can rev the
  engine while moving without holding the brake where the mod
  verifies zero torque through the transmission. On unverified
  configurations, fallback protection remains and free-rev may be
  limited.
- I tested declutching and free-rev in manual mode on Vodka Continued.
  Partial clutch slip may occasionally leave RPM low with slow vehicle
  acceleration; I plan to refine this behaviour.
- Real Automatic HUD displays the actual forward gear in D and S
  (D1, D2, S1, S2, etc.).

============================================================
6. FORCE FEEDBACK
============================================================

I enabled FFB by default and included the settings I use on my
Thrustmaster TX. Other wheels may produce different forces. Before
your first START, check Master intensity and Motor limit under
Force feedback & assists. With a powerful wheel, start with low
values and increase them gradually until the force feels right.

I included settings for self-aligning torque, speed-dependent damping,
friction, inertia, grip and road effects. You can adjust them in the game
without editing INI files.

If the menu displays "Driver reports conflicting FFB switch status",
stop the vehicle. Check the manufacturer's control panel and the wheel
itself to make sure FFB is actually ON. With wheel control and FFB ON,
open Force feedback & assists, select Confirm driver FFB ON and press
Enter. Press Enter again ONLY after verifying that FFB is ON, then
select START wheel control.

The confirmation is saved only for that wheel. Clear driver confirmation
removes it. Never confirm if the actual FFB switch is off, if there is
a power/safety issue or if gain is zero. If the wheel produces unexpected
force, stop the mod immediately using Ctrl + Alt + K.

============================================================
7. FEATURES I INCLUDED
============================================================

- Manual: H-pattern shifter and clutch. Real Automatic: P, R, N, D, S, M,
  with configurable mappings. Simple Automatic: native game gearbox.
  D shifts earlier at light throttle and S holds higher RPM; full
  throttle delays shifts. You can change modes while driving.
- Engine start when pressing the accelerator (ON by default,
  configurable). After the engine stops, release and press the
  accelerator again when nearly stationary. In manual mode use
  neutral or the clutch.
- Separate Car / Moto / Boat steering profiles, 180 to 1800 degrees.
  Match your physical wheel rotation in the manufacturer's software.
  I cannot guarantee 1:1 in-game steering wheel animation.
  Motorcycles use compatible transmission behavior without forced
  reverse; boats use native propulsion.
- Configurable force feedback, also for motorcycles and boats,
  adapted to vehicle type and available game telemetry.
- Wheel, shifter and keyboard button mapping: indicators, hazards,
  lights, horn, handbrake, look controls and mod functions.
- Compact Driving HUD: transmission mode, gear, speed and RPM;
  adjustable position, size and displayed indicators.
- Head tracking: OFF by default. Use OpenTrack with FreeTrack output
  (AITrack optional) and enable Head tracking in the main menu.
  It can operate independently of the adjustable cockpit camera.
- Adjustable cockpit camera (EXPERIMENTAL): height, distance, FOV,
  hide character. If image distortion appears, turn it off and use
  the original first-person camera (F7 on the launcher I tested).
- Realistic Handling and Native Stability for compatible cars.
- Automatic saving of settings, calibration and mappings. Adjust
  them in the game and keep them for your next session.

============================================================
8. UPDATING, UNINSTALLING AND TROUBLESHOOTING
============================================================

To update: close the game and reader, back up UDI_WheelMod.asi and the
UDI_WheelMod folder, then replace only UDI_WheelMod.asi,
UDI_WheelReader.exe and UDI_CameraMouse23.exe for a compatible update.
Do not overwrite your INI files if you want to keep your calibration,
settings and mappings.

If the menu does not appear: check that ViceHook.dll and UDI_WheelMod.asi
are in the same active mods folder. Check ViceHook.log and try
Ctrl + Shift + U. Make sure you do not have two copies of the mod.

If the wheel is not detected: check the manufacturer's software, then
repeat Hardware setup in the game. Do not launch the reader manually.

If other features do not work, check the game version, ViceHook, mappings
and wheel settings. Diagnostic logs in UDI_WheelMod can help troubleshoot
issues. Do not publicly share personal INI files or logs without
checking them first.

To uninstall: close the game, move UDI_WheelMod.asi and the entire
UDI_WheelMod folder outside mods. Do not remove ViceHook if other mods
need it. Do not modify the original game files.

Thank you for testing and for your feedback!
UDI Gaming & Simulation

v0.9.1: automated regression tests, adaptive steering, drift force,
progressive clutch control, zero-torque checks and D/S HUD tests passed.
I also conducted an approximately 21-minute manual transmission test
on Vodka Continued: the engine could rev freely in neutral and with the
clutch fully depressed, without significant unintended propulsion in
those tests. I have not yet separately validated the revised neutral
behaviour in Real Automatic. Other transmission types, vehicles, wheels
and launchers remain subject to testing.
See NOTICE_UDI.txt and the THIRD_PARTY folder for copyright and license information.
