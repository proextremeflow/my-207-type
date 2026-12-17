# Świna · projekt 207P

Gra w Unreal Engine 5.6 i C++ oraz grywalna wersja offline w przeglądarce. Okrętem wzorowanym na ORP „Gardno” (631) można przepłynąć od strony Zatoki Pomorskiej przez Świnoujście do północnego skraju Zalewu Szczecińskiego. Na osobnym akwenie są trzy tarcze. W misji portowej cumownicy wybierają liny po podejściu prawą burtą do fikcyjnego nabrzeża.

![Rejs ku plaży w Świnoujściu, widok z rufy](Docs/Swina.jpg)

*Zrzut wersji przeglądarkowej, start 5. Dostępne są również [widok ze sterówki](Docs/Sterowka.jpg) i [model z Blendera](Docs/Gardno.jpg). Silnik UE korzysta z osobnych materiałów, wody i interfejsu. [Opis terenu, źródeł i uproszczeń](Docs/Swina.md).*

[OpenFreeMap](https://openfreemap.org/) © [OpenMapTiles](https://openmaptiles.org/) Data from [OpenStreetMap](https://www.openstreetmap.org/copyright). © OpenStreetMap contributors, ODbL 1.0. Symulacja jest przeznaczona wyłącznie do gry.

## Pierwsze uruchomienie na Windowsie

1. Potrzebne są UE 5.6, Visual Studio 2022 lub Build Tools z MSVC, narzędziami C++ do tworzenia gier i Windows SDK. Edycję kodu można prowadzić w VS Code. [Konfiguracja VS Code według Epic](https://dev.epicgames.com/documentation/en-us/unreal-engine/setting-up-visual-studio-code-for-unreal-engine).
2. Po sklonowaniu repozytorium plik **Start.cmd** kompiluje cel edytora i uruchamia grę w oknie. Skrypt szuka UE w zmiennej `UE_ROOT`, rejestrze i domyślnym folderze Epic. Zmienna powinna wskazywać katalog zawierający folder `Engine`.
3. **1** rozpoczyna rejs przy Stawie Młyny. **T** uruchamia pokaz cumowania. **Enter** rozpoczyna własną próbę cumowania. **V** zmienia kamerę. W edytorze trzeba wybrać Play i kliknąć okno gry. Port powstaje w trakcie rozgrywki na mapie silnika `/Engine/Maps/Entry`, więc pusty widok przed Play jest spodziewany.

```powershell
git clone https://github.com/proextremeflow/my-207-type.git
cd my-207-type
code .
.\Start.cmd
```

Alternatywnie skrypt PowerShell przyjmuje ścieżkę silnika oraz przełączniki `-BuildOnly` i `-Editor`.

```powershell
.\Uruchom.ps1 -UE 'D:\Epic Games\UE_5.6' -BuildOnly
.\Uruchom.ps1 -UE 'D:\Epic Games\UE_5.6' -Editor
```

**Stan 0.2.** Przetestowano osobny moduł C++, przebudowę siatki w Blenderze i demonstrator w Chromium. Projekt UE czeka na pierwszą kompilację i próbę Play na stanowisku z silnikiem. [Instrukcja na pierwszą sesję z Codexem](Docs/Start-Codex.md).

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
```

Pierwsze polecenie sprawdza strumień geometrii, kompiluje testy modelu, sprawdza pełne przejście na zalew, porównuje pokaz, rejs i trafienia w C++ i JavaScript oraz generuje `BuildLocal/trials.csv`. Drugie sprawdza sterowanie, zwycięstwo, kolizję i interfejs. Oba działają bez Unreal Engine.

## Pliki projektu

| Miejsce | Zastosowanie |
| --- | --- |
| [HarborSim.h](Source/Tralowiec207/HarborSim.h) | Model ruchu, komendy, odbijacze, liny i stany misji |
| [HarborGame.cpp](Source/Tralowiec207/HarborGame.cpp) | Port, siatka, sterowanie, kamery i krok symulacji w UE |
| [HarborHUD.cpp](Source/Tralowiec207/HarborHUD.cpp) | Menu, telemetria, podpowiedzi i wynik |
| [Voyage.cpp](Source/Tralowiec207/Voyage.cpp) | Geometria 3D, podział detali na sektory, widoki i tarcze w UE |
| [VoyageHUD.cpp](Source/Tralowiec207/VoyageHUD.cpp) | Sterówka, mapa, UKF, radar oraz tryb działka w UE |
| [Świna](Docs/Swina.md) | Źródła, licencja, generowanie terenu, ograniczenia i geometria kolizji |
| [Gardno207P.blend](Art/Gardno207P.blend) | Edytowalny model 3D, siedem kolekcji |
| [Model i zdjęcia](Docs/Model.md) | Procedura edycji, eksport i publiczne ujęcia |
| [Fizyka i próby](Docs/Fizyka.md) | Źródła parametrów, przybliżenia i porównania |
| [Start-Codex.md](Docs/Start-Codex.md) | Gotowy prompt oraz test odbiorczy na komputerze z UE |
