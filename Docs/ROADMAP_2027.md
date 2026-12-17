# Plan wydania i aktualizacji 2027

Terminy są kolejnością prac. Wydanie zależy od wyników prób na PC. Stan z 17 grudnia 2026 r. opisuje [raport techniczny](CODEX_HANDOFF.md).

## Przed świętami 2026

| Kolejność | Zakres | Warunek przejścia dalej |
| --- | --- | --- |
| 1 | Natywny cel edytora i Win64 Shipping | Play i samodzielny MY207.exe uruchamiają menu, wczytują trzy pliki danych i tworzą okręt |
| 2 | Brak regresji dotychczasowych misji i sterowania | Pokaz 88/100, 7 startów, 6 scenariuszy klasycznych i 10 pozycji kampanii, rzeczywisty pad, wznowienie po restarcie |
| 3 | Menu, trzy profile, zapis ręczny i automatyczny | Rozłączne wyniki i pliki, poprawna kopia przy uszkodzonym zapisie. Weryfikacja ekranu O grze |
| 4 | Miasto, pory roku, ptaki i dźwięk | Czytelne sylwetki z wody, skala jakości, sezonowe życie plaży, przestrzenny odsłuch, brak regresji fizyki |
| 5 | Pocztówka i Powrót do Świnoujścia | PNG bez HUD, bezpieczne wznowienie, cała nocna trasa z komunikatem końcowym |
| 6 | Instalacja i wydajność | Sześć pomiarów, próba na czystym Windowsie, instalacja, ponowne uruchomienie, aktualizacja, odinstalowanie z zachowaniem zapisów |

Pierwszy obszar do redukcji przy słabej wydajności to liczba dekoracji, zasięg szczegółów i rozdzielczość efektów. Zachować sterowność, brak presji w pocztówce i całą trasę. Brak wyniku Shipping oznacza pozostawienie wersji do testów.

## Po świętach

| Etap | Zakres | Kryterium odbioru |
| --- | --- | --- |
| I kwartał | [Bielik](BIELIK.md), jego oświetlenie, kilwater, silniki, pasażerowie i „Dwie wyspy” | Obie strony przeprawy, wczytanie podczas ruchu, bez powielania istniejącego promu |
| I–II kwartał | [Autorski mostek i pokłady](NEXT_GENERATION.md), sterowanie piesze, połączenie z korytarzem | Bez ślizgania na fali i przejmowania napędu przez ruch postaci |
| II kwartał | Kajuty, mesa, techniczne i fikcyjna siłownia | Ładowanie sąsiednich stref i bezpieczny odczyt starego zapisu |
| II–III kwartał | Pieszy fragment przy cywilnej marinie, tło miasta, dodatkowe jednostki i ścieżka audio | Powrót na okręt po przejściu krótkiej trasy. Osobny budżet detalu dla lądu |
| III kwartał | Profilowanie HLOD, streamingu, impostorów i cząstek Niagara | Porównanie p99 i pamięci na tych samych kadrach przy zachowaniu sylwety |
| Kolejne prototypy | VR i multiplayer na oddzielnych gałęziach | VR z komfortową kamerą i pomiarem czasu klatki. W sieci jeden autorytatywny stan okrętu, dołączenie w trakcie rejsu, synchronizacja pogody i wznowienie |

Otwarty świat lądowy i odtwarzanie rzeczywistych instalacji pozostają poza zakresem. Szczegółowe modele i dodatkowe mechaniki nie blokują pierwszej paczki Win64.

## Integrated bridge (from the branch feature/next-generation-integrated-bridge)

| Next step | Why |
| --- | --- |
| Compile and Play in UE 5.6, then replace the UE HUD strip with render-target screens on the console | The browser already projects screens onto the 3D console; UE uses a strip in this first version |
| PBR materials and a round wheel and lever meshes from Blender | The current room is made of boxes with flat colours |
| Mouse interaction with the 3D controls in UE (line trace to components) | The browser has it; UE uses keys only |
| UE horn, searchlight and navigation-light modes in the scene | The state exists; only the browser shows them |
| First-person walk from the bridge into the corridor (modules and sockets from NEXT_GENERATION.md) | Interaction hot spots are already named for this |
| VR hand ray on the same hot spots | No new device logic is needed |
