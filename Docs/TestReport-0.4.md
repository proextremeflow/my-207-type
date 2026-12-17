# Test report 0.4 (Sprint 0.4: native Unreal Engine and environmental fidelity)

Date: 2026-12-17. Branch `feature/weather-and-minesweeping`, based on 0.3 commit `0009721`.
Environment for every result below: Linux cloud workspace, 2 vCPU Xeon, no GPU (Chrome 158 with SwiftShader), g++ 13.3, Node 22, Playwright 1.63. **No Windows, no Unreal Engine, no MSVC, no game controller.**

Results are reported separately for C++, the browser and UE, as AGENTS.md asks.

## C++ model (`python3 Tests/check.py`, exit 0, run 2026-12-17 10:27 CET)

- Docking demo: 43.3833 s, score 87.713 (88/100). Unchanged from 0.2 and 0.3.
- `trials.csv` byte-identical to the 0.2 baseline (`cmp` with the saved copy).
- `Tests/missions.cpp`: 1 372 295 checks, all 0.3 mission and weather results unchanged (M1 2846 s, M2 987 s, M3 989 s, M4 1274 s, M5 4035 s).
- New 0.4 checks: sea fog scales visibility (fog 1 → 1.5 % of clear visibility, fog 0 → identical), solar elevation at Świnoujście: midsummer noon 59.5°, midwinter noon 12.6° (expected 90 − 53.92 ± 23.44), midsummer sunrise 04:31 and sunset 21:38 local time, midwinter sunrise and sunset inside 07:50–08:40 and 15:20–16:10, morning sun in the east and evening sun in the west, running clock wraps at midnight.
- C++/JS parity sample extended with fog and sun position: agree within 1e-7.
- At default settings (no fog, clock not running) the clock and fog fields do not touch the dynamics. The 0.2 and 0.3 regressions above prove it.

## Browser preview (`python3 Tests/browser.py`, exit 0, run 2026-12-17 10:30 CET)

All 0.3 groups pass, plus five new ones:

| Group | What is checked |
| --- | --- |
| Time of day, fog | slider 00:00–23:59 drives the sun; night frame mean luma 16 vs 83 at noon (pixels read from the WebGL canvas); running clock wraps 23:59 → 00:00; fog 80 % gives visibility under 1 km in the HUD |
| Deck camera | `7` toggles; W/S walk, A/D turn; engine orders untouched; deckhouse blocks the centreline; side walkway passes it; bow limit at x = 17 m |
| Key remap and profiles | remap W → J swaps the two keys; controls text marks it; saved profile survives reset and reload from localStorage; remapped key drives the engines |
| Axis and button remap | on a virtual 6-axis device: rudder moved to axis 4, fire to button 5 with swap; reset returns defaults |
| Spatial audio | Web Audio graph builds: 2 engine and 2 bow-wash HRTF panners, winch, harbour |

Headless Chrome runs SwiftShader on 2 CPU cores, so no frame-rate figures are given for the browser.

Screenshots from the browser renderer (not UE): `Docs/ZachodSlonca.jpg`, `Docs/Noc.jpg`, `Docs/Mgla.jpg`, `Docs/Poklad.jpg`, `Docs/Profile.jpg`.

## Unreal Engine 5.6: not run

| Item from the brief | State |
| --- | --- |
| 1. Compile, fix errors, run, verify missions, cameras, weather, controls, collisions, docking, mine mechanics | **Blocked.** Only a syntax and name check of all `.cpp` files against stub UE headers on Linux (`g++ -std=c++20 -fsyntax-only`, 6 files, 0 errors). This catches typos, not UE API or linker problems. |
| 7. 60 FPS at 1440p on Ryzen 7 9800X3D / RTX 5070 Ti, weather 0, 5, 10 and near the city | **Blocked. No measurement exists.** `-PerfRun` mode written to produce it (6 stages, CSV with p50/p95/p99 and 1 % low). |
| 8. Shipping `MY207.exe` without UE, ZIP, instructions | **Blocked.** `Source/MY207.Target.cs`, `Tools/Native-Check.ps1` (BuildCookRun Shipping with `-prereqs`, ZIP, SHA-256), `Docs/Install-Windows.md` prepared. The script was not executed: there is no PowerShell or Windows here. |
| 9. Real UE screenshots | **Blocked.** PerfRun takes a HighResShot per stage. |
| 6. Physical joystick | **Not verified.** Remapping tested only with a virtual device in the browser. |

Procedure to remove the blocker: `Docs/NativeBuild.md`.

## UE code added in 0.4 (unverified)

- Sun direction, colour and intensity from the shared solar model; fill light dims at night; fog inscattering darkens with the light.
- Keys in a voyage: PgUp/PgDn ±30 min, Home running clock, Ins summer/winter, End fog 0–100 % in 25 % steps. HUD line with time and fog.
- Point lights for Świnoujście lighthouse (4 s on, 1 s off) and Stawa Młyny (light for 8.5 s of every 10 s) at night and in fog.
- `-PerfRun` mode (`PerfRun.cpp`), `MY207` game target.

## Not done in 0.4, and why

- **UE: spatial sound, key/axis remapping with profiles, deck camera.** Written for the browser and tested there. In UE they need an editor to test input and audio; writing them blind would add untested code paths to a build that has never compiled.
- **Wave displacement on the GPU in UE.** The browser already displaces the wave grid in the vertex shader. In UE this needs a material with World Position Offset, which is a `.uasset` made in the editor; the runtime-built scene has no material assets yet.
- **Ship model (materials, glass, railings, bridge interior).** Needs Blender (`Art/Gardno207P.blend`, `Tools/bake_ship.py`) and UE materials. Neither is available here. The physical model was not touched.
- **New coast geodata, HLOD, sector streaming.** The workspace cannot download map tiles (network allowlist). The existing OSM/OpenFreeMap geometry already contains the Świnoujście lighthouse, Stawa Młyny, beaches, dunes, forest and city blocks; their positions match public coordinates within about 30 m (lighthouse 53.9160 N 14.2843 E, Stawa Młyny 53.9262 N 14.2774 E). HLOD and streaming are editor features. The browser already culls 1.6 km terrain cells by distance per quality preset.
- **Detailed military infrastructure:** deliberately not modelled, as the brief asks.
