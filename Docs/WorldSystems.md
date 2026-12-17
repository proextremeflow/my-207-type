# Systemic world (0.5): seabirds and civilian traffic

Code: `Source/Tralowiec207/WorldSim.h`, shared by Unreal and the browser (converted to JavaScript by `Tools/build_preview.py`). Tests: `Tests/world.cpp`, C++/JS parity in `Tests/check.py`, browser group in `Tests/browser.py`.

The world has no script and no timeline. Each agent follows a few local rules and reads the same inputs as the player: weather, wind, waves, time of day, fog and visibility, the ship's position, speed and sweep gear, and gunfire. Nothing in the world feeds back into the ship model, missions or scores, so every 0.2–0.4 regression stays bit-identical. It does report events: give-way warnings, contacts, sound signals and flushed birds. These go to the HUD, the audio and the after-action report.

## Seabirds (48 gulls in 3 flocks)

| Rule | Input | Behaviour |
| --- | --- | --- |
| Flocking | neighbours within 30 m | separation under 4 m, alignment, cohesion |
| Seek with arrival | goal | slow down near the goal; gulls cannot hover, so they circle at 7 m/s or more |
| Follow the working ship | ship within 1.5 km, gear streamed or speed under 4.5 m/s | each bird holds its own slot 24–36 m astern over the wake at 6–14 m |
| Rest on the water | sea under 4, daylight, flock timer | the flock lands for 1–2.5 min, then takes off |
| Flush | ship within 120 m of a sitting bird | the bird takes off away from the ship; the flock is startled |
| Gunfire | shot within 900 m | panic: scatter away from the ship and climb; decays over 20 s |
| Roost | sun below −6° or sea 8 and above | the flock flies to its shore roost and sits until conditions allow |
| Wind | wind vector | air speed is the bird's own; the wind carries it over the ground |
| Wing beats | climb, low speed, panic | flapping at 3.2 Hz, otherwise mostly gliding |

## Civilian traffic (6 vessels)

Passenger ferry, city ferry across the Świna, two yachts, a fishing boat and a tour boat to Międzyzdroje. The shapes are procedural boxes, not plans of real ships. Routes are polylines through water; `Tests/world.cpp` samples every 5 m against `Swina.nav`.

| Rule | Behaviour |
| --- | --- |
| Weather | yachts and the tour boat sail only below 5 B, without fog and in daylight, otherwise they return and wait at their first point. The city ferry stops at 8 B. The fishing boat works 03:00–13:00 below 7 B. The ferry holds only at 10 B |
| Visibility | speed × 0.6 under 2 km, again × 0.6 under 800 m. One long blast every 2 min under 1 km |
| Give way | ship within 320 m and 70° of the bow: turn 35° to starboard and halve speed. Ends beyond 480 m or 110°. Five short blasts if the ship stays within 160 m |
| Arrival | slow down near a waypoint, wait at the ends of the route |
| Land | a step that would end on land is refused: the vessel stops and turns toward its route |
| Night and fog | masthead, side and stern lights; lit windows on the ferry |
| Contact | counted once per encounter when the hulls overlap; shown in the HUD and the report |

## Examples of emergent situations

- In mission 3 or 4 the streamed gear and low speed draw gulls astern. The first round fired scatters them. They come back as the panic fades.
- A ship racing out of the river mouth flushes the flock sitting there. The birds lifting off show the player where the ship is heading, even from the chart view.
- Weather that worsens in mission 2 empties the bay: the yachts head home, the tour boat turns back and the gulls go to roost. Only the ferry stays out.
- In morning fog the ferry slows in the channel and sounds every two minutes. A player who ignores it meets it in the narrows. It gives way to starboard, but a contact is still possible and goes in the report.
- At dusk with gear streamed in a rising wind, the flock follows the ship until the sun goes down, then leaves for the roost.

## Bird-like objects

The current scenarios contain no objects that imitate birds. If a fictional scenario adds one, telling it apart will use a game-only rule (for example a marker that the operator reveals by holding the binoculars on it), not real recognition features.

## Cost

One world update (48 birds, 6 vessels) takes about 8 µs in C++ on the 2-core test machine and runs at 30 Hz, every fourth model step. The browser draws birds within 1.6 km and vessels within 9 km. UE draws the birds as one instanced mesh and each vessel as four boxes and one light.
