# Stan projektu i przekazanie prac

**17 grudnia 2026 · TRAŁOWIEC: ŚWINOUJŚCIE — NOWA GENERACJA · 1.0.0-rc.ng1**

Wersja robocza. Model oraz interfejs WebGL przeszły próby. Natywny odbiór Win64 pozostaje otwarty. Nie ma potwierdzonego `MY207.exe`, uruchomienia Play, wyniku FPS ani zainstalowanej gry.

## Audyt przed zmianami

| Źródło | Stan wejściowy | Zachowany zakres |
| --- | --- | --- |
| [main](https://github.com/proextremeflow/my-207-type/tree/43ca1e29e6b75520970ee5f54618a2b3e75e3f23) | `43ca1e2`, osiem commitów od `0395ff8` | Prototyp 0.1–0.2, model Blendera i jego eksport, kod C++ i UE, cumowanie, akwen, siedem startów, WebGL, narzędzia i dokumentacja pierwszej sesji Codexa |
| [PR #1](https://github.com/proextremeflow/my-207-type/pull/1) | Szkic `feature/weather-and-minesweeping`, `916e38d`, 14 kolejnych commitów, 49 plików, +5804/−116 | Rozszerzenia Claude Code 0.3–0.5 oraz dwa nowsze commity 1.0. Baza prac NG obejmuje wszystkie 22 commity |
| `6f0e3fd…0009721` | Pogoda, misje, obsługa kontrolera, fikcyjne ćwiczenia i testy | F1–F6, tryb klasyczny i pokazy |
| `61c2e53`, `236bdef` | Słońce, mgła, woda, dźwięk, cel MY207 i PerfRun | Zegar i zmienne warunki, pomiar sześciu scen |
| `cd66484…185ae0d` | Stada, cywile, pokład i raport 0.5 | Wspólny model świata i osobne warstwy renderowania |
| `f547e5d`, `916e38d` | Model kampanii, dziesięć pozycji, menu WebGL, profile, zapisy, osiągnięcia | Dotychczasowe ID i zapisy przeglądarkowe, podłączenie kampanii do kontrolera UE |

W czasie audytu były dwie gałęzie i jeden otwarty szkic PR. GitHub nie pokazywał recenzji, wyników kontroli dla końcówki PR, przebiegów Actions, artefaktów ani wydań. Opis PR i starsze raporty nie obejmowały całej końcówki 1.0. Przed zmianami uruchomiono lokalnie `check.py`, `browser.py` i `release.py` na `916e38d`. Wszystkie przeszły. Położenie na gałęzi i historia plików są podstawą porównania, autorstwo nie wynika z samej nazwy commitu.

## Miejsca zmian

- `HarborSim.h`, `WorldSim.h` i `GameSim.h` zawierają wspólne reguły. `Tools/build_preview.py` generuje JavaScript. Jeden integrator w SI przy 120 Hz. Zmiana sezonów nie dodaje drugiego silnika ruchu.
- `VoyageSession.cpp` i `VoyageSave.h` łączą w UE wybór kampanii, trzy profile, najlepsze wyniki, oddzielne zapisy, kopię zapasową oraz aparat. Zapis binarny ma wersję, rozmiar i sumę kontrolną. Po zmianie układu struktur potrzebna jest migracja lub zmiana schematu. Zapis jest lokalny dla danego układu binarnego.
- `CoastalScene.cpp`, `WorldPresent.cpp` i `CoastalAudio.cpp` obsługują uproszczone grupy plaży, cywilne oświetlenie, zmienną liczbę widocznych ptaków i syntezę dźwięku. Wizualizacje dymu i zdarzeń kampanii w UE są zastępcze.
- `Preview/shell.js` zachowuje profile, osiągnięcia i blokady kampanii. `Preview/photo.js` dodaje aparat. ID 11 i 12 są dostępne bez odblokowywania poprzednich misji. W UE wszystkie dziesięć dotychczasowych pozycji pozostaje dostępnych z listy.
- `Swina.map3` zawiera 80 708 trójkątów w 37 grupach. `Swina.nav`, `Gardno.ship` i `Art/Gardno207P.blend` są niezmienione. Zasady aktualizacji scenerii opisuje [mapa](Swina.md).
- `Config/DefaultGame.ini` przechowuje nazwę, autora, wersję, tekst zastrzeżenia i puste pola Website i Contact. Po zatwierdzeniu danych ponownie wygenerować podgląd.
- [Pakowanie i wymagania](NativeBuild.md) obejmują BuildCookRun, ZIP, NSIS, kopie źródeł mapy i kontrolę raportu. [Instrukcja użytkownika](Install-Windows.md) jest dołączana do paczki.

## Próby po zmianach

Linux, Python 3.12, g++ 14, Node.js 24, Chromium sterowany przez Playwright. Wyniki dotyczą modelu i przeglądarki. Uruchomienie z katalogu projektu wymaga g++, Node.js, Pythona oraz Playwright z Chromium. Zmienna `CHROMIUM_PATH` pozwala wskazać inny plik wykonywalny.

```bash
python3 Tests/check.py
python3 Tests/browser.py
python3 Tests/release.py
python3 Tests/postcard.py
```

| Próba | Wynik |
| --- | --- |
| Ruch i cumowanie | 23 testy, w tym 64 losowe sekwencje. Pokaz 43,383 s oraz 87,713 pkt przed zaokrągleniem. Plik sześciu prób `trials.csv` identyczny bajtowo z bazą |
| Akwen i pogoda | 7 startów, 17 965 próbek kadłuba. Przejście na zalew wyłącznie sterem w 3533 s symulacji. Misje 1–5, 11 stanów pogody i porównanie C++ z JS przeszły |
| Świat i kampania | 12 901 sprawdzeń świata oraz 6585 sprawdzeń kampanii. Zgodność porównywanych wyników C++ i JS |
| Nowe scenariusze | Cztery sezony, akumulacja zimna i zanik lodu, odzyskanie pozycji w pocztówce. Pełny nocny rejs z komendami steru, 4/4 punkty, 683,592 s symulacji, 0 przywróceń. Ten sam wynik końcowy w obu implementacjach |
| Format zapisu | Odczyt po zapisie dla 12 wariantów. Test wykrywa obcięcie, zmianę bajtu i nieprawidłowy indeks stada. Wymaga jeszcze rzeczywistego zapisu przez UE |
| Dodatkowa kontrola C++ | Test `coastal.cpp` z AddressSanitizer i UndefinedBehaviorSanitizer zakończony bez zgłoszeń. LeakSanitizer był niedostępny w tym środowisku i wymaga oddzielnej próby |
| Chromium | Poprzednie sterowanie, próby z emulowanym padem, WebGL i plan zastępczy, profile, wyniki, kopia zapisu, obie nowe pozycje, VTS PL/EN, aparat, eksport PNG i szerokość 360 px przeszły |
| Pakowanie | Parser PowerShell 7.4 zaakceptował oba skrypty. NSIS 3.11 w środowisku Linux zbudował wyłącznie przykład na sztucznych plikach. Skrypt odrzucił niekompletny katalog. Nie wykonano instalacji |

## Pierwsze zadanie na Windowsie

1. Na gałęzi `codex/next-generation` uruchomić [procedurę natywną](NativeBuild.md). Zachować commit, logi UHT/UBT, wynik Play, raport oraz błędy z pierwszej próby. Sprawdzić zawartość gotowanej paczki na stanowisku bez edytora.
2. Wczytać profile po zamknięciu procesu, porównać przebieg kampanii, nocną ekspozycję, widoczność odblasków, liczbę instancji, działanie klawiszy i dźwięk. Odróżnić jakość obrazu WebGL od UE.
3. Uruchomić sześć prób w 1440p oraz instalację, aktualizację i odinstalowanie na czystym systemie. Docelowe 60 FPS jest celem pomiaru. Nie ma danych pozwalających deklarować jego osiągnięcie.
4. Najpierw rozwiązać problemy blokujące tę ścieżkę. Dalej obowiązują [wizja](PRODUCT_VISION.md) i [plan](ROADMAP_2027.md). Szczegółowy Bielik, wnętrza, piesze fragmenty miasta, VR i multiplayer są poza zakresem świątecznym.
