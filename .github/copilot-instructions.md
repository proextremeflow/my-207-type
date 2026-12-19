# Reguły wydawania Trałowca — Copilot

Pracuj lokalnie na Windows w repozytorium `proextremeflow/my-207-type`. Nie publikuj instalatorów ani GitHub Release bez osobnej akceptacji właściciela.

Każda ukończona aktualizacja musi przejść dokładnie:

`SAVE → TEST → COMMIT → PUSH → BUILD → PACKAGE → VERIFY → PROMOTE`

- Zachowuj istniejące buildy, assety i zmiany użytkownika. Nie używaj `git reset`, `git clean`, force push ani automatycznego stashowania.
- Przed commitem wykonaj `Tests\check.py` i `Tests\browser.py`; zatwierdzaj wyłącznie zamierzone pliki i wypychaj zwykłym `git push`.
- Po push uruchom `Tools\BuildAndPromote.ps1`. Skrypt wymaga czystego drzewa i zgodności HEAD z GitHubem, buduje oraz testuje release, weryfikuje commit i SHA-256, testuje menu w stagingu i dopiero wtedy promuje do `BuildLocal\Baltyk\Windows`.
- Poprzedni katalog kanoniczny jest archiwizowany w `BuildLocal\Archives`; nie usuwaj archiwum ani pozostałych buildów.
- W menu i instalatorze commit pojawia się wyłącznie w nowym buildzie z potwierdzonym `BUILD_INFO.json`. Nie przypisuj commita buildowi legacy bez zgodności jego hashy.
- `Uruchom.ps1` i `Start.cmd` uruchamiają katalog kanoniczny. Do edytora użyj `Uruchom.ps1 -Editor`, do kompilacji bez uruchamiania `Uruchom.ps1 -BuildOnly`.

Szczegóły i wymagania środowiska: `Docs\Release\BUILDING.md`.
