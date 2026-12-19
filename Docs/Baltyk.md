# Bałtyk · MY-207-TYPE

## Pierwszy rejs

W lokalnej wersji na Windows uruchom `BuildLocal/Baltyk_HD/Windows/TralowiecSwinojscie.exe` (nowy model i menu). Wcześniejsza wersja jest w `BuildLocal/Baltyk/Windows`. Zostaw plik EXE przy katalogach Engine i Tralowiec207. Galerię dziesięciu kadrów z tej wersji otwiera plik `BuildLocal/Baltyk/207P.html`. Pliki BuildLocal są wynikami lokalnego budowania i nie trafiają do Git.

Ze źródeł grę uruchamia `Start.cmd` z katalogu projektu. Wymaga UE 5.8, MSVC i Windows SDK. Skrypty startowe korzystają z lokalnego kompilatora shaderów. Przy włączonym XGE pakowanie na komputerze testowym czekało bez końca na zadania zdalne.

| Klawisz | Działanie |
| --- | --- |
| 2 w menu | Rejs po porcie w dzień |
| H w menu | Nocny powrót |
| T w menu | Pokaz cumowania |
| R w menu | Własna próba cumowania |
| Enter w menu | Podświetlony wiersz |
| Esc lub przycisk Menu na padzie | Pauza i ustawienia |
| Ruch myszy w rejsie | Obrót widoku dookoła okrętu lub z mostka |
| Kółko myszy | Odległość kamery, a w lornetce powiększenie |
| Środkowy przycisk myszy lub Y | Widok na wprost |
| V | Kolejne kamery, w tym widok z mostka |
| F12 w widoku zza rufy podczas rejsu | Włącz lub zatrzymaj oblot |
| F11 w rejsie | Przełącz między małym a pełnym panelem przyrządów |
| 9 w rejsie | Przełącz widoczność interfejsu |
| Tab w rejsie | Mapa |

## Model i otoczenie

- Siatka okrętu w UE pochodzi z `Art/Gardno207P_HD.blend`, a w przeglądarce z `Art/Gardno207P_Baltyk.blend`. Archiwalny plik `Art/Gardno207P.blend` pozostał bez zmian. Eksport sprawdzono w Blenderze 5.3.1. Szczegóły zawiera `Docs/Model.md`.
- Sylwetkę UE opracowano na podstawie publicznych zdjęć ORP Gardno (631), lecz bieżący model nosi fikcyjną nazwę DZIERZGOŃ i numer 647. To odniesienie do kształtu nie identyfikuje jednostki w grze ani nie potwierdza konfiguracji rzeczywistego okrętu. Wnętrze i systemy pozostają fikcyjne. Wersja przeglądarkowa ma wcześniejszą, uproszczoną sylwetkę. Zmiana oznaczeń nie modyfikuje integratora ruchu ani bryły kolizji.
- `M_Sea` łączy ruch siatki wody, odbicia nieba, refleksy, pianę i kilwater. `M_Sky` oraz `M_Rain` pokazują porę dnia i pogodę. `M_Ship` pokazuje malowany laminat okrętu, a `M_Coast` powierzchnie portu, w tym połysk, zabrudzenia, wilgoć i okna.
- Projekt działa na D3D12 z Shader Model 6, bo tego wymaga Nanite. Starsza ścieżka D3D11 (SM5) pokazuje uproszczone siatki zastępcze.
- Scena powstaje po włączeniu Play na mapie Entry. W kodzie `Baltic.cpp` znajdują się m.in. światła, mgła, postprocessing i detale nabrzeży. Zabudowa portu i roślinność są uproszczone, część obiektów się powtarza. Dane mapy i licencje opisuje `Docs/SOURCES.md`.

## Załoga, sztorm i śmigłowiec

- `Crew.cpp` ustawia marynarzy. Przy cumowaniu jedni pracują na pokładzie, drudzy na kei. Na morzu obserwatorzy z lornetkami stoją na otwartym pomoście nad sterówką, a przy trale pracuje grupa na rufie. Postacie mają dziesięć póz z `Tools/build_crew.py`. Latem noszą granatowe mundury i czapki z daszkiem, a zimą i poniżej 6°C czarne kurtki i czapki wełniane. Do tego pomarańczowe kamizelki i brązowe buty. Ratownik ze śmigłowca ma pomarańczowy kombinezon i biały kask.
- Misja MAYDAY pokazuje podjęcie rannego: śmigłowiec w zawisie nad rufą, ratownik na linie, nosze i załoga na pokładzie. Śmigłowiec wzorowano na ogólnym wyglądzie maszyn ratowniczych lotnictwa morskiego. Oznaczenia są fikcyjne.
- `Spray.cpp` tworzy bryzgi spod dziobu, przy falochronach i pył wodny zrywany z fal od około 8 stopni Beauforta.
- Mostek używa materiału `M_Room` z teksturami metalu, skóry, drewna i wykładziny. Mapa na stole powstaje z `Swina.nav` i nie służy do nawigacji.

