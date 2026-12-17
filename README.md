# TRAŁOWIEC: ŚWINOUJŚCIE — NOWA GENERACJA

**MINESWEEPER: ŚWINOUJŚCIE — NEXT GENERATION**

Szymon Kowalczyk · HAURATRONS · Unreal Engine 5.6 · PC

> Niezależna gra morska inspirowana Świnoujściem i jego tradycjami. Przedstawione jednostki, wyposażenie, wnętrza i scenariusze są autorskimi interpretacjami. Gra nie jest oficjalnym produktem Marynarki Wojennej RP ani Miasta Świnoujście

![Ekran tytułowy w Chromium](Docs/Menu-NG.jpg)

**Gałąź `feature/playable-release` (17.12.2026).** Doszły: spacer po fikcyjnych wnętrzach okrętu (korytarz, mesa, pomieszczenie techniczne, siłownia, schody, sterówka, drzwi), HAURATRONS SINGULARITY ENGINE (Resonance, Ghost, Core) w trybie emergentnym, tryby menu „Rejs w trudnych warunkach”, „Zwiedzanie okrętu”, „Tryb emergentny”, czułość myszy i pole widzenia. Przetestowane w C++ i w przeglądarce. **Unreal nie był kompilowany ani uruchomiony; `TralowiecSwinojscie.exe` jeszcze nie istnieje.** [Raport](Docs/TestReport-Playable.md) · [Jak zbudować i blokery](Docs/NativeBuild.md) · [Singularity](Docs/SINGULARITY_ENGINE.md) · [Wnętrza](Docs/INTERIORS.md)

**Stan 1.0.0-rc.ng1 z 17 grudnia 2026 r.** Działają i przeszły próby model C++ oraz grywalna wersja przeglądarkowa. Warstwa UE, paczka MY207.exe, instalator z grą i wydajność na PC wymagają sprawdzenia na Windowsie. [Audyt i wyniki](Docs/CODEX_HANDOFF.md) · [Procedura Win64](Docs/NativeBuild.md) · [Historia zmian](CHANGELOG.md)

## Dwa nowe rejsy

W **Pocztówce ze Świnoujścia** okręt czeka przy plaży. Można dopłynąć do miasta, zmienić porę roku, rozglądać się przez lornetkę lub zatrzymać chwilę na zdjęciu. Kontakt z brzegiem przenosi okręt na bezpieczną wodę. Brak limitu czasu i obowiązkowych ćwiczeń.

W **Powrocie do Świnoujścia** rejs zaczyna się o 23.00. Cztery punkty prowadzą od zatoki ku światłom miasta. Fikcyjny VTS wyświetla po polsku lub angielsku informacje o warunkach i ruchu. Podczas rejsu J włącza aparat, L przełącza język komunikatów.

| [Pocztówka i aparat](Docs/TOURISM_MODE.md) | [Noc, ruch cywilny i radio](Docs/CIVILIAN_TRAFFIC.md) |
| --- | --- |
| ![Plaża widziana z wody](Docs/Pocztowka-NG.jpg) | ![Powrót o 23.00](Docs/Powrot-NG.jpg) |

