# TRAŁOWIEC: ŚWINOUJŚCIE — NOWA GENERACJA

Gra na PC w Unreal Engine 5.6 i C++. Stan techniczny opisują README.md i Docs/CODEX_HANDOFF.md. Priorytetem są działający build natywny, sterowność i widok miasta z wody. Wyposażenie i wnętrza są fikcyjną modernizacją według Docs/NEXT_GENERATION.md. Nie ustalaj rzeczywistej konfiguracji jednostek.

- Przed zmianami sprawdź stan Git. Zachowaj istniejące zmiany użytkownika oraz ręczne poprawki modelu. Pliki źródłowe i interfejs po polsku zachowuj w UTF-8.
- Używaj publicznych referencji z Docs/SOURCES.md. Oddzielaj pochodzenie danych prototypu od założeń modelu gry. Do repozytorium publicznego włączaj wyłącznie materiały przeznaczone do publikacji.
- Logika dynamiki i misji mieszka w Source/Tralowiec207/HarborSim.h. Wewnątrz są SI i radiany, a konwersje do centymetrów i stopni należą do warstwy UE. Stały krok wynosi 1/120 s. Zachowaj jeden integrator ruchu.
- Tools/build_preview.py przekształca ograniczony podzbiór C++ między znacznikami modelu w JavaScript. Przy zmianach składni zaktualizuj generator i test zgodności. Wynik w BuildLocal jest odtwarzalny.
- Po zmianach kodu uruchom python3 Tests/check.py z Linuksa lub WSL i według dostępności python3 Tests/browser.py. Przed zmianami hydrodynamiki zachowaj poprzedni CSV do porównania. Po zmianach UE zbuduj także cel edytora i sprawdź Play, gdy silnik jest dostępny. Podawaj oddzielnie wyniki dla C++, przeglądarki i UE.
- Model źródłowy to Art/Gardno207P.blend. Po ręcznej edycji użyj Tools/bake_ship.py. Tools/build_ship.py generuje model od zera i nadpisuje plik .blend. Procedura jest w Docs/Model.md.
- Wyjściowy pokaz w spokojnym basenie trwa około 43,38 s i kończy się wynikiem 88/100. Zmiana tego wyniku po korekcie fizyki wymaga ponownego sprawdzenia sterowania i podania przyczyny w dokumentacji.
- W rejsie X wskazuje północ, Y wschód. Pliki Swina.nav i Swina.map3 powstają razem. Zachowuj atrybucję i udostępnienie danych ODbL. Po zmianie terenu sprawdź przejście z zatoki na zalew i kolizje w Tests/voyage.cpp.\n