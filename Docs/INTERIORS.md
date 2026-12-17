# Wnętrza i spacer po okręcie (fikcyjne)

Układ wnętrz jest autorskim projektem gry. Nie odwzorowuje planów żadnej rzeczywistej jednostki. Proporcje zgadzają się z bryłą pokładówki z modelu okrętu (x od −7,5 do 8,8 m), żeby spacer pasował do widoku z zewnątrz.

## Model (`Source/Tralowiec207/ShipWalk.h`, wspólny dla UE i przeglądarki)

- Przestrzeń: 17 prostopadłościanów w osiach okrętu (x do przodu, y w lewo, z w górę). Każdy ma podłogę płaską albo rosnącą liniowo (schody).
- Ściany: tam, gdzie nie ma żadnego prostopadłościanu. Przy ścianie chodzący się zatrzymuje albo ślizga; przy zwężającym się dziobie jest łagodnie wsuwany (do 0,6 m).
- Ruch w podkrokach ≤ 5 cm, więc długa klatka nie przenika przez ściany ani zamknięte drzwi.
- Drzwi (3): przejście tylko przy otwarciu > 90 %; otwieranie 0,67 s; nie zamykają się na stojącym w progu.
- Panele: siłownia, szafa techniczna, ster.

| Pomieszczenie | Poziom podłogi | Uwagi |
| --- | --- | --- |
| Pokład rufowy, przejścia boczne, pokład dziobowy | 2,75 m | jak dotychczasowy spacer po pokładzie |
| Korytarz | 2,75 m | drzwi rufowe z pokładu |
| Mesa załogi (lewa burta) | 2,75 m | drzwi z korytarza |
| Pomieszczenie techniczne (prawa burta) | 2,75 m | drzwi z korytarza, szafa z diodami |
| Schody na mostek | 2,75 → 4,0 m | wejście przez otwór w tylnej ścianie sterówki |
| Sterówka | 4,0 m | konsola, ster, telegrafy z PR #3 |
| Schody do siłowni | 2,75 → 0,6 m | z pomieszczenia technicznego |
| Siłownia | 0,6 m | dwie fikcyjne maszyny, tablica, woda w zęzie przy usterce |

## Sterowanie (przeglądarka)

7 spacer wł./wył. · W/S krok · A/D obrót · mysz z wciśniętym lewym przyciskiem: rozglądanie (czułość w Ustawieniach) · E drzwi i panele · Y patrz na wprost · F8 diagnostyka Singularity. E przy sterze przenosi do widoku ze sterówki.

Podczas spaceru okręt płynie dalej: maszyny trzymają ostatnie nastawy, ster wraca na zero, autopilot (jeśli włączony, w trybach z menu jest włączany) trzyma kurs.

## Dowody (17.12.2026)

- `Tests/walk.cpp`: 26 testów (drzwi, schody, ściany, panele, przenikanie przy długiej klatce) i zgodność C++/JS w `Tests/check.py`.
- `Tests/browser.py`: dotychczasowy test spaceru po pokładzie przechodzi na nowym modelu (zmieniono jedno oczekiwanie: dziób osiągany do x > 16,9 m zamiast dokładnie 17).
- `Tests/interior_ui.py`: przejście przez drzwi, korytarz, mesa, pomieszczenie techniczne, siłownia, schody na mostek, przejęcie steru; okręt przepłynął w tym czasie dalej na autopilocie.
- Zrzuty: `Docs/Spacer-*.jpg` (headless Chromium, programowy WebGL, bez GPU).

Unreal: brak. Model jest gotowy do podłączenia (`Walk`, `walkStep`, `support`), ale wnętrza w UE nie powstały, bo P0 (kompilacja UE) nie jest zielone.
