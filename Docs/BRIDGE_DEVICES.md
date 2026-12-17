# Bridge device catalogue (fictional next-generation ship)

All values are fictional game parameters. The chart is a game map and is marked **NIE DO NAWIGACJI**.

| Device | Data source | Shown | Controls | State |
| --- | --- | --- | --- | --- |
| Telegraph, port and starboard | `portCmd`, `stbdCmd` in 0.2 steps | Lever angle ±40°, order name (full ahead … full astern), shaft % | Drag the lever; Q/Z, E/C, W/S; gamepad as before | Browser 3D and UE 3D |
| Wheel and rudder indicator | `helm` → wheel ±135°; `rudder` from the model | Wheel rotation, rudder angle | Drag the wheel; A/D; gamepad axis | Browser 3D and UE 3D |
| Autopilot | Gyro heading, PD rudder command | AP mark, set course | Num 5 on/off (takes the current heading), Num 7/9 ±1°, Num 1/3 ±10°, click the gyro screen | Both |
| GNSS | Game-frame position, SOG, COG | Lat/lon in degrees and minutes, FIX status | Power (overhead panel, Ctrl+F1 in UE) | Both |
| Gyrocompass | `yaw` wrapped to 000–359.9° | Rose, heading, set-course bug | Power | Both |
| Anemometer | Weather wind, ship velocity | True wind (from, m/s, kn), apparent wind (angle off the bow, m/s), wind rose | Power | Both |
| Sounder | `echo()` every 0.25 s | Depth, shallow alarm under 5 m | Power | Both |
| Radar | Shoreline segments and civilian vessels within range | Head-up picture, 2.5 s sweep with fading trail, range rings | Click: 0.75 / 1.5 / 3 / 6 km | Browser full. UE: vessels and sweep |
| Chart display | Shoreline, own ship, COG vector, planned route | Up to 8 waypoints, bearing and distance to WP1 | Click: add a waypoint (the 9th clears the route); right click or top-right corner: scale 2–16k | Browser |
| Conning | All of the above | Heading, set course, SOG/COG, STW, ROT, rudder, depth, time, heel and trim, both engines (order, shaft, temperature), fuel | — | Both |
| Alarms and power | `bridge.alarms` | Low fuel, engine temperature, shallow water, no GNSS, large heel, sweep gear fault, device off; acknowledge | Click a device to switch it; `/` acknowledge | Both |
| Navigation lights | `bridge.navLights` | Off / under way / at anchor; changes the ship's lights at night | `'` or the LIGHTS switch | Browser lights. UE: state only |
| Searchlight | `bridge.searchlight`, bearing | Beam from the bridge roof | J or the switch | Browser |
| Horn | `bridge.horn` | Two-tone procedural horn in 3D | `` ` `` or the switch | Browser sound. UE: state only |
| Wipers | `bridge.wipers` | Off / interval / continuous, animated blades; clear most of the rain streaks | `;` or the switch | Both |
| Night mode and brightness | `bridge.night`, `bridge.brightness` | Red display palette, dimmed room, red overhead light; screens 20–100% | L, `\` | Both |
| Fuel and engine temperature | Fictional: fuel use ∝ shaft³, temperature follows load and sea | Conning, alarms | — | Both |
| Hull vibration | Shaft load and sea state | Small camera vibration in the room | — | Both |
| VHF radio | Existing fictional VTS (Codex) and channel/call keys K/I | Radio panel | K, I | Unchanged |
