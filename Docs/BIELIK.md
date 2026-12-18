# Bielik

**Stan z 18 grudnia 2026 r.** W wersji UE pływają dwa promy na przeprawie między wyspami Uznam i Wolin w rejonie Warszowa. Misja „Dwie wyspy” i zapis stanu przeprawy opisane niżej pozostają planem. Wersja przeglądarkowa pokazuje promy w uproszczeniu.

## Co jest w grze

- Własny model promu w `Tools/build_harbour.py`, wykonany na podstawie publicznych zdjęć. Zdjęcia posłużyły tylko do porównania sylwetki.
- Oba promy kursują na zmianę. Dobijają dziobem do pochylni, opuszczają klapę, a po postoju odpływają. Rozkład i czasy są umowne, dostrojone do tempa gry.
- Podczas postoju samochody zjeżdżają na ląd, a następne wjeżdżają na pokład. Piesi schodzą i wchodzą osobno. Samochody i ludzie płyną z promem.
- Położenie promu, samochodów i pieszych wynika z czasu świata, dlatego wczytanie gry w połowie przeprawy nie powiela promu. Ruch promu liczy `WorldSim.h`, a obraz załadunku `City.cpp`.

## Plan rozwoju: widok z pokładu gracza

- Kierunek przeprawy między wyspami Uznam i Wolin w rejonie Warszowa. Punkty postoju, częstotliwość rejsów i czasy są dostrojone do tempa gry. Bez rozkładu czasu rzeczywistego.
- Własny model w Blenderze z publicznych zdjęć o udokumentowanych warunkach użycia. Osobne kolekcje kadłuba, nadbudowy, pokładu, ruchomych elementów i lamp. Zdjęcia służą do porównania sylwetki. Każdy materiał włączany do gry wymaga wpisu w [rejestrze](SOURCES.md).
- Trzy poziomy detalu do weryfikacji z lornetką. Z bliska bryły, lampy i kilka grup pasażerów. Dalej uproszczona bryła. Na horyzoncie jedna sylwetka ze światłami. Pasażerowie jako instancje z kilkoma fazami ruchu.
- Prędkość względem wody steruje rozmiarem kilwateru, obciążenie wpływa na barwę odgłosu silnika. W nocy i we mgle rośnie znaczenie świateł. Sygnały mają osobny limit częstotliwości.

## Plan rozwoju: zachowanie

Istniejąca jednostka miejska dostanie wariant wizualny i stan przeprawy. Od postoju przechodzi do przygotowania, odejścia, przejścia, wytracenia prędkości i postoju po drugiej stronie. Każda zmiana stanu jest zapisywana. Zajęta strefa w grze może opóźnić odejście. Wspólny model ruchu wykrywa zbliżenia do innych jednostek. Wznowienie w połowie przeprawy nie może powielić promu.

## Plan rozwoju: misja „Dwie wyspy”

Gracz ma dotrzeć do cywilnej przystani po drugiej stronie umownego pasa przeprawy i pozwolić promowi ukończyć rejs. Może poczekać, zwolnić albo wybrać inne bezpieczne podejście w granicach gry. Oceniane są odstęp, płynność manewru i brak kontaktu. Brak premii za ryzykowne wyprzedzanie. W razie kontaktu gra wraca do zapisu sprzed spotkania.

Odbiór obejmuje oba kierunki promu, noc, mgłę, rezygnację z przeprawy przy pogorszeniu pogody, konflikt z inną jednostką i ponowne wczytanie. Na niskim ustawieniu liczba pasażerów może spaść do zera bez zmiany czasu dotarcia i oceny gracza.
