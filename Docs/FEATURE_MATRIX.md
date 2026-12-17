# Feature and requirements matrix (integrated bridge brief, 17.12.2026)

Legend: **Done**: implemented and tested in C++ or the browser. **Partial**: works in one platform or as a simple form. **Missing**: not built. **Needs test**: written, not yet run where it must run (UE).

## Existing systems (audit)

| System | C++ model | Browser | UE code | Notes |
| --- | --- | --- | --- | --- |
| Hull dynamics, two engines, rudder, one integrator | Done | Done | Needs test | Demo 43.38 s / 88; `trials.csv` identical to 0.2 |
| Docking mission | Done | Done | Needs test | Unchanged |
| Voyage, coast, collisions, 7 starts | Done | Done | Needs test | |
| Weather 0–10, fog, time of day, seasons | Done | Done | Needs test | Seasons from Codex |
| Missions 1–12, campaign, checkpoints, boundaries | Done | Done | Partial | UE campaign wiring by Codex, not compiled |
| Seabirds, civilian traffic, beach life | Done | Done | Needs test | |
| Profiles, saves | — | Done | Needs test | UE binary save by Codex |
| Radar (2D overlay) | — | Done | Done | Kept; the new bridge radar is an additional screen |
| Gun, sweeps, smoke, MAYDAY | Done | Done | Partial | UE visuals partly placeholders |
| Blender ship model | — | — | — | `Art/Gardno207P.blend` unchanged; no Blender here |

## Brief requirements

| # | Requirement | State | Evidence |
| --- | --- | --- | --- |
| 3 | 3D bridge room: windows, console, helm station, commander's chair, wheel, two levers, switches, embedded monitors, day/night lighting, wipers, labels | Done in the browser; Partial in UE (boxes, HUD strip instead of embedded screens) | `bridge_ui.py`, screenshots `Docs/Mostek-*.jpg` |
| 3 | PBR materials | Missing | Flat-colour boxes; needs UE materials and Blender meshes |
| 4 | 11 telegraph orders per engine, animated, neutral, model-compatible | Done | `bridge.cpp` §1–2, `bridge_ui.py` levers |
| 4 | Mouse, keyboard, controller | Mouse and keyboard Done (browser); keyboard and controller unchanged in UE | |
| 4 | Indicators show simulation values | Done | One source; `bridge.cpp` parity |
| 5 | GNSS: position, SOG, COG, status, map | Done | `bridge.cpp` §5 |
| 5 | Gyrocompass 000–359, rose, current and set course, 360 wrap | Done | `bridge.cpp` §4 |
| 5 | Anemometer: true and apparent, m/s and kn, rose | Done | `bridge.cpp` §6 |
| 5 | ECDIS-like chart: own ship, scale, waypoints, route, "not for navigation" | Done (browser); Partial (UE: position text) | `bridge_ui.py` |
| 5 | Radar: sweep, scale, world objects | Done (browser); Partial (UE) | |
| 5 | Conning display | Done | |
| 6 | Nav-light panel, horn, searchlight, VHF, clock, alarms, heel and trim, engine temps, fuel, power panel, brightness, night mode | Done in the browser; state and HUD in UE, no UE horn sound, searchlight or light modes | |
| 7 | First-person movement architecture, interaction system, VR readiness | Browser: Done (playable release: `ShipWalk.h` rooms, doors, stairs, panels, `interior_ui.py`); UE: not wired | INTERIORS.md |
| 8 | Weather, day/night, rain, fog, wipers, engine sounds, wind and waves, hull vibration, civilian traffic, city lights, port sounds | Done (existing systems + wipers and vibration) | |
| 9 | Separated layers, one data source | Done | BRIDGE_ARCHITECTURE.md |
| 10 | Limited screen update rate, shared materials, modular devices | Done (10 Hz screens, shared boxes). LOD, profiling: Needs test in UE | |
| 11.1–9 | Lever independence, animation, wheel, compass, GNSS and map, wind, night mode, docking, scenarios | Done | `bridge.cpp`, `bridge_ui.py`, `check.py`, `browser.py`, `release.py`, `postcard.py` |
| 11.10–12 | UE 5.6 compile, Play, performance | **Blocked**: no Windows or UE in this environment | NativeBuild.md |


## Playable release (feature/playable-release, 17.12.2026)

| Priority | Requirement | C++ | Browser | UE | Evidence |
| --- | --- | --- | --- | --- | --- |
| P0 | Compile and run, `TralowiecSwinojscie.exe`, keep Start.cmd | — | — | **Blocked** (no Windows/UE) | NativeBuild.md, target file added |
| P1 | Controls, bridge, cameras, stable voyage | Done | Done | Not compiled | check.py, browser.py, bridge_ui.py |
| P2 | Graphics, water, audio, weather | Existing | Existing + interior lights, escape signs | Not compiled | screenshots |
| P3 | Walk through the ship: bridge, corridor, decks, crew room, engine room, technical room; doors, lights, collisions, stairs, interactions; ship sails on | Done | Done | Not wired | walk.cpp, interior_ui.py, Docs/Spacer-*.jpg |
| P4 | Singularity MVP: World, Resonance, Ghost, Core; causes, symptoms, consequences; ignore / investigate / counteract | Done | Done | Not wired | singularity.cpp, shipmind.cpp, interior_ui.py |
| — | Menu modes, settings (quality, resolution, volume, mouse, FOV), save/load | — | Done | Codex menu not compiled | interior_ui.py, release.py |
| — | Visual research | — | — | — | VISUAL_RESEARCH.md (text sources only, no videos watched) |
