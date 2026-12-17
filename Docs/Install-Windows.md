# MY207 0.4 – instalacja na Windowsie

1. Rozpakuj `MY207-0.4-Win64-Shipping.zip` do dowolnego folderu z prawem zapisu, np. `C:\Gry\MY207`.
2. Uruchom `MY207.exe`. Unreal Engine nie jest potrzebny. Jeśli Windows zgłosi brak bibliotek Visual C++, uruchom instalator z folderu `Engine\Extras\Redist\en-us` (dołączony przez `-prereqs`).
3. Przy pierwszym starcie gra kompiluje shadery, to może potrwać kilka minut.

## Joystick lub gamepad

- Podłącz kontroler przed uruchomieniem gry. Pady XInput (Xbox i zgodne) działają od razu w układzie standardowym.
- W menu `F10` otwiera kalibrację: strzałki zmieniają martwą strefę i czułość, `I` odwraca oś, `Tab` przełącza oś steru i rozglądania. Ustawienia zapisują się w `GameUserSettings.ini`.
- Pełne przypisywanie osi i przycisków oraz profile są na razie w wersji przeglądarkowej (Sterowanie, Gamepad). W UE zostają w planie.

## Pomiar wydajności

`MY207.exe -PerfRun -windowed -ResX=2560 -ResY=1440` przechodzi przez sześć scen i sam się zamyka. Wynik: `Saved\Perf\MY207-perf-*.csv` w folderze gry (albo w `%LOCALAPPDATA%\Tralowiec207\Saved\Perf`). Opis kolumn: `Docs/NativeBuild.md`.

## Sterowanie skrótem

`W/S` maszyny, `A/D` ster, `V` widok, `G` działko, `N` trał, `Tab` mapa, `−/=` pogoda, `PgUp/PgDn` godzina, `End` mgła, `P` pauza, `M` menu. Pełna lista: `Docs/Controls.md`.
