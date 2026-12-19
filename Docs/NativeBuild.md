# TralowiecSwinojscie.exe — historyczna procedura kompilacji

> **Uwaga:** ten dokument zachowuje stan i instrukcje z 17.12.2026. Są one nieaktualne dla bieżącego projektu UE 5.8.4. Użyj [procedury wydania demo](Release/BUILDING.md) i skryptu `Tools\Build-DemoRelease.ps1`; skrypt zapisuje wynik w nowym katalogu, nie nadpisuje `BuildLocal\Baltyk_HD` i nie publikuje wydania.

**Stan 17.12.2026, gałąź `feature/playable-release`.** Działają i przeszły testy: model C++ (Linux, g++), wersja przeglądarkowa (headless Chromium) i generator JS. **UE 5.6 nie był kompilowany ani uruchamiany. `TralowiecSwinojscie.exe` nie istnieje.** Sesja, w której powstała ta gałąź, działała w chmurze z Linuksem bez Windowsa, bez Unreal Engine i bez GPU. Nie jest to wydanie EXE, tylko kod źródłowy i procedura.

## Blokery P0 (stan na 17.12.2026)

| # | Bloker | Kto może go zdjąć | Jak |
| --- | --- | --- | --- |
| 1 | Brak komputera z Windows 10/11 x64 i UE 5.6 w sesji agenta | Właściciel | Otworzyć rozmowę w aplikacji Claude desktop na komputerze z UE i dodać folder repozytorium (+ → Add folder) albo zbudować samodzielnie według kroków poniżej |
| 2 | Kod UE (moduł `Tralowiec207`, w tym zmiany Codex i mostek z PR #3) nie przeszedł UBT/UHT ani MSVC | Build na Windows | `Start.cmd` lub `Tools\Native-Check.ps1`; błędy z `build-editor.log` |
| 3 | Brak NSIS na maszynie budującej (tylko dla instalatora) | Właściciel | NSIS 3, ścieżka do `makensis.exe` w `-Nsis` |
| 4 | Brak pomiarów FPS | Build na docelowym PC | `TralowiecSwinojscie.exe -PerfRun`, sekcja Pomiar |
| 5 | Nowe nagłówki `ShipWalk.h`, `ShipMind.h`, `SingularityCore.h` nie są jeszcze podłączone do aktorów UE | Kolejny etap po zielonym P0 | Zgodnie z zasadą briefu: najpierw działający build, potem rozbudowa |

Nagłówki współdzielone (`HarborSim.h`, `WorldSim.h`, `GameSim.h`, `BridgeSim.h`, `SingularityCore.h`, `ShipMind.h`, `ShipWalk.h`) kompilują się bez ostrzeżeń w g++ 13 z `-std=c++17 -Wall -Wextra -Wshadow -Werror -pedantic`. To nie zastępuje MSVC.

## Najkrótsza droga do grywalnego EXE

1. Zainstaluj UE 5.6 z Epic Games Launcher i Visual Studio 2022 z obciążeniem „Game development with C++” (MSVC x64, Windows 10/11 SDK).
2. `git clone --branch feature/playable-release https://github.com/proextremeflow/my-207-type.git` i `cd my-207-type`.
3. Dwuklik `Start.cmd`: kompiluje `Tralowiec207Editor` i uruchamia grę w oknie (`-game`). Jeżeli UE jest w innym folderze, ustaw `UE_ROOT` na katalog zawierający `Engine`.
4. Paczka: `powershell -NoProfile -ExecutionPolicy Bypass -File .\Tools\Native-Check.ps1` (domyślny cel `TralowiecSwinojscie`, plik `TralowiecSwinojscie.exe`). Stara nazwa: `-Target MY207`.
5. Instalator: dodaj `-Installer -Nsis "C:\Program Files (x86)\NSIS\makensis.exe"`. Plik: `Dist\TralowiecSwinoujscie-<wersja>-Setup.exe`, skrót w menu Start i na pulpicie.
6. Wynik i błędy: `Saved\NativeCheck\report.md`, `build-editor.log`, `package.log`.

## Środowisko i polecenia

Windows 10/11 x64, Unreal Engine 5.6, Visual Studio 2022 lub Build Tools z MSVC x64 i Windows SDK. Do instalatora potrzebny jest NSIS 3 z `makensis.exe`. Pad lub joystick przydaje się przy odbiorze. Na stanowisku docelowym pomiar ma objąć 2560 × 1440.

```powershell
git clone --branch feature/playable-release https://github.com/proextremeflow/my-207-type.git
cd my-207-type
powershell -NoProfile -ExecutionPolicy Bypass -File .\Tools\Native-Check.ps1 -Installer -Nsis "C:\Program Files (x86)\NSIS\makensis.exe"
```

Z istniejącego katalogu na właściwej gałęzi wystarcza ostatnie polecenie. Opcjonalny argument `-EngineRoot "D:\Epic Games\UE_5.6"` wskazuje katalog zawierający Engine. Standardowe wywołanie bez `-Installer` buduje grę, ZIP i wykonuje pomiar bez NSIS. Skróty diagnostyczne to `-SkipEditor`, `-SkipShipping`, `-SkipPerf` oraz zmiana `-ResX` i `-ResY`. Połączenie instalatora z pominięciem Shipping jest odrzucane.

1. Skrypt sprawdza środowisko, buduje `Tralowiec207Editor Win64 Development` i wywołuje `BuildCookRun -target=TralowiecSwinojscie -platform=Win64 -clientconfig=Shipping` (cel w `Source/TralowiecSwinojscie.Target.cs`; `-Target MY207` buduje starą nazwę). Mapa startowa to `/Engine/Maps/Entry`. Widok powstaje po Play. Do pracy z edytorem służy również `.\Uruchom.ps1 -Editor`.
2. Nowy katalog `Saved\NativeCheck\Package-…` oddziela bieżące wyniki od wcześniejszych prób. Pakowanie sprawdza startowy `TralowiecSwinojscie.exe` i dane `.pak`. Do paczki trafiają opis instalacji, źródła i katalog ODbL.
3. Docelowe pliki w `Dist` mają nazwy `MY207-<wersja>-Win64-Shipping.zip` oraz, po wyborze instalatora, `TralowiecSwinoujscie-<wersja>-Setup.exe`. Wersja pochodzi z `Config\DefaultGame.ini`. Sumy SHA-256, polecenia i status znajdują się w `Saved\NativeCheck\report.md`.
4. Błąd zatrzymuje dalsze etapy. Do diagnozy służą `build-editor.log`, `package.log`, ich pliki `.err` i `installer.log`. Powodzenie polecenia dotyczy wykonanych etapów. Odbiór gry wymaga osobnego przejścia listy poniżej.

## Pomiar

`TralowiecSwinojscie.exe -PerfRun -windowed -ResX=2560 -ResY=1440` uruchamia sześć prób. Każda ma 6 s rozgrzewki i 30 s pomiaru. Zrzut jest zlecany przez `FScreenshotRequest` przed pomiarem. Program zapisuje CSV w `Saved\Perf` i kończy pracę. Skrypt oczekuje świeżego CSV z sześcioma niepustymi seriami oraz sześciu zrzutów PNG. Kopie mają trafić do `Saved\NativeCheck`.

| Scena | Start | Morze | Godzina | Mgła |
| --- | ---: | ---: | ---: | ---: |
| Otwarte morze, spokój | 4 | 0 | 13.00 | 0% |
| Otwarte morze, wiatr | 4 | 5 | 13.00 | 0% |
| Otwarte morze, sztorm | 4 | 10 | 13.00 | 0% |
| Miasto | 2 | 3 | 13.00 | 0% |
| Ujście przy zachodzie | 1 | 5 | 21.30 | 0% |
| Noc w mieście | 2 | 3 | 23.00 | 50% |

Raport zawiera identyfikację CPU i GPU, rozdzielczość, poziom jakości, liczbę klatek, średnią, p50, p95, p99, maksimum, średni FPS i odsetek klatek powyżej 16,7 ms. Kryterium stabilnych 60 FPS to p99 ≤ 16,7 ms w każdej scenie. Samo utworzenie CSV nie oznacza osiągnięcia tego celu. W razie przekroczeń porównać koszt GPU i CPU w Unreal Insights.

## Odbiór ręczny

- [ ] UBT, UHT, cook i start na komputerze bez edytora. W logach brak błędów danych okrętu i obu plików mapy.
- [ ] Menu, O grze, trzy profile, ręczny zapis, autozapis, wyłączenie procesu, wczytanie i odzyskanie z kopii po uszkodzeniu roboczego zapisu testowego.
- [ ] Pokaz T około 47,33 s i 89/100, cumowanie ręczne, sterowanie oddzielnymi wałami, kolizje, restart, F1–F6, starty 1–7, kampania 1–10.
- [ ] Lornetka, kamery, mapa, zmiana pory, mgły, wiatru, słyszalność mew i maszyn. Kalibracja rzeczywistego kontrolera, przywrócenie ustawień i automatyczna jakość.
- [ ] Pocztówka i nocny rejs z czterema punktami. Wymiana PL/EN, brak ćwiczeń w pocztówce, zrzut bez HUD, powrót z aparatu i poprawna ekspozycja.
- [ ] Pomiary 1440p oraz dodatkowa obserwacja plaży latem i zimą. Zapisać warunki, sterownik i p99.
- [ ] Instalacja bez administratora, skrót Start, test redystrybucji bibliotek, ponowna instalacja i odinstalowanie z zachowaniem plików utworzonych przez gracza.

Raport dla tej wersji należy zapisać osobno. Historyczne raporty 0.3–0.5 pozostają punktem odniesienia.
