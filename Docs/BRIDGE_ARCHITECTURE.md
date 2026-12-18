# Integrated bridge: system architecture

Branch `feature/next-generation-integrated-bridge`, based on `codex/next-generation` (`1ebf27f`). All bridge equipment belongs to a fictional next-generation ship and follows publicly known ideas from modern civilian shipping. It does not describe any real vessel.

## Layers

| Layer | Where | Owns |
| --- | --- | --- |
| Physical model | `Source/Tralowiec207/HarborSim.h` | Hull, two independent engines and shafts, rudder, waves, wind, collisions. One integrator at 1/120 s |
| Ship state | `Harbor::State` (same file) | Position, heading, velocities, engine commands, helm, weather, clock |
| Environment | `WorldSim.h` | Seabirds, civilian traffic, climate |
| Scenarios | `GameSim.h` | Campaign, boundaries, checkpoints, score |
| Simulated sensors and devices | `BridgeSim.h` (new) | Telegraph levers, wheel, autopilot, device power and warm-up, GNSS, gyrocompass, anemometer, sounder sampling, fuel, engine temperatures, wipers, lights, horn, alarms |
| User interface | Browser: `Preview/bridge.js`, `Preview/voyage.js`. UE: `BridgeHUD.cpp`, `VoyageHUD.cpp` | Screens, labels and text. Screens redraw at 10 Hz |
| 3D interaction | Browser: `Preview/scene.js` (`bridgeRoom`), `bridge.js` (hit tests, dragging). UE: `BridgeRoom.cpp` | The room, lever and wheel animation, switches |
| Audio | Browser: `voyage.js` buses, `bridge.js` horn. UE: `CoastalAudio.cpp` (Codex) | Engines, sea, radio, equipment, interface |

`BridgeSim.h` is converted to JavaScript by `Tools/build_preview.py` (section `BEGIN BRIDGE`). The C++ and browser bridges therefore run the same code. `Tests/check.py` compares them after 2 minutes of autopilot steering.

## One source of truth

Every screen reads the same `State` and `Bridge`.

- Heading is `headingDeg(s.yaw)`; set course is `bridge.setCourse`.
- SOG and COG come from `speedX/speedY`, the same velocity the integrator uses. They include the current.
- Position is `latitude/longitude(s)`, the game-frame mapping already used by the HUD: 53.93° + x/111 300, 14.28° + y/65 500. It is a game datum, not a geodetic one.
- Wind is `windX/windY` from the weather model. Apparent wind subtracts the ship's velocity.
- Depth is the existing `echo()` sounder, sampled every 0.25 s.
- Lever positions animate toward `portCmd/stbdCmd`. The wheel animates toward `helm`. The rudder indicator shows the model's `rudder`.

The bridge changes the ship only through commands that already exist: `portCmd`, `stbdCmd` (telegraph) and `helm` (wheel, autopilot). `Tests/bridge.cpp` checks that a voyage with the bridge running is bit-identical to one without it.

## Telegraph and model compatibility

The keyboard has always changed each engine command in steps of 0.2 between −1 and 1. That is 11 positions per engine, which map directly to the 11 telegraph orders from full astern (−5) to full ahead (+5). No new engine model was added. Shaft response, thrust and the docking demo (43.38 s, 88/100 at that time) were unchanged.

## Interiors, first-person movement and VR (prepared, not implemented)

- The bridge room is in hull coordinates, so it rides the hull motion. Everything in it is a module with a local transform, the convention described in `NEXT_GENERATION.md`.
- Interaction goes through named hot spots: `bridgeHot` in the browser, components in UE. A future first-person or VR hand ray only needs to supply the same hot-spot hits.
- Doors, corridors, mess, cabins, the fictional engine room and the technical space are planned as further modules with sockets (ROADMAP_2027). They are not built here.

## Rendering notes

- Browser: from inside the room, the hull mesh is drawn with back-face culling so its walls do not block the view. The room is drawn in its own depth pass after the world, so it never intersects distant geometry. Displays are offscreen canvases mapped onto the projected screen quads with an affine transform.
- UE: the room is a set of boxes attached to the vessel actor and shown only in view 4. The instruments are a HUD strip in this first version.
