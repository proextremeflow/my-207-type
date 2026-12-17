# Pory roku

W menu pogody WebGL dostępne są cztery sezony. Klawisz Insert przechodzi kolejno przez reprezentatywne dni w roku. Dzień i zegar zasilają wysokość i azymut słońca. Wcześniejsze zapisy z lipca i grudnia należą odpowiednio do lata i zimy. To pogoda w grze, bez danych meteorologicznych na żywo.

| Pora | Dzień roku | Temperatura bazowa | Goście w pogodny dzień | Mewy względem limitu | Obraz i dźwięk |
| --- | ---: | ---: | ---: | ---: | --- |
| Wiosna | 111 | 10 °C | 45% | 100% | Jasna zieleń, częsty głos ptaków, powrót żagli |
| Lato | 196 | 21 °C | 100% | 5/6 | Długi dzień, parawany, parasole, leżaki i ruch plaży |
| Jesień | 288 | 8 °C | 16% | 2/3 | Ciepły brąz, silniejszy składnik losowej pogody, częstszy deszcz, opadające liście |
| Zima | 355 | −2 °C | 0% | 1/3 | Krótki dzień, chłodne światło, oszronione barwy, śnieg przy opadzie i mrozie, rzadsze odgłosy |

Temperaturę korygują godzina, stan morza i mgła. Zachmurzenie oraz deterministyczne pasma opadów zmieniają wygląd, widoczność i liczbę osób, bez pobierania losowań ze strumienia fizyki. Mgłę można ustawić ręcznie. Przy słońcu poniżej 3°, morzu co najmniej 6 lub mgle powyżej 60% plaża pustoszeje. Przy temperaturze do 0 °C opad przechodzi w śnieg.

## Lód przy brzegu

Licznik `coldSeconds` rośnie podczas rejsu w temperaturze poniżej −3 °C i na morzu poniżej 2,5. W tej wersji taki chłód osiąga tylko zimowa krzywa. Po 90 sekundach symulacji można zobaczyć kry przy brzegu. W przeciwnych warunkach każda sekunda usuwa trzy sekundy akumulacji. Temperatura ≥ 0 °C lub morze ≥ 3 natychmiast wyłącza widok. Zmiana sezonu zeruje licznik. Efekt jest wizualny, bez kolizji z kadłubem.

## Próby

1. Z tej samej kamery porównać wysokość słońca w południe i długość dnia we wszystkich sezonach.
2. Przy mroźnej, spokojnej nocy sprawdzić brak natychmiastowego lodu i jego pojawienie po czasie. Podnieść falę i sprawdzić zanik.
3. Przy letnim słońcu porównać gości przed i po wzroście zachmurzenia, opadu i mgły. Potwierdzić pustą plażę zimą.
4. Po zapisie i odczycie porównać zegar, pogodę i akumulację chłodu. Ustawienia grafiki mogą zmienić wyłącznie warstwę wizualną.

Reguły w `HarborSim.h` i `WorldSim.h` są wspólne dla C++ i JavaScript. Kontrola obrazu i barw w UE jest otwarta.
