# Świnoujście widziane z wody

Alternatywna wersja miasta, bez przypisania do konkretnego roku. Najważniejsza jest kolejność rozpoznawania kształtów podczas rejsu. [Rejestr źródeł](SOURCES.md) opisuje materiały odniesienia. Żadna odległość, sygnał ani pozycja w grze nie służy prowadzeniu prawdziwej jednostki.

| Kadr | Co przedstawia model | Do sprawdzenia na PC |
| --- | --- | --- |
| Zatoka i wejście | Zachowane falochrony, Stawa Młyny i latarnia. Stawa Galeriowa jako uproszczona, smukła wieża z galeriami | Rozdzielenie wież w lornetce, kontrast wiatraka na tle wody |
| Widok równoległy do plaży | Piasek, pas wydm, korony drzew i rytm zadaszeń promenady. Sezonowe grupy spacerowiczów i sprzętu | Widoczność ludzi z bliska i zanik bez migotania |
| Dzielnica uzdrowiskowa | Sylwety hoteli i apartamentowców o różnych wysokościach, balkony i niskie bryły miasta | Linia dachów rozpoznawalna z pokładu bez tekstu |
| Basen Północny i marina | Symboliczne kadłuby i maszty za pierwszym planem nabrzeża | Brak przenikania przez wodę przy zmianie kamery |
| Fortyfikacje turystyczne | Autorska ceglana baszta, mur i ziemny wał inspirowane fortami | Odczyt z przejścia, bez szczegółowych planów |
| Wschodni brzeg | Park, drzewa i neutralna niska pierzeja | Brak modeli terminalu LNG, infrastruktury paliwowej i szczegółów militarnych |
| Powrót po zmroku | Ciepłe punkty świateł miasta, cywilne jednostki, latarnia i światła od strony ujścia | Odblaski widoczne na niskiej jakości, bez przepalenia |

## Geometria

Istniejąca mapa kolizji `Swina.nav` pozostała niezmieniona, wraz z uogólnionym obrysem wody i nabrzeży. Zmiana dotyczy oprawy `Swina.map3`. Warstwa budynków jest filtrowana, usunięto szare powierzchnie przemysłowe, cylindry i żurawie. `Tools/postcard.py` dodaje autorskie bryły ze stałym ziarnem. Dane nadal są objęte zasadami [udostępnienia ODbL](Swina.md).

To pierwsza warstwa scenografii. Elementy mariny, promenady i fortów są umownymi sylwetkami. Nie budujemy wnętrz hoteli ani ulic ukrytych z perspektywy wody. Następny etap wymaga oceny kadrów w UE przy słońcu z przodu, we mgle i po zmroku.
