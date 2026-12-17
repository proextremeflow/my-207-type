# Manewr portowy · projekt 207P

Krótka gra w Unreal Engine 5.6 i C++. Jedno podejście prawą burtą do fikcyjnego nabrzeża. Punktem odniesienia jest ORP „Gardno” (631). Po podaniu lin cumownicy wybierają je automatycznie. Wynik zależy od czasu, poprzecznej prędkości kontaktu oraz ustawienia kadłuba.

![Studium trałowca w Blenderze](Docs/Gardno.jpg)

*Render autorskiego modelu z Blendera. Widok w grze korzysta z prostszych materiałów i oświetlenia. Geometria jest przybliżona. Projekt służy do gry, nie do szkolenia nawigacyjnego.*

## Pierwsze uruchomienie na Windowsie

1. Potrzebne są UE 5.6, Visual Studio 2022 lub Build Tools z MSVC, narzędziami C++ do tworzenia gier i Windows SDK. Edycję kodu można prowadzić w VS Code. [Konfiguracja VS Code według Epic](https://dev.epicgames.com/documentation/en-us/unreal-engine/setting-up-visual-studio-code-for-unreal-engine).
2. Po sklonowaniu repozytorium plik **Start.cmd** kompiluje cel edytora i uruchamia grę w oknie. Skrypt szuka UE w zmiennej `UE_ROOT`, rejestrze i domyślnym folderze Epic. Zmienna powinna wskazywać katalog zawierający folder `Engine`.
3. **T** uruchamia pokaz. **Enter** rozpoczyna własną próbę. **V** zmienia kamerę. W edytorze trzeba wybrać Play i kliknąć okno gry. Port powstaje w trakcie rozgrywki na mapie silnika `/Engine/Maps/Entry`, więc pusty widok przed Play jest spodziewany.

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

**Stan 0.1.** Przetestowano osobny moduł C++, przebudowę siatki w Blenderze i demonstrator w Chromium. Projekt UE czeka na pierwszą kompilację i próbę Play na stanowisku z silnikiem. [Instrukcja na pierwszą sesję z Codexem](Docs/Start-Codex.md).

## Cel i sterowanie

Na początku okręt ma rozpęd. Biała kreska na nabrzeżu wyznacza miejsce dla śródokręcia, a dwa żółte polery wyznaczają końce cum. Na manewr są trzy minuty.

| Klawisze | Działanie |
| --- | --- |
| Enter / T / N | Start / pokaz / zmiana warunków w menu |
| W / S | Obie maszyny o jeden stopień naprzód lub wstecz |
| Q / A | Tylko lewa maszyna |
| E / D | Tylko prawa maszyna |
| X | Obie nastawy na zero. Okręt zachowuje rozpęd |
| ← / → | Wychylenie sterów podczas przytrzymania, po puszczeniu powrót do zera |
| Spacja | Podanie obu cum po spełnieniu warunków |
| V | Kolejna kamera |
| P / R / M | Pauza / kolejna próba / menu |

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

Do wygenerowania pliku offline wystarczy Python 3. Wersja HTML ma przyciski dotykowe, plan z góry i trzy kamery WebGL. Można grać na samym planie, gdy WebGL jest niedostępny. `Preview/index.html` jest szablonem. Do otwarcia służy wygenerowany plik.

```powershell
python Tools/build_preview.py
Start-Process .\BuildLocal\Manewr207.html
```

Testy na Linuksie lub w WSL wymagają Python 3, g++ z C++17 oraz Node.js. Dodatkowy test przeglądarki wymaga pakietu Playwright z Chromium obsługującym WebGL. Zmienna `CHROMIUM_PATH` pozwala wskazać plik wykonywalny.

```bash
python3 Tests/check.py
python3 Tests/browser.py
```

Pierwsze polecenie sprawdza strumień geometrii, kompiluje testy modelu, porównuje wynik pokazu w C++ i JavaScript oraz generuje `BuildLocal/trials.csv`. Drugie sprawdza sterowanie, zwycięstwo, kolizję i interfejs. Oba działają bez Unreal Engine.

## Pliki projektu

| Miejsce | Zastosowanie |
| --- | --- |
| [HarborSim.h](Source/Tralowiec207/HarborSim.h) | Model ruchu, komendy, odbijacze, liny i stany misji |
| [HarborGame.cpp](Source/Tralowiec207/HarborGame.cpp) | Port, siatka, sterowanie, kamery i krok symulacji w UE |
| [HarborHUD.cpp](Source/Tralowiec207/HarborHUD.cpp) | Menu, telemetria, podpowiedzi i wynik |
| [Gardno207P.blend](Art/Gardno207P.blend) | Edytowalny model 3D, siedem kolekcji |
| [Model i zdjęcia](Docs/Model.md) | Procedura edycji, eksport i publiczne ujęcia |
| [Fizyka i próby](Docs/Fizyka.md) | Źródła parametrów, przybliżenia i porównania |
| [Start-Codex.md](Docs/Start-Codex.md) | Gotowy prompt oraz test odbiorczy na komputerze z UE |

