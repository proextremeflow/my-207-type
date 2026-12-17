# Test report: integrated bridge

Date: 2026-12-17, 14:11–14:16 CET. Branch `feature/next-generation-integrated-bridge`.
Environment: Linux cloud workspace, 2 vCPU, no GPU (Chrome with SwiftShader), g++ 13, Node 22, Playwright. **No Windows, no Unreal Engine.**

## C++ and generated JavaScript (`python3 Tests/check.py`, exit 0)

- Docking demo 43.3833 s, 87.713 points (88/100). `trials.csv` byte-identical to the 0.2 baseline.
- All earlier groups pass: tutorial, voyage, weather, world (12 901 checks), campaign (6585), Codex coastal and night tests.
- `Tests/bridge.cpp`, 44 checks:
  - 11 notches per engine, independent, levers follow the command within 1 s;
  - wheel at ±135° for full helm, rudder at 32° and −16°;
  - compass wraps (−0.5° → 359.5°, 725° → 5°), shortest turn across north;
  - GNSS round trip to the map frame; SOG 4.698 m/s against 4.700 m covered in 1 s; COG within 0.55° of the track;
  - head wind adds the ship's speed; beam wind seen at −67° off the bow under way, −90° stopped;
  - device warm-up, GNSS and power alarms, night mode;
  - autopilot holds 010° across north within 0.04° in 3 B and drops out without the gyro;
  - fuel and temperature follow the load (92 °C at full power vs 68 °C at dead slow);
  - the ship state is bit-identical with the bridge running.
- C++ and JS bridge agree after 2 minutes of autopilot steering.

## Browser (exit 0 for all)

| Suite | Groups |
| --- | --- |
| `browser.py` (classic) | 14 |
| `release.py` (title, menus, profiles, saves) | 6 |
| `postcard.py` (Codex NG) | passes |
| `bridge_ui.py` (new) | 8: room with five projected screens; levers by mouse (independent, notched, animation equals state); wheel by mouse and keys; switches, night mode, brightness; autopilot keys; chart waypoint and radar range by mouse; device power, warm-up, alarms; view cycle |

Screenshots (WebGL in SwiftShader, not UE): `Docs/Mostek-dzien.jpg`, `Docs/Mostek-noc.jpg` (night mode, 7 B, wipers on).

## Unreal Engine

Not compiled, not run. The bridge files (`BridgeRoom.cpp`, `BridgeHUD.cpp` and the edits in `HarborGame`, `Voyage`, `VoyageHUD`, `VoyageSession`) pass a syntax and name check with `g++ -fsyntax-only -Wshadow` against stub headers. Other files from the Codex branch use UE APIs the stubs do not declare (audio component, config, game user settings). Those stub errors are not real compile errors and say nothing about UE.

## Limitations

1. UE: not compiled. No Play run, no frame-rate data.
2. UE instruments are a HUD strip, not screens on the console. The UE wheel is a flat disc made of a box. There is no mouse interaction with 3D controls in UE yet.
3. No PBR materials. The room uses flat colours on boxes in both platforms.
4. UE has no horn sound, searchlight beam or navigation-light modes in the scene; their state exists.
5. Browser display text uses the system monospace font. Headless Linux falls back to a serif font; Windows has Consolas.
6. The radar shows the shoreline and civilian vessels only. It has no rain clutter, no gain or sea-clutter controls, and does not paint training targets.
7. The autopilot is a simple heading hold, without track mode.
8. Fuel and engine temperatures are fictional and have no effect on the ship.
9. Bridge state is saved in browser saves. UE saves do not include it yet.
