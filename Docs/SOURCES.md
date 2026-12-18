# Źródła i prawa do materiałów

**TRAŁOWIEC: ŚWINOUJŚCIE — NOWA GENERACJA** · Szymon Kowalczyk · HAURATRONS

Niezależna gra morska inspirowana Świnoujściem i jego tradycjami. Przedstawione jednostki, wyposażenie, wnętrza i scenariusze są autorskimi interpretacjami. Gra nie jest oficjalnym produktem Marynarki Wojennej RP ani Miasta Świnoujście

## Mapa i baza pochodna

[OpenFreeMap](https://openfreemap.org/) © [OpenMapTiles](https://openmaptiles.org/) Data from [OpenStreetMap](https://www.openstreetmap.org/copyright). © OpenStreetMap contributors. [Open Database License 1.0](https://opendatacommons.org/licenses/odbl/1-0/).

Bazę pochodną obejmującą geometrię wód i terenu udostępniamy na ODbL 1.0. Pliki `Content/Data/Swina.nav` i `Content/Data/Swina.map3`, skrypty `Tools/region.py`, `Tools/build_region.py` i `Tools/postcard.py` oraz `Docs/Swina.md` są w [repozytorium projektu](https://github.com/proextremeflow/my-207-type/tree/codex/next-generation). Skrypt pakowania umieszcza ich kopie w katalogu `ODbL` obok gry. Zachować atrybucję w menu i przy publikacji materiałów. Źródłowe kafle OpenFreeMap w historycznym wypieku mają identyfikator `20261214_190122_pt`. Nie określa on roku przedstawionego miasta. Pliki nie zawierają kafli, zdjęć ani zrzutów Google Maps.

## Odniesienia cywilne

| Źródło | Rola w projekcie |
| --- | --- |
| [Visit Świnoujście](https://visit.swinoujscie.pl/) i [wersja angielska](https://visit.swinoujscie.pl/en/) | Rozpoznawalne motywy wybrzeża, plaży, wiatraka i latarni |
| [Promenada z lotu ptaka](https://visit.swinoujscie.pl/aktualnosci/swinoujska-promenada-z-lotu-ptaka/) | Rytm zabudowy uzdrowiskowej, pas zieleni i promenady |
| [Turystyczne fortyfikacje](https://visit.swinoujscie.pl/aktualnosci/pogoda-w-kratke-cale-szczescie-ze-jestescie-w-swinoujsciu/) | Ceglane motywy i zieleń wokół uproszczonych brył |
| [Port jachtowy, Miasto Świnoujście](https://www.swinoujscie.pl/artykul/port-jachtowy) | Basen Północny i marina jako temat widoku z wody |
| [Informacja miasta o promach](https://www.swinoujscie.pl/artykul/od-1-pazdziernika-zmiany-w-kursowaniu-promow) | Kontekst przyszłej przeprawy Bielik. Gra stosuje własne czasy i reguły |

Stawa Galeriowa i pozostałe punkty widokowe są artystycznymi motywami z założeń projektu. W tej iteracji nie kopiowano fotografii, nagrań, tekstów portali ani materiałów promocyjnych do zasobów. Zdjęcia poglądowe służą wyłącznie do porównania stylu. Włączenie cudzego pliku wymaga sprawdzenia jego indywidualnej licencji.

## Okręt, dźwięk i oprogramowanie

- Bazowa, autorska siatka pochodzi z `Art/Gardno207P.blend`. Siatka wersji przeglądarkowej pochodzi z `Art/Gardno207P_Baltyk.blend`, a siatka dla UE z `Art/Gardno207P_HD.blend`, którą tworzą `Tools/build_ship_hd.py` i `Tools/ship_207p.py`. Tekstury (`Tools/make_textures.py`) i drzewa (`Tools/make_trees.py`) są obliczane w skryptach projektu i nie zawierają cudzych plików. Chmury korzystają z materiału wolumetrycznego dostarczanego z Unreal Engine. Materiały proceduralne utworzono w `Tools/baltic_materials.py`. Przy ocenie kształtu wykorzystano jako referencje [zdjęcie burtowe](https://commons.wikimedia.org/wiki/File:GARDNO_5197.jpg) i [zbliżenie nadbudówki](https://commons.wikimedia.org/wiki/File:ORP_Gardno_nadbudowka.jpg) oraz inne zdjęcia okrętów projektu 207 z Wikimedia Commons. Najważniejsze z nich wymienia `Docs/Model.md`. Fotografie nie wchodzą w skład gry. Historyczne odniesienia do sylwetki są w `Docs/Model.md`. Rozwiązania NG stanowią fikcyjną modernizację. Wizualizacje miast, sezonów i ruchu powstają proceduralnie.
- Wypowiedzi VTS powstały na potrzeby gry. Są tekstowe. Dźwięki syntetyzowane lokalnie nie korzystają z cudzych nagrań ani transmisji.
- Unreal Engine podlega [warunkom Epic Games](https://www.unrealengine.com/eula/unreal). Przed dystrybucją sprawdzić wymagane oznaczenia, informacje o komponentach zewnętrznych oraz warunki [NSIS](https://nsis.sourceforge.io/License). Licencja bazy geograficznej nie określa licencji pozostałego kodu, modelu ani marki. W repozytorium brak odrębnej licencji ogólnej.
- Zatwierdzony adres HAURATRONS i kontakt autora mają pochodzić z `Config/DefaultGame.ini`. Pola pozostają puste do czasu zatwierdzenia.

Podziękowania dla współtwórców OpenStreetMap, osób dokumentujących cywilne dziedzictwo wysp i testerów rejsów.
