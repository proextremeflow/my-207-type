# Test report 0.5 (Sprint 0.5: native playable release)

Date: 2026-12-17. Branch `feature/weather-and-minesweeping`.
Environment for every result below: Linux cloud workspace, 2 vCPU, no GPU (Chrome with SwiftShader), g++ 13.3, Node 22, Playwright. **No Windows, no Unreal Engine, no MSVC, no controller.** The user's Windows computer was not connected to this work: `list_computer_folders` returned no folders.

## Acceptance criteria from the brief

| Criterion | State |
| --- | --- |
| Working `MY207.exe` | **Not met.** Never built. |
| Play without the UE editor | **Not met.** Depends on the Shipping package. |
| All existing missions work | Met in the C++ model and the browser. **UE not verified.** |
| Keyboard, gamepad, joystick | Browser: keyboard, virtual gamepad and a virtual 6-axis joystick in tests, remapping and profiles. UE: keyboard and standard gamepad code with calibration; remapping not ported. **No physical device tested.** |
| Regression tests kept | Met: demo 43.38 s / 88/100, `trials.csv` byte-identical to 0.2, all mission results unchanged. |
| Real performance measurements | **Not met.** `-PerfRun` mode is ready; no measurement exists. |
| Stable 60 FPS | **Unknown.** No GPU measurement. |
| Run instructions | `Docs/Install-Windows.md`, `Docs/NativeBuild.md` |
| Bug and limitation report | this file |
| Current documentation | README, CHANGELOG, Docs/WorldSystems.md, Docs/Controls.md |

## C++ model (`python3 Tests/check.py`, exit 0)

- Docking demo 43.3833 s, score 87.713; `trials.csv` identical to 0.2; missions M1–M5 unchanged.
- `Tests/world.cpp`, 12 901 checks:
  - civilian routes in water (sampled every 5 m);
  - the ship state is bit-identical with and without the world running;
  - calm day: 5 of 6 vessels under way, flocks hold together (largest flock radius about 19 m);
  - 32 gulls follow a slow ship astern; 8 s after a shot, 2 are left within 150 m;
  - a flock settles on calm water and the ship flushes it;
  - the birds roost at night and leave in the morning;
  - at 7 B yachts and the tour boat are back and waiting;
  - fog: 16 sound signals and a slower ferry;
  - the city ferry gives way 54° to starboard without contact;
  - the world is deterministic;
  - one world update costs about 8 µs.
- C++/JS parity: civilian traffic and event counters are exact. Bird positions agree to 1e-7 relative at 25 s. Flocking is chaotic, and libm and V8 differ in the last bit of trigonometric results, so the bird positions are not compared after longer runs.

## Browser (`python3 Tests/browser.py`, exit 0)

All 0.3 and 0.4 groups pass, plus "Seabirds and civilian traffic in the voyage". Screenshots from the browser renderer (not UE): `Docs/Mewy.jpg` (gulls following the ship, ferry giving way), `Docs/Prom.jpg`.

## Unreal Engine 5.6

Only a syntax and name check of all 7 `.cpp` files against stub headers, now also with `-Wshadow`, because UE treats shadowed names as errors. It found two shadowed names and two identifiers (`near`, `floor`) that would break under the Windows headers. All are fixed. This check does not prove that UE compiles, links or runs.

## Known bugs and limitations

1. **UE never compiled, run or packaged.** Every UE feature since 0.3 is unverified.
2. **No UE sound**: spatial sound, gull calls and horns exist only in the browser.
3. **No UE remapping or profiles**: UE keeps the 0.3 gamepad calibration (F10).
4. **UE waves still on the CPU** (48 × 48 grid); GPU displacement needs an editor-made material.
5. **Ship model unchanged** (needs Blender).
6. **Civilian craft are boxes**, with no wake or bow wave. Their hulls are not checked against breakwaters, only their centres. A large ferry in the narrows can visually overlap a breakwater head.
7. **A civilian contact has no consequence** beyond the HUD and the report; missions do not fail on it.
8. **Bird and vessel avoidance of each other** is not modelled.
9. Browser: birds and lights keep a minimum on-screen size, so very distant birds look slightly too large.
10. Headless browser tests use SwiftShader, so no browser frame rate is reported.

## To remove the blocker

Open this conversation in the Claude desktop app on the Windows computer with UE 5.6 and choose "Add folder" for `my-207-type`; or run `powershell -ExecutionPolicy Bypass -File Tools\Native-Check.ps1` and send back `Saved\NativeCheck`. Details: `Docs/NativeBuild.md`.
