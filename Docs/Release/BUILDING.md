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
3. Wykonaj pełny proces wydawniczy lokalnie na Windows: `SAVE → TEST → COMMIT → PUSH → BUILD → PACKAGE → VERIFY → PROMOTE`. Zapisz zamierzone zmiany, uruchom testy, zatwierdź i wypchnij commit na bieżącą gałąź bez force push.
4. Po udanym push uruchom skrypt, który buduje, weryfikuje i promuje build do katalogu kanonicznego:

   ```powershell
   powershell -NoProfile -ExecutionPolicy Bypass -File .\Tools\BuildAndPromote.ps1 `
     -EngineRoot "E:\UE_5.8" `
     -PythonExe "C:\Python311\python.exe" `
     -Chrome "C:\Program Files\Google\Chrome\Application\chrome.exe"
   ```

   Parametry narzędzi można pominąć, jeśli są wykrywalne automatycznie; ścieżkę Inno Setup można podać przez `-ISCC`.
5. Pipeline buduje edytor Development i Win64 Shipping oddzielnymi, szeregowymi wywołaniami UnrealBuildTool, a następnie wykonuje cook/package bez ponownej kompilacji. Dzięki temu cele nie konkurują o pamięć. Testy modelu, przeglądarki, menu i wydajności, instalator, test instalacji/uruchomienia/deinstalacji, commit i SHA-256 są weryfikowane przed promocją. `BuildAndPromote.ps1` kopiuje paczkę do osobnego stagingu, ponownie uruchamia test menu z izolowanymi danymi, archiwizuje dotychczasowe `BuildLocal\Baltyk\Windows` w `BuildLocal\Archives`, a następnie promuje zweryfikowaną paczkę do `BuildLocal\Baltyk\Windows`. W razie błędu katalogi pozostają do diagnostyki; skrypt nie czyści ani nie nadpisuje istniejących release’ów.
6. W menu głównym nowego buildu widnieją wersja i pełny commit. `BUILD_INFO.json` potwierdza tę samą parę dla paczki. Nie dopisuj commita do buildów legacy bez niezależnego dowodu zgodności.

Wynikiem jest katalog `Windows` (portable Shipping), instalator, logi, `BUILD_INFO.json`, `RELEASE_NOTES.md`, `INSTALLATION.md`, `SYSTEM_REQUIREMENTS.md`, `KNOWN_ISSUES.md`, `SESSION_HANDOFF.md` oraz `SHA256SUMS.txt`. `BUILD_INFO.json` wiąże paczkę z pełnym commitem, wersją Unreal Engine, wynikami testów i SHA-256 instalatora oraz natywnego pliku Shipping; osobno zapisuje sumę launchera. `SHA256SUMS.txt` zawiera sumy instalatora, natywnej gry i launchera.

Wersja widoczna dla użytkownika zachowuje identyfikator projektu, obecnie `1.0.0-rc.ng2`. Metadane pliku Windows wymagają wersji liczbowej, więc skrypt wyprowadza z niej format czteroczłonowy (`1.0.0.0`) dla instalatora.

Skrypty nie wykonują `git add`, `commit`, `push`, podpisywania ani publikacji. Lokalny instalator jest niepodpisany i nie stanowi zgody na dystrybucję. Zachowują `BuildLocal\Baltyk_HD\Windows`; poprzedni katalog kanoniczny archiwizują bez usuwania.

## Kontrola przed publikacją

- Przejrzyj `THIRD_PARTY_NOTICES.md`, sprawdź prawa do wszystkich assetów i danych mapowych oraz uzupełnij ewentualne wymagane oznaczenia.
- Zweryfikuj instalację na czystym Windowsie i wymagania sprzętowe. Test jedynie na maszynie budującej nie ustala minimalnej specyfikacji.
- Uzyskaj akceptację właściciela projektu przed publicznym GitHub Release lub dystrybucją instalatora.
