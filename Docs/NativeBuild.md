# MY207 — kompilacja, paczka Win64 i odbiór

**Stan 17.12.2026** — potwierdzono lokalny model C++, WebGL oraz kompilację NSIS z zestawem testowym. Wymagane pozostają kompilacja UE 5.6, Play, cook, Shipping, uruchomienie instalatora z właściwą grą i pomiary.

## Środowisko i polecenia

Windows 10/11 x64, Unreal Engine 5.6, Visual Studio 2022 lub Build Tools z MSVC x64 i Windows SDK. Do instalatora potrzebny jest NSIS 3 z `makensis.exe`. Pad lub joystick przydaje się przy odbiorze. Na stanowisku docelowym pomiar ma objąć 2560 × 1440.

```powershell
git clone --branch codex/next-generation https://github.com/proextremeflow/my-207-type.git
cd my-207-type
powershell -NoProfile -ExecutionPolicy Bypass -File .\Tools\Native-Check.ps1 -Installer -Nsis "C:\Program Files (x86)\NSIS\makensis.exe"
```

Z istniejącego katalogu na właściwej gałęzi wystarcza ostatnie polecenie. Opcjonalny argument `-EngineRoot "D:\Epic Games\UE_5.6"` wskazuje katalog zawierający Engine. Standardowe wywołanie bez `-Installer` buduje grę, ZIP i wykonuje pomiar bez NSIS. Skróty diagnostyczne to `-SkipEditor`, `-SkipShipping`, `-SkipPerf` oraz zmiana `-ResX` i `-ResY`. Połączenie instalatora z pominięciem Shipping jest odrzucane.

1. Skrypt sprawdza środowisko, buduje `Tralowiec207Editor Win64 Development` i wywołuje `BuildCookRun -target=MY207 -platform=Win64 -clientconfig=Shipping`. Mapa startowa to `/Engine/Maps/Entry`. Widok powstaje po Play. Do pracy z edytorem służy również `.\Uruchom.ps1 -Editor`.
2. Nowy katalog `Saved\NativeCheck\Package-…` oddziela bieżące wyniki od wcześniejszych prób. Pakowanie sprawdza startowy `MY207.exe` i dane `.pak`. Do paczki trafiają opis instalacji, źródła i katalog ODbL.
3. Docelowe pliki w `Dist` mają nazwy `MY207-<wersja>-Win64-Shipping.zip` oraz, po wyborze instalatora, `MY207-<wersja>-Setup.exe`. Wersja pochodzi z `Config\DefaultGame.ini`. Sumy SHA-256, polecenia i status znajdują się w `Saved\NativeCheck\report.md`.
4. Błąd zatrzymuje dalsze etapy. Do diagnozy służą `build-editor.log`, `package.log`, ich pliki `.err` i `installer.log`. Powodzenie polecenia dotyczy wykonanych etapów. Odbiór gry wymaga osobnego przejścia listy poniżej.

## Pomiar

`MY207.exe -PerfRun -windowed -ResX=2560 -ResY=1440` uruchamia sześć prób. Każda ma 6 s rozgrzewki i 30 s pomiaru. Zrzut jest zlecany przez `FScreenshotRequest` przed pomiarem. Program zapisuje CSV w `Saved\Perf` i kończy pracę. Skrypt oczekuje świeżego CSV z sześcioma niepustymi seriami oraz sześciu zrzutów PNG. Kopie mają trafić do `Saved\NativeCheck`.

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
- [ ] Pokaz T około 43,38 s i 88/100, cumowanie ręczne, sterowanie oddzielnymi wałami, kolizje, restart, F1–F6, starty 1–7, kampania 1–10.
- [ ] Lornetka, kamery, mapa, zmiana pory, mgły, wiatru, słyszalność mew i maszyn. Kalibracja rzeczywistego kontrolera, przywrócenie ustawień i automatyczna jakość.
- [ ] Pocztówka i nocny rejs z czterema punktami. Wymiana PL/EN, brak ćwiczeń w pocztówce, zrzut bez HUD, powrót z aparatu i poprawna ekspozycja.
- [ ] Pomiary 1440p oraz dodatkowa obserwacja plaży latem i zimą. Zapisać warunki, sterownik i p99.
- [ ] Instalacja bez administratora, skrót Start, test redystrybucji bibliotek, ponowna instalacja i odinstalowanie z zachowaniem plików utworzonych przez gracza.

Raport dla tej wersji należy zapisać osobno. Historyczne raporty 0.3–0.5 pozostają punktem odniesienia.
