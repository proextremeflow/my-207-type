# Changelog

## [Unreleased] — playable release (feature/playable-release)

- **P0:** new game target `TralowiecSwinojscie` (`TralowiecSwinojscie.exe`), default in `Tools/Native-Check.ps1` (`-Target MY207` keeps the old name); installer accepts either exe and adds a desktop shortcut; `Start.cmd` unchanged. **UE was not compiled or run**: blockers and build steps in `Docs/NativeBuild.md`.
- **Walk through the ship** (`ShipWalk.h`, shared C++/JS): fictional interior with corridor, crew room, technical room, engine room, stairs to the bridge and to the engine room, three sliding doors, panels, walls and sub-stepped collisions. Browser rendering of the rooms, mouse look, E to use doors and panels, helm hand-over to the bridge view. The ship keeps sailing on its last orders and autopilot.
- **HAURATRONS SINGULARITY ENGINE MVP**: generic `SingularityCore.h` (Resonance: history, baseline anomalies, trends, 60 s forecast, dependency graph, symptom matching; Ghost: 7-D intent, Utility AI, idle option, fairness limits; Core: event bus and memory, intent adaptation from player feedback, seeded generator, decision diagnostics) and the ship adapter `ShipMind.h` with 8 fictional faults (causes, symptoms, rooms, repair at a panel). F8 diagnostics panel in the browser, radar clutter, masthead lamp fault, bilge water.
- **Menu**: Rejs w trudnych warunkach, Zwiedzanie okrętu, Tryb emergentny; „Cumowanie (tryb klasyczny)”. Settings: mouse sensitivity and FOV. Saves include the Singularity state and the walker.
- Tests: `Tests/singularity.cpp` (40), `Tests/shipmind.cpp` (124, multi-seed long play), `Tests/walk.cpp` (26), C++/JS parity for all three in `Tests/check.py`, `Tests/interior_ui.py`. Docs: SINGULARITY_ENGINE, INTERIORS, VISUAL_RESEARCH, TestReport-Playable, NativeBuild (blockers).

## [Unreleased] — integrated bridge (feature/next-generation-integrated-bridge)

- Shared bridge layer `BridgeSim.h` (C++ and generated JS): 11-notch telegraphs for both engines, wheel, autopilot with set course, GNSS, gyrocompass, anemometer (true and apparent wind), sounder, device power with warm-up, fictional fuel and engine temperatures, wipers, lights, searchlight, horn, alarms with acknowledgement, night mode and brightness.
- Browser: a 3D bridge room (view 4) with console, wheel, two levers, switches, seats, window frames, wipers and day/night lighting. Five displays projected onto the console (conning, radar, chart, gyro and wind, alarms and power) at 10 Hz. Mouse and keyboard control. Navigation-light modes, searchlight beam, vibration, horn. Saves include the bridge.
- UE (not compiled): the same state ticked with the ship, room view 4 attached to the vessel, animated levers, wheel and wipers, instrument strip, bridge keys.
- Tests: `Tests/bridge.cpp` (44 checks, C++/JS parity), `Tests/bridge_ui.py`. Docs: BRIDGE_ARCHITECTURE, BRIDGE_DEVICES, FEATURE_MATRIX, TestReport-Bridge.

## [1.0.0-rc.ng2] — wersja testowa, niepublikowana

- Fikcyjna nazwa DZIERZGOŃ i numer 647 na rufie, burtach, tablicach oraz w menu głównym.
- Bez zmian mechanik, fizyki, otoczenia i scenariuszy.
- Wymagany audyt prawny oznaczeń i zasobów oraz akceptacja właściciela przed dystrybucją.

## [1.0.0-rc.ng1] — wersja robocza, 17.12.2026

- Nowa tożsamość HAURATRONS, menu, O grze i ekran wyboru rejsu.
- Dwa dodatkowe tryby, pocztówka z aparatem oraz nocny powrót z fikcyjnym VTS PL/EN.
- Alternatywna panorama, cztery pory roku, warunkowy lód, życie plaży, sezonowe stada i ruch cywilny.
- Podłączenie kampanii, trzech profili, zapisów, dźwięku i aparatu w kodzie Unreal. Natywny odbiór pozostaje otwarty.
- Procedura Win64 z wersjonowaniem, kontrolą danych, źródłami ODbL oraz opcjonalnym instalatorem NSIS.
- [Wyniki i ograniczenia](Docs/CODEX_HANDOFF.md) oraz [plan wydania i prac w 2027 r.](Docs/ROADMAP_2027.md).

## [0.5] – unreleased (branch feature/weather-and-minesweeping)

The native Windows build, `MY207.exe` and real frame-rate measurements are **still not done**: no Windows machine with Unreal Engine has been connected to the work. See Docs/TestReport-0.5.md.

### Added

- **Systemic world** (Docs/WorldSystems.md), shared by UE and the browser:
  - 48 procedural seabirds in 3 flocks: boids, seek with arrival, following a working ship, resting on calm water, flushed by the ship, scattered by gunfire, night and gale roosts, wind drift and wing beats;
  - 6 civilian vessels on water-checked routes, reacting to weather, time of day and fog: speed limits, a long blast in fog, giving way to starboard with hysteresis, five short blasts, night lights, contact count.
