# Świna w grze

Obszar gry ma 24,3 × 35,7 km w przybliżonym lokalnym odwzorowaniu. Obejmuje część Zatoki Pomorskiej, Świnoujście, pas plaży po Międzyzdroje, ujście Świny, Kanał Mieliński, Karsibór i Kanał Piastowski aż po północny skraj Zalewu Szczecińskiego. Granica jest tuż za wylotem kanału. Szczecin leży poza grą. Basen do cumowania jest osobną, fikcyjną sceną.

Zasięg i ogólne relacje przestrzenne porównano z [Google Maps](https://www.google.com/maps/@53.9068,14.2792,12z). Pliki projektu nie zawierają kafli, zdjęć, wektorów ani zrzutów Google. Geometrię oblicza skrypt z danych poniżej.

## Źródło i udostępnienie danych

[OpenFreeMap](https://openfreemap.org/) © [OpenMapTiles](https://openmaptiles.org/) Data from [OpenStreetMap](https://www.openstreetmap.org/copyright).

© OpenStreetMap contributors. Dane geograficzne dostępne na [Open Database License 1.0](https://opendatacommons.org/licenses/odbl/1-0/). Pochodna baza geometrii gry jest udostępniona na tych samych warunkach w postaci [Swina.nav](../Content/Data/Swina.nav) i [Swina.map3](../Content/Data/Swina.map3) wraz ze [skryptem konwersji](../Tools/build_region.py) i [odczytem warstw](../Tools/region.py). Przy dystrybucji zachować informację o źródle i licencji oraz dostęp do danych pochodnych.

Użyto wydania kafli OpenFreeMap `20261214_190122_pt`. Data paczki nie określa daty pomiaru każdego obiektu. Linie wody, lasów, piasku i terenów przemysłowych pochodzą z poziomu 12. Budynki i pomosty z poziomu 14 ograniczono do dwóch skupisk miejskich. Przekształcenie do metrów ma początek w 53,93° N i 14,28° E oraz stałe współczynniki 111 300 i 65 500 m na stopień. Gra ma konwencję X na północ, Y na wschód.

## Zakres uproszczeń

- Około 1400 brył zastępuje zabudowę. Prostokąty wpisują się w orientację obrysów. Wysokości pochodzą z warstwy renderowania i szacunków. Bryły portowe, żurawie, korony drzew, klif i detale elewacji są umowne. Charakterystyczne sylwetki to Stawa Młyny, latarnia morska oraz molo w Międzyzdrojach. Punkty odniesienia zawierają [Muzeum Rybołówstwa Morskiego](https://mrm.swinoujscie.pl/) i [miejski portal turystyczny](https://visit.swinoujscie.pl/).
- Wybrzeże uproszczono z tolerancją 3,2 m po uogólnieniu w kaflach. Odrzucono m.in. małe oczka wodne. Kadłub ma 14 punktów kontrolnych sprawdzanych co 0,05 s czasu gry względem tego samego obrysu co teren. Ozdobne pomosty i wystające detale nie są przeszkodami. Miniaturowe cieśniny mogą być zniekształcone.
- Linia na mapie to pomoc do gry, zweryfikowana wyłącznie na wirtualnej geometrii. Echosonda pokazuje wartość obliczoną z odległości od brzegu. Radar rysuje brzegi i cele gry bez modelowania propagacji. Komunikaty UKF są lokalne. Projekt nie zawiera batymetrii, aktualnych komunikatów portowych, rzeczywistych kanałów łączności ani certyfikowanej mapy nawigacyjnej. Nie nadaje się do prowadzenia jednostki.
- Wariant 207P ma w grze podwójne działko 23 mm inspirowane opisem [ORP Gardno](https://en.wikipedia.org/wiki/ORP_Gardno) i [zestawieniem sylwetek, s. 8](https://img.trojmiasto.pl/download/1/Sylwetki_okretow.pdf#page=8). Gra liczy wyłącznie trafienia w trzy fikcyjne tarcze. Zasięg, czas, ruch podstawy i efekty są arbitralne. Układ sterówki i konsol jest autorską interpretacją.

## Odtworzenie danych

Do budowy gry i uruchomienia testów wystarczą gotowe pliki w `Content/Data`. Odświeżenie geometrii wymaga dodatkowo Pythona 3.11+, programu curl i dostępu do sieci.

```sh
python3 -m pip install "shapely>=2.1,<3" "mapbox-vector-tile>=2.2,<3" "mapbox-earcut>=2,<3" numpy
python3 Tools/build_region.py
python3 Tests/check.py
```

Pierwszy przebieg pobiera aktualny indeks i 59 kafli do `BuildLocal/geo`. Kolejne używają pamięci podręcznej. Zmiana wydania może wymagać ponownego sprawdzenia punktów startowych i linii pomocniczej. Test odstępu w generatorze zatrzyma wypiek, jeśli linia podejdzie zbyt blisko wirtualnego brzegu.

Formaty są little-endian. `NAV2` zawiera dwie liczby uint32 (liczba odcinków i liczba punktów linii), prostokąt W,S,E,N oraz odcinki X,Y,X2,Y2 i punkty X,Y w int16 w metrach. `SWA2` zawiera liczbę grup uint32. W każdej grupie są cztery bajty R,G,B,poziom, dwie liczby uint32 (liczba wierzchołków i indeksów), trójki int16 (północ i zachód w metrach, wysokość w decymetrach) i indeksy uint16 w trójkach. Poziom 1 oznacza detale bliskie. Jedna grupa obejmuje wiele obiektów.
