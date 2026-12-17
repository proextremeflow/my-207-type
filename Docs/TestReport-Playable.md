# Raport: HAURATRONS — TRAŁOWIEC: ŚWINOUJŚCIE — PLAYABLE RELEASE

Gałąź `feature/playable-release` (od `feature/next-generation-integrated-bridge`, PR #3). Data: 17.12.2026, 15:08–15:15 CET. Środowisko: chmura, Linux, 2 vCPU, **bez GPU, bez Windowsa, bez Unreal Engine**. g++ 13, Node, headless Chromium (programowy WebGL).

## Najważniejsze

- **To nie jest wydanie EXE.** `TralowiecSwinojscie.exe` nie został zbudowany. P0 (kompilacja i uruchomienie UE) jest zablokowane: blokery i jednoznaczna instrukcja są w [NativeBuild.md](NativeBuild.md).
- Zgodnie z zasadą briefu nie rozbudowywano UE o kolejne priorytety, dopóki P0 nie jest zielone. Nowe systemy (spacer, Singularity) są w nagłówkach C++ wspólnych z UE i działają w wersji przeglądarkowej. Nie są podłączone do aktorów UE.
- Wynik bazowy bez zmian: pokaz 43,38 s, 87,71 pkt (88/100), `trials.csv` identyczny z 0.2.

## Wyniki według warstw

### C++ (Linux, g++ 13, `-Wall -Wextra -Wshadow -Werror -pedantic`)

| Polecenie | Wynik |
| --- | --- |
| `python3 Tests/check.py` | exit 0 |
| model, pokaz | DEMO 43,38333 s, 87,7131 pkt; `trials.csv` identyczny z 0.2 |
| `Tests/singularity.cpp` | 40 testów rdzenia Singularity |
| `Tests/shipmind.cpp` | 124 testy; 12 rejsów po 1 h (4 ziarna × 3 typy gracza): 126 usterek, 84 naprawy, 25 ustąpiło, Resonance wykrył 32/32 usterek widocznych w przyrządach; gry 3 h: sumienny 45 usterek, 44 naprawy; ignorujący 3 usterki, 0 napraw, bez spiętrzania; ten sam seed daje identyczny przebieg |
| `Tests/walk.cpp` | 26 testów: drzwi, schody, ściany, panele, przenikanie przy długiej klatce |
| zgodność C++/JS | rdzeń Singularity (50 min), adapter okrętu (20 min rejsu), spacer, mostek, kampania, świat: wszystkie zgodne |

### Przeglądarka (headless Chromium, `CHROMIUM_PATH=/usr/bin/google-chrome`)

| Test | Wynik |
| --- | --- |
| `Tests/browser.py` | exit 0, 14 grup; test spaceru po pokładzie działa na nowym modelu (jedno oczekiwanie zmienione: dziób x > 16,9 m) |
| `Tests/release.py` | exit 0 |
| `Tests/bridge_ui.py` | exit 0 |
| `Tests/postcard.py` | exit 0 |
| `Tests/interior_ui.py` (nowy) | exit 0: nowe pozycje menu; zwiedzanie: drzwi zamknięte blokują, E otwiera, korytarz, mesa, pomieszczenie techniczne, siłownia, schody na mostek, przejęcie steru; okręt płynął dalej na autopilocie; tryb emergentny: usterka wykryta przez Resonance po 200–280 s, zdiagnozowana i naprawiona przy panelu; 40 min dalszej gry ×20 bez przerwania rejsu; zapis i odczyt stanu Singularity i spaceru; FOV 90° daje ogniskową 1,0; czułość myszy |

Zrzuty: `Docs/Spacer-poklad.jpg`, `Spacer-korytarz.jpg`, `Spacer-mesa.jpg`, `Spacer-techniczne.jpg`, `Spacer-silownia.jpg`, `Spacer-mostek.jpg`, `Emergent-diagnoza.jpg`. Renderowane programowo, bez GPU; nie świadczą o wydajności.

### Unreal Engine

**Nie wykonano.** Brak kompilacji, Play, cook, Shipping, instalatora i pomiarów FPS. Nie ma pomiaru 60 FPS i nie deklarujemy go.

## Priorytety briefu

| Priorytet | Stan |
| --- | --- |
| P0 kompilacja i uruchomienie | Zablokowane. Dodano cel `TralowiecSwinojscie` (`Source/TralowiecSwinojscie.Target.cs`); `Native-Check.ps1` buduje go domyślnie (`-Target MY207` dla starej nazwy); instalator przyjmuje oba pliki i tworzy skrót na pulpicie; `Start.cmd` bez zmian |
| P1 sterowanie, mostek, kamery, stabilny rejs | Przeglądarka i C++: działa (testy jak wyżej). UE: niesprawdzone |
| P2 grafika, woda, dźwięk, pogoda | Bez zmian w systemach; we wnętrzach lampy, nocne czerwone światło, oznaczenia dróg ewakuacji |
| P3 poruszanie się po okręcie | Przeglądarka: działa. Modułowe fikcyjne wnętrza, drzwi, schody, kolizje, światła, interakcje E, mysz. UE: niepodłączone |
| P4 Ghost / Resonance / Singularity MVP | C++ i przeglądarka: działa, testy wieloziarnowe i długiej gry. UE: niepodłączone |
| P5 dodatki | Nie rozpoczęto |

Dodatkowo: menu (Swobodny rejs, Rejs nocny, Rejs w trudnych warunkach, Cumowanie, Zwiedzanie okrętu, Tryb emergentny, Ustawienia, Kontynuuj, Wyjście), zapis i odczyt, ustawienia jakości, rozdzielczości renderowania (preset własny), głośności, czułości myszy i pola widzenia.

## Znane ograniczenia

- Wnętrza to proste bryły w jednolitych kolorach, bez tekstur PBR; meble nie kolidują z graczem.
- Rozpoznanie wizualne oparto na tekstach z wyszukiwarki; nie obejrzano filmów ani nie analizowano zdjęć ([VISUAL_RESEARCH.md](VISUAL_RESEARCH.md)).
- Usterka „szum w radiu” nie ma jeszcze dźwięku, tylko komunikat.
- Zwrot patrolowy autopilota w trybach z menu to pomoc gry (zawraca przed lądem i granicą mapy), nie procedura nawigacyjna.
- Starszy test spaceru zmieniono w jednym miejscu (opis wyżej).
