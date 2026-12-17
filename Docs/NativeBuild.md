# Native build, Shipping package and performance measurement (0.4)

Status on 2026-12-17: **not run.** The 0.4 work was done in a Linux cloud workspace without Windows, Unreal Engine, MSVC, a GPU or a game controller. The UE code was checked only for syntax and names against stub headers (`g++ -std=c++20 -fsyntax-only`). It has not been compiled by UnrealBuildTool, cooked or started. Everything below is the procedure that removes this blocker; none of its results exist yet.

## What blocks it

| Needed | Why | Where |
| --- | --- | --- |
| Windows 10/11 x64 | UE editor, MSVC and the Win64 package | target machine: Ryzen 7 9800X3D, RTX 5070 Ti, 32 GB |
| Unreal Engine 5.6 | `EngineAssociation` in `Tralowiec207.uproject` | Epic Games Launcher |
| Visual Studio 2022 with MSVC x64 | UnrealBuildTool compiles the C++ module | workload "Game development with C++" (or "Desktop development with C++") |
| Windows 10/11 SDK | linker and headers | installed with the workload |
| A physical joystick or gamepad | phase 6 acceptance | any XInput or DirectInput device |

## Option A: run it yourself (about 1–2 h, most of it compiling shaders)

1. Install UE 5.6 from the Epic Games Launcher. In Visual Studio Installer add the C++ game workload. Reboot if the installer asks.
2. Get the branch:
   ```
   git clone https://github.com/proextremeflow/my-207-type
   cd my-207-type
   git switch feature/weather-and-minesweeping
   git lfs pull
   ```
3. Run the whole check in PowerShell from the repository root:
   ```
   powershell -ExecutionPolicy Bypass -File Tools\Native-Check.ps1
   ```
   Options: `-EngineRoot "D:\UE_5.6"` if UE is not in the default folder, `-SkipEditor`, `-SkipShipping`, `-SkipPerf`, `-ResX 2560 -ResY 1440`.
4. The script checks the environment, builds `Tralowiec207Editor`, packages `MY207.exe` (Shipping, `-prereqs` adds the VC++ runtime installer), zips it to `Dist\MY207-0.4-Win64-Shipping.zip`, starts `MY207.exe -PerfRun` at 2560×1440 and copies the frame-time CSV and UE screenshots to `Saved\NativeCheck`.
5. Send back `Saved\NativeCheck\report.md`, the CSV, the `MY207_*.png` screenshots and, if a step failed, its log (`build-editor.log`, `package.log`). Compiler errors are in the last 40 lines that the script also prints.
6. Manual acceptance in the editor (Play) or in `MY207.exe`, checklist below.

## Option B: let Claude run it on your computer

Open this conversation in the Claude desktop app on the Windows machine, choose "Add folder" from the + menu and add the `my-207-type` folder. With access to a shell on that computer the same script can be run, errors fixed and the results committed. From a phone this is not possible: the app has to run on the computer that has UE.

## PerfRun mode

`MY207.exe -PerfRun` (or `UnrealEditor.exe Tralowiec207.uproject -game -PerfRun`) turns off VSync and the frame cap and runs six stages, each 6 s warm-up plus 30 s of measured frames:

| Stage | Start | Weather | Time | Fog |
| --- | --- | --- | --- | --- |
| open_sea_B0_noon | open sea (preset 4) | 0 | 13:00 | 0 |
| open_sea_B5_noon | open sea | 5 | 13:00 | 0 |
| open_sea_B10_noon | open sea | 10 | 13:00 | 0 |
| city_swinoujscie_B3_noon | inside Świnoujście port (preset 2) | 3 | 13:00 | 0 |
| river_mouth_B5_sunset | river mouth (preset 1) | 5 | 21:30 | 0 |
| city_swinoujscie_night_fog | Świnoujście port | 3 | 23:00 | 50 % |

The CSV in `Saved/Perf` has CPU, GPU, resolution and scalability in its header, then one row per stage: frame count, mean, p50, p95, p99 and max frame time in ms, mean FPS, 1 % low FPS, and the share of frames over 16.7 ms. Every frame time follows on a `# frames` line. The target from the brief, "stable 60 FPS at 1440p", is met for a stage when p99 ≤ 16.7 ms. These are frame times measured by the engine (`DeltaSeconds`), which include CPU and GPU. For a GPU split, repeat a stage with `stat unit` or `-csvprofile`.

A HighResShot is taken 2 s before each measurement window, so the screenshot frame is not counted.

## Manual acceptance checklist (UE)

Write the result next to each line in `Docs/TestReport-0.4.md`: OK, fault (with what happened) or not checked.

- [ ] Editor build without errors or new warnings in `Tralowiec207`
- [ ] Play from the editor: menu, F1–F5 missions, F6 sandbox, 1–7 free voyages
- [ ] Docking mission: demo T ends near 43.4 s with 88/100
- [ ] Cameras: V stern/bridge, G gun, 8 operator, Tab chart, F binoculars, 9 clean HUD
- [ ] Weather −/= 0–10, `,` `.` wind, 0 random; HUD shows the same values as the browser
- [ ] Time of day: PgUp/PgDn ±30 min, Home clock running, Ins summer/winter, End fog 0–100 %; the sun moves, night is dark, lighthouse and Stawa Młyny lights at night and in fog
- [ ] 0.5 world: gulls follow a slow ship and scatter after a shot; civilian craft move, give way and show lights at night
- [ ] 0.5 deck walk on 7
- [ ] Collisions with the coast and breakwaters end the run as in the browser
- [ ] Docking in the basin, lines, berth result
- [ ] Fictional sweep: N deploy and recover, tension, fault and recovery, targets found and cleared with the gun
- [ ] Gamepad or joystick: rudder and look axes, buttons, F10 calibration saved between runs
- [ ] `MY207.exe` started on a machine without UE (or after renaming the UE folder) from the unzipped package
- [ ] PerfRun finished and the CSV exists

## Not in UE yet

The browser preview has two features that the UE layer does not: procedural spatial sound (engines, wash, gulls, horns) and key/axis/button remapping with named profiles. The deck camera was ported in 0.5. UE keeps the 0.3 gamepad calibration. Porting them needs a working editor to test, so they were not written blind. The plan is in `Docs/TestReport-0.4.md`.
