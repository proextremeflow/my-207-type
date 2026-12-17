# Żyjące wybrzeże

## Wspólny stan

`Harbor::State` przechowuje czas, dzień, pogodę, ruch okrętu i ekspozycję brzegu na mróz. Jeden krok fizyki trwa 1/120 s. `World` ma oddzielny generator losowy i aktualizuje ptaki oraz ruch cywilny co czwarty krok. `Play` odczytuje wyniki ruchu i stan zadań. Ustawienia grafiki sterują prezentacją. Zmiana liczby widocznych ptaków nie powinna zmienić przebiegu misji.

| Zdarzenie | Skutki współdzielone |
| --- | --- |
| Zachód i zmierzch | Zmiana położenia słońca, wyciszenie plaży, powrót stad, mniej żagli, światła i aktywacja punktów powrotu |
| Wzrost wiatru | Fale, dryf, widoczność, ograniczenie żeglugi rekreacyjnej i zmiana lotu |
| Mgła | Krótszy widok, mniejsza prędkość ruchu, sygnały, mniej gości i inne komunikaty radiowe |
| Mróz i słaba fala | Akumulacja zimna i dekoracyjny lód. Silniejsza fala ogranicza efekt |
| Fotografia | Zatrzymanie kroku okrętu, zegara, ruchu i zwierząt. Kamera porusza się w czasie renderowania |

## Mewy, ludzie i dźwięk

Trzy stada dzielą 48 miejsc. Sterowanie wynika z lokalnego położenia, sąsiedztwa, celu grupy, wiatru i dystansu do okrętu. W trybach turystycznych część mew okresowo obiera osobny cel, a jedna grupa w pocztówce krąży przy plaży. Ptaki mogą usiąść na wodzie, poderwać się lub skierować ku noclegowisku. Ruch skrzydeł wynika z fazy lotu. Algorytm nie wymaga osobnego skryptu trajektorii dla każdego ptaka.

Spacerowicze i plażowy sprzęt to lekkie, kolorowe bryły. Pozycja, faza ruchu, odległość od kamery i wspólny budżet zastępują kontroler AI na osobę. W UE `CoastalScene.cpp` grupuje elementy w komponentach ISM. Przeglądarka korzysta ze wspólnych buforów sceny. `CoastalAudio.cpp` syntetyzuje w UE szum tła, pracę napędu i przestrzenny głos mewy. Web Audio zachowuje przestrzenne źródła z wcześniejszej wersji. Brzmienie na rzeczywistym sprzęcie wymaga odsłuchu.

## Budżet obrazu

| Jakość | Limit wyświetlanych mew przed sezonem | Limit letnich gości przed pogodą |
| --- | ---: | ---: |
| Niska | 12 | 18 |
| Średnia | 26 | 42 |
| Wysoka i wyższa | 48 | 84 |

W WebGL rozdzielczość, siatka wody i efekty zależą od ustawień. W UE pozostaje lokalna siatka wody, uproszczone grupy terenu, odcięcie dystansem i automatyczny dobór skalowalności. Po zmianie sezonu zmieniają się materiały istniejących grup. WebGL wylicza stylizowane odbicia w shaderze wody. Kod UE korzysta z puli 40 odblasków na falach, zsynchronizowanych z dwoma światłami. Wygląd na GPU w UE wymaga odbioru.

Kolejność optymalizacji po pierwszym pomiarze to rozdzielenie kosztu CPU i GPU, dopasowanie rozdzielczości oraz odległych grup, a następnie test HLOD, strumieniowania sektorów, impostorów i Niagara dla pyłu wodnego oraz opadów. Te cztery rozszerzenia są planowane. Nie podwyższono deklarowanego minimum sprzętowego.

[Reguły sezonów](SEASONS.md) · [Ruch i radio](CIVILIAN_TRAFFIC.md) · [Metoda pomiaru](NativeBuild.md)
