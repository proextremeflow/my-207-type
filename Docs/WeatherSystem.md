# Weather system (0.3)

Weather is a single value from 0 to 10, inspired by the Beaufort scale. It changes wind, waves, ship motion, visibility, clouds, rain, spray, sound and how hard the ship is to steer. All relations are approximate and chosen for play. They are not a marine forecast and the game makes no claim of certified maritime accuracy.

The model lives in the shared subset of `Source/Tralowiec207/HarborSim.h`, so Unreal Engine and the browser preview run the same code. `Tests/check.py` compares the two after 90 s of mission 4 with a wind change, a jump to level 8, sweep gear and gunnery. They agree within 10⁻⁷.

## State

| Field | Meaning |
| --- | --- |
| `sea` | Current level, 0–10. Approaches `seaGoal` at 0.12 per second, so 0 to 10 takes about 83 s. |
| `seaGoal` | Requested level. `setWeather()` rounds and clamps to 0–10. |
| `windFrom` | Direction the wind blows from, radians, 0 north, 90° east. Approaches `windGoal` at 4°/s along the shorter way round. |
| `windGoal` | Requested direction. `setWind()` wraps it to ±180°. Default is west. |
| `randomWeather` | When set, every 75–135 s the goal moves by up to ±3 levels and the wind by up to ±40°. A Park–Miller generator stored in `seed` makes a run reproducible. |
| `heave`, `pitch`, `roll` | Display motion of the hull. Not used by the horizontal integrator. |
| `maxSea` | Highest level reached, for the mission report. |

## Relations

| Quantity | Formula | Level 0 | Level 5 | Level 10 |
| --- | --- | --- | --- | --- |
| Wind speed | `0.836 · B^1.5` m/s (empirical Beaufort relation) | 0 | 9.3 m/s | 26.4 m/s |
| Gusts | factor `1 + 0.14 sin(0.31 t) + 0.06 sin(1.7 t + 0.4)` | | | |
| Probable wave height | `0.09 · B² · shelter` m, close to the usual Beaufort table | 0 | 2.25 m | 9.0 m |
| Wave period | `3.2 + 0.85 · B` s | 3.2 s | 7.5 s | 11.7 s |
| Visibility | `24 km · exp(−0.36 · max(0, B − 3)) · (1 − 0.25 · rain)` | 24 km | 11.7 km | 1.4 km |
| Rain | `clamp((B − 5.5) / 3.5)` | 0 | 0 | 1 |
| Cloud cover | `clamp(0.15 + 0.085 · B)` | 0.15 | 0.58 | 1 |
| Spray | `clamp((B − 4) / 5) · shelter` | 0 | 0.2 | 1 |

`shelter` reduces waves by location: 0.25 in the docking basin, 0.6 between the breakwaters (`x < 150`), 0.3 in the river and canal (`x < −1150`), 0.55 on the lagoon, 1 at sea.

## Waves

Two deterministic wave trains travel downwind (`waveAt()`):

- train A: angular frequency ω, wave number k = ω²/g, 69% of the amplitude;
- train B: 1.37 ω, 1.8769 k, 20° off the wind, phase offset 1.3, 31% of the amplitude.

Their sum, scaled to half the wave height, gives the surface elevation. The browser vertex shader (`Preview/scene.js`, `kind 7`) and the Unreal grid (`PresentWeather()` in `Voyage.cpp`) evaluate the same function. Both build a local grid that follows the ship and fades into the distant flat water.

## Effect on the ship

Every weather load is exactly zero at level 0. As a result the 0.2 results are unchanged: the docking demo (43.38 s, 87.7), the voyage parity sample and `trials.csv` are identical to the 0.2 baseline.

- **Wind on the superstructure.** The existing 108 m² side load now uses the true wind vector plus the 0.2 basin wind. A 38 m² frontal load uses the true wind along the hull, without the ship's own speed, so calm runs are unchanged.
- **Wave slopes.** The slopes under the bow and stern produce sway, yaw and surge. Each load is scaled to 6% of the hull weight times the slope. This makes quartering seas push the stern around.
- **Added resistance.** `30 · H² · u|u|`.
- **Display motion.** Heave follows 92% of the mean surface under the hull with a 0.45 s lag. Pitch follows 0.8 × the slope between bow and stern, limited to ±10°, with a 0.8 s lag. Roll follows 2.4 × the slope across the beam, limited to ±22°, with a 1.2 s lag.
- **Gun.** The line of fire is offset by 0.25 × roll. Both crosshairs show the offset, so the player can fire as the roll passes zero.

Measured in `Tests/missions.cpp`: open water, 3 m/s, beam seas (wind from the west, heading north), 4 minutes per level, a bang-bang heading hold at 4 Hz.

| Level | Wind | Wave | Max roll | Max heading error |
| --- | --- | --- | --- | --- |
| 0 | 0 m/s | 0 m | 0° | 0° |
| 2 | 2.4 m/s | 0.36 m | 2.2° | 0.9° |
| 4 | 6.7 m/s | 1.44 m | 6.1° | 1.3° |
| 6 | 12.3 m/s | 3.24 m | 10.7° | 1.4° |
| 8 | 18.9 m/s | 5.76 m | 14.6° | 1.4° |
| 10 | 26.4 m/s | 9.0 m | 17.9° | 1.4° |

At level 10 in a head sea the pitch reaches 6.1°, and 6.5° in a following sea. A 15 minute run at level 10 with alternating full helm stays finite and below 12 m/s. Every level remains playable. The difficulty shows mainly as drift, roll and longer turns, and in gunnery, not as loss of control.

## Presentation

| Effect | Browser | Unreal |
| --- | --- | --- |
| Waves | Local grid, 40–80 cells depending on preset, normals from the analytic gradient, whitecaps from 2.5 B | 48 × 48 cells of 8 m, normals from finite differences, far water lowered to the trough |
| Clouds | Sky shader coverage and darkening | Sun intensity × (1 − 0.6 · cloud) |
| Visibility | Haze coefficient max(1.05·10⁻⁷, 3/V²), so fair weather looks as in 0.2 | Fog density 0.003 · max(1, 24 km/V), start distance scaled, colour towards grey |
| Rain | 50–200 streaks on the HUD canvas, slanted by the relative wind | Up to 240 canvas streaks |
| Spray | 6–18 particles at the bow, scaled by speed | Not implemented |
| Sound | Filtered noise for wind (gain and cutoff follow the level and gusts), band noise for rain | Not implemented, no audio assets in the project |
| Camera | On-board cameras follow the hull. The chase camera uses 25%, 50% or 100% of the motion (menu setting) | On-board cameras follow the hull, the chase camera 50% |

## Controls

Before a voyage the weather slider in the missions panel sets the starting level for free starts, docking and the sandbox. During play: `−` / `=`, the Weather panel, or a gamepad with LT + D-pad. The wind direction uses `,` / `.`, the independent wind slider, or RT + D-pad. `0` toggles random weather. During mission 2 the level follows the mission ramp and the level controls are locked. See [Controls.md](Controls.md).

## Known limits

- One wave spectrum for the whole map. Shelter is a step function of position, not a fetch model.
- Hull motion is kinematic, from the wave surface, and does not feed back into the horizontal dynamics beyond the slope loads.
- Parameters are game estimates. No sea trials or model basin data are behind them. Docs/Fizyka.md keeps the separation between sourced facts and estimates.
