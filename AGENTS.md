# TRAŁOWIEC: ŚWINOUJŚCIE — NOWA GENERACJA

Gra na PC w Unreal Engine 5.6 i C++. Stan techniczny opisują README.md i Docs/CODEX_HANDOFF.md. Priorytetem są działający build natywny, sterowność i widok miasta z wody. Wyposażenie i wnętrza są fikcyjną modernizacją według Docs/NEXT_GENERATION.md. Nie ustalaj rzeczywistej konfiguracji jednostek.

- Przed zmianami sprawdź stan Git. Zachowaj istniejące zmiany użytkownika oraz ręczne poprawki modelu. Pliki źródłowe i interfejs po polsku zachowuj w UTF-8.
- Używaj publicznych referencji z Docs/SOURCES.md. Oddzielaj pochodzenie danych prototypu od założeń modelu gry. Do repozytorium publicznego włączaj wyłącznie materiały przeznaczone do publikacji.
- Logika dynamiki i misji mieszka w Source/Tralowiec207/HarborSim.h. Wewnątrz są SI i radiany, a konwersje do centymetrów i stopni należą do warstwy UE. Stały krok wynosi 1/120 s. Zachowaj jeden integrator ruchu.
- Tools/build_preview.py przekształca ograniczony podzbiór C++ między znacznikami modelu w JavaScript. Przy zmianach składni zaktualizuj generator i test zgodności. Wynik w BuildLocal jest odtwarzalny.
- Po zmianach kodu uruchom python3 Tests/check.py z Linuksa lub WSL i według dostępności python3 Tests/browser.py. Przed zmianami hydrodynamiki zachowaj poprzedni CSV do porównania. Po zmianach UE zbuduj także cel edytora i sprawdź Play, gdy silnik jest dostępny. Podawaj oddzielnie wyniki dla C++, przeglądarki i UE.
- Model źródłowy to Art/Gardno207P.blend. Po ręcznej edycji użyj Tools/bake_ship.py. Tools/build_ship.py generuje model od zera i nadpisuje plik .blend. Procedura jest w Docs/Model.md.
- Wyjściowy pokaz w spokojnym basenie trwa około 47,33 s i kończy się wynikiem 89/100. Od 18 grudnia 2026 r. cuma działa dopiero 4,5 s po poleceniu, bo załoga rzuca rzutkę i zakłada ucho na poler (`LinesFast` w `HarborSim.h`). Wcześniej było to 43,38 s i 88/100. Zmiana tego wyniku po korekcie fizyki wymaga ponownego sprawdzenia sterowania i podania przyczyny w dokumentacji.
- W rejsie X wskazuje północ, Y wschód. Pliki Swina.nav i Swina.map3 powstają razem. Zachowuj atrybucję i udostępnienie danych ODbL. Po zmianie terenu sprawdź przejście z zatoki na zalew i kolizje w Tests/voyage.cpp.\n

## Wydawanie buildów Windows

- Działaj lokalnie na Windows. Kanoniczny build jest w `BuildLocal\Baltyk\Windows`; `Uruchom.ps1` i `Start.cmd` uruchamiają właśnie tę kopię. `Uruchom.ps1 -Editor` uruchamia edytor, a `-BuildOnly` kompiluje bez uruchamiania.
- Każde wydanie przechodzi dokładnie: `SAVE → TEST → COMMIT → PUSH → BUILD → PACKAGE → VERIFY → PROMOTE`.
- Przed testami zapisz zamierzone zmiany, wykonaj `Tests\check.py` i `Tests\browser.py`, a po ich powodzeniu zatwierdź wyłącznie właściwe pliki i wypchnij zwykłym `git push`. Nie używaj force push.
- Po commicie i push uruchom `Tools\BuildAndPromote.ps1`. Skrypt wymaga czystego drzewa i zgodności lokalnego HEAD z gałęzią GitHub; buduje i testuje wydanie, sprawdza `BUILD_INFO.json` oraz SHA-256, testuje menu i dopiero wtedy promuje.
- Każdy wcześniejszy katalog kanoniczny trafia do nowego katalogu `BuildLocal\Archives`; nie usuwaj ani nie nadpisuj archiwów, release’ów lub buildów Claude.
- Build bez potwierdzonego `BUILD_INFO.json` i zgodnych hashy nie może otrzymać identyfikatora commita. Prywatne buildy pozostają nieopublikowane; nie twórz publicznego release’u ani nie publikuj instalatora bez odrębnej akceptacji.
- Szczegóły procesu są w `Docs\Release\BUILDING.md`; identyczne reguły obowiązują w `CLAUDE.md` i `.github\copilot-instructions.md`.