Wszystkie powyższe obrazy to zrzuty z WebGL. Można wygenerować plik offline poleceniem `python Tools/build_preview.py` i otworzyć `BuildLocal/Swina207.html` w przeglądarce z obsługą WebGL. Wygenerowany plik zawiera model, mapę i interfejs. [Dalsze instrukcje i testy](#wersja-przeglądarkowa-i-testy)

## Projekt

- [Wizja i zasady gry](Docs/PRODUCT_VISION.md) · [Fikcyjna modernizacja i modułowe wnętrza](Docs/NEXT_GENERATION.md)
- [Panorama miasta](Docs/SWINOUJSCIE_LANDMARKS.md) · [Środowisko, mewy i wydajność](Docs/ENVIRONMENT_DESIGN.md) · [Pory roku](Docs/SEASONS.md)
- [Bielik i przyszła misja](Docs/BIELIK.md) · [Zakres wydania i 2027](Docs/ROADMAP_2027.md) · [Źródła, licencje i podziękowania](Docs/SOURCES.md)

Zachowano rejs od Zatoki Pomorskiej przez Świnoujście do północnego skraju Zalewu Szczecińskiego, ćwiczenia, osobny basen cumowniczy, kampanię i ustawienia sterowania. Mapa stanowi artystyczną interpretację krajobrazu. Służy wyłącznie do gry.

[OpenFreeMap](https://openfreemap.org/) © [OpenMapTiles](https://openmaptiles.org/) Data from [OpenStreetMap](https://www.openstreetmap.org/copyright). © OpenStreetMap contributors, ODbL 1.0. Symulacja jest przeznaczona wyłącznie do gry.

## Pierwsze uruchomienie na Windowsie

1. Potrzebne są UE 5.6, Visual Studio 2022 lub Build Tools z MSVC, narzędziami C++ do tworzenia gier i Windows SDK. Edycję kodu można prowadzić w VS Code. [Konfiguracja VS Code według Epic](https://dev.epicgames.com/documentation/en-us/unreal-engine/setting-up-visual-studio-code-for-unreal-engine).
2. Po sklonowaniu repozytorium plik **Start.cmd** kompiluje cel edytora i uruchamia grę w oknie. Skrypt szuka UE w zmiennej `UE_ROOT`, rejestrze i domyślnym folderze Epic. Zmienna powinna wskazywać katalog zawierający folder `Engine`.
3. **1** rozpoczyna rejs przy Stawie Młyny. **T** uruchamia pokaz cumowania. **Enter** rozpoczyna własną próbę cumowania. **V** zmienia kamerę. W edytorze trzeba wybrać Play i kliknąć okno gry. Port powstaje w trakcie rozgrywki na mapie silnika `/Engine/Maps/Entry`, więc pusty widok przed Play jest spodziewany.

```powershell
git clone --branch codex/next-generation https://github.com/proextremeflow/my-207-type.git
cd my-207-type
code .
.\Start.cmd
```

Alternatywnie skrypt PowerShell przyjmuje ścieżkę silnika oraz przełączniki `-BuildOnly` i `-Editor`.

```powershell
.\Uruchom.ps1 -UE 'D:\Epic Games\UE_5.6' -BuildOnly
.\Uruchom.ps1 -UE 'D:\Epic Games\UE_5.6' -Editor
```

W menu UE przewidziano także P dla pocztówki, H dla nocnego rejsu, A dla kampanii, Tab do zmiany profilu, O dla informacji o grze oraz F8 do wyboru jakości. [Pełna instalacja i sterowanie](Docs/Install-Windows.md)

## Historia prototypu

Starsze raporty i obrazy poniżej dotyczą kolejnych etapów rozwoju. Stan bieżącej wersji zawiera [raport NG](Docs/CODEX_HANDOFF.md).

## Wersja 0.5: żywy świat wokół okrętu

**Stan 0.5.** Model C++ i wersja przeglądarkowa przechodzą wszystkie testy, wyniki 0.2–0.4 bez zmian. **`MY207.exe`, gra bez edytora i pomiary FPS nadal nie istnieją**: do tej pracy nie był podłączony komputer z Windows i UE 5.6. Kod UE nie był kompilowany. [Raport 0.5 z listą błędów i ograniczeń](Docs/TestReport-0.5.md), [jak odblokować build](Docs/NativeBuild.md).

![Mewy nad kilwaterem, prom ustępuje drogi w ujściu Świny, wersja przeglądarkowa](Docs/Mewy.jpg)

- **Ptaki morskie**: 48 mew w trzech stadach. Lecą za pracującym okrętem, siadają na spokojnej wodzie, zrywają się, gdy okręt podejdzie, rozpraszają się po strzale, nocą i w sztormie odlatują na brzeg.
- **Ruch cywilny**: prom pasażerski, prom miejski przez Świnę, dwa jachty, kuter, statek wycieczkowy do Międzyzdrojów. Reagują na pogodę, porę dnia i mgłę, ustępują drogi w prawo i dają sygnały dźwiękowe.
- Wszystko to jest wspólne dla UE i przeglądarki i nie zmienia fizyki ani wyników misji. Opis: [WorldSystems.md](Docs/WorldSystems.md).
- W UE: spacer po pokładzie (7), ptaki i statki cywilne ze światłami.

## Wersja 0.4: pora dnia, mgła, dźwięk, sterowanie i build natywny

**Stan 0.4.** Model C++ i wersja przeglądarkowa przechodzą wszystkie testy, wyniki 0.2 i 0.3 bez zmian. **Kompilacja UE, paczka Shipping `MY207.exe` i pomiar 60 FPS w 1440p nie zostały wykonane**: prace prowadzono bez Windowsa i bez Unreal Engine. Procedura jednym skryptem: [NativeBuild.md](Docs/NativeBuild.md), `Tools\Native-Check.ps1`. [Raport testów 0.4](Docs/TestReport-0.4.md), [instalacja paczki](Docs/Install-Windows.md).

![Zachód słońca nad ujściem Świny, wersja przeglądarkowa](Docs/ZachodSlonca.jpg)

*Zrzuty z wersji przeglądarkowej, nie z UE: [noc](Docs/Noc.jpg), [mgła morska](Docs/Mgla.jpg), [spacer po pokładzie](Docs/Poklad.jpg), [profile sterowania](Docs/Profile.jpg).*

- **Pora dnia 00:00–23:59** w panelu Pogoda (UE: PgUp/PgDn, Home zegar, Ins zmiana sezonu). Słońce liczone dla Świnoujścia.
- **Mgła morska 0–100 %** (UE: End). Nocą i we mgle świecą latarnia, Stawa Młyny i światła nawigacyjne okrętu.
- **Dźwięk przestrzenny** generowany w przeglądarce: maszyny, woda przy dziobie, wiatr, deszcz, trzeszczenie kadłuba, kabestan, działko, odległy port.
- **Dowolne przypisanie klawiszy, osi i przycisków** z zapisanymi profilami (Misje, pogoda i ustawienia → Sterowanie / Gamepad).
- **Spacer po pokładzie (7)**: W/S krok, A/D obrót, Y na wprost.
- **`MY207.exe -PerfRun`**: sześć scen (pogoda 0, 5, 10, miasto, zachód, noc z mgłą), czasy klatek do CSV i zrzuty z UE.

## Wersja 0.3: pogoda, trałowanie i misje

![Sztorm 9 B przy plaży w Świnoujściu, wersja przeglądarkowa](Docs/Sztorm.jpg)

*Zrzuty z wersji przeglądarkowej: [kamera operatora trału](Docs/Tral.jpg), [cel ćwiczebny w widoku działka](Docs/Cel.jpg), [cel zaliczony](Docs/Trafienie.jpg).*

| Misja | Cel |
| --- | --- |
| 1 Wybrzeże Bałtyku | Z Międzyzdrojów wzdłuż brzegu do portu miejskiego, cztery punkty |
| 2 Pogarszająca się pogoda | Pogoda rośnie od 2 do 8 B. Schronienie za falochronami |
| 3 Trałowanie, spokojnie | Cztery fikcyjne cele, 1 B |
| 4 Trałowanie, sztorm | Pięć celów, 6 B |
| 5 Ćwiczenie łączone | Wyjście z portu, trałowanie, ogień, powrót z podniesionym trałem |
| 6 Piaskownica | Własna pogoda, liczba celów, miejsce startu i ziarno losowania |

W przeglądarce misje, pogodę na starcie, grafikę, sterowanie i kalibrację gamepada otwiera przycisk **Misje, pogoda i ustawienia**. W UE w menu działają **F1–F5** (misje), **F6** lub **Shift+1–7** (piaskownica), **−/=** (pogoda), **[ ]** (cele), **C** (sterowanie), **F10** (gamepad) i **F8** (grafika).

W grze **−/=** zmienia pogodę, **,/.** kierunek wiatru, a **0** włącza pogodę losową. **N** wystawia i podnosi trał, **8** przełącza kamerę operatora, **9** czysty obraz bez HUD. Trałowanie, cele i zasady są fikcyjne i służą wyłącznie grze. Pogoda jest przybliżeniem do gry, nie prognozą.

| Dokument | Treść |
| --- | --- |
| [WeatherSystem.md](Docs/WeatherSystem.md) | Model pogody, fale, wpływ na okręt, ograniczenia |
| [MinesweepingGameplay.md](Docs/MinesweepingGameplay.md) | Stany trału, cele ćwiczebne, misje, granice treści |
| [Controls.md](Docs/Controls.md) | Klawiatura, gamepad, kalibracja |
| [TestReport-0.3.md](Docs/TestReport-0.3.md) | Wykonane testy, wyniki, stan UE, lista odbiorcza |

## Rejs i sterowanie

W menu klawisze **1–7** wybierają miejsce. W przeglądarce dostępna jest również lista i przycisk **W rejs**.

| Start | Scena |
| --- | --- |
| 1 | Stawa Młyny i wejście na Świnę |
| 2 | Port miejski i zakole Świny |
| 3 | Kanał Piastowski w kierunku zalewu |
| 4 | Trzy tarcze na morzu. Początkowo okręt stoi, widok działka jest aktywny |
| 5 | Panorama miasta i plaży od strony morza |
| 6 | Międzyzdroje i molo |
| 7 | Zatoka Pomorska przed wejściem. Najdłuższy wariant rejsu |

W rejsie żółta linia na mapie i radarze to wskazówka do gry. Kontakt z lądem lub granicą kończy próbę. Okręt po starcie ma rozpęd i nastawę 60% poza ćwiczeniem z tarczami. Przy plaży i molo warto od razu zredukować nastawę lub rozpocząć zwrot.

| Klawisze | Działanie |
| --- | --- |
| W / S | Obie maszyny o jeden stopień naprzód lub wstecz |
| A / D | Ster w lewo i w prawo. Po puszczeniu stopniowy powrót do zera |
| Q / Z oraz E / C | Więcej i mniej osobno na lewej oraz prawej maszynie |
| X | Obie nastawy na zero. Okręt zachowuje rozpęd |
| V | Widok z rufy i ze sterówki. Przy aktywnej mapie lub celowniku powrót do kamery |
| U / O / Y | Rozglądanie się w lewo, w prawo i powrót na wprost. W HTML także przeciągnięcie palcem lub myszą |
| F | Lornetka ×1, ×2 lub ×4 podczas rejsu |
| Tab / B | Mapa akwenu i przełączanie zasięgu radaru. Mapa nie wstrzymuje gry |
| K / I | Zmiana symulowanego kanału UKF i wywołanie. Odpowiedzi są tekstowe |
| H | Czas ×1, ×5, ×20. Przyspieszenie wyłączone w widoku działka |
| G | Widok działka 2 × 23 mm i powrót |
| J / L lub ← / → | Obrót w widoku działka. Poza tym widokiem strzałki działają jak A/D |
| Spacja lub lewy przycisk myszy | Ogień w widoku działka. Tylko tarcze rejestrują trafienia |
| P / R / M | Pauza, powtórzenie sceny, powrót do menu |
| Enter / T / N | W menu własna próba cumowania, pokaz lub zmiana warunków |
| Spacja w basenie | Podanie obu cum po spełnieniu warunków |

Wskaźniki pokazują kurs, prędkość względem dna (SOG), prędkość wzdłużną względem wody (log), symulowany odczyt sondy, obrót, pozycję gry, wspólne wychylenie obu płetw sterowych i osobne nastawy maszyn. Na mostku są wskaźniki wałów. Układ przyrządów jest umowny. Brak danych głębokościowych i połączenia z radiem. Wartości na mapie i echosondzie nie służą do nawigacji.

## Cumowanie

Na początku okręt ma rozpęd. Biała kreska na nabrzeżu wyznacza miejsce dla śródokręcia, a dwa żółte polery wyznaczają końce cum. Na manewr są trzy minuty. V przełącza kamery basenu.

Jeden stopień to 20% zakresu komendy w grze. Ujemne nastawy oznaczają wstecz. Pokaz korzysta ze zwykłych komend w spokojnym basenie. W okolicach 8. sekundy ster idzie w lewo, w 14. wraca do zera. W 20. sekundzie obie maszyny dostają −60%, w 26. zero. Cumy można podać, gdy wskazania mieszczą się w tolerancji.

| Warunek w grze | Próg |
| --- | --- |
| Przesunięcie środka wzdłuż nabrzeża | do 4 m |
| Kąt kadłuba do linii nabrzeża | do 6° |
| Odległość obu punktów podawania cum | do 2,65 m każdy |
| Prędkość względem dna | do 0,32 m/s, około 0,62 w. |
| Bezwzględna prędkość poprzeczna przy obu punktach | do 0,19 m/s |
| Prędkość obrotu | do 0,55°/s |
| Obie nastawy | zero |

Po podaniu cum symulacja trwa aż do ustabilizowania okrętu przez 3 s. Silne uderzenie, zerwanie liny, opuszczenie basenu lub przekroczenie czasu kończy próbę. Wszystkie progi są regułami gry.

## Wersja przeglądarkowa i testy

Do wygenerowania pliku offline wystarczy Python 3. Wersja HTML ma plan z góry, kamery WebGL i sterowanie dotykowe w obu trybach. Można grać na samym planie, gdy WebGL jest niedostępny. `Preview/index.html` jest szablonem. Do otwarcia służy wygenerowany plik.

```powershell
python Tools/build_preview.py
Start-Process .\BuildLocal\Swina207.html
```

Testy na Linuksie lub w WSL wymagają Python 3, g++ z C++17 oraz Node.js. Dodatkowy test przeglądarki wymaga pakietu Playwright z Chromium obsługującym WebGL. Zmienna `CHROMIUM_PATH` pozwala wskazać plik wykonywalny.

```bash
python3 Tests/check.py
python3 Tests/browser.py
python3 Tests/release.py
python3 Tests/postcard.py
```

Pierwsze polecenie sprawdza strumień geometrii, kompiluje testy modelu, sprawdza pełne przejście na zalew, porównuje pokaz, rejs i trafienia w C++ i JavaScript oraz generuje `BuildLocal/trials.csv`. Od 0.3 sprawdza też 11 stanów pogody, przejścia, stany trału, cele i ukończenie misji 1–5 samymi komendami gracza, a próbkę pogody z trałem porównuje między C++ i JS. Drugie polecenie sprawdza sterowanie, zwycięstwo, kolizję i interfejs, a od 0.3 także misje, pogodę, trał, kamery, czysty HUD i wirtualny gamepad. Dwa ostatnie testy dotyczą menu, profili, kampanii, nowych rejsów, komunikatów i zdjęć. Wszystkie cztery działają bez Unreal Engine.

## Pliki projektu

| Miejsce | Zastosowanie |
| --- | --- |
| [HarborSim.h](Source/Tralowiec207/HarborSim.h) | Model ruchu, komendy, odbijacze, liny, pogoda, trał, cele ćwiczebne i misje |
| [missions.cpp](Tests/missions.cpp) | Testy pogody, trału, celów i misji 0.3 |
| [HarborGame.cpp](Source/Tralowiec207/HarborGame.cpp) | Port, siatka, sterowanie, kamery i krok symulacji w UE |
| [HarborHUD.cpp](Source/Tralowiec207/HarborHUD.cpp) | Menu, telemetria, podpowiedzi i wynik |
| [Voyage.cpp](Source/Tralowiec207/Voyage.cpp) | Geometria 3D, podział detali na sektory, widoki i tarcze w UE |
| [VoyageHUD.cpp](Source/Tralowiec207/VoyageHUD.cpp) | Sterówka, mapa, UKF, radar oraz tryb działka w UE |
| [Świna](Docs/Swina.md) | Źródła, licencja, generowanie terenu, ograniczenia i geometria kolizji |
| [Gardno207P.blend](Art/Gardno207P.blend) | Edytowalny model 3D, siedem kolekcji |
| [Model i zdjęcia](Docs/Model.md) | Procedura edycji, eksport i publiczne ujęcia |
| [Fizyka i próby](Docs/Fizyka.md) | Źródła parametrów, przybliżenia i porównania |
| [Start-Codex.md](Docs/Start-Codex.md) | Gotowy prompt oraz test odbiorczy na komputerze z UE |
