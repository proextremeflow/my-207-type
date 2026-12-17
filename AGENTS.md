# Projekt 207P

Gra na PC w Unreal Engine 5.6 i C++. Zakres pierwszej wersji to pełny krótki manewr prawą burtą od menu do wyniku. Stan na początku pracy opisują README.md i Docs/Start-Codex.md. Priorytetem są sterowność i podobieństwo do 631.

- Przed zmianami sprawdź stan Git. Zachowaj istniejące zmiany użytkownika oraz ręczne poprawki modelu. Pliki źródłowe i interfejs po polsku zachowuj w UTF-8.
- Używaj publicznych referencji wymienionych w Docs/Model.md. Zachowaj rozdział między faktami o jednostce, przyjętym stanem załadowania i oszacowaniami modelu. Do repozytorium publicznego włączaj wyłącznie materiały przeznaczone do publikacji.
- Logika dynamiki i misji mieszka w Source/Tralowiec207/HarborSim.h. Wewnątrz są SI i radiany, a konwersje do centymetrów i stopni należą do warstwy UE. Stały krok wynosi 1/120 s. Zachowaj jeden integrator ruchu.
- Tools/build_preview.py przekształca ograniczony podzbiór C++ między znacznikami modelu w JavaScript. Przy zmianach składni zaktualizuj generator i test zgodności. Wynik w BuildLocal jest odtwarzalny.
- Po zmianach kodu uruchom python3 Tests/check.py z Linuksa lub WSL i według dostępności python3 Tests/browser.py. Przed zmianami hydrodynamiki zachowaj poprzedni CSV do porównania. Po zmianach UE zbuduj także cel edytora i sprawdź Play, gdy silnik jest dostępny. Podawaj oddzielnie wyniki dla C++, przeglądarki i UE.
- Model źródłowy to Art/Gardno207P.blend. Po ręcznej edycji użyj Tools/bake_ship.py. Tools/build_ship.py generuje model od zera i nadpisuje plik .blend. Procedura jest w Docs/Model.md.
- Wyjściowy pokaz w spokojnym basenie trwa około 43,38 s i kończy się wynikiem 88/100. Zmiana tego wyniku po korekcie fizyki wymaga ponownego sprawdzenia sterowania i podania przyczyny w dokumentacji.

