# Changelog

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
