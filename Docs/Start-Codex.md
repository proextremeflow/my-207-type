# Pierwsza sesja w VS Code

Bieżący stan opisuje [CODEX_HANDOFF.md](CODEX_HANDOFF.md). Pierwsza sesja na PC obejmuje kompilację i próbę Play według [procedury natywnej](NativeBuild.md). Następnie należy porównać manewry, kampanię i oba nowe rejsy. Zachować ręczne zmiany kadłuba. Dalsze wyposażenie jest fikcyjne. Poniżej historyczne wyniki prototypu 0.2 i dodatkowa lista regresji.

## Sprawdzony punkt odniesienia

| Warstwa | Weryfikacja przed pierwszym uruchomieniem UE |
| --- | --- |
| Blender 4.3.2 | Plik otworzył się ponownie. Ponowny eksport dał identyczne bajty siatki |
| Model C++17 | 23 testy, w tym 64 losowe sekwencje komend. Próby dają plik CSV |
| Rejs C++17 | 7 startów, 17 965 próbek obrysu kadłuba, pełny rejs z komendami steru w 3533 s czasu gry, wyjście poza obszar, kontakt z brzegiem i tarcze |
| JavaScript | Pozycja, kąt, sonda i strzały w próbie rejsu zgodne z C++. Wynik, czas, położenie i kąt końcowy pokazu zgodne z C++ w tolerancji 10⁻⁷ |
| Chromium | Ręczny manewr, pokaz, kolizja, pauza, restart, sterowanie dotykowe w emulacji, kamery, plan bez WebGL, UKF, sterówka, mapa i tarcze |
| UE 5.6 | Wymaga kompilacji, sprawdzenia interfejsu i testu plików po spakowaniu |

## Kryteria odbioru na komputerze z Unreal

- [ ] `Tralowiec207Editor Win64 Development` kompiluje się i uruchamia bez błędu ładowania modułu.
- [ ] Play tworzy basen i okręt. W grze kadłub ma około 3847 cm długości, dziób jest skierowany w +X, nabrzeże znajduje się po prawej.
- [ ] `T` kończy się komunikatem o zacumowaniu po około 43,4 s czasu symulacji i wynikiem 88/100. Przebieg jest zgodny przy 30, 60 i 120 FPS.
- [ ] Klawisze Q/Z oraz E/C działają niezależnie. X nie zatrzymuje kadłuba natychmiast. Po zwolnieniu A/D ster wraca do zera.
- [ ] Obie cumy są widoczne po podaniu. Kolizja kończy próbę. R zeruje stan, a M przywraca menu.
- [ ] Kamera na prawym skrzydle nie przenika przez model. Po ewentualnej zmianie geometrii należy sprawdzić również widoki z rufy i z góry.
- [ ] Start 5 pokazuje plażę i miasto. V odsłania dziób i wskaźniki. F przybliża widok. Tab pokazuje właściwe położenie, B zmienia skalę. H zmienia tempo symulacji. K i I przełączają kanał i wywołują odpowiedź.
- [ ] Start 3 przy spokojnej wodzie i braku komend przechodzi do zalewu. Kontakt z lądem w innym scenariuszu pozwala powtórzyć tę samą scenę.
- [ ] Start 4 pozwala obrócić podstawę, trafić tarcze i wznowić rejs. G i V przywracają widok. M i Enter przywracają wyłącznie basen, bez obiektów mapy.
- [ ] W spakowanej wersji Windows są obecne mapa Entry, materiały oraz komplet plików w `Content/Data` (Gardno.ship, Swina.nav, Swina.map3). Osobno sprawdzić pierwszy start na komputerze bez edytora.

Testy sprzętowe i pakowanie pozostają do wykonania. Gra w przeglądarce pozwala wcześniej ocenić sterowanie i geometrię.

## Wersja 0.3

Kod 0.3 dla UE (pogoda, trał, misje, gamepad, HUD) nie był jeszcze kompilowany. Dodatkowa lista odbiorcza jest w [TestReport-0.3.md](TestReport-0.3.md).
