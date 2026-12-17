# Controls (0.3)

The keyboard layout of 0.2 is unchanged. The new keys use positions that were free. In the browser one table (`bindings` in `Preview/game.js`) drives the controls screen. `Tests/browser.py` checks that every key in that table appears once. Unreal shows the same layout on its controls page (`C` in the menu).

## Keyboard

| Key | Action | Since |
| --- | --- | --- |
| W / S | Both engines one step ahead / astern | 0.2 |
| Q / Z, E / C | Port / starboard engine one step | 0.2 |
| X | Both engines to zero, the ship keeps its way | 0.2 |
| A / D, ← / → | Helm; in the gun view ← / → train the mount | 0.2 |
| V | Stern / bridge view; returns from chart, gun and operator view | 0.2 |
| U / O / Y | Look left / right / ahead | 0.2 |
| F | Binoculars ×1, ×2, ×4 | 0.2 |
| Tab / B | Chart / radar range | 0.2 |
| H | Time ×1, ×5, ×20 (not in the gun view) | 0.2 |
| K / I | VHF channel / call. The weather channel reports the live weather | 0.2 |
| G, J / L, Space or left mouse | Gun view, train, fire | 0.2 |
| P / R / M | Pause / repeat the scene or mission / menu | 0.2 |
| T, Enter | Docking demo; in the menu, a docking attempt | 0.2 |
| **N** | Sweep gear: stream or recover (in the menu: basin wind, as before) | 0.3 |
| **8** | Sweep operator camera, looking aft from above the stern | 0.3 |
| **9** | Clean view without HUD, for screenshots and recording. The OpenStreetMap credit stays | 0.3 |
| **− / =** | Weather one level weaker / stronger | 0.3 |
| **, / .** | Wind 15° anticlockwise / clockwise (independent wind direction) | 0.3 |
| **0** | Random weather on / off | 0.3 |

Unreal menu only: **F1–F5** missions, **F6** sandbox from start 7, **Shift + 1–7** sandbox from that start, **− / =** starting weather, **[ / ]** number of targets, **C** controls page, **F10** gamepad calibration. **F8** cycles the graphics preset (low, medium, high, epic) everywhere. The browser menu offers the same settings in the "Misje, pogoda i ustawienia" panel.

## Gamepad (standard layout)

| Control | Action |
| --- | --- |
| Left stick ↔ | Helm, proportional. Keyboard A / D take priority |
| Right stick ↔ | Look around; in the gun view, train the mount proportionally |
| D-pad ↑ / ↓ | Both engines one step |
| LB or RB + D-pad ↑ / ↓ | Port or starboard engine only |
| D-pad ← / → | Operator camera / switch view |
| LT + D-pad ← / → | Weather weaker / stronger |
| RT + D-pad ← / → | Wind direction |
| A | Fire in the gun view; send lines in the basin; restart after a result |
| B | Engines to zero; resume from pause |
| X | Sweep gear |
| Y | Gun view; restart the mission from pause |
| L3 / R3 | Binoculars / look ahead |
| View (Back) | Chart |
| Menu (Start) | Pause; in the menu, start the selected mission |

## Calibration

Each analog axis (helm and look / train) has:

- a dead zone, 0–0.4, default 0.12 for the helm and 0.15 for look;
- a sensitivity, 0.5–2;
- inversion.

The output is `sign · clamp((|v| − dead) / (1 − dead) · gain, 0, 1)`, inverted when inversion is on.

- **Browser.** Menu → "Misje, pogoda i ustawienia" → "Gamepad". Bars show the raw and the calibrated value live, and the settings are stored in `localStorage`.
- **Unreal.** `F10` in the menu, `Tab` switches the axis, ← / → change the dead zone, ↑ / ↓ the sensitivity, `I` inverts. The settings are stored in `GameUserSettings.ini` under `/Script/Tralowiec207.Settings`.

## Touch

The 0.2 touch controls are unchanged. The new Trał, Operator and Pogoda buttons sit in the bottom navigation bar of the voyage view.