- Browser: rendering of birds and civilian craft (lights and birds keep a readable size at a distance), procedural gull calls and horn signals in 3D, a HUD notice, and civilian traffic and flushed birds in the after-action report.
- UE: the same world (instanced birds, box craft with mast lights), the deck walk on 7, HUD notices.
- Generator: fixed-size double arrays in `struct World`, `constexpr` double tables, `static_cast<int>`.
- Tests: `Tests/world.cpp` (12 901 checks: routes, the world never changes the ship, flocking, following and scatter, flush, roost, gale, fog, give way, determinism, cost), C++/JS parity, a browser group.

### Fixed

- Identifiers `near` and `floor` that would clash with Windows header macros and globals under MSVC. Shadowed names in `PerfRun.cpp` and `VoyageHUD.cpp` that UE builds treat as errors. Found with `g++ -Wshadow` against stub headers.

### Unchanged

- Docking demo 43.38 s / 88/100, `trials.csv`, all mission results.

## [0.4] – unreleased (branch feature/weather-and-minesweeping)

Native Unreal build, Shipping package and frame-rate measurement are **prepared but not run**: the work was done without Windows or Unreal Engine. See Docs/NativeBuild.md and Docs/TestReport-0.4.md.

### Added

- **Time of day** 00:00–23:59 with a solar model for Świnoujście (sun bearing and elevation by date, summer/winter), running clock, sunrise and sunset sky, stars, dark nights. Shared by UE and the browser.
- **Sea fog** 0–100 %, independent of the wind, lowering visibility and the HUD figure.
- **Water (browser):** colour follows weather and light, sun glitter tied to the sun position, churned water astern and a bow wave, fogged horizon.
- **Night lights:** Świnoujście lighthouse and Stawa Młyny light characteristics (decorative), ship running lights, lit city windows.
- **Spatial procedural sound (browser):** engines per shaft, bow wash, winch, gun, hull creak on fast roll, distant harbour, all generated from noise and oscillators with HRTF panning. No recorded samples.
- **Remapping (browser):** any key, any controller axis or button, swap on conflict, named profiles saved in localStorage.
- **Deck camera (browser, key 7):** walk the main deck; the deckhouse is passed on the side walkways.
- **UE:** sun, fill light and fog driven by the clock; PgUp/PgDn, Home, Ins, End keys; beacon point lights; `-PerfRun` scripted measurement to CSV with screenshots; `MY207` game target.
- **Windows tooling:** `Tools/Native-Check.ps1` (environment check, editor build, Shipping package, ZIP, PerfRun), `Docs/NativeBuild.md`, `Docs/Install-Windows.md`.
- Tests: fog and solar checks in Tests/missions.cpp, parity extended, five browser groups.

### Unchanged

- Docking demo 43.38 s / 88/100, `trials.csv`, all 0.3 mission results.

## [0.3] – unreleased (branch feature/weather-and-minesweeping)

### Added

- **Weather 0–10.** Inspired by the Beaufort scale: smooth transitions, wind direction with an independent control, fixed-seed random mode, two deterministic wave trains, display heave, pitch and roll, and game-scaled wind and wave loads. The weather also sets visibility, cloud, rain, spray and wind/rain sound. Shared by Unreal and the browser. See Docs/WeatherSystem.md.
- **Fictional contact sweep.** Five gear states (stowed, deploying, streamed, recovering, fault), tension and strain, deterministic training targets in a generated exercise area, an operator camera, and visual and audio cues. See Docs/MinesweepingGameplay.md.
- **Surface engagement.** Surfaced training targets are cleared with the existing 2 × 23 mm mount. Roll offsets the line of fire and the cross shows it.
- **Five missions and a sandbox** with objectives, progress, restart and an after-action report.
- **Gamepad.** Standard layout with per-axis dead zone, sensitivity and inversion. Calibration screen in the browser (localStorage) and in Unreal (F10, GameUserSettings.ini).
- **Controls screen** generated from one binding table. Docs/Controls.md.
- **Clean HUD (9)**, graphics presets (browser low/medium/high, Unreal F8 scalability) and a camera-motion setting.
- Tests/missions.cpp, a new C++/JS parity sample in Tests/check.py, three new browser groups, Docs/TestReport-0.3.md and four screenshots.

### Changed

- `voyageTick()` takes a fractional traverse for analog input. Integer callers are unaffected.
- The VHF weather channel reports the live weather.
- `R` and the result dialog restart the same mission with the same settings.

### Unchanged on purpose

- Docking demo 43.38 s and 87.7 points, the voyage parity sample and `trials.csv` are identical to 0.2. All new loads are exactly zero at level 0.
- The keyboard layout of 0.2. New keys only use free positions.

### Not verified

- Unreal Engine build and Play. Not available in the development environment (see Docs/TestReport-0.3.md).

## [0.2] – 43ca1e2

Offline Świna region, coast contacts, cruise dynamics, arcade targets, bridge instruments, WASD, binoculars, twin mount, touch and keyboard WebGL preview, browser checks and UE handoff.
