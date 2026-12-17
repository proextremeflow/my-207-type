# Test report 0.3

Branch `feature/weather-and-minesweeping`, based on `43ca1e2` (0.2). Results are listed separately for C++, the browser and Unreal Engine, as `AGENTS.md` requires.

Environment: Linux x86-64 cloud sandbox, 2 vCPU Intel Xeon, g++ 13.3.0 (C++17), Node 22.23.5, Python 3, Playwright 1.63.0 with Google Chrome for Testing 158 (headless, SwiftShader WebGL). No Unreal Engine, MSVC, Windows, GPU or gamepad. Date 2026-12-17.

## Summary

| Layer | Result |
| --- | --- |
| C++ model and tests | Pass. 23 docking tests, the voyage regression and the new weather, sweep and mission test with 1 372 285 checks |
| C++ / JavaScript parity | Pass. Docking demo, cruise sample and a new weather + sweep + gunnery sample agree within 10⁻⁷ |
| 0.2 regression | Unchanged. Demo 43.38 s and 87.7 points, voyage sample identical, `trials.csv` byte-identical to 0.2 |
| Browser (Chromium) | Pass. 11 groups: the 8 groups from 0.2 and 3 new ones |
| Unreal Engine 5.6 | **Not built and not run.** Sources pass only a g++ syntax and name check against stand-in headers |

## Commands

```bash
python3 Tests/check.py      # exit 0
python3 Tests/browser.py    # exit 0, CHROMIUM_PATH=/usr/bin/google-chrome
```

## C++ (Tests/sim.cpp, Tests/voyage.cpp, Tests/missions.cpp)

| Area | What is checked | Result |
| --- | --- | --- |
| Docking (0.2) | 23 tests, 64 randomized command sequences, demo 43.383 s / 87.71 | Pass, values unchanged |
| Voyage (0.2) | 7 starts, 17 965 hull samples on the trail, Baltic to lagoon on helm only in 3533 s, shore, chart edge, targets, cooldown, traverse | Pass, unchanged |
| 11 weather levels | Monotonic wind, wave and visibility. Bounded roll (≤ 22°), pitch (≤ 10°) and heave. Motion zero only at level 0. Heading held within 25° for 4 min at every level | Pass, worst error 1.47° (level 9) |
| Head and following sea, level 10 | Pitch between 2° and 10° | Pass, 6.1° and 6.5° |
| Transitions | At most 0.12 level/s, 0 → 10 in 83.3 s, wind at most 4°/s, wraps through 180° the short way, goal rounding and clamping | Pass |
| Random weather | Fixed seed gives identical runs, goal stays 0–10, at least 3 changes in 15 min | Pass |
| Stability | 15 min at level 10 with alternating full helm: finite state, speed below 12 m/s | Pass |
| Sweep states | Deploy 20 s, recover 15 s, overspeed leads to a fault, no detection while faulted, slower recovery, strain reset | Pass |
| Targets | Wet, inside the area, distinct, reproducible. Not hittable before surfacing, hittable after, 0.2 floats untouched | Pass |
| Missions | Every mission starts afloat. Missions 1–5 completed with player commands only | Pass: 2846 s, 987 s, 989 s, 1274 s (6 gear faults at 6 B), 4035 s |
| Terminal state | A completed mission freezes time, position and shots; sandbox limits | Pass |
| Basin at level 0 | No motion and no weather | Pass |

## Browser (Tests/browser.py)

| Group | Result |
| --- | --- |
| Layout at 6 viewports, touch, conditions, neutral, pause, resume, menu | Pass (0.2) |
| Manual docking win 43.40 s / 87.7, hard contact, demo win | Pass (0.2) |
| Voyage controls, independent shafts, bridge, binoculars, VHF, chart, time scale | Pass (0.2) |
| Three floats by touch, keyboard and mouse | Pass (0.2) |
| Land collision and retry | Pass (0.2) |
| **Missions 1–6 from the menu and restart; weather keys, panel slider, wind and random mode; gear stream and recover; operator camera; clean HUD** | Pass (new) |
| **Weather ramp lock in mission 2; sandbox weather, targets and start; after-action report after grounding** | Pass (new) |
| **Controls screen, no duplicate key bindings, virtual gamepad (proportional helm with dead zone, engine steps with LB/RB, stop, gear, weather and wind with triggers, pause, gun and fire), calibration and inversion** | Pass (new) |
| No WebGL fallback | Pass (0.2) |

