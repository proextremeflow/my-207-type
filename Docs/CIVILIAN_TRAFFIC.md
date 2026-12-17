# Ruch cywilny i fikcyjny VTS

## Co pływa po akwenie

Dotychczasowe sześć jednostek obejmuje prom pasażerski, umowny prom miejski, dwa jachty, kuter i statek wycieczkowy. Mają własne uproszczone trasy w świecie gry. `civilSails` wyznacza aktywność. Widoczność, pora i odległość od gracza wpływają na ruch i sygnały. Zimą ruch rekreacyjny zostaje w porcie. Duże jednostki mogą płynąć dłużej przy gorszej pogodzie. Zachowanie jest umowne i nie stanowi instrukcji nawigacyjnej.

Prom miejski z poprzedniej wersji pozostaje w grze. Osobny projekt [Bielik](BIELIK.md) obejmuje późniejszą warstwę modelu, pasażerów i misji. Unikamy podwójnego ruchu na tej samej trasie.

## Powrót do Świnoujścia

Start z zatoki o 23.00, przy umiarkowanym stanie morza w skali gry. Oświetlone znaki, miasto i sylwetki statków tworzą widok z pokładu. HUD podaje numer, odległość i kierunek do kolejnego punktu. Należy kolejno znaleźć się bliżej niż 150 m od czterech umownych punktów, gdy słońce jest poniżej −6°. Zmiana zegara na dzień wstrzymuje zaliczanie. Wcześniej osiągnięte punkty pozostają zaliczone. Pięć przywróceń kończy próbę. Ostatni punkt kończy rejs.

Regułę definiują `homeGate`, `homeDistance`, `homeCourse` i `playTick` w `GameSim.h`. Kursy, progi, trasa i znaki służą wyłącznie rozgrywce. Nie mają zastosowania w żegludze.

## Komunikaty

W obu nowych trybach `L` przełącza polskie i angielskie podpisy VTS SIM. Wspólna funkcja `portCue` wybiera wypowiedź według czasu, warunków, ruchu, postępu i ukończenia. Przy powitaniu słychać tło środowiska, a tekst przedstawia głos fikcyjnej obsługi portu.

| Sytuacja | Przykład PL | Przykład EN |
| --- | --- | --- |
| Powitanie | Witamy na wyspach | Welcome to the islands |
| Pogoda | Pogoda i bieżące wartości widzialności i wiatru | Weather, visibility and wind |
| Zbliżenie | Widać światła portu | Harbour lights in sight |
| Spotkanie | Ruch cywilny w pobliżu | Civil traffic nearby |
| Meta | Witamy w domu. Rejs zakończony. | Welcome home. Voyage complete. |

Komunikaty są autorskimi napisami. Nie ma podłączenia do radia, danych AIS ani nagrań bieżącej korespondencji. Dubbing pozostaje poza tym wydaniem. Uzupełnienie o nagrania wymaga własnych głosów, praw do obu wersji i osobnej regulacji głośności.
