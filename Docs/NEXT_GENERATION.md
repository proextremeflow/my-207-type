# Fikcyjna modernizacja okrętu

Wszystkie propozycje dotyczą wyłącznie świata gry. Nazwy plików `Gardno207P.blend`, `Gardno.ship` i `Tralowiec207` są dziedzictwem prototypu. W wersji NG widoczna identyfikacja jednostki to fikcyjne **DZIERZGOŃ / 647**; przed publicznym wydaniem nadal wymagany jest audyt prawny i zatwierdzenie właściciela. Konstrukcja korzysta z rozpoznawalnych proporcji małego okrętu, ale nie deklaruje konfiguracji ani oznaczeń żadnej istniejącej jednostki.

## Mostek i napęd

| Warstwa | Wariant w kodzie | Następna iteracja artystyczna |
| --- | --- | --- |
| Sterówka | Widok z mostka, mapa, kurs, prędkość, praca wałów i wskazówki do celu | Niska konsola pod oknami, centralny ekran kursu, boczne pulpity, czytelność na siedząco i stojąco |
| Napęd | Dwa niezależne polecenia ciągu, narastanie obrotów, jeden integrator ruchu | Fikcyjny napęd hybrydowy. Spokojny tryb portowy ogranicza tempo zmiany zadania, bez dodatkowego modelu ruchu |
| Zarządzanie | Wspólne dane rejsu, widoczności i czasu, fikcyjny VTS, profile | Panel energii z czytelnym bilansem i stanem oświetlenia, ręczne przyciemnienie ekranów |
| Pokład | Dotychczasowe bryły, kamera pokładowa, oświetlenie w nocy | Własne moduły obserwacyjne, chowane schowki, matowe panele kompozytowe, gumowe przejścia i światło pod poręczami |
| Ergonomia | Przełączanie kamer i lornetka, tryb zdjęć | Ciepłe światło wewnętrzne, osłony przed odblaskiem, symbole i tekst obok kolorów, światła robocze zewnętrzne |

W tej iteracji zachowano dostrojone współczynniki z [modelu ruchu](Fizyka.md). Zmiana ciągu ma wynikać z prób wybiegu, hamowania, zwrotu i cumowania. Przy porównaniu obowiązuje to samo ziarno, fala i zestaw poleceń, a na wyjściu `trials.csv`. Ocenie podlegają drogi i czasy w grze.

## Wnętrza modułowe w 2027 roku

Propozycja techniczna dla UE. Każdy moduł ma stały identyfikator, transformację lokalną względem kadłuba, gniazda przejść z kierunkiem i progiem, obrys kolizji, strefę dźwięku i światła, siatkę zewnętrzną oraz opcjonalne wnętrze ładowane na żądanie. Połączenia powstają według identyfikatorów gniazd. To autorski układ do testowania ruchu.

| Moduł | Dostępne przejścia w koncepcji | Pierwsza funkcja |
| --- | --- | --- |
| Sterówka | Korytarz i pokład dziobowy | Przejęcie lub oddanie steru |
| Pokład dziobowy | Sterówka i zewnętrzne przejście na rufę | Obserwacja plaży |
| Pokład rufowy | Przejście na dziób i korytarz | Kilwater, widok nabrzeża |
| Korytarz | Sterówka, rufa, mesa, techniczne | Główna strefa przejściowa |
| Mesa i kajuty | Mesa łączy korytarz i pomieszczenia mieszkalne załogi | Mapa rejsu, odpoczynek |
| Techniczne i fikcyjna siłownia | Przejście z korytarza przez moduł techniczny | Odczyt obciążenia i lokalny dźwięk |

1. Postać korzysta z ruchomej podstawy kadłuba. Fala i przechył są nakładane tylko raz. Ster otrzymuje wejście wyłącznie podczas prowadzenia. Po odejściu od pulpitu ciąg pozostaje jawnie widoczny, z dostępnym zatrzymaniem maszyn.
2. W pamięci pozostają bieżąca strefa oraz sąsiedzi. Drzwi otwierają się po wczytaniu podłogi i kolizji. Pokład z zewnątrz działa także bez wnętrza. Brak modułu zamyka jego przejście.
3. Zapis przechowuje identyfikator modułu i lokalną pozycję. Przy niezgodnej wersji powrót do bezpiecznego punktu na mostku. Migrację testować na starym zapisie.
4. Dopiero po zacumowaniu przy przygotowanej cywilnej przystani można wczytać małą scenę lądową i połączyć pomost z pokładem. Wyjście poza scenę prowadzi z powrotem na okręt.

**Stan** — istnieje kamera pokładowa. Postać, wnętrza, nowa siatka mostka i zejście na ląd są projektem przyszłej aktualizacji.
