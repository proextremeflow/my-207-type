# Budowanie wydania demo Trałowca Świnoujście

## Wymagania

- Windows x64, Unreal Engine 5.8.x oraz Visual Studio 2022 Build Tools z MSVC x64 i Windows SDK.
- Inno Setup 6 (kompilator `ISCC.exe`) do stworzenia instalatora.
- Python 3, Node.js, Google Chrome i Playwright do pełnego zestawu testów.
- Wolne miejsce na kompilację i osobny pakiet. Wartość zależy od konfiguracji Unreal Engine i rozmiaru DDC.

Jeżeli nie masz środowiska Python z Playwright, przygotuj je poza repozytorium:

```powershell
$testEnv = Join-Path $env:LOCALAPPDATA "HAURATRONS\release-tests"
py -3 -m venv $testEnv
& (Join-Path $testEnv "Scripts\python.exe") -m pip install playwright pillow
```

## Przygotowanie i uruchomienie

1. Zapisz i zatwierdź wszystkie zamierzone zmiany. Skrypt odmawia pracy na brudnym drzewie Git, aby identyfikator źródła w `BUILD_INFO.json` był jednoznaczny.
2. Sprawdź `Config\DefaultGame.ini` i `Docs\SOURCES.md`; przed publiczną dystrybucją wymagane jest osobne zatwierdzenie praw do materiałów.
3. Uruchom PowerShell z katalogu repozytorium:

   ```powershell
   powershell -NoProfile -ExecutionPolicy Bypass -File .\Tools\Build-DemoRelease.ps1 `
     -EngineRoot "E:\UE_5.8" `
     -PythonExe "C:\Python311\python.exe" `
     -Chrome "C:\Program Files\Google\Chrome\Application\chrome.exe"
   ```

   Jeżeli zmienne narzędzi są w `PATH`, parametry `-EngineRoot`, `-PythonExe` i `-Chrome` można pominąć. Ścieżka do Inno Setup może być przekazana przez `-ISCC`.
4. Skrypt buduje edytor Development i samodzielny Win64 Shipping, wykonuje testy modelu/przeglądarki/menu/wydajności, kopiuje informacje licencyjne i runtime, kompiluje instalator, instaluje go w osobnym katalogu, uruchamia test menu i odinstalowuje. Testy gry uruchamiają bezpośrednio binarny plik Shipping, sprawdzają kod wyjścia oraz używają osobnych katalogów `UserDir` w folderze logów wydania; nie powinny modyfikować zapisów ani ustawień bieżącego profilu Windows. Przed deinstalacją skrypt potwierdza, że proces testowanej gry zakończył działanie, a instalator pozwala deinstalatorowi zamknąć aplikacje blokujące pliki programu.
5. Wszystkie pliki trafiają do nowego katalogu `BuildLocal\Releases\Trałowiec-<wersja>-<commit>-<czas>`. Istniejący katalog powoduje przerwanie — skrypt niczego w nim nie czyści ani nie nadpisuje.

Wynikiem jest katalog `Windows` (portable Shipping), instalator, logi, `BUILD_INFO.json`, `RELEASE_NOTES.md`, `INSTALLATION.md`, `SYSTEM_REQUIREMENTS.md`, `KNOWN_ISSUES.md`, `SESSION_HANDOFF.md` oraz `SHA256SUMS.txt`. `BUILD_INFO.json` wiąże paczkę z pełnym commitem, wersją Unreal Engine, wynikami testów i SHA-256 instalatora oraz natywnego pliku Shipping; osobno zapisuje sumę launchera. `SHA256SUMS.txt` zawiera sumy instalatora, natywnej gry i launchera.

Wersja widoczna dla użytkownika zachowuje identyfikator projektu, np. `1.0.0-rc.ng1`. Metadane pliku Windows wymagają wersji liczbowej, więc skrypt wyprowadza z niej format czteroczłonowy (`1.0.0.0`) dla instalatora.

Skrypt nie wykonuje `git add`, `commit`, `push` ani publikacji. Nie podpisuje pliku wykonywalnego ani instalatora. Zachowuje dotychczasowy build `BuildLocal\Baltyk_HD\Windows`.

## Kontrola przed publikacją

- Przejrzyj `THIRD_PARTY_NOTICES.md`, sprawdź prawa do wszystkich assetów i danych mapowych oraz uzupełnij ewentualne wymagane oznaczenia.
- Zweryfikuj instalację na czystym Windowsie i wymagania sprzętowe. Test jedynie na maszynie budującej nie ustala minimalnej specyfikacji.
- Uzyskaj akceptację właściciela projektu przed publicznym GitHub Release lub dystrybucją instalatora.
