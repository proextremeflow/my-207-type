# Model 207P w Blenderze

Plik [Gardno207P.blend](../Art/Gardno207P.blend) zawiera siedem kolekcji. Kadłub, napęd, relingi i polery, nadbudówkę, maszt, pokład rufowy i pokład dziobowy można edytować osobno. Widoczne wyposażenie to uproszczone bryły dekoracyjne. To autorskie studium sylwetki 631, bez potwierdzenia konfiguracji z konkretnego roku.

## Zdjęcia do porównania

| Widok | Publiczna referencja | Co porównać |
| --- | --- | --- |
| Całość z prawej burty | [GARDNO 5197](https://commons.wikimedia.org/wiki/File:GARDNO_5197.jpg) | Wznios pokładu, położenie numeru, udział nadbudówki w długości jednostki |
| Dziób | [Świnoujście, 2022](https://commons.wikimedia.org/wiki/File:Gardno_class_Minensucher_%C5%9Awinouj%C5%9Bcie_W_Swinem%C3%BCnde_29-08-2022.jpg) | Rozchylenie burt i symetria mostka |
| Mostek | [Nadbudówka](https://commons.wikimedia.org/wiki/File:ORP_Gardno_nadbudowka.jpg) | Okna, skrzydła, przejścia, wysokości kondygnacji |
| Maszt | [Ujęcie pionowe](https://commons.wikimedia.org/wiki/File:ORP_Gardno_maszt.jpg) | Nachylenie, platformy i poprzeczki |
| Rufa | [Pokład](https://commons.wikimedia.org/wiki/File:ORP_Gardno_poklad.jpg) i [drugi kąt](https://commons.wikimedia.org/wiki/File:ORP_Gardno_poklad_1.jpg) | Relingi, pokładowe bębny, prowadnice i żurawiki |
| Sylwetka typu | [Sylwetki okrętów, strona 8](https://img.trojmiasto.pl/download/1/Sylwetki_okretow.pdf#page=8) | Zgrubny obrys boczny. Różnice względem 631 są możliwe |

[Pełna galeria na Wikimedia Commons](https://commons.wikimedia.org/wiki/Category:ORP_Gardno_(ship,_1984)). W repozytorium znajdują się linki do zdjęć. Wykorzystanie pliku jako tekstury lub opublikowanie go z grą wymaga sprawdzenia warunków na stronie danego zdjęcia.

## Kolejność poprawek

1. Wybrać rok i konkretną konfigurację 631. Zebrać możliwie prostopadły profil, widok od dziobu, od rufy i dwie ćwiartki. Lokalne pliki odniesienia mogą trafić do ignorowanego przez Git katalogu `References/Local`.
2. Ustawić kamerę Blendera dla każdej fotografii. Dopasować horyzont i perspektywę na podstawie tych samych punktów. Wymiary kadłuba pozostają zablokowane. Okręt widziany ukośnie ma na zdjęciu skróconą długość.
3. Porównać linię wodną, obrys dziobu i pawęży, wznos pokładu, początek i koniec nadbudówki oraz maszt. Po dopasowaniu dużych brył przejść do okien, relingów, drabinek i oznaczeń. Jedno odłożone zdjęcie służy wyłącznie do kontroli.
4. Zdjęcie z poziomu nabrzeża nie rozstrzyga kształtu dna. Dalsza korekta wymaga publicznego rysunku linii teoretycznych lub użytecznych zdjęć w suchym doku. Po zmianie wodnicy sprawdzić objętość zanurzoną i zaktualizować punkty podparcia w modelu ruchu.

## Eksport i ponowne generowanie

Oś +X wskazuje dziób, +Y lewą burtę, +Z górę. Jedna jednostka Blendera oznacza metr. Początek układu leży pośrodku długości na konstrukcyjnej płaszczyźnie wody. UE odbija oś Y i zamienia milimetry formatu pośredniego na centymetry. Zakres poszczególnych współrzędnych formatu to od −32,768 m do +32,767 m.

**Po edycji ręcznej** plik należy zapisać w Blenderze. Eksport obejmuje obiekty typu Mesh z własną właściwością `Export207` ustawioną na prawdę i przypisanym materiałem. Używany jest kolor wyświetlania materiału `diffuse_color`. Modyfikatory są uwzględniane. Format przenosi geometrię i płaskie kolory, bez węzłów materiałowych, UV, animacji i tekstur.

```powershell
blender -b Art/Gardno207P.blend --python-exit-code 1 -P Tools/bake_ship.py
blender -b Art/Gardno207P.blend --python-exit-code 1 -P Tools/render_study.py
python Tools/build_preview.py
```

Pierwsze polecenie odtwarza `Content/Data/Gardno.ship`, drugie zapisuje render `Docs/Gardno.jpg`, a trzecie pakuje demonstrator. Na Windowsie zamiast polecenia `blender` można użyć operatora `&` i pełnej ścieżki do pliku wykonywalnego w cudzysłowie. [Tryb skryptowy Blendera](https://docs.blender.org/api/current/info_tips_and_tricks.html#use-blender-without-a-user-interface).

**Tylko do przebudowy od podstaw.** Poniższe polecenie zastępuje źródłowy plik .blend oraz siatkę. Niezapisane w generatorze poprawki ręczne trzeba wcześniej zachować w Git lub oddzielnym pliku.

```powershell
blender -b --factory-startup --python-exit-code 1 -P Tools/build_ship.py
```

Sprawdzono w Blenderze 4.3.2. Ponowny eksport zapisanego modelu dał identyczny strumień 28 704 trójkątów w 17 grupach materiałowych. W dalszym etapie można zastąpić siatkę proceduralną assetem Static Mesh z LOD i materiałami PBR, zachowując położenie początku układu i niezależną fizykę.

