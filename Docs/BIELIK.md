# Bielik — wymagania aktualizacji 2027

**Zakres przyszły.** W wersji świątecznej pozostaje generyczny prom miejski. Niniejszy dokument opisuje plan fikcyjnego promu inspirowanego świnoujskimi Bielikami. Nie dodano modelu, siatki pasażerów ani misji.

## Widok z pokładu gracza

- Kierunek przeprawy między wyspami Uznam i Wolin w rejonie Warszowa. Punkty postoju, częstotliwość rejsów i czasy są dostrojone do tempa gry. Bez rozkładu czasu rzeczywistego.
- Własny model w Blenderze z publicznych zdjęć o udokumentowanych warunkach użycia. Osobne kolekcje kadłuba, nadbudowy, pokładu, ruchomych elementów i lamp. Zdjęcia służą do porównania sylwetki. Każdy materiał włączany do gry wymaga wpisu w [rejestrze](SOURCES.md).
- Trzy poziomy detalu do weryfikacji z lornetką. Z bliska bryły, lampy i kilka grup pasażerów. Dalej uproszczona bryła. Na horyzoncie jedna sylwetka ze światłami. Pasażerowie jako instancje z kilkoma fazami ruchu.
- Prędkość względem wody steruje rozmiarem kilwateru, obciążenie wpływa na barwę odgłosu silnika. W nocy i we mgle rośnie znaczenie świateł. Sygnały mają osobny limit częstotliwości.

## Zachowanie

Istniejąca jednostka miejska dostanie wariant wizualny i stan przeprawy. Od postoju przechodzi do przygotowania, odejścia, przejścia, wytracenia prędkości i postoju po drugiej stronie. Każda zmiana stanu jest zapisywana. Zajęta strefa w grze może opóźnić odejście. Wspólny model ruchu wykrywa zbliżenia do innych jednostek. Wznowienie w połowie przeprawy nie może powielić promu.

## Misja „Dwie wyspy”

Gracz ma dotrzeć do cywilnej przystani po drugiej stronie umownego pasa przeprawy i pozwolić promowi ukończyć rejs. Może poczekać, zwolnić albo wybrać inne bezpieczne podejście w granicach gry. Oceniane są odstęp, płynność manewru i brak kontaktu. Brak premii za ryzykowne wyprzedzanie. W razie kontaktu gra wraca do zapisu sprzed spotkania.

Odbiór obejmuje oba kierunki promu, noc, mgłę, rezygnację z przeprawy przy pogorszeniu pogody, konflikt z inną jednostką i ponowne wczytanie. Na niskim ustawieniu liczba pasażerów może spaść do zera bez zmiany czasu dotarcia i oceny gracza.
