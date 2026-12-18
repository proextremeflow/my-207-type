# Ruch cywilny i fikcyjny VTS

## Co pływa po akwenie

Dziesięć jednostek obejmuje prom morski, dwa promy Bielik, dwa jachty, kuter, statek wycieczkowy, kontenerowiec i masowiec płynące w stronę Szczecina oraz pilotówkę. Nazwy statków są fikcyjne, poza promem Bielik. Mają własne uproszczone trasy w świecie gry. `civilSails` wyznacza aktywność. Widoczność, pora i odległość od gracza wpływają na ruch i sygnały. Zimą ruch rekreacyjny zostaje w porcie. Duże jednostki mogą płynąć dłużej przy gorszej pogodzie. Zachowanie jest umowne i nie stanowi instrukcji nawigacyjnej.

Przeprawę Uznam–Warszów z wjazdem samochodów i wejściem pieszych opisuje [Bielik](BIELIK.md). W teście świata trwającym 40 minut oba promy dobiły po osiem razy, najmniejszy odstęp między nimi wyniósł 22,8 m, a duże statki mijały je w odległości co najmniej 78 m.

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
