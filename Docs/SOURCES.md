# Źródła i prawa do materiałów

**TRAŁOWIEC: ŚWINOUJŚCIE — NOWA GENERACJA** · Szymon Kowalczyk · HAURATRONS

Niezależna gra morska inspirowana Świnoujściem i jego tradycjami. Przedstawione jednostki, wyposażenie, wnętrza i scenariusze są autorskimi interpretacjami. Gra nie jest oficjalnym produktem Marynarki Wojennej RP ani Miasta Świnoujście

## Mapa i baza pochodna

[OpenFreeMap](https://openfreemap.org/) © [OpenMapTiles](https://openmaptiles.org/) Data from [OpenStreetMap](https://www.openstreetmap.org/copyright). © OpenStreetMap contributors. [Open Database License 1.0](https://opendatacommons.org/licenses/odbl/1-0/).

Bazę pochodną obejmującą geometrię wód i terenu udostępniamy na ODbL 1.0. Pliki `Content/Data/Swina.nav`, `Content/Data/Swina.map3`, `Content/Data/Swina.city` i `Art/City/swinoujscie.json`, skrypty `Tools/region.py`, `Tools/build_region.py`, `Tools/postcard.py`, `Tools/city_data.py` i `Tools/build_city.py` oraz `Docs/Swina.md` są w [repozytorium projektu](https://github.com/proextremeflow/my-207-type/tree/codex/next-generation). Skrypt pakowania umieszcza ich kopie w katalogu `ODbL` obok gry. Zachować atrybucję w menu i przy publikacji materiałów. Źródłowe kafle OpenFreeMap w historycznym wypieku mają identyfikator `20261214_190122_pt`. Nie określa on roku przedstawionego miasta. Pliki nie zawierają kafli, zdjęć ani zrzutów Google Maps.

## Odniesienia cywilne

| Źródło | Rola w projekcie |
| --- | --- |
| [Visit Świnoujście](https://visit.swinoujscie.pl/) i [wersja angielska](https://visit.swinoujscie.pl/en/) | Rozpoznawalne motywy wybrzeża, plaży, wiatraka i latarni |
| [Promenada z lotu ptaka](https://visit.swinoujscie.pl/aktualnosci/swinoujska-promenada-z-lotu-ptaka/) | Rytm zabudowy uzdrowiskowej, pas zieleni i promenady |
| [Turystyczne fortyfikacje](https://visit.swinoujscie.pl/aktualnosci/pogoda-w-kratke-cale-szczescie-ze-jestescie-w-swinoujsciu/) | Ceglane motywy i zieleń wokół uproszczonych brył |
| [Port jachtowy, Miasto Świnoujście](https://www.swinoujscie.pl/artykul/port-jachtowy) | Basen Północny i marina jako temat widoku z wody |
| [Informacja miasta o promach](https://www.swinoujscie.pl/artykul/od-1-pazdziernika-zmiany-w-kursowaniu-promow) | Kontekst przyszłej przeprawy Bielik. Gra stosuje własne czasy i reguły |

Stawa Galeriowa i pozostałe punkty widokowe są artystycznymi motywami z założeń projektu. Fotografii miasta, tekstów portali ani materiałów promocyjnych nie skopiowano do zasobów. Wykorzystane cudze nagrania, modele i tekstury wymienia tabela poniżej. Zdjęcia poglądowe służą wyłącznie do porównania stylu. Włączenie cudzego pliku wymaga sprawdzenia jego indywidualnej licencji.

## Cudze materiały włączone do gry

| Materiał | Autor i źródło | Licencja | Użycie |
| --- | --- | --- | --- |
| Muzyka menu „Sailing Away” | [Shane Ivers, Silverman Sound Studios](https://www.silvermansound.com/free-music/sailing-away) | [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/) | Skrócona do 140 s, z wyciszeniem na końcu. Autor wymieniony w oknie „O grze” |
| Nagranie rzeki Wisły | [Sea and river wave sounds, OpenGameArt](https://opengameart.org/content/sea-and-river-wave-sounds) | CC0 | Zapętlony szum wody przy kadłubie |
| Głosy mew (7) | [Solo seagull sound effects, OpenGameArt](https://opengameart.org/content/solo-seagull-sound-effects) | CC0 | Pojedyncze głosy |
| Głosy mew (2) | avphillips, Wikimedia Commons: [Gull 1](https://commons.wikimedia.org/wiki/File:Gull_1.ogg), [Gull 2](https://commons.wikimedia.org/wiki/File:Gull_2.ogg) | Domena publiczna | Pojedyncze głosy |
| Mewy w oddali | earthcalling, [Wikimedia Commons](https://commons.wikimedia.org/wiki/File:Gulls_above_the_street_at_dawn.ogg) | Domena publiczna | Tło portu |
| Sygnał mgłowy | Tvabutzku1234, [Wikimedia Commons](https://commons.wikimedia.org/wiki/File:Fog_signal_Bremerhaven.ogg) | CC0 | Syrena statków |
| Samochody (6) | Quaternius, Poly Pizza: [SUV](https://poly.pizza/m/xsMtZhBkxL), [Car](https://poly.pizza/m/unqqkULtRU), [Car](https://poly.pizza/m/Cz6yDaUcM9), [Pickup Truck](https://poly.pizza/m/qn4grQgHm8), [Truck](https://poly.pizza/m/cXw6oiFtZ8), [Sports Car](https://poly.pizza/m/OyqKvX9xNh) | CC0 | Przemalowane i przeskalowane |
| Ludzie (6) | Quaternius, Poly Pizza: [Casual Character](https://poly.pizza/m/kZ3DmIoGip), [Animated Woman](https://poly.pizza/m/qJ2gsTUBHL), [Hoodie Character](https://poly.pizza/m/gKLBoRsyKe), [Animated Woman](https://poly.pizza/m/9kF7eTDbhO), [Beach Character](https://poly.pizza/m/DojKLcO34E), [Animated Woman](https://poly.pizza/m/nIItLV9nxS) | CC0 | Uproszczone siatki, chód zapisany w siatce |
| Tekstury miasta (8) | [Poly Haven](https://polyhaven.com/license): brick_wall_006, clay_roof_tiles_02, plastered_wall_03, rock_wall_08, asphalt_02, concrete_pavers_02, sparse_grass, concrete_floor_02 | CC0 | Wyłącznie jasność faktury w `T_CityA` i `T_CityB` |

Szum wiatru, przybój, silniki i odgłosy portu poza mewami oblicza `Tools/make_audio.py`.

Odniesienia do promu, latarni i Stawy Młyny: [Promy typu Bielik](https://pl.wikipedia.org/wiki/Promy_typu_Bielik), [Przeprawa promowa Warszów](https://polska-org.pl/7190631,Swinoujscie,Przeprawa_promowa_Swinoujscie_Warszow.html), [Świnoujście Lighthouse](https://en.wikipedia.org/wiki/%C5%9Awinouj%C5%9Bcie_Lighthouse), [Lighthouses of Northwestern Poland](https://www.ibiblio.org/lighthouse/plnw.htm), [Stawa Młyny](https://en.wikipedia.org/wiki/Stawa_M%C5%82yny). Zdjęcia nie wchodzą w skład gry.

## Okręt, dźwięk i oprogramowanie

- Bazowa, autorska siatka pochodzi z `Art/Gardno207P.blend`. Siatka wersji przeglądarkowej pochodzi z `Art/Gardno207P_Baltyk.blend`, a siatka dla UE z `Art/Gardno207P_HD.blend`, którą tworzą `Tools/build_ship_hd.py` i `Tools/ship_207p.py`. Tekstury (`Tools/make_textures.py`) i drzewa (`Tools/make_trees.py`) są obliczane w skryptach projektu i nie zawierają cudzych plików. Chmury korzystają z materiału wolumetrycznego dostarczanego z Unreal Engine. Materiały proceduralne utworzono w `Tools/baltic_materials.py`. Przy ocenie kształtu wykorzystano jako referencje [zdjęcie burtowe](https://commons.wikimedia.org/wiki/File:GARDNO_5197.jpg) i [zbliżenie nadbudówki](https://commons.wikimedia.org/wiki/File:ORP_Gardno_nadbudowka.jpg) oraz inne zdjęcia okrętów projektu 207 z Wikimedia Commons. Najważniejsze z nich wymienia `Docs/Model.md`. Fotografie nie wchodzą w skład gry. Historyczne odniesienia do sylwetki są w `Docs/Model.md`. Rozwiązania NG stanowią fikcyjną modernizację. Wizualizacje miast, sezonów i ruchu powstają proceduralnie.
- Wypowiedzi VTS powstały na potrzeby gry. Są tekstowe. Gra nie korzysta z nagrań korespondencji radiowej ani transmisji.
- Unreal Engine podlega [warunkom Epic Games](https://www.unrealengine.com/eula/unreal). Przed dystrybucją sprawdzić wymagane oznaczenia, informacje o komponentach zewnętrznych oraz warunki [NSIS](https://nsis.sourceforge.io/License). Licencja bazy geograficznej nie określa licencji pozostałego kodu, modelu ani marki. W repozytorium brak odrębnej licencji ogólnej.
- Zatwierdzony adres HAURATRONS i kontakt autora mają pochodzić z `Config/DefaultGame.ini`. Pola pozostają puste do czasu zatwierdzenia.

Podziękowania dla współtwórców OpenStreetMap, osób dokumentujących cywilne dziedzictwo wysp i testerów rejsów.
