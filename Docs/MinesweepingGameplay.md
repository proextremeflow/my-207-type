# Fictional minesweeping gameplay (0.3)

Version 0.3 adds a simplified sweeping game mode. Everything in it is fictional: the targets are made-up training targets, and the sweep is an abstract game mechanic.

It does not reproduce operational naval minesweeping procedures, real equipment configurations or real neutralization parameters. The numbers below are game rules chosen for pacing and readability, and they are kept in one place (`HarborSim.h`) so they can be tuned.

## Loop

1. Stream the gear with `N` (gamepad X) while under way.
2. Pass over the exercise area. A training target that comes inside the swept band surfaces with a visual and audio cue.
3. Switch to the bow gun (`G`) and engage the surfaced target as an arcade target.
4. A hit clears it: water column, sound, counter and progress update.
5. Recover the gear with `N` before returning to harbour (mission 5).

## Sweep gear states

| State | Enter | Leaves when | Gameplay |
| --- | --- | --- | --- |
| Stowed | start, or recovery finished | `N` | No effect. Strain resets to 0 on reaching this state. |
| Deploying | `N` from stowed | 20 s, gear length 0 → 100% | Strain accumulates if the tension is over 100%. |
| Streamed | deployment finished | `N`, or a fault | Detects targets when the speed through water is at least 1 m/s. |
| Recovering | `N` from any other state | 15 s to stowed, 30 s after a fault | No detection. |
| Fault | strain reaches 100% | `N` starts the slow recovery | No detection. Red floats and slack cables. Fault counter +1. |

**Tension** (shown as a percentage) = gear length × ((speed / 4.8 m/s)² + 0.9 × turn rate / 3.5°/s + 0.035 × level × shelter). Above 100%, strain grows by 0.6 × (tension − 1) per second. Otherwise it relaxes by 0.05 per second. Fast running, hard turns and heavy weather therefore lead to faults. Mission 4 at level 6 produced 6 faults with the test autopilot, which recovered and redeployed each time.

## Detection band

A target is found while the gear is streamed, the ship makes at least 1 m/s through the water, and the target is between 40 and 220 m astern and within 55 m of the track. The HUD reports "za wolno" when the speed is too low. The radar shows the band as a shaded area.

## Training targets

- Up to 8 per run (`MaxTargets`). Mission 3 has 4, mission 4 has 5, mission 5 has 4, and the sandbox 0–8.
- Placed in a 800 × 800 m exercise area centred at (4600 N, −2700 E) in game coordinates, on the Pomeranian Bay north-east of the 0.2 target range.
- Positions come from a hash of the area seed and the target index, so a seed always gives the same layout. The default seed depends on the mission, count and level. The sandbox accepts a seed.
- `Tests/missions.cpp` checks that every generated target is in open water, inside the area and distinct, and that two runs give the same layout.

## Surface engagement

The existing 2 × 23 mm mount and its `shoot()` rule are reused. There is no second weapon system.

- Only surfaced, uncleared targets can be hit. The lateral tolerance is 3.0 m (3.5 m for the 0.2 floats) and the range 3–205 m.
- When a floating target and a training target are both on the line of fire, the closer one counts.
- Roll offsets the line of fire (see [WeatherSystem.md](WeatherSystem.md)), so waves make gunnery harder. The cross moves with the offset.
- A hit sets the target as cleared, shows "CEL ZALICZONY" with a water column and a low boom, and updates the counters. The 0.2 floats keep "TRAFIENIE".

## Missions

| # | Name | Start | Weather | Objective |
| --- | --- | --- | --- | --- |
| 1 | Wybrzeże Bałtyku | off Międzyzdroje, heading west | 2 B | Four waypoints along the coast to the city port in Świnoujście |
| 2 | Pogarszająca się pogoda | 2.9 km north-east of the entrance | ramp from 2 to 8 B over 7 min, wind from the north-west | Reach the breakwaters, then shelter beyond Stawa Młyny |
| 3 | Trałowanie, spokojnie | south edge of the exercise area, heading north | 1 B | Find and clear 4 targets |
| 4 | Trałowanie, sztorm | as 3 | 6 B | Find and clear 5 targets |
| 5 | Ćwiczenie łączone | inside the port, heading out | 3 B | Reach the area, clear 4 targets, recover the gear and return to the fictional harbour point |
| 6 | Piaskownica | any of starts 1–7 | slider 0–10, optional random | Clear the chosen number of targets, or free play with 0 |

Waypoints are reached within 180 m. Mission progress is the waypoint fraction for missions 1–2, and (found + cleared) / (2 × count) for the sweep missions. Mission 5 adds 20% for reaching the area and 20% for the return. A finished mission freezes the simulation and opens the after-action report with time, distance, targets, shots and accuracy, gear faults, maximum strain, the strongest weather and progress. `R` restarts the same mission with the same settings.

`Tests/missions.cpp` completes each of missions 1–5 using only player commands (helm, engine orders, gear toggle, traverse, trigger): 2846 s, 987 s, 989 s, 1274 s and 4035 s of game time.

## Content boundaries

- Targets are fictional training objects with no explosive or technical detail. Clearing one is an arcade hit with a generic water effect.
- No real sweep types, depths, speeds, cable lengths or influence signatures are modelled. The band, speeds and timings are game rules.
- The game is entertainment, not a training system.