## Odtworzenie testu obrazu

Po kompilacji celu edytora wywołaj w PowerShell z katalogu projektu poniższe polecenie. W razie innej lokalizacji UE zmień ścieżkę programu. Test zapisuje szesnaście plików `Baltic_*.png` w katalogu Screenshots oddzielnego profilu, po czym zamyka grę.

```powershell
& E:/UE_5.8/Engine/Binaries/Win64/UnrealEditor-Cmd.exe "$PWD/Tralowiec207.uproject" -game -RenderOffScreen -d3d12 -windowed -ForceRes -ResX=1920 -ResY=1080 -unattended -nosound -NoLiveCoding -NoSplash -NoXGEController -NoRemoteShaderCompile -NoAsyncShaderCompile -BalticReview "-UserDir=$PWD/BuildLocal/ReviewEditor" "-abslog=$PWD/Saved/Logs/My207-review.log"
```

Po zmianie źródła materiałów można odtworzyć zasoby w `Content/Baltic`. Wymaga to zbudowanego edytora i zastępuje ewentualne ręczne edycje tych materiałów.

```powershell
& E:/UE_5.8/Engine/Binaries/Win64/UnrealEditor-Cmd.exe "$PWD/Tralowiec207.uproject" -run=pythonscript "-script=`"$PWD/Tools/baltic_materials.py`"" -unattended -NoLiveCoding -NullRHI -NoXGEController -NoRemoteShaderCompile -nosound -nosplash -stdout "-abslog=$PWD/Saved/Logs/My207-materials.log"
```

## Test miasta i wydajności

`-CityReview` zapisuje czterdzieści trzy kadry `City_*.png` ze stałych miejsc, a `-Shots=1,5` wybiera z nich tylko podane. `-Level=0` do `-Level=3` wymusza jakość. Przebieg pomiarowy przyjmuje też `-PerfStages=6+7` i `-PerfWindow=10`.

## Weryfikacja

Stan z 18 grudnia 2026 r.

- C++ i JavaScript. `Tests/check.py` przeszedł w całości pod Windows z adapterem MSVC i Node. Pokaz cumowania trwa 47,33 s i kończy się wynikiem 88,64/100.
- WebGL. Przeszły testy `browser.py`, `release.py`, `bridge_ui.py`, `interior_ui.py` i `postcard.py` w Chrome przez Playwright. Podgląd ma własny kod renderowania.
- UE 5.8.4. Cel edytora się kompiluje, a test menu `-MenuTest` (klawiatura, mysz, pad) przeszedł 28 z 28 kroków. Samodzielny pakiet Win64 Shipping z D3D12 zapisał szesnaście ujęć 1920 × 1080. Ujęcia nowego modelu obejrzano w wersji z edytora, a z pakietu wyrywkowo. Nie wykonano przejścia pełnej kampanii.
- Wydajność pakietu Shipping z miastem, 2560 × 1440, Ryzen 7 9800X3D i RTX 5070 Ti, miasto i otwarte morze. Najwyższa jakość od 96 do 104 kl./s, wysoka od 145 do 159, niska od 363 do 406, w tym sztorm 10 B na otwartym morzu. Słabszych kart nie sprawdzono fizycznie.
- Dźwięk pakietu nagrano bezpośrednio z procesu gry: łącznie ponad 90 s na trzech poziomach jakości, bez przerw i trzasków.
- Stabilność. UE 5.8.4 zawieszał kartę graficzną przy starcie na najwyższej jakości (8 z 24 uruchomień). Wyłączenie `r.Shadow.Virtual.NonNanite.UseHZB` usunęło błąd: 84 kolejne uruchomienia pakietu bez awarii. Pakiet z załogą i sztormem uruchomiono kolejne 24 razy na najwyższej jakości, także bez awarii.
