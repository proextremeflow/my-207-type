# HAURATRONS SINGULARITY ENGINE — MVP

Silnik zdarzeń emergentnych dla gry TRAŁOWIEC: ŚWINOUJŚCIE — NOWA GENERACJA. Działa bez modelu językowego i bez sieci: Utility AI, grafy zależności liczone z obserwacji, deterministyczny generator z ziarnem. Ten sam kod C++ działa w Unreal (po podłączeniu) i, po przekształceniu przez `Tools/build_preview.py`, w przeglądarce.

## Pliki

| Plik | Rola | Zależności |
| --- | --- | --- |
| `Source/Tralowiec207/SingularityCore.h` | Rdzeń ogólny: Resonance, Ghost, magistrala zdarzeń, pamięć, adaptacja, ziarno, diagnostyka | tylko `<cmath>`; przestrzeń nazw `Hauratrons` |
| `Source/Tralowiec207/ShipMind.h` | Adapter okrętu: katalog 8 fikcyjnych usterek, przyczyny, objawy, pomieszczenia, naprawy | `BridgeSim.h`, `SingularityCore.h` |
| `Preview/interior.js` | Interfejs w przeglądarce: komunikaty Resonance, panele, F8 diagnostyka | wygenerowany model JS |
| `Tests/singularity.cpp` | 40 testów rdzenia na sygnałach syntetycznych | |
| `Tests/shipmind.cpp` | Długa gra: 4 ziarna × 3 typy gracza × 1 h, dwie gry po 3 h, powtarzalność | |

**Rozdzielność.** `SingularityCore.h` nie zna okrętu, Świnoujścia ani UE. Można go przenieść do osobnego repozytorium bez zmian; gra dostarcza kanały obserwacji, katalog zdarzeń i informacje o działaniach gracza.

## Warstwy

**World Engine.** Świat gry to istniejący model: `HarborSim.h` (fizyka, pogoda, mgła, pora dnia), `WorldSim.h` (ptaki, ruch cywilny), `BridgeSim.h` (urządzenia, temperatury, alarmy). Singularity niczego tu nie nadpisuje poza ograniczonymi kanałami objawów (niżej).

**Resonance** (raz na sekundę):
- obserwacja 8 kanałów: temperatura lewej i prawej maszyny, prędkość, wiatr, widzialność, zęza, GNSS, echa radaru;
- historia: okno 120 s na kanał;
- bazowa średnia o stałej czasowej 300 s i skala szumu z różnic sekunda do sekundy; z-score pokazuje i skok, i powolny dryf;
- prognoza: trend liniowy z 30 s, 60 s naprzód; ostrzeżenie, gdy kanał jest powyżej 85 % progu i prognoza go przekracza;
- zależności: korelacja par kanałów co 10 s (graf zależności 8 × 8);
- objawy: każdy rodzaj zdarzenia ma sygnaturę (kanał rośnie / spada); dopasowanie z-score do sygnatury daje podejrzenie 0–1 i komunikat „objaw” przy 0,6.

**Ghost** (co 30 s, po 180 s spokoju na starcie):
- intencja 7D: chaos, porządek, przetrwanie, odkrycie, izolacja, niepewność, stabilizacja (0–1);
- każdy rodzaj zdarzenia ma profil w tych wymiarach; użyteczność = średnia intencji ważona profilem × waga przyczyny + losowość z ziarna;
- opcja „nic nie rób” zawsze startuje; wygrywa, gdy Ghost skłania się ku stabilizacji;
- zasady uczciwości (twarde, w kodzie): zdarzenie startuje tylko przy spełnionej przyczynie (`need > 0`); najwyżej 2 aktywne; co najmniej 240 s między startami; czas odnowienia na rodzaj; nasilenie ≤ 1; brak funkcji kończącej grę, karzącej lub zmieniającej fizykę.