The gamepad tests use a virtual gamepad object in the page. No physical controller was connected.

## Screenshots

These are browser screenshots from play, rendered with headless Chromium and SwiftShader. The mission 3 shots come from a script that sails using player commands only: helm, engine orders, the gear key, the gun traverse stick and the trigger.

- [Sztorm.jpg](Sztorm.jpg): start 5 at 9 B, stern camera, rain and spray.
- [Tral.jpg](Tral.jpg): mission 3, operator camera, gear streamed, 2 targets found.
- [Cel.jpg](Cel.jpg): gun view on a surfaced training target.
- [Trafienie.jpg](Trafienie.jpg): "CEL ZALICZONY" after the hit.

No Unreal screenshots exist yet.

## Performance

| Measurement | Result |
| --- | --- |
| Model in C++ (`-O2`, sandbox CPU), mission 6 with 8 targets and gear out | 0.62 µs per 1/120 s tick at level 0, 0.68 µs at level 10 |
| Model in Node (generated JS) | about 30 µs per tick, 3.6 ms per simulated second; unchanged by the weather level |
| Browser rendering | Not measured. Headless SwiftShader frame times do not represent an RTX 5070 Ti |
| Unreal, 1440p at 60 FPS on Ryzen 7 9800X3D / RTX 5070 Ti | Not measured: no build. The 49 × 49 wave grid is updated on the CPU every frame (about 7 200 wave evaluations), to be profiled first |

## Unreal Engine status

Not available here, so not compiled, not launched and not played. The new code uses the APIs already present in the project plus the standard UE5 gamepad keys, `GetInputAnalogKeyState`, `UProceduralMeshComponent::UpdateMeshSection`, `UExponentialHeightFogComponent::SetFogInscatteringColor`, `GConfig` and the `scalability` console command.

A g++ `-fsyntax-only` pass against permissive stand-in headers found and fixed one real error: a range-for with `auto*` over `TArray<TObjectPtr<>>`. That check confirms names and types only against the stand-ins, not against the engine.

## Acceptance checklist for a machine with UE 5.6

The 0.2 checklist in [Start-Codex.md](Start-Codex.md) still applies. In addition:

- [ ] `Tralowiec207Editor Win64 Development` compiles without UHT, compiler or linker errors.
- [ ] Docking demo still ends at about 43.4 s with 88/100 at 30, 60 and 120 FPS.
- [ ] `=` raises the weather in steps. Hull heave, pitch and roll, the local wave grid, fog and sun follow smoothly. At level 0 the voyage looks as in 0.2.
- [ ] F1–F6 and Shift+1–7 start missions; R restarts the same mission; the report shows time, targets, shots, faults, weather.
- [ ] `N` streams floats and cables; overspeed shows AWARIA; `N` recovers; targets surface and can be cleared with the gun; the cross moves with roll.
- [ ] `8` operator camera, `9` clean view, `F8` presets, `F10` calibration values persist after restart.
- [ ] Xbox-layout gamepad: proportional helm, D-pad engines, triggers + D-pad weather and wind, A fire, X gear, Start pause.
- [ ] Frame time at 1440p on the reference PC at levels 0, 5 and 10, at the city entrance and in the exercise area; profile `PresentWeather()`.

## Not done in 0.3

- **Phase 4, coastal improvements.** Not started. The terrain pipeline (`Tools/build_region.py`) and the collision outline are tested together. A geometry change needs a new OSM extract, an LOD and instancing pass in both renderers, and a fresh collision check. That did not fit this sprint without risking the verified navigation.
- **Phase 2, native validation.** Requires a machine with UE 5.6 (see the checklist above).
- Unreal audio and spray, a native in-game slider and a native touch UI.
