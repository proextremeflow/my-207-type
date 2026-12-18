# Model ruchu i jego sprawdzanie

Celem wersji 0.1 jest odczuwalna bezwładność przy podejściu do nabrzeża. Model służy wyłącznie rozgrywce. Rzeczywiste charakterystyki manewrowe jednostki pozostają niezweryfikowane.

## Źródła historyczne i umowne wartości prototypu

Bazą liczbową jest zestawienie dla [ORP Gardno, sekcja Technical specifications](https://en.wikipedia.org/wiki/ORP_Gardno#Technical_specifications). [Zestawienie dla całej rodziny](https://pl.wikipedia.org/wiki/Tra%C5%82owce_projektu_207) i [publikacja AON, s. 63](https://www.aon.edu.pl/wp-content/uploads/biuletyn/Biuletyn_1_23.pdf#page=63) podają też inne wartości. Wymiarów i wyporności z różnych pozycji nie uśredniono.

| Wielkość | Wariant przyjęty dla gry | Jak jest używana |
| --- | --- | --- |
| Długość całkowita | 38,47 m | Kadłub od −19,235 do +19,235 m. Wyposażenie może wystawać poza kadłub |
| Szerokość | 7,34 m | Maksymalna szerokość kadłuba i położenie odbijaczy |
| Zanurzenie średnie | 1,64 m | Geometria modelu i opór poprzeczny |
| Wyporność standardowa / normalna / pełna | 191 / 199 / 206 t | Jeden wybrany stan normalny daje 199 000 kg |
| Napęd | Dwie śruby o stałym skoku w stałych dyszach, dwa silniki po 1000 KM | Osobne nastawy i zwłoka wałów. Moc jest informacją o jednostce, nie przelicznikiem ciągu |
| Stery | Dwa, po 1,25 m² | Wspólne wychylenie, osobny napływ na każdą płetwę |

Wariant NG traktuje powyższe liczby jako założenia gry. Dalsze parametry napędu wynikają z grywalności i prób regresji. Sylwetka i wyposażenie nie mają przypisanej rzeczywistej konfiguracji ani roku.

Dla przyjętej gęstości wody 1005 kg/m³ z prawa Archimedesa wynika objętość 199000 / 1005 ≈ 198,010 m³. Generator Blendera dopasowuje jeden współczynnik kształtu obła do tej objętości. Oblicza objętość zamkniętej części podwodnej samego kadłuba, bez oddzielnie wymodelowanych elementów napędu. Wielu różnym kształtom odpowiada taka sama objętość.

Położenie środka masy wymaga rozkładu ciężarów lub wyników odpowiednich prób. Do trymu i stateczności potrzebne są też wiarygodne linie teoretyczne, wodnice, stan załadowania i dane hydrostatyczne. Samo ważenie trójkątów na powierzchni gotowej grafiki dałoby mylący wynik. Opór, masy dodane i efektywny ciąg przy małych prędkościach wymagają dodatkowych obserwacji.

## Co liczy gra

[HarborSim.h](../Source/Tralowiec207/HarborSim.h) działa w metrach, sekundach, kilogramach i radianach. Jeden krok trwa 1/120 s. UE dostaje położenie w centymetrach i kąt w stopniach. Oś X biegnie wzdłuż nabrzeża, dodatnia oś Y w stronę lądu. W układzie kadłuba dodatni X oznacza dziób, dodatni Y prawą burtę. Dodatni obrót prowadzi w prawo. Woda jest płaska, a zanurzenie stałe.

Trzy stopnie swobody to ruch wzdłużny, ruch poprzeczny i obrót wokół osi pionowej. Punktem odniesienia dla równań jest [model jednostki pływającej T. I. Fossena](https://www.fossen.biz/html/marineCraftModel.html). W grze przyjęto diagonalną macierz bezwładności i uproszczone człony sprzężeń. Dla prędkości względem wody `u, v` i prędkości obrotu `r` równania są następujące.

```text
mx · du/dt = X + my · v · r
my · dv/dt = Y − mx · u · r
Iz · dr/dt = N + (mx − my) · u · v
```

Składniki X, Y i N obejmują siły i momenty od napędu, sterów, oporów, wiatru, kontaktu i lin. Prąd jest jednorodny, dodawany przy obliczaniu ruchu względem dna. Prędkość punktu na burcie uwzględnia obrót, więc dziób może nadal zbliżać się do ściany, gdy śródokręcie prawie stoi.

| Założenie modelu gry | Wartość początkowa |
| --- | --- |
| Środek masy w płaszczyźnie | Środek długości, oś symetrii |
| Efektywne masy wzdłużna / poprzeczna | 106% / 164% masy jednostki |
| Efektywny moment bezwładności | 1,32 × masa × (9,85 m)² |
| Ramiona wałów / sterów | 1,62 m od osi symetrii / 16,9 m za środkiem |
| Ciąg odniesienia jednego wału przy postoju | 76 kN, wstecz 66% wartości |
| Opóźnienie wału, maksymalne wychylenie i tempo steru | 1,35 s, 32°, 6°/s |
| Odbijacz w punkcie kontaktu | 400 kN/m i 235 kN·s/m |
| Lina w napięciu | 44 kN/m i 41 kN·s/m, próg gry 55 kN |

Wszystkie liczby z ostatniej tabeli to hipotezy do strojenia. Również opory, współczynniki napływu, powierzchnia nawiewu i położenie punktów kontaktu są przybliżone. Przepływ poprzeczny jest próbkowany w 12 przekrojach. Odbijacze mają 18 punktów podparcia i tarcie. Kontakt obejmuje prostą ścianę na całej długości dozwolonego basenu. Liny działają tylko przy rozciąganiu. Długość efektywna liny jest liczona w rzucie poziomym.

[Komponent wyporności w UE](https://dev.epicgames.com/documentation/unreal-engine/water-buoyancy-component-in-unreal-engine) przybliża zanurzoną objętość kulami. W tej wersji jeden integrator prowadzi ruch kadłuba. Chaos i komponent wyporności są wyłączone dla siatki. Przy przejściu do 6 DOF konieczne będzie ustalenie, który układ liczy poszczególne siły i pozycję. Falowanie powierzchni, kołysanie, przegłębienie, interakcje hydrodynamiczne ze ścianą, płytkowodzie, kawitacja i efekt boczny śrub są poza obecnym modelem.

## Próby porównawcze

`python3 Tests/check.py` tworzy `BuildLocal/trials.csv`. [Generator](../Tools/trials.cpp) zapisuje próbki co 0,25 s oraz wynik końcowy pokazu. Wartości poniżej są wynikami **tej symulacji**. Próby zaczynają się z zatrzymanymi wałami. Przy zadanej prędkości początkowej okręt ma rozpęd.

| Próba | Warunki | Odczyt w wersji 0.1 |
| --- | --- | --- |
| coast | 2,5 w., obie nastawy zero | Po 30 s przebyte 29,66 m, nadal 1,47 w. |
| brake | 2,5 w., obie nastawy −60% | Zmiana znaku prędkości wzdłużnej między 8,75 i 9 s, około 6,45 m |
| split | Postój, lewa +40%, prawa −40% | Po 30 s obrót +15,59°, przesunięcie wzdłuż osi basenu 6,73 m |
| turn | 2,5 w., obie +20%, pełne żądanie steru w prawo | Po 30 s zmiana kursu +35,43° |
| wind | Z postoju, wiatr 4 m/s ku kei, prąd wzdłużny 0,065 m/s | Po 30 s dryf poprzeczny 1,01 m |
| demo | Pokaz z menu, spokojny basen | Sukces po ok. 47,33 s, ocena 89/100. Od 18 grudnia 2026 r. cuma działa dopiero 4,5 s po poleceniu, bo załoga rzuca rzutkę i zakłada ucho na poler (`LinesFast` w `HarborSim.h`). Wcześniej było to 43,38 s |

Najpierw warto dopasować swobodny wybieg i czas zatrzymania, następnie różnicę w działaniu maszyn, później odpowiedź steru i dryf. Dla każdej próby należy zachować warunki początkowe i jeden odrębny przebieg do niezależnego porównania. Dane referencyjne powinny być publiczne lub dopuszczone do wykorzystania. Bez pomiarów poprawny test regresji świadczy tylko o powtarzalności kodu.

## Dwie maszyny

Każda śruba ma własny rozkaz i własny wał. Klawisze Q i Z zmieniają lewą maszynę, E i C prawą, a W i S obie naraz. Na padzie służy do tego krzyżak z LB lub RB. Lewa naprzód i prawa wstecz obracają okręt w prawo prawie w miejscu, co pokazuje próba `split`. Dwa wskaźniki na ekranie pokazują rozkaz (kolorowy słupek) i rzeczywiste obroty wału (biała kreska), które dochodzą do rozkazu z opóźnieniem.

## Cumowanie

Polecenie „Cumy” podaje cztery liny: dziobową, rufową i dwa szpringi. Załoga rzuca rzutkę, cumownicy na kei wybierają ją razem z cumą i zakładają ucho na poler. Dopiero po 4,5 s liny zaczynają trzymać. Siły liczą się dla dwóch lin, dziobowej i rufowej. Szpringi są widoczne, ale nie działają na ruch okrętu.

## Fala na Zatoce Pomorskiej

Wysokość znacząca fali na otwartej wodzie wynosi `5·tanh(0,018·B²)` metra, czyli 2,9 m przy 6 i 4,7 m przy 10 stopniach Beauforta. Okres rośnie od 2,6 do 9,1 s. Punktem odniesienia są pomiary boi pod Lubiatowem, gdzie największa wysokość znacząca wyniosła 5,03 m, a pojedyncza fala 7,18 m. Za falochronami i w głębi Świny wysokość maleje zgodnie z `shelterAt`.

Przybój jest tylko obrazem i liczy go materiał wody. Fala, której wysokość zbliża się do głębokości, staje się stroma, łamie się i biegnie na plażę z pianą. Dno przy plaży opada o 1,7 m na 100 m. Przy falochronach woda się pieni i bije w górę. Bryzgi tworzy `Spray.cpp`. Symulacja ruchu okrętu ich nie uwzględnia.

## Rejs w wersji 0.2

Na Świnie zostaje ten sam integrator. Znikają limit 180 s i ściana basenu. Oś X wskazuje północ. Granice i kontakt z brzegiem są opisane w [opisie akwenu](Swina.md). Przyspieszenie czasu wykonuje więcej kroków bez zwiększania kroku fizyki.

Podczas próby swobodnego przejścia przez kanał małe błędy zmiennoprzecinkowe w ruchu poprzecznym rosły do samoczynnego skrętu. Model dostał siłę tłumiącą przepływ poprzeczny 15 m za środkiem kadłuba. Przyjęto w SI F = −10600 · max(0, |u| − 1,30) · (v − 15r) oraz moment −15F. Jest to hipoteza gry dla większych prędkości. Ten składnik odbiera energię proporcjonalnie do kwadratu lokalnego ruchu bocznego. W teście prostego odcinka od startu 3 okręt utrzymuje kurs przez ponad 13 minut i wychodzi na zalew. Wszystkie próbki sześciu dotychczasowych prób CSV po zmianie pozostały identyczne.