**Core**: magistrala 64 komunikatów (start, objaw, zbadanie, naprawa, ustąpienie, prognoza, bezczynność) z czasem; liczniki działań gracza; adaptacja intencji (gracz szybki → więcej niepewności i chaosu; gracz ignorujący → więcej porządku i stabilizacji, zero spiętrzania); ziarno Park–Miller; diagnostyka ostatniej decyzji (użyteczności wszystkich rodzajów, bezczynność, wybór).

## Katalog okrętu (fikcyjny)

| # | Zdarzenie | Przyczyna (warunek) | Objaw | Gdzie usunąć |
| --- | --- | --- | --- | --- |
| 0 | zapychający się filtr paliwa L | lewa maszyna > 20 % | temp. L rośnie do +14 °C | siłownia |
| 1 | słabnąca pompa chłodzenia P | prawa maszyna > 20 % | temp. P rośnie do +16 °C | siłownia |
| 2 | przerwy GNSS | zawsze możliwe | odbiornik znika i nagrzewa się 2–5 s | pomieszczenie techniczne (lub ustępuje po 5 min) |
| 3 | fałszywe echa radaru | rośnie ze stanem morza | punkty na radarze | pomieszczenie techniczne (lub ustępuje po 4 min) |
| 4 | woda w zęzie | morze ≥ 3 | poziom zęzy rośnie, maks. 0,8 | siłownia |
| 5 | lampa nawigacyjna | noc | gaśnie światło masztowe | pomieszczenie techniczne |
| 6 | szum w radiu | zawsze możliwe | komunikat | pomieszczenie techniczne (lub ustępuje po 6 min) |
| 7 | ławica mgły | morze < 4, bez mgły i śniegu | widzialność spada | nie da się naprawić; ustępuje po 10 min |

Wartości, urządzenia i usterki są mechaniką gry. Nie opisują rzeczywistego wyposażenia ani procedur.

## Gracz: ignoruj, zbadaj, przeciwdziałaj

1. Resonance zgłasza objaw z podejrzaną przyczyną (górny środek ekranu, F8 pełna diagnostyka).
2. Spacer (7) do siłowni lub pomieszczenia technicznego, E przy panelu: diagnoza (zbadanie).
3. Ponowne E: naprawa trwa 6 s przy panelu; odejście ją przerywa.
4. Zignorowane: zdarzenia przejściowe ustępują same, trwałe pozostają z ograniczonym objawem; Ghost nie dokłada kolejnych ponad limit.

## Wyniki testów (17.12.2026, Linux, g++ 13, Node)

- `Tests/singularity.cpp`: 40 testów rdzenia, w tym trend 0,1/s z błędem < 1e-6, korelacja > 0,99 dla zależnych i < 0,3 dla niezależnych kanałów, anomalia skokowa, ostrzeżenie prognozy, limity, odstęp startów, bezczynność, cykl życia i adaptacja.
- `Tests/shipmind.cpp`: 124 testy; 12 rejsów po 1 h (ziarna 1, 7, 2027, 31337; gracz sumienny, ignorujący, ciekawy): 126 usterek, 84 naprawy, 25 ustąpiło; Resonance wykrył 32 z 32 usterek widocznych w przyrządach; okręt nie przerwał rejsu; zęza ≤ 0,8; temperatura ≤ 96,54 °C. Dwie gry po 3 h (gracz sumienny 45 usterek, 44 naprawy; ignorujący 3 usterki, 0 napraw, bez spiętrzania). Ten sam seed daje identyczny przebieg bit w bit.
- `Tests/check.py`: zgodność C++ i JS rdzenia (50 min) i adaptera (20 min rejsu).
- `Tests/interior_ui.py`: w przeglądarce usterka wykryta, zdiagnozowana i naprawiona przy panelu; zapis i odczyt stanu.

Unreal: nagłówki nie są jeszcze podłączone do aktorów UE i nie były kompilowane w MSVC (patrz `Docs/NativeBuild.md`, blokery P0).
