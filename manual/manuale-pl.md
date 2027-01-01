---
title: "NBMODES-IC8TEM — Instrukcja obsługi"
subtitle: "Wersja 1.19.0 · styczeń 2027"
lang: pl
toc-title: "Spis treści"
---

# Czym jest NBMODES

NBMODES-IC8TEM to program do emisji cyfrowych w krótkofalarstwie. Opiera się na **WSJT-X 3.3.0-beta8** (K1JT i zespół WSJT) i zachowuje wszystkie jego emisje i dekodery. Dodaje funkcje przejęte z **JTDX** i **MSHV** (LZ2HV) oraz inne, napisane specjalnie do pracy na VHF, w meteor scatter, EME i w pracy DX na KF.

Program jest pomyślany **także dla starych komputerów**: wystarczy Windows 7, 4 GB RAM i 2 rdzenie. Każda ciężka funkcja dopasowuje się do mocy komputera, a zużycie RAM i CPU widać w **Pomoc › Zasoby (RAM i CPU)…**.

W skrócie, w porównaniu z WSJT-X dostajesz:

- przeprojektowane okno główne z kolumną poleceń po prawej i automatycznymi układami dla małych ekranów;
- **późną fazę** FT8/FT4, która ponownie czyta każdy okres innymi dekoderami i odzyskuje najsłabsze sygnały;
- **Multi Answer** z MSHV (kilka QSO naraz, wiadomości złożone) i **Polowanie W&P+**;
- emisje meteor scatter z MSHV (FSK441, JTMS, ISCAT, JT6M) i **wyświetlacz MS** do pingów;
- czat KST, DX cluster, aircraft scatter, okno EME, rotor, alarmy otwarć tropo/Es;
- źródła SDR (SDRplay, TCI I/Q, ExtIO, rtl_tcp, SDRangel, KiwiSDR, SpyServer) i **szerokopasmowy nasłuch** na KF;
- **filtr a priori**, który wstrzymuje wątpliwe dekodowania AP do czasu ich potwierdzenia;
- automatyczne aktualizacje z potwierdzeniem, szczegółowy log i przycisk do zgłaszania problemów.

Ta instrukcja otwiera się także w programie: **Pomoc › Podręcznik NBMODES…** pokazuje okno z klikalnym spisem treści, wyszukiwaniem (Ctrl+F) i przyciskiem **Otwórz PDF** do wydruku.

> **O nazwach.** W tej instrukcji polecenia są zapisane tak, jak wyglądają po polsku: *Menu › Podmenu › Pozycja*. W innym języku nazwy się zmieniają, ale położenie zostaje to samo. Od wersji 1.11.0 w każdym widoku jest jedno menu, **☰** (także **Ctrl+Shift+M**): *Plik › …* oznacza *☰ › Plik › …*.

# Co nowego w 1.19.0

## Dekodowanie

- **MSK144:** dekoder MSHV pracuje teraz także w MSK144, obok dekodera WSJT-X. Nowe są też: pomoc dwóch znanych znaków (znacznik «a2»), szukanie słabego sygnału pod silnym i głębsza korekcja błędów. Wszystko dodaje się do tego, co było dekodowane wcześniej.
- **FSK441:** pełna linia «(N)» z oboma poprawnymi znakami posuwa QSO naprzód. Linie, w których nie da się nic rozpoznać, są szare. **Nieodczytane: N** przechowuje ostatnie 20 nieodczytanych pingów: jedno kliknięcie próbuje ponownie.
- **FT8, więcej słabych sygnałów:** więcej przejść w późnej fazie, te cięższe tylko na szybkich komputerach. Sygnały na granicy są szare z «?»: nie uruchamiają żadnej automatycznej odpowiedzi i nie trafiają do PSK Reporter.
- **FT8, dB jak w WSJT-X:** raporty wysyłane do silnych stacji są wyższe niż wcześniej.
- **FT4:** jedno przejście więcej dla słabych sygnałów i mniej pracy dla komputera. Czuły silnik jest zawsze włączony i nie ma nic do wybierania.
- **QO-100 i satelity:** przy włączonym **Odzyskiwaniu dryftu** odzyskiwane są sygnały FT8, które przesuwają się w częstotliwości, od 144 MHz w górę. Domyślnie wyłączone, tylko szybkie komputery.
- **Q65:** widać, ile okresów jest uśrednianych. W EME ostrzeżenie pojawia się 10, 3 i 1 minutę przed końcem wspólnego okna Księżyca.
- **Jak pewna jest linia:** zatrzymaj mysz na linii FT8 lub FT4, a podpowiedź powie «pewna», «dobra» albo «na granicy».

## Bezpieczeństwo nadawania

- **Strażnik PTT** (Windows): mały osobny program zwalnia PTT, jeśli NBMODES ulegnie awarii lub zostanie zamknięty siłą.
- **TX bez operatora:** zatrzymuje się po wybranej przez Ciebie liczbie minut. Domyślnie wyłączone (Ustawienia › Ogólne).
- **Dekoder, który nie uruchamia się ponownie:** NBMODES pozostaje otwarty, zatrzymuje TX i próbuje znowu po 5, 15 i 60 sekundach. W MSK144 można nadawać dalej.
- **Multi Answer** jest zawsze wyłączony po uruchomieniu NBMODES.
- **Zamykanie podczas QSO:** możesz wybrać **Zamknij po zakończeniu QSO**.
- **Hound:** liczbę minut wołania ustawia się w Ustawieniach.

## Okna

- **Menu zawsze widoczne** (IK0NHT, Pierluigi): pola, które je ukrywało, już nie ma.
- **Zrobione stacje przekreślone w każdej wiadomości** (IZ8EDJ, Oreste), nie tylko w CQ i 73.
- **Ostrzeżenie «cię woła»** (IZ0BTV, Simone): przy «CQ: brak» pozostaje na ekranie, dopóki ktoś Cię woła. Jeśli ostrzeżeń jest kilka, pokazują się na zmianę.
- **Dwa motywy o wysokim kontraście**, czarny i biały, oraz czytelniejsze ciemne motywy.
- **Ctrl i kółko myszy** zmieniają rozmiar dekodowań. Cieniowanie co drugiego wiersza jest w menu Widok.
- **Podwójny nasłuch** (IK0NHT): «[S]» oznacza linie usłyszane tylko przez SDR. Nasłuch szerokopasmowy obejmuje też 160 i 80 metrów.

## Log, sieć i pliki

- **eQSL, QRZ i Club Log:** bez sieci QSO czekają i wychodzą same. **Niewysłane** w oknie Log pokazuje, których brakuje i dlaczego. Po poprawce NBMODES pyta, czy wysłać QSO ponownie.
- **Hasło eQSL** w systemowym pęku kluczy, już nie jawnym tekstem. Jeśli wrócisz do starszej wersji, musisz wpisać je ponownie.
- **Stany USA według pasm:** tabela zrobionych i potwierdzonych stanów, w menu okna Log.
- **JTAlert i GridTracker** dostają też linie ukryte przez filtry. Inny program nie może już zamknąć NBMODES.
- **KiwiSDR:** to, co słyszy, nie trafia już do PSK Reporter ani LiveCQ.
- **Zapisane pliki WAV:** najwyżej 5 GB albo tyle, ile wybierzesz. Za pierwszym razem ostrzeżenie pojawia się trzy dni przed usunięciem czegokolwiek.
- **Ostatnie 10 minut audio** do ponownego zdekodowania. Domyślnie wyłączone.
- **Uszkodzone ustawienia:** NBMODES sam przywraca kopię z wcześniejszego dnia i informuje o tym.
- **Konfiguracje WSJT-X** można zaimportować jako pełne profile.

## Lżej

- Silniki MSHV rezerwują o 71-78 MB mniej pamięci, a log jest zapisywany na dysk znacznie rzadziej.

Te funkcje zostały przetestowane na komputerze, jeszcze nie na paśmie. Jeśli z nich korzystasz, napisz nam, jak poszło.

# Co nowego w 1.18.0

## QSO i dekodowanie

- **Multi Answer, TX, który pozostawał wyłączony** (IZ0BTV, Simone): NBMODES teraz sam wraca do CQ, także wtedy, gdy druga stacja nie odbierze Twojego RR73 i powtarza raport. Log zapisuje, dlaczego TX się wyłączył. RR73 jest od razu wysyłane ponownie, także przy wyłączonym «CQ:».
- **Multi Answer z kilkoma slotami** (IW0QOX, Andrea): stacje, które już zakończyły QSO, dostają 73, a nie kolejne RR73.
- **Wątpliwy lokator:** w FT8 i FT4 znak «⚠» pokazuje lokator daleki od kraju znaku wywoławczego. Linia zostaje, ale nie liczy się jako nowy kwadrat.
- **Znak i lokator bez CQ** (IZ7NLJ, Fabio): «IZ0DZX JN61» nie jest już pokazywane jako Japonia; kraj wynika ze znaku.
- **Dwuklik na 73 znaku złożonego** (IZ7NLJ): na linii takiej jak «IU5SEY/7 \<E21EIC\> 73» wołany jest teraz E21EIC. Wcześniej zostawał poprzedni DX i to on dostawał 73.
- **MSK144:** jeszcze jedna próba dla pingów, w których faza sygnału się przesuwa. Dodaje się do dotychczasowego dekodera, nie zmieniając go.
- **FSK441, drugi dekoder (N):** teraz domyślnie włączony, raz także u aktualizujących. Jeśli go wyłączysz, pozostanie wyłączony.
- **FT8, mniej błędnych raportów:** zniknęły te, które dekoder przenosił z poprzedniego okresu.
- **Ostrzeżenie Hound:** komunikat informuje, czy Hound lub SuperHound jest włączony na zwykłej częstotliwości wywoławczej FT8.

## Okna

- **Okna lepiej się dopasowują:** ten sam rozmiar daje zawsze ten sam wygląd, a przyciski zwężają się, zamiast wychodzić poza krawędź.
- **Te same polecenia w każdym widoku.** Polecenia jednego trybu widać tylko w tym trybie.
- **Licznik QSO i kwadratów** dla używanego trybu.
- **Okno logu posortowane według daty i godziny** (IC8FAX).
- **Kolor we wszystkich wierszach** (IK3BNO, Emiliano): domyślnie włączony, raz także u aktualizujących.
- **Wodospad ze skalą u góry** (IC8AIK, Mario): do wyboru, w przycisku linii i czasu widma.
- **Ciemne motywy:** zieleń «już zrobione» jest ciemniejsza i tekst da się czytać.
- **Mniejsze znaki między < >** (IZ7NLJ): do wyboru w menu Widok, domyślnie wyłączone. Długie linie zajmują mniej miejsca, a kraj łatwiej przeczytać.
- **Lista częstotliwości** (IZ7NLJ): w Ustawienia › Ogólne wybierasz jej czcionkę i wyrównanie. Strona Częstotliwości ma trzy wewnętrzne zakładki oraz filtry Pasmo i Tryb i jest czytelna nawet przy 1024x768.
- **Widok JTDX** (IZ7NLJ): pasek między dwoma oknami dekodowań można przeciągnąć dalej w prawo.

## Radio i SDR

- **Kliknięcie na tryb** (IK0NHT, Pierluigi): przywraca radio do trybu danych, jeśli inny program zostawił je w LSB lub CW.
- **IC-7610 jako SDR** (IK0XBX): jedna pozycja, «IC-7610 (automatycznie)», sama znajduje właściwą drogę.
- **KiwiSDR i sieciowe SDR:** wklej adres strony WWW; ostatnie i ulubione odbiorniki są zapamiętywane.
- **MAP65 i QMAP z większą liczbą odbiorników:** RTL-SDR, Airspy, HackRF, SoapySDR i HPSDR, także z dwiema antenami. Linrad działa jak dotąd. Podążają za radiem nawet z SDR na jego wyjściu IF.
- **Szerokie pasmo w zakładkach** (IK0NHT): KF i 50 MHz, UKF z transwerterem, MAP65 i QMAP, każde z własnymi kanałami.
- **MSKMAP, eksperymentalny:** osobny program, który dekoduje MSK144 na całej szerokości SDR. Kliknij stację dwukrotnie, a NBMODES przejdzie na nią z wpisanym już znakiem; TX włączasz Ty.
- **Profile** (DK5EW): znak i lokator są już wpisane, a przycisk tworzy profil dla innego radia. **Zamień na profil dla jednego radia…** daje własne radio i audio profilowi, który zmieniał tylko znak.

## Sieć i log

- **LiveCQ od N6NU:** możesz wysyłać swoje dekodowania i czytać cudze. Domyślnie wyłączone.
- **DX cluster** (IC8FAX): wybór czcionki, ustawienia w tym samym oknie, automatyczny spot każdego QSO (domyślnie wyłączony).
- **LoTW** (DD0VF, Steffen): data końcowa do wyboru, a opcje otwierają się też z Filtrów.
- **QRZ i Club Log** (IU8MHG, Gianni): spacje skopiowane razem z kluczem są usuwane, a klucz można wpisać ponownie z menu.
- **Import QSO z Log4OM i CQRLOG:** częstotliwość, dzień i godzina są poprawne. Kto już importował z CQRLOG lub innego logu SQLite, niech usunie te QSO przed ponownym importem, inaczej będą podwójne.
- **Dokładniejszy stan USA:** gdy kwadrat obejmuje kilka stanów, używany jest lokator z CALL3, a stan trafia także do logu. **Uzupełnij brakujące stany USA…** w menu okna Log uzupełnia stare QSO: pokazuje liczby i najpierw pyta.
- **Zapisane pliki WAV** także tylko na **1 dzień**: Plik › Zapis › Zachowuj zapisane pliki WAV.

## Lżej

- Cogodzinny zapis CALL3.TXT skraca się z około 3,5 do 0,3 sekundy. Panel poleceń nie jest już mierzony od nowa przy każdym początku i końcu TX. Poza FT8 i FT4 zwalnia się około 50 MB.

Te funkcje zostały przetestowane na komputerze, jeszcze nie na paśmie. Jeśli z nich korzystasz, napisz nam, jak poszło.

# Co nowego w 1.11.0

Wersja 1.11.0 porządkuje interfejs (jedno menu ☰ w każdym widoku, te same polecenia w każdym widoku, podpowiedzi w menu), przenosi z JTDX wyróżnianie i znacznie pełniejszy import ustawień, sprawia, że automatyczne aktualizacje i czyszczenie zapisanych plików są bezpieczne, oraz dodaje rotor na gorące punkty, KiwiSDR i SpyServer, a także okna tekstowe dla clustra i samolotów. Tam, gdzie nowa funkcja jest wyłączona, dekodowania, pliki i ekran pozostają takie jak wcześniej.

## Jak przejść na 1.11.0 (przeczytaj najpierw)

- **Jeśli masz 1.9.0 lub 1.10.0, musisz raz zainstalować 1.19.0 ręcznie.** Te wersje nie widzą nowego pakietu aktualizacji (`.nbmpkg2`). Pobierz instalator ze strony wydań NBMODES-IC8TEM na GitHubie: **x64** (`NBMODES-IC8TEM-1.19.0-windows-x64-setup.exe`) dla 64-bitowego Windows, **x86** (`NBMODES-IC8TEM-1.19.0-windows-x86-setup.exe`) dla 32-bitowego Windows, tego samego typu, który miałeś. Zainstaluj go na starą wersję: ustawienia i log zostają.
- **Potem aktualizacje są automatyczne, z potwierdzeniem**: NBMODES sam pobiera i sprawdza nową wersję, potem pyta «**Install now?**» (zainstalować teraz?) i instaluje tylko wtedy, gdy stacja jest bezczynna (zob. «Automatyczne aktualizacje» w rozdziale **Narzędzia kontrolne**).
- Nowa nazwa pakietu chroni tych, którzy używają wersji 32-bitowej: wcześniej mogli dostać pakiet 64-bitowy i NBMODES przestawał się uruchamiać.

## Jedno menu ☰ i podpowiedzi w menu

- **Jedno menu w każdym widoku.** W widoku normalnym i JTDX niebieski pasek u góry ma tylko **☰ Menu** (słów Plik, Widok, Dekoduj… już tam nie ma); w widoku kompaktowym i MSHV jest zwykły przycisk **☰**. **Ctrl+Shift+M** otwiera je w każdym widoku. Na samej górze jest **Automation** (automatyzacja): Multi Answer, Polowanie W&P+, Wait and Pounce, Odpowiedź na CQ, DXpedition (Fox/Hound), Lokatory i DXCC; pod nim, jak dotąd, Plik, Widok, Dekoduj, Akcesoria, Narzędzia, Profile i Pomoc. Pozycje Automation zostają też w Akcesoriach. W tej instrukcji «Plik › …» oznacza «☰ › Plik › …». Skróty klawiaturowe się nie zmieniają.
- **Menu tooltips** (podpowiedzi w menu): gdy zatrzymasz mysz nad pozycją menu, widzisz, co robi, czy powoduje nadawanie i dlaczego jest szara. Wyłącza się je w **☰ › Widok › Menu tooltips** (domyślnie włączone).
- W oknach z zakładkami nazwy zakładek nie są już obcinane.

## Widoki: wszędzie te same polecenia

- **Polecenie jest jedno i to samo w każdym widoku**: Auto sekwencja, Tylko CQ, Tol. F, «TX CQ» i Stała częstotliwość TX (w widoku JTDX nazywa się **Tx/Rx Split**) działają tak samo w każdym widoku, a kopie są szare, gdy prawdziwe polecenie jest szare. Jeśli widok nie pokazuje włączonego polecenia, mówi o tym: «**⚠ Active, not shown here: …**» (aktywne, tu niewidoczne).
- **Profil, Emisja i Pasmo w niebieskim pasku**: **przełącznik profilu** (nazwa profilu, z «+» do utworzenia nowego profilu) jest w niebieskim pasku u góry, zaraz po tytule i przed ☰ Menu. Jeśli niebieski pasek jest za wąski (okno węższe niż około 900 pikseli), zamiast przełącznika pojawia się na dole przycisk z nazwą profilu; w widoku kompaktowym i MSHV ten przycisk jest w dolnym pasku. Wiersze emisji i pasm można ukryć przez **Widok › Show the Mode and Band rows** (pokaż wiersze emisji i pasm) albo w **Ustawienia › Różne › Mode and Band rows:** (wiersze emisji i pasm): Automatyczny / **Always shown** (zawsze widoczne) / **Always hidden** (zawsze ukryte). Przy **Automatyczny** (domyślnie) są ukryte, gdy okno jest węższe niż 1100 pikseli; wtedy w niebieskim pasku pojawiają się listy rozwijane **Emisja** i **Pasmo**, z tymi samymi emisjami i pasmami co przyciski.
- **Widok normalny w małym oknie**: poniżej około 1440×900 kolumna Stan zwija się do przycisku **Stan**; poniżej 1100 pikseli okna dekodowań stają się szersze.
- **Widok kompaktowy**: przy wyłączonym Multi Answer jest pole **Commands** (polecenia) z poleceniami karty, a pod przyciskami zawsze **Vol RX**, **Gł. TX** i **Stała częstotliwość TX**.
- **Widok JTDX**: przegrodę między dekodowaniami a prawą częścią można przesuwać i jej położenie jest zapamiętywane; karta Fox jest widoczna w całości przy 1024×768.
- **Widok JTDX z trzema kolumnami**: na ekranach 15" (1366×768, 1280×720) Aktywność pasma, Częstotliwość RX i polecenia są obok siebie. **JTDX view, two columns** (widok JTDX, dwie kolumny) to drugi wybór w **☰ › Widok › Układ okna głównego**: dekodowania obok siebie na całą szerokość, a polecenia w pasku pod nimi. Do 1366 pikseli karta Multi Answer jest bardziej zwarta.
- **Okno zmaksymalizowane przy pierwszym uruchomieniu**: za pierwszym razem okno główne otwiera się zmaksymalizowane; potem otwiera się takie, jakie było przy zamknięciu.
- **Widok MSHV**: gdy brakuje miejsca, najpierw ustępuje widmo, więc dekodowania i polecenia zostają w całości; po przełączeniu na MSK144 polecenia nie przeskakują już z miejsca.
- **Węższe widmo**: na monitorach 4:3 wodospad schodzi do 0–3000 Hz w 1024 pikselach, nagłówek łamie się na kilka wierszy i jest pole **Scale** (skala) jak w JTDX.
- **Widmo audio od 0 do 3000 Hz** domyślnie: przy pierwszym otwarciu widmo pokazuje 0–3000 Hz, a **Początek** zawsze zostaje widoczny w nagłówku. **Dekodowanie** natomiast zawsze sięga co najmniej 4000 Hz: sygnały powyżej 3000 Hz są dekodowane, nawet jeśli nie widzisz ich na widmie.
- **Wyświetlacz MS w osobnym oknie**, o jedną trzecią mniejszym, z tym samym rozmiarem tekstu.
- **Kółko dopiero po kliknięciu**: Vol RX, Gł. TX, AGC i Moc zmieniają się kółkiem myszy dopiero po kliknięciu suwaka, więc nie zmienisz ich przypadkiem, gdy mysz nad nimi przejeżdża.

Zob. rozdział **Okno główne**.

## Fox, Hound, SuperFox i SuperHound w każdym widoku

Podmenu **DXpedition (Fox/Hound)** (DXpedycja) w **☰ › Automation** i w **☰ › Dekoduj › Tryb**, z jednym zaznaczonym wyborem (Wyłączone, Hound, SuperHound, Fox, SuperFox), oraz «Automatyczny Hound po usłyszeniu Foxa» i «Rozpoznawaj SuperFox w zwykłym FT8»; czerwony przycisk pokazuje stan. Przy Fox lub SuperFox Multi Answer się wyłącza i wraca ze zwykłym FT8. Po wyjściu z FT8 Fox i Hound wyłączają się same, razem z Włącz TX.

## Filtry, Bypass, wyróżnianie i czerwone linie

- **Przycisk Bypass** w nagłówku Aktywności pasma, w każdym widoku: na chwilę pokazuje wszystko; nigdy nie jest włączony razem z Filtrami i CQ/73.
- **Ten sam blok nasłuchu w każdym widoku**: Głębokość, NB2, ZAP, AGCc, Filtry, Bypass, CQ/73 i **More…** (więcej…), a menu **☰ › Dekoduj** jest uporządkowane w tych samych grupach: **Signal cleaning** (czyszczenie sygnału), **Lines to show** (linie do pokazania), Rozpraszanie meteorowe. Żadna opcja nie została usunięta.
- **Highlight callsigns, grids and countries** (wyróżnij znaki, lokatory i kraje) jak w JTDX: szukane linie kursywą i wielkimi literami w wybranym przez Ciebie kolorze, bez ukrywania czegokolwiek. W widoku JTDX trzy wiersze «znaki / lokatory / kraje» teraz wyróżniają, a nie ukrywają.
- **Kto Cię woła, jest zawsze na czerwono**: czerwone tło i czarny tekst w każdym widoku i oknie.
- **Pola filtrów bez limitu długości**, a w filtrach DXCC działa też krótka nazwa kraju («Germany»).
- «Tylko CQ/73» filtruje też w widoku SWL i na potwierdzonych liniach AP.

Zob. rozdział **Kolory, powiadomienia i filtry**.

## Pełniejszy import z JTDX

**☰ › Plik › Importuj ustawienia z WSJT-X / JTDX / MSHV…** przenosi teraz z JTDX oba zestawy kolorów (jasny i ciemny), filtry wiadomości, listy Poszukiwane, alarmy i lokator do 8 znaków; przy audio TCI włącza też audio TX przez TCI. Przenosi też poszukiwane kraje (łącznie z jednostkami WAE), filtry JTDX ukrywające znaki lub kraje (jeśli były włączone w JTDX), **Hide partially transmitted messages** (ukryj częściowo nadane wiadomości) i liczbę przebiegów FT8. Hasła i tokeny nigdy nie są przenoszone. Zob. rozdział **Instalacja i pierwsze uruchomienie**.

## Dekodowanie

- **Znaki złożone**: dodatkowa pamięć w wielowątkowym dekoderze FT8, domyślnie włączona, znajduje więcej linii ze znakami złożonymi lub w «< >».
- **JTDX rc9 front end** i **WSJT-X b8 in addition**: dwie eksperymentalne opcje dekodera FT8, domyślnie wyłączone.
- **MSK144**: ping jest dekodowany tylko raz, bez podwójnych linii.
- **Wyszukiwanie lokatora** (przycisk Wyszukaj, Ctrl+L, dwuklik) także poza milionem linii CALL3.TXT: wcześniej znaki po OM6KDD nie były znajdowane.
- **Dekodowanie co najmniej do 4000 Hz**: także późna faza i drugi kanał SDR, które wcześniej kończyły się na 3200 Hz.
- **TX CQ od razu szare**, gdy znak staje się złożony, także przy zamknięciu Ustawień i przy zmianie podprofilu; częstotliwość CQ można wpisać tylko przy włączonym **TX CQ**.
- **Dwa otwarte NBMODES**: dekodowania późnej fazy nie mieszają się już między dwiema kopiami.

## Radio i CAT

- **TX na tej samej częstotliwości co DX**: nowe pole **Allow TX on the same frequency as the DX** (pozwól nadawać na tej samej częstotliwości co DX; *Ustawienia › Ogólne*, ramka **Zachowanie**) jest **domyślnie włączone**, także u tych, którzy aktualizują. W FT8 i FT4 nie ma już zatrzymania przeciw QRM z WSJT-X: jeśli wołasz DX na jego własnej częstotliwości, a on odpowiada komuś innemu, TX trwa dalej. Zatrzymanie zostaje w Fox/Hound, w zawodach, z Polowaniem W&P+ i z Multi Answer. Jeśli chcesz zachowania WSJT-X i JTDX, odznacz je. Na prośbę IK0NHT.
- **Włączanie i wyłączanie radia** z programu, jak w JTDX: **☰ › Narzędzia › Radio power** (zasilanie radia) i dwa pola w **Ustawienia › Radio**.
- **Split «Fake It»**: VFO B pozostawione z innego użycia nie staje się już częstotliwością nadawania; częstotliwość nadawania jest sprawdzana przed PTT.
- **Bez CAT** program startuje od ostatnio używanej częstotliwości.
- **ALC**: limit Gł. TX zostaje stały i nie spada już przy radiach, które wysyłają ALC tylko jako 0 lub 100%.
- **Dwuklik na spocie przy włączonym Włącz TX**: pasmo się zmienia, a Włącz TX się wyłącza, więc stara wiadomość nie wychodzi na nowym paśmie.
- W Linuksie lista rozwijana kart dźwiękowych jest zwykłą listą z paskiem przewijania.
- **Radia na TCI**: jeśli program SDR (ExpertSDR, Thetis…) przestaje odpowiadać przy wciąż otwartym połączeniu albo audio RX już nie przychodzi, NBMODES to zauważa, informuje o tym w linii stanu i co 5 sekund sam łączy się ponownie; dopóki połączenie nie wróci, nie nadaje.
- **Drugi NBMODES na tym samym radiu**: jeśli inny NBMODES już steruje tym samym radiem (ten sam port COM lub ten sam TCI), druga kopia startuje **bez CAT, tylko w nasłuchu**: odbiera audio, nie steruje radiem i nie nadaje. Ustawienia się nie zmieniają.
- **CAT zablokowany w sterowniku**: jeśli radio nie odpowiada przez 45 sekund, ostrzeżenie mówi, co zrobić (odłącz kabel USB na kilka sekund); NBMODES sam łączy się ponownie. Link **Szczegóły** w czerwonej ramce pokazuje ostatnie komunikaty Hamlib, a błąd Hamlib jest opisany jednym zdaniem.
- **Kopia zawieszona przy starcie**: jeśli kopia NBMODES zawiesiła się przy zamykaniu, przy starcie możesz ją zamknąć i uruchomić program normalnie.
- **Zegar korygowany samoczynnie**: jeśli zegar komputera się spieszy lub późni, NBMODES mierzy go serwerem NTP (albo, gdy żaden serwer nie odpowiada, średnim DT dekodowań) i koryguje do 3 sekund dla odbioru i nadawania, nie dotykając zegara Windows. Zob. «Zegar i okres» w rozdziale **Okno główne**.

## Log

- Po każdym zalogowanym QSO linia stanu informuje, że QSO zostało zapisane w logu (znak, pasmo i emisja).
- Częstotliwość RX w logu liczona z audio RX i pole **TX Frequency** w oknie logowania QSO: pomysły PA1HD dla QO-100.
- Okno logu jest odświeżane po każdym QSO.

## SDR, nasłuch szerokopasmowy, cluster i samoloty

- **KiwiSDR** (I/Q i audio) i **SpyServer**: odbiorniki sieciowe, tylko odbiór.
- Zakładka **DX alerts** (alarmy DX) w szerokopasmowym nasłuchu KF: jeden wiersz na każdy DX do zawołania, z pasmami i emisjami, na których jest słyszany.
- **Podwójny nasłuch SDR + radio** z poprawnymi licznikami i hamulcem dla odległych odbiorników.
- **ExtIO tej samej architektury co program**: 64-bitowy NBMODES (x64) wczytuje 64-bitowe DLL ExtIO, 32-bitowy NBMODES (x86) wczytuje 32-bitowe DLL ExtIO (prawie wszystkie zrobione dla HDSDR). DLL o złej architekturze daje jasny komunikat: zainstaluj NBMODES o tej samej architekturze co DLL.
- Okno **Telnet cluster** z tekstem serwera i okno **Aircraft data** (dane samolotów) z każdą wymianą danych z airplanes.live, VHF e Superiori i OpenSky.
- Drugi kanał i kanały szerokie w osobnym wątku: przy czterech kanałach lub więcej około jedną czwartą mniej CPU.

## Rotor i okno «Station»

- **☰ › Narzędzia › Station (rotator, power, SWR)…** (stacja: rotor, moc, SWR): rotor (Turn, Stop, To DX, Long path) i miernik mocy z radia w jednym oknie.
- **Rotor na gorące punkty A/B** w emisjach meteor scatter, ze stroną wybraną na początku skedu.

## Makra jak w MSHV

Makra Tx1–Tx7 jak w MSHV, także dla MSK144, FT8, FT4, Q65 i JT65, są w zakładce **Makra TX** w Ustawieniach; **☰ › Narzędzia › MS macros (as MSHV)…** (makra MS jak w MSHV) otwiera tę zakładkę. Domyślne makra dają te same wiadomości co wcześniej.

## Pamięć na komputerach z małą ilością RAM

- **Wodospad i karta graficzna**: przy niektórych kartach graficznych wodospad rysowany przez GPU zajmował coraz więcej pamięci. Teraz NBMODES to zauważa, przenosi rysowanie na procesor i informuje o tym w linii stanu. Przy **☰ › Widok › Wygląd › Rysowanie wodospadu i widma › Automatycznie (GPU, jeśli odpowiedni)** po 7 dniach znowu próbuje GPU; przy **Zawsze przez GPU** zostaje na GPU.
- **Historia paneli**: na komputerach z 4 GB RAM lub mniej panele dekodowań zachowują ostatnie 1000 linii (do 1.13 było 2000; w wersji 32-bitowej z ponad 4 GB jest 2000), więc pamięć nie rośnie w długich sesjach.
- **Szybszy CALL3.TXT**: jest wczytywany w ułamku sekundy, późna faza nie trzyma w pamięci jego drugiej kopii, a plik jest zapisywany najwyżej raz na godzinę i przy zamknięciu.

## Zamykanie, zawieszenia i logi

- **Koniec z zawieszaniem przy zamykaniu**: na radio czeka najwyżej 10 sekund, a CALL3.TXT jest zapisywany w tle; NBMODES zamyka się, nawet jeśli radio lub jakieś połączenie nie odpowiada.
- **Ostrzeżenie o zawieszeniu**: jeśli NBMODES pozostaje zamrożony przez 60 sekund, okno «NBMODES is not responding» (NBMODES nie odpowiada) mówi o tym i przygotowuje na Pulpicie plik zip wsparcia do wysłania IC8TEM. Możesz wybrać **Wait** (czekaj) albo **Zamknij**.
- **«Preparing the callsign list…»** (przygotowanie listy znaków…): ta linia pojawia się w linii stanu, gdy NBMODES ponownie wczytuje listę znaków, żeby nie wyglądało na zamrożony.
- **Szczegółowe logi**: zachowywane jest ostatnie 30 dni, starsze usuwają się same.

## Bezpieczniejsze aktualizacje i zapisane pliki

- **Aktualizacje z potwierdzeniem**: tylko oficjalne wersje, bez tworzenia tokenu, nigdy podczas nadawania, jedna pobrana kopia, kopia zapasowa przed instalacją i powrót do poprzedniej wersji, jeśli coś pójdzie źle.
- **Czyszczenie zapisanych plików**: «Usuwaj zapisane pliki po 30 dniach» i «Zachowuj zapisane pliki WAV» usuwają tylko pliki o nazwach, które nadaje im program; wcześniej pierwsza opcja usuwała wszystkie stare pliki w folderze.
- **Sprawdzanie aktualizacji najwyżej raz dziennie**: NBMODES nie pyta GitHuba przy każdym uruchomieniu; **Sprawdź teraz** zawsze sprawdza od razu.
- **Ekran startowy**: jeśli zaznaczyłeś **Do not show this again** (nie pokazuj więcej), pojawia się znowu jeden raz przy każdej nowej wersji; pole teraz zawsze przyjmuje kliknięcie.

## Ostatnie dodatki w 1.11.0

- **Na komputerach, które nie nadążają** (pozycja 490): pierwsze dekodowanie sięga do 3000 Hz zamiast 4000, potem zmniejszane są cykle i czułość; gdy komputer znów ma zapas, sam wraca do 4000 Hz. Zob. sekcję «Wolne komputery» w rozdziale **Dekodowanie**.
- **Widok JTDX** (pozycja 500): przy przyciskach **Wyszukaj** i **Dodaj** czytasz azymut i odległość DX-a (**Az** i **km**; w emisjach MS także **HOT** i **El**), jak w JTDX. Przyciski Tx1–Tx6 można odczytać także przy wąskim oknie, a osobne okno **Stan i dekodowanie** otwiera się obok głównego.
- **Widok kompaktowy: «Kto mnie odbiera»** (pozycja 503): przy wyłączonym Multi Answer jego karta pokazuje **Kto mnie odbiera**: ostatnie stacje, które Cię odebrały według PSK Reporter (znak, dB, odległość, ile minut temu); «recent/far» (ostatnie/dalekie) zmienia kolejność, a ⧉ otwiera pełną listę, która jest także w **Okna › Stacje, które mnie odbierają (PSK Reporter)**.
- **Koniec z czerwonym i niebieskim podświetleniem** (pozycja 502): czerwone (znak DX-a) i niebieskie (lokator DX-a) podświetlenie odziedziczone z WSJT-X Improved zniknęło ze wszystkich widoków; dwa pola zniknęły też z Ustawień.
- **Multi Answer** (pozycja 499): stacja wzięta z kolejki, która nigdy nie odpowiada, jest porzucana po 3 wywołaniach; ta, która już odpowiedziała, podlega ustawieniu «Prób na slot przed jego opuszczeniem». Jeśli woła ponownie, wraca do kolejki. Jeśli pasmo zmienisz pokrętłem radia, Multi Answer i Polowanie W&P+ zatrzymują się.
- **FT-847** (pozycja 504): zaznacz **Odczytuj i wyświetlaj PWR oraz SWR** (Ustawienia › Radio) i ustaw w radiu przycisk METER na PO: w TX NBMODES pokazuje moc jak JTDX (orientacyjne waty). Mocy FT-847 nie można ustawić przez CAT: zamiast suwaka **Moc** jest napis «Moc: w radiu».
- **Port CAT** (pozycja 499): jeśli port COM do CAT znika, program łączy się ponownie sam, gdy wróci (TX zostaje wyłączony). Błędną emisję radia NBMODES poprawia sam (pozycja 497). **Test CAT** w kopii tylko do nasłuchu pozostaje czerwony («Radio już w użyciu») (pozycja 491).
- **Pomoc i pierwsze uruchomienie** (pozycja 491): **Pomoc › Pokaż ponownie ekran startowy**; przy pierwszym uruchomieniu nowej wersji pojawia się małe okno z nowościami i przyciskiem **Otwórz podręcznik**, tylko raz; drugi wyświetlacz MS ma własne ustawienia; import z JTDX przenosi także włączanie i wyłączanie radia (RigPower); zip dla wsparcia nazywa się `NBMODES-support-…zip`.
- **Zawieszenie podczas nadawania** (pozycja 494): jeśli NBMODES zawiesi się podczas nadawania na dłużej niż 15 sekund, sam zwalnia PTT i audio oraz wyłącza Włącz TX: nadawanie nie rusza ponownie, dopóki znów go nie włączysz.
- **Dysk** (pozycja 494): szczegółowe logi razem nie przekraczają 200 MB; gdy na dysku jest mniej niż 500 MB wolnego miejsca, NBMODES usuwa zapisane pliki WAV starsze niż jeden dzień (nigdy te z ostatniego dnia).
- **Audio i tryb uśpienia** (pozycja 495): zatrzymane audio: ostrzeżenie po 5 s i nowa próba; po trybie uśpienia wyłącza Włącz TX i łączy ponownie radio i audio (korekta zegara nie jest trybem uśpienia); port UDP już zajęty: okno proponuje nowe porty albo szuka innych.
- **Samonaprawa** (pozycja 496): dekoder, który się zamknie, startuje sam ponownie; zablokowany log ADIF: plik zapasowy i nowa próba; okna poza ekranem wracają na ekran. Jeśli antywirus umieści w kwarantannie dekoder lub jedną z jego DLL, NBMODES się nie zamyka: ostrzeżenie mówi, którego pliku brakuje i jak go przywrócić (albo zainstalować program od nowa), z przyciskiem **Ponów**; dopóki pliku brak, stały czerwony napis o tym przypomina, a kliknięcie go otwiera ostrzeżenie ponownie.
- **Pamięć, ALL.TXT, duplikaty, .ini** (pozycje 497 i 499): wersja 32-bitowa z małą pamięcią zwalnia jej część i ostrzega raz; ALL.TXT to jeden plik na miesiąc; zdublowane QSO jest mimo to zapisywane, z ostrzeżeniem; uszkodzony .ini z ustawieniami jest sam zastępowany kopią zapasową.
- **Testy (`--test-mode`)** (pozycja 492): NBMODES nie pobiera niczego z internetu (CALL3, LoTW, cty.dat, Hamlib, próbki, kalendarz DXpedycji). Nauczone lokatory trafiają do `CALL3-in-attesa.txt`, a przy zamykaniu do CALL3.TXT; CALL3.TXT ze zdublowanymi blokami na końcu czyści się sam bez utraty wpisów; wpisy ręczne, stałe i z clustera nie zmieniają się już razem ze spotami.

### Używanie JTAlert z NBMODES-IC8TEM

JTAlert nie zna jeszcze NBMODES-IC8TEM z nazwy: przy starcie szuka WSJT-X (`wsjtx.exe`) i bierze port UDP z jego ustawień. Dlatego uruchom raz WSJT-X, przed NBMODES.

1. W WSJT-X, Settings › Reporting, zapisz adres i port «UDP Server» (zwykle `127.0.0.1` i `2237`); zostaw włączone «Accept UDP requests».
2. W NBMODES, na tej samej karcie (Ustawienia › Raportowanie): **ten sam adres i ten sam port**, włączone «Akceptuj żądania UDP» i włączone «Przedstawiaj się jako WSJT-X przez UDP». Zamknij NBMODES.
3. Uruchom WSJT-X, potem JTAlert; poczekaj, aż się podłączy.
4. Zamknij WSJT-X; **JTAlert zostaw uruchomiony**.
5. Otwórz NBMODES: po kilku sekundach JTAlert odbiera dekodowania, alerty i zalogowane QSO, a dwuklik na znaku w JTAlert odpowiada na niego w NBMODES.

Nigdy nie uruchamiaj WSJT-X i NBMODES razem na tym samym porcie UDP ani z tym samym radiem. Port musi być taki sam w obu programach, a JTAlert czyta go tylko przy starcie: jeśli go zmienisz, zamknij wszystko i uruchom od nowa. Jeśli uruchomisz JTAlert ponownie, powtórz kroki 3-5. Zostaw włączone «Przedstawiaj się jako WSJT-X przez UDP». Z `--rig-name` użyj tej samej nazwy w obu. JTAlert 2.100 i nowsze nie działają w Windows 7 ani 8.

## Podziękowania za tę wersję

Dziękujemy autorom pomysłów filtrów **NB2** (NR0V, LZ2HV, DL2FW) i **ZAP** (K1JT i WSJT Development Group), PA1HD za pomysły dla QO-100 oraz testerom, którzy wypróbowali tę wersję: IK0LYL, IZ1DNQ, IU1MJS, IW1ACL, IV3DXW, IK3BNO, IZ0BTV, IK5AEQ, IK3JLT, IC8FAX, IZ7AUH, IT9RWB, IW1DQS, IZ0JNY i innym. Testerzy są wymienieni także w rozdziale **Podziękowania**.

# Co nowego w 1.5.0

- **Widok MSHV** (*Widok › Układ okna głównego › Widok MSHV*): jedno okno jak w MSHV, z wyświetlaczem MS w środku (bieżący i poprzedni okres, Tone/Contrast, 2D/1D, D1/D2, Speed, Start i Band, Save 1/Save 2, ZAP, NB2) oraz Aktywnością pasma i Częstotliwością RX obok siebie. To samo menu przywraca widok normalny lub kompaktowy.
- **Icom LAN**: nowe radio «Icom LAN» w *Ustawienia › Radio*: CAT, PTT i audio 48 kHz przez kabel sieciowy, bez karty dźwiękowej i kabla USB; użytkownik i hasło w systemowym magazynie kluczy, model wykrywany automatycznie. *Jeszcze nie testowane z prawdziwym radiem.*
- **Jedno okno Filtry**: zakładka Filtry z WSJT-X jest teraz częścią okna Filtry NBMODES; słowa kluczowe i znaki do ukrycia są w jednym polu.
- **Meteor scatter**: Fast Graph to teraz *Widok › Widok meteor scatter*; wyświetlacz nie powiększa już wybranego pingu, ma suwak «Poziom białej linii» (±20 dB) i nie ma panelu «Dekody pingów». W MSK144/FSK441 przycisk TX ma napis «TX 1st/odd» / «TX 2nd/even». Dekodowanie po kliknięciu na wyświetlaczu działa osobno i nie zawiesza już okna.
- **MSK144**: każdy ping trafia od razu do obu dekoderów, WSJT-X i MSHV, i od razu pojawia się w Aktywności pasma; w emisjach meteor scatter żaden filtr nie usuwa linii; «Automatycznie» zawsze używa obu dekoderów.
- **Nowy czat KST**: lista rozwijana pokoi, filtry według odległości, «Do mnie», «Tylko QRV w tym trybie», «Ukryj zrobione»; wiadomości w zwartej tabeli i przyciski do znaku DX, Sked?, QRV tutaj, rotora i aircraft scatter.
- **Dekodowania jak w JTDX 2.2.160**: domyślne kolory wzięte z JTDX; w liniach CQ/73 tło kończy się na kropce; w kolorowych liniach tekst jest czarny na jasnym tle i biały na ciemnym, także po zmianie motywu. Gdy w okresie nie pojawia się żadna linia, jego szara linia nie zostaje: zastępuje ją linia następnego okresu.
- **Menu**: «FT8 Activity» bez dnia tygodnia; «Kompensacja AGC FT8» zaraz pod «Ogranicz fałszywe dekodowania»; oba testy porównawcze w *Narzędzia › Testy i porównania*; przetłumaczone nazwy motywów.
- **Szczegółowy log**: plik zachowuje tylko ostatni dzień, reszta trafia do archiwum (*Plik › Szczegółowy dziennik*).
- **EME i stanowisko testowe**: Doppler porównany z MSHV-IC8TEM i z niezależnym obliczeniem (NBMODES liczy poprawnie aż do 10 GHz); Q65-60D i Echo sprawdzone na symulowanych sygnałach; porównanie LDPC(128,90) z LDPC(174,91) w `docs/LDPC-128-90-vs-174-91.md`.
- **Linux**: zostaje tylko pakiet x86_64.

# Co nowego w 1.4.1 i 1.4.2

- **Dekodowania w stylu JTDX**: dodatnie i ujemne DT są w tej samej kolumnie; znak z kropką LoTW jest zaraz po szarej linii okresu; potem kraj i znacznik a priori (a1…a9, (L)). Coś nowego (DXCC, lokator, prefiks, znak) koloruje tło całej linii, pogrubionej.
- **Widok kompaktowy**: częstotliwość, zegar i «TX 00/30» tylko w górnym pasku; sześć dużych przycisków w siatce 2×3; wąskie Tx1–Tx6 z Vol RX, AGC, Vol TX i poziomem w kolumnie po ich prawej stronie; przycisk **Filtry** obok «TX 00/30» (klik = filtry wł./wył., zielony = włączone; prawy przycisk = okno filtrów).
- **Widok normalny**: gdy obok dużych przycisków brakuje miejsca, głośności przechodzą do kolumny po prawej stronie Tx1–Tx6. Mniejsze duże przyciski (10 pt) i węższe marginesy boczne.
- **Motyw «Lila»** (mauve) w *Widok › Motyw*.
- **FT8 jak w JTDX 2.2.160**: kompensacja AGC (*Dekoduj › Kompensacja AGC FT8*, domyślnie wyłączona: włączaj ją tylko przy włączonym AGC radia) i automatyczne centrowanie DT.
- **Multi Answer**: gdy RR73 jest więcej niż slotów, logowane są tylko QSO, których RR73 naprawdę idzie w eter.
- **CALL3.TXT**: jeden plik z 1 324 009 znakami (pobrane źródła, stałe lokatory z logów IC8TEM, vhf.csv, call3 z JTDX) i cluster **DM4X**, który poprawia lokatory deklarowane przez stacje.
- **FT8 Activity**: dzień i godzina w UTC, wyciąg ADIF do wysłania na koniec wieczoru lub przy zamykaniu programu, lokator z porównania kilku źródeł (zob. rozdział o FT8 Activity).
- **Szerokopasmowy nasłuch**: pole częstotliwości przyjmuje też «7.074.000», «14074 kHz», «28.074FT4» i mówi, czego nie zrozumiało.
- **EME**: Tx Shift do ±999,999 MHz w krokach co 1 kHz, z rzeczywistą częstotliwością TX.
- **Linux**: pakiety dla Arch Linux ARM (aarch64) i Arch/Manjaro/EndeavourOS (x86_64), instalator (`sudo pacman -U …`) albo archiwum do używania bez instalacji (`./nbmodes.sh`).

# Instalacja i pierwsze uruchomienie

## Instalacja

1. Uruchom instalator `NBMODES-IC8TEM-1.19.0-windows-x64-setup.exe` (64-bitowy Windows) albo `…-windows-x86-setup.exe` (32-bitowy Windows) i postępuj zgodnie z krokami. NBMODES instaluje się obok WSJT-X i JTDX, nie dotykając ich: foldery, ustawienia i logi są osobne. Jeśli masz 1.9.0 lub 1.10.0, przeczytaj «Jak przejść na 1.11.0».
2. Instalator nie zawiera API SDRplay ani DLL Icoma dla ExtIO: jeśli ich potrzebujesz, pobierz je ze stron producentów.
3. Przy pierwszym uruchomieniu działa **automatyczny test odbiorczy**: sprawdza audio, CAT, dekoder na testowych plikach WAV, foldery i sieć, a wynik zapisuje w szczegółowym logu (linie `COLLAUDO`). Nigdy nie nadaje.

## Ekran startowy i okno główne przy pierwszym uruchomieniu

Podczas uruchamiania NBMODES pojawia się **ekran startowy**. Jeśli zaznaczysz **Do not show this again** (nie pokazuj więcej), nie zobaczysz go już, ale od wersji 1.11.0 pojawia się znowu **jeden raz przy każdej nowej wersji**. Przy pierwszym uruchomieniu okno główne otwiera się **zmaksymalizowane**; potem otwiera się takie, jakie było przy zamknięciu.

## Pierwsze uruchomienie z przewodnikiem

Przy pierwszym uruchomieniu okno proponuje krok po kroku:

- **import ustawień** z WSJT-X, JTDX lub MSHV (**Plik › Importuj ustawienia z WSJT-X / JTDX / MSHV…**). Pliki innych programów są tylko czytane: widzisz podgląd, a ustawienia zaczynają działać po naciśnięciu OK. Z JTDX przenosi też kolory (jasne i ciemne), filtry wiadomości, listy Poszukiwane, alarmy i lokator do 8 znaków, poszukiwane kraje (także jednostki WAE, takie jak IT9 Sycylia), filtry JTDX ukrywające znaki lub kraje (tylko jeśli były włączone w JTDX: znaki trafiają do Ignore List, kraje do filtrów DXCC), **Hide partially transmitted messages** (ukryj częściowo nadane wiadomości) i liczbę przebiegów FT8; haseł i tokenów nigdy nie przenosi;
- **import logu** z QLog, Log4OM, CQRLOG lub z pliku ADIF (**Plik › Log › Importuj QSO**). Oryginalny log nigdy nie jest zmieniany;
- sprawdzenie **znaku, lokatora i karty dźwiękowej**. Jeśli brakuje karty dźwiękowej, od razu pojawia się ostrzeżenie.

Aby zrobić wszystko od nowa, użyj **Plik › Konfiguracja z przewodnikiem…**, która przechodzi przez te same kroki.

## Profile stacji

Jeśli używasz kilku radiostacji lub stanowisk, każda konfiguracja WSJT-X jest **profilem**. Menu **☰ › Profile** je wymienia: aktywny jest zaznaczony, inne włącza się jednym kliknięciem (radio, audio i wszystkie ustawienia profilu zmieniają się razem).

**Podprofile dla znaku** to coś innego: zmieniają tylko znak i lokator (na przykład IC8TEM w domu i IC8TEM/P w terenie), a dekodowania zostają. W widoku normalnym i JTDX wybierasz je **przełącznikiem profilu** w niebieskim pasku u góry, zaraz po tytule: jego menu wymienia profile (aktywny jest zaznaczony) z pozycjami **New profile…** (nowy profil), **Edit this profile…** (edytuj ten profil) i **Delete this profile…** (usuń ten profil), a **«+»** obok tworzy nowy. Jeśli niebieski pasek jest za wąski (okno węższe niż około 900 pikseli), zamiast przełącznika pojawia się na dole przycisk z nazwą profilu; w widoku kompaktowym i MSHV ten przycisk jest w dolnym pasku. Zmiana jest odrzucana, gdy nadajesz lub masz QSO w połowie.

# Okno główne

## Obszary okna

- **Aktywność pasma** (po lewej): wszystkie dekodowania okresu.
- **Częstotliwość RX**: linie na Twojej częstotliwości odbioru i bieżącego QSO.
- **Karta poleceń**: wiadomości Tx1–Tx6, częstotliwość, zegar, duże przyciski (Włącz TX, Zatrzymaj TX, Monitor, Strojenie), głośności RX i TX.
- **Prawa kolumna**: zwijane karty **Stan**, **Kolejki i listy**, **Dekoduj**, FT8 Activity i Filtry. Przeciągnij pasek na krawędzi, aby ją poszerzyć lub zwęzić; dwuklik przywraca szerokość automatyczną.
- **Przyciski emisji i pasm**: u góry albo po prawej w kolumnie (**Widok › Pasma i tryby po prawej**). W **Widok › Przyciski trybów i pasm…** wybierasz, które przyciski pokazać. Jeśli wiersze się nie mieszczą albo gdy **Widok › Show the Mode and Band rows** (pokaż wiersze emisji i pasm) jest wyłączone, **Emisja** i **Pasmo** stają się listami rozwijanymi w niebieskim pasku u góry (*Ustawienia › Różne › Mode and Band rows:* Automatyczny / Always shown / Always hidden; Automatyczny ukrywa wiersze, gdy okno ma mniej niż 1100 pikseli szerokości).
- **Widmo**: domyślnie pokazuje 0–3000 Hz; dekodowanie i tak sięga co najmniej 4000 Hz (także późna faza i drugi kanał SDR; dolna granica idzie za polem **Początek**).

## Układ automatyczny i małe ekrany

**Widok › Układ okna głównego** oferuje trzy wybory:

- **Automatyczny**: NBMODES wybiera układ według szerokości i wysokości okna;
- **Aktywność pasma na całą wysokość**: dekodowania po lewej na całą wysokość, polecenia po prawej;
- **Klasyczny**: układ WSJT-X.

W tym samym menu, w części «Widok», wybierasz widok: **Widok normalny**, **Widok kompaktowy**, **Widok MSHV** lub **Widok JTDX**. Od wersji 1.11.0 polecenia są takie same w każdym widoku; włączone polecenie, którego widok nie pokazuje, jest wymienione jako «**⚠ Active, not shown here: …**» (aktywne, tu niewidoczne).

**Widok JTDX** wygląda jak w JTDX: Aktywność pasma po lewej na całą wysokość, polecenia nad i pod Częstotliwością RX, z wąskimi przyciskami. Od 1.12.0 nie ma już układów z trzema i z dwiema kolumnami.

Jeśli wybrany układ nie mieści się w oknie, NBMODES używa najbliższego, który się mieści, i zapisuje to w logu (linia «Disposizione finestra»).

### Widok kompaktowy (dwa NBMODES obok siebie)

**Widok › Widok kompaktowy** (Ctrl+Shift+P) służy do trzymania dwóch NBMODES obok siebie na ekranie 1920×1080, na przykład po jednym na radiostację. Zamiast paska menu i przycisków jest jeden wiersz:

- **☰** otwiera menu, takie samo jak w każdym widoku (także Ctrl+Shift+M), z **Automation** (automatyzacja) na samej górze;
- **nazwa instancji** (podana z `-r`, na przykład `nbmodes.exe -r "IC-9700"`) w jej kolorze; kolor jest też górną krawędzią wiersza i zmienia się go w **Widok › Kolor instancji…**;
- listy rozwijane **Pasmo** i **Emisja**, potem częstotliwość, czas UTC, okres TX, poziom audio i stan CAT.

Aktywność pasma zajmuje całą wysokość po lewej; po prawej zostają Częstotliwość RX, karta poleceń i pod nią **Multi Answer** (wyłączone: mała karta z przyciskiem **Włącz**); przy wyłączonym Multi Answer jest pole **Commands** (polecenia) z poleceniami karty, a pod przyciskami zawsze **Vol RX**, **Gł. TX** i **Stała częstotliwość TX**. Karty Stan, Kolejki i listy oraz Dekoduj, legenda i przyciski znikają. W WSPR kolumna kart zostaje. Naciśnij ponownie Ctrl+Shift+P, aby wrócić do pełnego okna.

Na ekranach mniejszych niż 1600×900 w **Ustawienia › Ogólne › Ekran** jest pozycja **Mały ekran**: cieńsze przyciski i pola oraz czcionka MS Shell Dlg 2 o rozmiarze 8 punktów. Przy **Automatyczny** program decyduje przy starcie.

## Karta Stan

Karta **Stan** pokazuje w siatce: radio i CAT, TX, moc i SWR, bieżącą aktywność, ostatnią transmisję, Doppler, sieć, audio, zużycie RAM i CPU. Jeśli radio nie odpowiada, jeśli audio brakuje dłużej niż 10 sekund albo CAT gubi odpowiedzi, ostrzeżenie pojawia się tutaj, a nie w okienku.

## Zegar i okres

- Duży **zegar UTC** pokazuje czas komputera. Odchyłka od serwera NTP («NTP +0.03 s», domyślnie `pool.ntp.org`, zmienia się prawym przyciskiem) jest w pasku na dole po prawej i powyżej ±0,5 s robi się czerwona.
- **Automatyczna korekta zegara** (od wersji 1.11.0): NBMODES mierzy zegar serwerem NTP (albo, gdy żaden serwer nie odpowiada od ponad 30 minut, średnim DT dekodowań FT8/FT4) i **sam go koryguje** do ±3 s, jeden krok na okres, nigdy podczas nadawania ani strojenia. Przesuwa tylko własne okresy (odbiór, nadawanie, czas UTC dekodowań); zegar Windows nie jest dotykany. Korekta nie jest zapisywana. Małe okno w prawym górnym rogu okna głównego ostrzega, niczego nie blokując, na przykład «⚠ Clock ahead 0.72 s (NTP)», z przyciskami **Correct … s** (koryguj … s) i **Remove correction** (usuń korektę) oraz polem **Koryguj automatycznie**. Jeśli zegar różni się o więcej niż 3 s, prosi o poprawienie czasu Windows (*Ustawienia › Data i godzina › Synchronizuj teraz*).
- **Prawy przycisk na odchyłce NTP** w dolnym pasku: **Koryguj automatycznie** (domyślnie włączone; po wyłączeniu NBMODES tylko ostrzega), **Remove correction (… s)** (usuń korektę) i **Serwer NTP...**, aby wybrać inny serwer.
- **Pasek okresu** jest zielony w Twoim okresie, szary podczas odbioru i czerwony podczas nadawania.
- Pole **TX 15/45** (lub 00/30) mówi, w której połowie minuty nadajesz.

## Częstotliwość: kliknięcia i kółko

Na częstotliwości (QRG) możesz:

- **kliknąć lewym przyciskiem cyfrę**, aby ją zmniejszyć, i **prawym**, aby ją zwiększyć, jak w JTDX;
- używać **kółka** myszy bez klikania: nad cyfrą zmienia tę cyfrę, gdzie indziej przesuwa o ±1 kHz. Częstotliwość idzie do radia 150 ms po ostatnim kroku. Podczas nadawania kółko nic nie robi.

# Ustawienia

Otwiera się je przez **Plik › Ustawienia...** lub **F2**. Jeśli otworzysz je podczas odbioru, otwarcie czeka na koniec okresu: nie tracisz dekodowań. Na małych ekranach okno zostaje w obrębie ekranu, a każda strona się przewija.

> **Kółko na polach.** Pole liczbowe lub lista rozwijana zmienia wartość kółkiem **dopiero po kliknięciu w pole**. Bez kliknięcia kółko przewija stronę: nic nie zmienia się przypadkiem.

## Radio (CAT)

- Wybierz radio, port i prędkość jak w WSJT-X. Dla radiostacji SDR jest **TCI** (ExpertSDR, SunSDR i zgodne), z audio RX i TX przez TCI bez ponownego uruchamiania.
- **Wyszukiwanie CAT**: jeśli nie wiesz, jakich ustawień użyć, automatyczne wyszukiwanie próbuje port, prędkość, handshake i RTS. Nigdy nie nadaje. Uruchamia się też z okienka błędu radia.
- **Split**: «Radio» albo «Fake It». Jeśli ExpertSDR sam włącza split z powrotem, NBMODES znowu go wyłącza.
- **Przesunięcia transwerterów**: w **Ustawienia › Częstotliwości**, dla każdego pasma, z osobnymi przesunięciami RX i TX (kolumna *Offset TX*; puste = jak RX).
- Jeśli pasmo jest **odrzucone przez radio** (na przykład 144 MHz w radiu tylko KF), od razu pojawia się ostrzeżenie, a częstotliwość pozostaje edytowalna.
- **Pojedyncze błędy CI-V** (IC-7300 i podobne): Hamlib próbuje trzy razy, zanim zamknie sterowanie. Rada: *CI-V Transceive* wyłączone i żaden inny program na tym samym porcie CI-V.
- **Radio power** (zasilanie radia): **☰ › Narzędzia › Radio power** włącza i wyłącza radio, jak w JTDX (dwa pola w *Ustawienia › Radio*).
- Przy splicie **«Fake It»** VFO B pozostawione z innego użycia nie jest już brane jako częstotliwość nadawania.
- **Radio nie odpowiada** (od wersji 1.11.0): czerwona ramka «Błąd sterowania radiem» ma linki **Ustawienia**, **Znajdź ustawienia CAT…** i **Szczegóły** (ostatnie komunikaty Hamlib). Jeśli radio nie odpowiada od 45 sekund (połączenie utknęło w sterowniku jego portu), ostrzeżenie każe odłączyć na kilka sekund kabel USB radia (albo wyłączyć i włączyć radio); NBMODES sam łączy się ponownie co 5 s, po pierwszej minucie co 30 s, a nadawanie zostaje wyłączone, dopóki go znowu nie włączysz.
- **TCI** (od wersji 1.11.0): jeśli program SDR przestaje odpowiadać przy wciąż otwartym połączeniu, NBMODES po 10 sekundach ponownie prosi o audio RX, a po 20 sekundach bez oznak życia zamyka połączenie i co 5 sekund sam łączy się ponownie, nigdy podczas nadawania. Mówi o tym ramka «TCI connection lost» (utracono połączenie TCI); dopóki połączenie nie wróci, nic nie jest nadawane.
- **Zamykanie i zawieszona kopia**: przy zamykaniu NBMODES czeka na radio najwyżej 10 sekund. Jeśli przy następnym uruchomieniu poprzednia kopia nadal jest zawieszona, przycisk **Close the stuck copy and start normally** (zamknij zawieszoną kopię i uruchom normalnie) ją zamyka.

### Kilka programów na tym samym radiu

NBMODES oferuje **serwer rigctld** (127.0.0.1:4532) i **serwer TCI** (ws://127.0.0.1:41001) dla innych programów: **Narzędzia › Serwery dla innych programów**. To lepsze niż rozdzielacz portu: jeśli NBMODES widzi na swoim porcie CAT odpowiedzi przeznaczone dla innego programu, informuje o tym w karcie Stan («CAT: missing replies»).

**Dwa NBMODES na tym samym radiu: tylko nasłuch** (od wersji 1.11.0). Jeśli otworzysz drugi NBMODES z tym samym radiem (ten sam port COM albo ten sam adres TCI, port i odbiornik), pojawia się ramka «Radio already in use» (radio już w użyciu), a druga kopia startuje **bez CAT, tylko w nasłuchu**: odbiera audio (przy audio TCI nawet tego nie), nie steruje radiem i nie nadaje; Włącz TX, Strojenie i CQ są szare. Twoje ustawienia się nie zmieniają: aby sterować radiem z tej kopii, zamknij drugi NBMODES i uruchom ją ponownie. Nie dotyczy to rigctld, Omni-Rig, DX Lab, HRD i FLRig, które już dzielą radio; RX1 i RX2 tego samego radia TCI nie blokują się nawzajem.

## Audio

Jak w WSJT-X. Dodatkowo karta Stan ma wskaźnik poziomu wejścia i zgłasza brak audio. Głośności **Vol RX** i **Vol TX** są w wierszu dużych przycisków; wartość w dB można wpisać ręcznie. **Vol RX**, **Gł. TX**, AGC i Moc zmieniają się kółkiem myszy dopiero po kliknięciu suwaka.

## Ogólne: auto sekwencja

- **Watchdog TX**: minuty nadawania bez ingerencji, po których TX się zatrzymuje. Ta sama wartość jest też w oknie głównym.
- **Powtórzenia bez odpowiedzi** i **potem CQ**: po ilu nadaniach tej samej wiadomości bez odpowiedzi auto sekwencja się poddaje (domyślnie 4, 0 = nigdy). Przy wyłączonym *potem CQ* (domyślnie) nadawanie się zatrzymuje (Włącz TX wyłączone, znak DX zostaje); przy włączonym *potem CQ* znak DX jest kasowany, a program wraca do CQ. Działa przy włączonym *Auto sekwencja*, nie z Multi Answer, Fox/Hound i w zawodach.
- **Allow TX on the same frequency as the DX** (pozwól nadawać na tej samej częstotliwości co DX; ramka **Zachowanie**, domyślnie włączone): w FT8/FT4, jeśli wołasz DX na jego częstotliwości, a on odpowiada komuś innemu, TX trwa dalej. Wyłączone: TX się zatrzymuje, jak w WSJT-X i JTDX. Fox/Hound, zawody, Polowanie W&P+ i Multi Answer zachowują zatrzymanie.
- **MS: zrezygnuj po**: w losowych QSO meteor scatter (MSK144, FSK441, JTMS, ISCAT, JT6M), przy włączonym Auto, po ilu minutach bez pingu wołanej stacji program wraca do CQ (domyślnie 10, 0 = nigdy).
- **Filtrowanie logu** (pod danymi stacji): «Użyj bieżącego znaku» i «Filtruj log od daty/godziny». Dzięki nim tylko właściwe QSO liczą się jako «wcześniej zrobione».

## Log i LoTW

Użytkownicy LoTW: znak liczy się jako użytkownik LoTW, jeśli wysłał log mniej niż N dni temu **albo** po wybranej dacie. Znacznik LoTW na końcu linii włącza się w **Widok › Wygląd**.

# Dekodowanie

## FT8 i FT4 w trzech krokach

NBMODES dekoduje każdy okres FT8 w trzech chwilach:

1. **wczesne dekodowania** około 11,8 i 13,5 s, aby od razu widzieć silne sygnały;
2. **dekodowanie końcowe** około 14,7 s, które steruje auto sekwencją;
3. **późna faza** (*Dekoduj › Późna faza FT8/FT4*): w następnym okresie, w osobnym procesie, to samo audio czytają ponownie dekoder beta8 i MSHV. Znalezione tak linie mają **(L)** w kolumnie adnotacji i przechodzą przez filtr przeciw fałszywym dekodowaniom (format, ALLCALL7/CALL3, znaki słyszane w ostatniej godzinie).

Późna faza jest **automatyczna**: wyłącza się sama, gdy dekodowanie końcowe przychodzi późno albo komputer jest na granicy, i włącza się znowu, gdy wszystko wraca do normy. Linie `FASE TARDIVA` w logu mówią, co zrobiła. W testach dała około 4% więcej linii w FT8.

Późne linie można klikać jak inne. Jeśli późna linia jest odpowiedzią do Ciebie i przychodzi **w ciągu 3 sekund** od początku okresu (1,8 s w FT4), Multi Answer odpowiada od razu w tym okresie.

## Wolne komputery: przerzedzanie listy kandydatów

Jeśli dekodowanie nie nadąża, NBMODES odciąża je stopniowo (**Dekoduj › Wydajność PC**):

1. najpierw zmniejsza liczbę kandydatów FT8 do 60%, 40% i 25%, bez utraty linii;
2. potem obniża czułość i cykle, tylko jeśli nadal trzeba.

Przy **Przerzedzanie listy kandydatów (FT8): Automatyczny** robi wszystko sam; można to też ustawić na stałe albo wyłączyć. Linie `NBM decode load level` w logu mówią, na którym kroku jesteś.

## Dryft (od 144 MHz)

Na VHF i wyższych pasmach, gdy DX (albo sygnał w pobliżu Twojej częstotliwości RX) nie jest zdekodowany, NBMODES szuka **dryftu liniowego** do ±5 Hz/s (regulowanego od ±2 do ±6 w zakładce Dekoduj), koryguje go i próbuje ponownie. Linie odzyskane w ten sposób kończą się literą **d**. Metoda MadModem autorstwa IZ6NNH.

## Dekodowania a priori (AP) i filtr a priori

Dekodowania a priori (oznaczone a1…a9, q1…q3) są najsłabsze, ale też najbardziej narażone na błąd. **Filtr a priori** (**Widok › Test a priori**):

- wstrzymuje dekodowania AP słabsze niż próg (domyślnie −22 dB) i zapisuje je tylko w ALL.TXT;
- pokazuje je ze znacznikiem **[PSK]**, gdy nadawca jest aktywny w PSK Reporter w ostatnich 5 minutach, albo **[BIS]**, gdy ta sama wiadomość wraca w późniejszym okresie;
- **zawsze od razu pokazuje** wiadomości do Ciebie od stacji, z którą prowadzisz QSO.

Od 50 MHz w górę filtr jest domyślnie wyłączony (pole «Także od 50 MHz (6 m, 4 m, 2 m i wyżej)»). Okno testu pokazuje statystyki i pozwala ręcznie pokazać wstrzymane linie (znacznik **[MAN]**, nigdy nie przekazywane do auto sekwencji) albo zaufać nadawcy na czas sesji.

### Jak to działa, krok po kroku

Komunikat FT8 lub FT4 ma 77 bitów: 29 na pierwszy znak, 29 na drugi i 19 na resztę (raport, lokator, RR73 i typ komunikatu). Nadajnik dodaje 14 bitów kontrolnych i 83 korekcyjne: razem 174. Dekoder pracuje tak:

1. Najpierw próbuje bez pomocy. Jeśli się uda, wiersz pojawia się bez znacznika.
2. Jeśli nie, zakłada część komunikatu, na przykład oba znaki, jakby odebrał ją bezbłędnie, i szuka tylko reszty.
3. Sprawdza wynik: musi zgadzać się z sygnałem i z 14 bitami kontrolnymi. Jeśli nie, nic się nie pojawia. Kontrola może się jednak pomylić: przypadkiem przechodzi jedna próba na 16 384, a prób jest dużo. Stąd biorą się fałszywe wiersze.
4. Jeśli kontrola wypadnie dobrze, wiersz pojawia się ze znacznikiem użytej pomocy.

| AP | Bity założone | Bity do odczytania |
|---|---|---|
| **a1**, **a2** | 32 | 45 |
| **a3** | 61 | 16 |
| **a4**, **a5**, **a6** | 77 | żadne: sprawdza tylko, czy ten komunikat jest |

Według autorów WSJT-X AP daje do 4 dB zysku, przy nieco większej liczbie fałszywych dekodowań. **a7** i **a8** działają inaczej: porównują sygnał z listą pełnych komunikatów i zostawiają najbardziej podobny.

### Jakich pomocy próbuje w każdej chwili QSO

Zależy to od wybranego komunikatu (Tx1…Tx6), bo z niego dekoder wie, jakiej odpowiedzi oczekiwać:

| Wybrany komunikat | FT8, multithread | FT8, WSJT-X | FT4 |
|---|---|---|---|
| Tx6 (CQ) | a1, a2, a3 | a1, a2 | a1, a2 |
| Tx1, Tx2 | a1, a3 | a2, a3 | a2, a3 |
| Tx3 | a3, a4, a5, a6 | a3, a4, a5, a6 | a3, a6 |
| Tx4 | a2, a3, a4, a5, a6 | a3, a4, a5, a6 | a3, a6 |
| Tx5 (73) | a1, a2 | a1, a2, a3 | a1, a2, a3 |

a3, a4, a5 i a6 wymagają znaku DX w jego polu. a7, a8 i a9 mają własne zasady, podane w tabeli znaczników.

### Kiedy AP nie może pomóc

- **Pole DX puste lub błędne.** Puste: a3…a6 nie są próbowane. Błędne: dekoder szuka niewłaściwej stacji, a fałszywy wiersz miałby właśnie ten znak. Po QSO wyczyść pole.
- **Daleko od twojej częstotliwości.** a3…a6 są szukane tylko blisko twojej częstotliwości RX (w FT8 także TX): jeśli DX się przesunął, przesuń się też.
- **Włącz AP wyłączone** albo znaki złożone: z dekoderem WSJT-X niektóre pomoce nie są próbowane.

### Jak ocenić wiersz AP

Patrz na część **odczytaną**, nie założoną: w «IC8TEM K1ABC R-15 a3» dekoder odczytał tylko «R-15». Zaufaj, jeśli stacja już tam była, z podobną częstotliwością i DT, i jeśli to komunikat oczekiwany w tym miejscu QSO. Miej wątpliwości przy znaku nigdy niesłyszanym, lokatorze niepasującym do kraju lub dziwnym DT. W razie wątpliwości poczekaj jeszcze jeden okres: prawdziwy komunikat zwykle się powtarza, fałszywy prawie nigdy.

### Co oznacza każdy znacznik

Znacznik mówi, **co dekoder przyjął za znane**: tej części wiadomości nie odczytał z sygnału, tylko ją założył. Resztę («???») naprawdę odczytał. Im więcej części przyjętych za znane, tym więcej słabych sygnałów wychodzi, ale tym łatwiej o błędną linię.

W FT8 pracują dwa dekodery: **wielowątkowy** (domyślny, pochodzi z JTDX) i dekoder **WSJT-X** (przy wyłączonym wielowątkowym). Szukają tych samych rzeczy, z kilkoma różnicami opisanymi w tabeli. W przykładach Ty jesteś IC8TEM, a w polu znaku DX jest K1ABC (lokator FN42).

| Znacznik | Co przyjmuje za znane | Kiedy się pojawia | Na ile ufać, przykład |
|---|---|---|---|
| **a1** | «CQ ??? ???»: tylko to, że to CQ (w zawodach «CQ TEST», «CQ FD», «CQ RU», «CQ WW») | gdy wołasz CQ albo nie jesteś w QSO, i po Twoim 73; przy wielowątkowym także gdy wołasz DX-a albo wysyłasz raport do DX-a | dość: znak i lokator są odczytane z sygnału; sprawdź znak, którego nie znasz. `CQ K1ABC FN42 a1` |
| **a2** | «IC8TEM ??? ???»: Twój znak na początku | przy wielowątkowym tylko przez 2 minuty po Twoim nadawaniu; przy WSJT-X gdy wołasz CQ, wołasz DX-a, wysyłasz raport albo 73 | dość: ktoś woła Ciebie, ale znak tej stacji jest odczytany ze słabego sygnału: sprawdź go. `IC8TEM K1ABC FN42 a2` |
| **a3** | «IC8TEM K1ABC ???»: Twój znak i znak DX-a | w trakcie QSO, ze zwykłym znakiem (bez dziwnych `/`) w polu znaku DX, tylko blisko Twojej częstotliwości RX lub TX: do 5 Hz na KF, 15 Hz na 6 i 4 m, 50 Hz od 144 MHz w górę (przy WSJT-X zawsze 50 Hz) | dobrze: do odczytania zostaje tylko raport, R albo lokator. `IC8TEM K1ABC R-15 a3` |
| **a4** | cała wiadomość «IC8TEM K1ABC RRR» | po wysłaniu R i raportu (Tx3) albo RRR/RR73 (Tx4), w tej samej odległości od RX lub TX co a3 | dekoder sprawdza tylko, czy ta wiadomość tam jest: zwykle trafnie, ale na bardzo słabym sygnale może to być fałszywka. `IC8TEM K1ABC RRR a4` |
| **a5** | cała wiadomość «IC8TEM K1ABC 73» | jak a4 | jak a4. `IC8TEM K1ABC 73 a5` |
| **a6** | cała wiadomość «IC8TEM K1ABC RR73» | jak a4 | jak a4. `IC8TEM K1ABC RR73 a6` |
| **a7** | dwa znaki z linii zdekodowanej 30 s wcześniej (ten sam okres, parzysty lub nieparzysty), na tej samej częstotliwości i z tym samym DT. Dekoder próbuje wszystkich możliwych dalszych ciągów (raport, R i raport, RRR, RR73, 73, lokator) i zostawia najczytelniejszy; jeśli wcześniejsza linia była CQ, próbuje tylko tego samego CQ. Działa dla wszystkich stacji, nie tylko dla Twojego QSO | tylko FT8. Zwykle z późnej fazy (dekoder MSHV), jako «a7 (L)», także przy wyłączonym AP; w głównym dekoderze tylko przy wyłączonym wielowątkowym, przy włączonym AP i nie w Fox/Hound | średnio: jeśli stacja przestała nadawać albo zmieniła częstotliwość, może to być «duch» wcześniejszej linii. Dla filtra a priori jedna a7 nie potwierdza innej a7. `IK0NHT K1ABC RR73 a7` |
| **a8** | lista pełnych wiadomości między Tobą a DX-em: «IC8TEM K1ABC» samo albo z raportem (od −30 do +30), R i raport, RRR, RR73, 73 albo lokator, oraz «CQ K1ABC FN42» | tylko FT8, tylko na Twojej częstotliwości RX (±5 Hz), ze znakiem **i** lokatorem DX-a w polach, przy włączonym AP, nie w Fox/Hound, i tylko jeśli w tym okresie nie wyszła żadna linia w odległości do 3 Hz od Twojej częstotliwości RX | dekoder wybiera z listy wiadomość najbardziej podobną do sygnału. Pomaga zamknąć trudne QSO; ze znakiem «?» jest mało pewna. `IC8TEM K1ABC R-18 a8` |
| **a9** | inne pomoce dekodera wielowątkowego: CQ śledzonej stacji DX z jej lokatorem («CQ K1ABC FN42»), jej RR73 i 73 do kogokolwiek («??? K1ABC RR73»), także ze znakiem złożonym; wiadomości Twojego QSO oczekiwane blisko Twojej częstotliwości RX; pomoce w Hound. Także linie nasłuchu szerokopasmowego (MSHV) z typem AP 9 lub wyższym | FT8, dekoder wielowątkowy | najmniej pewna: zawsze ją sprawdź, zanim odpowiesz. `W1XYZ K1ABC RR73 a9` |
| **aN d** | jak aN (na przykład «a3 d»): linia odzyskana dzięki korekcji dryftu i znaleziona z tą pomocą a priori | FT8, odzyskiwanie dryftu (od 144 MHz), z włączonym AP | jak oznaczenie aN; filtr a priori wstrzymuje ją jak inne linie AP. `IC8TEM K1ABC -15 a3 d` |

W Q65 znacznik zaczyna się od **q**:

| Znacznik | Co przyjmuje za znane | Na ile ufać, przykład |
|---|---|---|
| **q0** | nic: zwykłe dekodowanie, nie a priori | jak linia bez znacznika. `CQ K1ABC FN42 q0` |
| **q1** | «CQ ??? ???» | jak a1. `CQ K1ABC FN42 q1` |
| **q2** | «IC8TEM ??? ???» | jak a2. `IC8TEM K1ABC FN42 q2` |
| **q3** | «IC8TEM K1ABC ???» albo lista pełnych wiadomości między Tobą a DX-em, jak a8 | jak a3 albo a8. `IC8TEM K1ABC -21 q3` |
| **q4** | «IC8TEM K1ABC RRR», po wysłaniu R i raportu | jak a4 (rzadka) |
| **q5** | lista z q3, z szukaniem także dryftu sygnału | jak a8 (rzadka) |

Cyfra po znaczniku Q65 liczy okresy zsumowane przez uśrednianie («q32» = q3 z 2 okresów). «#» na końcu oznacza, że stacja (w trybie Q65 pile-up) sygnalizuje, że odebrała ostatnie nadawanie swojego korespondenta. Filtr a priori traktuje q1…q5 jak a1…a9; q0 nie.

Inne znaki w tej samej kolumnie:

- **?** po wiadomości, szary tekst: dekodowanie AP niskiej jakości (w FT4 także linia znaleziona przez czuły silnik). a8 dostaje go, gdy podobieństwo do wybranej wiadomości jest słabe. a7 nigdy go nie ma.
- **(L)**: linia pochodzi z późnej fazy; może stać po znaczniku («a7 (L)»). Samo nie jest pomocą a priori.
- **d**: linia odzyskana dzięki korekcji dryftu (zob. «Dryft (od 144 MHz)»). Jeśli została znaleziona z pomocą a priori, oznaczenie stoi przed «d» («a3 d», zob. tabelę), a filtr a priori wstrzymuje ją jak inne linie AP.

W innych trybach: **FT4** ma tylko a1, a2, a3 i a6 (a3 i a6 tylko do 50 Hz od Twojej częstotliwości RX, bez AP w Fox/Hound); **FST4** ma a1, a2, a3 i a6; **JT65** z AP ma «aN», z jedną cyfrą więcej, gdy używa uśredniania. W Hound i w zawodach zawartość a1…a6 trochę się zmienia (na przykład a1 = «CQ TEST ???»), a dekoder wielowątkowy w Hound oznacza jako a9 większość swoich dekodowań AP.

## Szumy i zakłócenia

- **NB2** (FT8, «z i bez»): jedno przejście z noise blankerem i jedno bez.
- **AGC −60 dB**: jeśli radio nie pozwala zmieniać AGC przez CAT, jest programowe tłumienie RX regulowane dla każdego pasma.

# Kolory, powiadomienia i filtry

## Kolory linii

Kolory są jak w JTDX: **kolor zawsze dotyczy całej linii**.

- **Tekst** mówi o typie wiadomości: CQ czarny, wiadomości do Ciebie czerwone i pogrubione, linie Twojego DX z innymi szare.
- **Tło** mówi, co jest nowe: DXCC, lokator, prefiks, znak, także «na paśmie» albo «w grupie pasm».
- **Wcześniej zrobione**: przekreślone.
- Kolory są używane dla wszystkich linii, także raportów, RRR i RR73.

Kolejność priorytetów i kolory zmienia się w **Ustawienia › Kolory**, dla wszystkich pasm albo grupami (HF, VHF, UHF, Up).

### Ciemny motyw: szare i pogrubione wiersze

W ciemnych motywach zwykły tekst jest prawie biały, więc szarość i pogrubienie rzucają się w oczy bardziej niż w jasnym motywie. To nie są błędy: mówią, czym jest wiersz.

- **Szary** (kolor «inne standardowe wiadomości», domyślnie #9eb3a9 w ciemnym motywie, zmiana w Ustawienia › Powiadomienia):
  - **twój DX** (znak w polu DX) prowadzi QSO z inną stacją: jego wiersze stają się szare, widzisz, że jest zajęty i nie trzeba ich klikać;
  - przy włączonym **«koloruj każdy wiersz»** wszystkie wiersze QSO między innymi (raporty, R-xx, RR73), które nie są CQ ani 73;
  - **niepewne dekodowania** (a priori z «?»), w kolorze «niepewne».
- **Pogrubienie**:
  - wiadomości **do ciebie** (twój znak pierwszy), w kolorze «mój znak» (jasnozielony w ciemnym motywie, ciemnoczerwony w jasnym), jak w JTDX;
  - wiersze z **nowością** (nowy DXCC, lokator, prefiks lub znak): cały wiersz dostaje tło w kolorze nowości.

Wiersze CQ i 73 mają kolor tekstu «CQ» (prawie biały w ciemnym motywie, czarny w jasnym) i tło nowości, jeśli jest.


## Zrobione według grupy pasm

W karcie Filtry **«Zrobione = cała grupa pasm»**: znak zrobiony na jednym paśmie grupy (KF 1,8–28 MHz albo od 50 MHz w górę) liczy się jako zrobiony na wszystkich. Od 50 MHz w górę nowe DXCC lub lokator na paśmie nadal pozostaje do zrobienia.

## Powiadomienia

**Ustawienia › Powiadomienia** ma cztery pozycje z JTDX: inne wiadomości standardowe, RR73/73, odwrócony tekst i tło oraz **znaczniki** (czerwony/niebieski, ukryj znak AP). **Alarmy dźwiękowe** są celowo wyłączone.

## Filtry

- **Narzędzia › Filtry: DXCC, lokatory, kontynenty…**: kontynenty jako przyciski, DXCC i lokatory do pokazania lub ukrycia, «tylko nowe» oraz przycisk **ukryj mój kontynent** (wzięty z Twojego znaku, jak w JTDX). Odfiltrowane linie zostają w ALL.TXT; **linie do Ciebie zawsze przechodzą**.
- **Filtry wiadomości** (jak w JTDX): ukrywają wolny tekst, wiadomości zawodów i telemetrii.
- **Tylko stacje LoTW** i **Ukryj stacje, które nie używają LoTW**.
- **Filtry UDP** (*Ustawienia › Raportowanie*, domyślnie wyłączone): do JTAlert, GridTracker i podobnych można wysyłać tylko CQ i wiadomości do Ciebie albo pomijać niepewne dekodowania («?»). Od wersji 1.19.0 programy te dostają też linie ukryte przez filtry.
- **Bypass** (nagłówek Aktywności pasma): na chwilę pokazuje wszystko; nigdy nie jest włączony razem z Filtrami i CQ/73.
- **Highlight callsigns, grids and countries** (wyróżnij znaki, lokatory i kraje) jak w JTDX: szukane linie kursywą i wielkimi literami w Twoim kolorze, bez ukrywania czegokolwiek.
- Kto Cię woła, jest zawsze **na czerwono** (czerwone tło, czarny tekst) w każdym widoku.
- **☰ › Dekoduj › Lines to show › Hide partially transmitted messages** (linie do pokazania › ukryj częściowo nadane wiadomości; od wersji 1.11.0, jak w JTDX): jeśli zmienisz wiadomość w ciągu 2 sekund od początku nadawania, linię w połowie nadanej wiadomości zastępuje nowa.

# Prowadzenie QSO

## Dwuklik i pierwsza wiadomość

**Dwuklik** na dekodowaniu przygotowuje QSO. Możesz zacząć od **Tx1** (znaki i lokator) albo od razu od **raportu** (Tx2). **Prawym przyciskiem** na linii wybierasz «Wołaj z lokatorem (Tx1)» albo «Wołaj z raportem (Tx2)» tylko dla tego QSO.

Przy znakach złożonych lub niestandardowych Tx1 jest wymagany. W Fox/Hound decyduje dwuklik; przy włączonym Multi Answer dwuklik dodaje stację do kolejki.

## Auto sekwencja

- Działa jak w WSJT-X, plus reguła JTDX: jeśli wołana stacja nie odpowiada, a odpowiada stacja, którą wołałeś w ostatnich 2 minutach, auto sekwencja **przechodzi do niej** (linie `W2` w logu). Nie dotyczy Multi Answer ze slotami.
- TX nie startuje, jeśli jest za późno: w FT8 do 4,5 s od początku okresu, w FT4 do 1,8 s. Później obcięta wiadomość nie dałaby się już zdekodować.
- QSO jest logowane jak w WSJT-X. Z Multi Answer ten sam znak nie jest logowany dwa razy w ciągu 10 minut.
- **TX CQ**: częstotliwość CQ obok niego można wpisać tylko przy włączonym **TX CQ**. Ze znakiem złożonym spoza krótkiej listy **TX CQ** jest szare; od wersji 1.11.0 robi się szare od razu, także przy zamknięciu Ustawień lub zmianie podprofilu.

## Poszukiwane i DXpedycje

**Akcesoria › FT8/FT4 › Listy Poszukiwane (W&P) i DXpedycje…**: znaki, prefiksy (z `*`), podmioty DXCC i lokatory. Pasujące linie dostają swój kolor. Gdy zalogujesz QSO z poszukiwaną stacją, sama znika z listy. Fox, Hound, SuperFox i SuperHound wybiera się w **☰ › Automation › DXpedition (Fox/Hound)** (także w *Dekoduj › Tryb*); czerwony przycisk pokazuje stan. Po wyjściu z FT8 Fox i Hound wyłączają się razem z Włącz TX.

# Multi Answer

**Multi Answer** (z MSHV autorstwa LZ2HV) odpowiada kilku stacjom: jednej po drugiej albo razem w **równoczesnych slotach**, jak Fox w WSJT-X. Włącza się go w **Akcesoria › FT8/FT4 › Multi Answer** lub w **☰ › Automation › Multi Answer**; opcje są w **Opcje Multi Answer…**. Od wersji 1.19.0 Multi Answer jest po uruchomieniu programu zawsze wyłączony: trzeba go włączyć ręcznie.

## Kolejka

Stacje, które Cię wołają, wchodzą do kolejki uporządkowanej tak:

1. stacje z **«Odpowiedz teraz»** (prawy przycisk na linii);
2. stacje **w połowie QSO** (wysłały Ci już R+raport lub RRR);
3. potem według Twojego wyboru: nowości (DXCC, lokator), najdalsze, najsilniejsze albo kolejność przybycia.

Stacje już zrobione są pomijane. Dwuklik na linii = dodaj do kolejki; Ctrl+klik = usuń. Jeśli klikniesz stację, która Cię nie wołała, QSO zaczyna się od Tx1.

## Równoczesne sloty i wiadomości złożone

- Przy kilku slotach sygnały sumują się w odstępie 60 Hz, jak u Foxa. Dwóm stacjom odpowiada się razem wiadomością złożoną **SMSG** («C1 RR73; C2 <MÓJ> raport»), tylko przy znakach standardowych.
- Znaki złożone lub niestandardowe są wysyłane w **< >**, jak w WSJT-X.
- Gdy QSO jest mniej niż slotów, **wolny slot woła CQ** (jak w MSHV).
- Znaczniki slotów i kolejki są widoczne na widmie.

## Ograniczenia i odblokowanie

Bez odblokowania kilka slotów jest dozwolonych tylko na KF, dalej niż 4 kHz od częstotliwości standardowych. Na VHF (≥ 50 MHz), w pobliżu częstotliwości standardowych i z FT8 Activity jest **1 slot**. Pole **Odblokuj** (jak w MSHV-IC8TEM) usuwa te ograniczenia: używaj go z rozwagą.

## Późna faza i Multi Answer

- Wywołanie znalezione przez późną fazę w ciągu 3 s, przy pustej kolejce, dostaje odpowiedź od razu w tym samym okresie.
- Wolne dekodowania z minionych okresów **zawsze idą do kolejki** na następny okres.
- Multi Answer zatrzymuje się tylko po Zatrzymaj TX, watchdogu albo błędzie. Każdy wybór jest w logu (linie `MULTI ANSWER`).

# Polowanie W&P+

**Polowanie W&P+** (z forków WSJT-Z) szuka ciekawych stacji i sam je woła. Włącza się je przyciskiem **Polowanie W&P+** w karcie QSO (także w **☰ › Automation**); przycisk ⚙ otwiera opcje.

- **Kolejka priorytetowa**: Ctrl+dwuklik na linii (▶ n na końcu linii).
- **Wybór następnej**: nowe DXCC, lokator lub pasmo, z SNR, LoTW, kontynentem («poza moim kontynentem») albo «najdalsza»; najpierw te, które słyszą Cię w PSK Reporter (📶).
- **Pounce**: do 8 wywołań stacji, potem przechodzi dalej; nigdy dwa razy ta sama stacja na paśmie.
- **Auto CQ**, **Auto Answer** (kto odpowiada na Twoje CQ, idzie zaraz po kolejce), naprzemienność, limit QSO, nasłuch bez TX, szybkie RR73, zatrzymanie przy braku aktywności.

Polowanie i Multi Answer **nie działają razem**: włączenie jednego wyłącza drugie. FT8 Activity też wyłącza Polowanie. Każdy wybór jest w logu (linie `CACCIA`).

# Środowe FT8 Activity

Na wieczór **ft8activity.it**: **Akcesoria › FT8/FT4 › Środowe FT8 Activity**.

- Przy włączaniu wybierz **godzinę rozpoczęcia wieczoru**: wcześniejsze QSO nie liczą się jako wcześniej zrobione. Log się nie zmienia.
- Tylko jeden slot, bez SMSG. Tablica wyników liczy QSO, mnożniki (lokatory 4-znakowe) i punkty.
- Przy włączaniu NBMODES sprawdza **CALL3.TXT** i uruchamia wszystkie aktualizacje (LoTW, CALL3, brakujące lokatory z G7VRD) z podsumowaniem.
- **Dzień i godzina** (*Opcje FT8 Activity…*): zawsze zalecane jest **środa 17:00–21:00 UTC**, co jest też ustawieniem domyślnym; można wybrać inne dni i godziny, zawsze w UTC. Jeśli jest włączona przy starcie, a dziś nie jest wybrany dzień, tego dnia zostaje wyłączona i wraca sama następnym razem.
- **Wyciąg ADIF do wysłania**: o godzinie końca pojawia się podsumowanie wieczoru z pytaniem «Czy chcesz wyciąg ADIF z dziennika do wysłania?»; to samo pytanie jest polem wyboru w okienku zamykania programu. Gdy odpowiesz tak, wybierasz, gdzie go zapisać (`FT8Activity_<date>_<call>.adi`), a plik się otwiera. Przy «Zatrzymaj FT8 Activity samoczynnie o godzinie końca» zatrzymuje się też tablica wyników.
- **Lokator QSO**: przy włączonej aktywności logowany lokator pochodzi z porównania źródeł, w tej kolejności: dekodowania, czat ON4KST (jeśli jesteś połączony), PSK Reporter, cluster DM4X. Źródło niższe może tylko doprecyzować lokator 6-znakowy w obrębie tego samego kwadratu. Porównanie jest w szczegółowym logu (linie «FT8 Activity, locatore»).

# Meteor scatter

## MSK144

- **Okres T/R dla pasma**: 30 s na 2 m, 15 s na 6 i 4 m (regulowany). Krótkie wiadomości **Sh** są domyślnie wyłączone. **F Tol** jest domyślnie na maksimum (500 Hz).
- **Wszystkie pingi**: każdy ping z własnym SNR, jak w MSHV.
- **Dekodery MSK144** (*Dekoduj › Dekodery MSK144*): **Automatycznie** (domyślnie) zawsze używa WSJT-X i MSHV razem, także na wolnych komputerach; można też wybrać WSJT-X + MSHV, tylko WSJT-X albo tylko MSHV. Przy obu linie są oznaczone **(W)**, **(M)** lub **(WM)**, jeśli znajdują je oba. Wartości dB z MSHV są przeliczane na skalę WSJT-X.
- **Pliki WAV**: przy «Zapisz zdekodowane» jeden krótki WAV na każdy zdekodowany ping (0,5 s przed i 1,5 s po), a nie cały okres.
- **ZAP i NB2**: usuwają stałe nośne i krótkie impulsy, nie dotykając pingów.
- W emisjach MS **AGC musi być wyłączone**: NBMODES pyta w okienku i wyłącza je przez CAT, gdy może.

## Wyświetlacz MS

W emisjach meteor scatter otwiera się **wyświetlacz MS** (zamiast Fast Graph z WSJT-X):

- zbliżenie pingu i cały okres z wodospadem i krzywą mocy;
- czerwone linie na dekodowaniach i **lista wszystkich pingów okresu**, także niezdekodowanych (szara linia z «—»): **dwuklik** na niezdekodowanym pingu = zdekoduj go, prawy przycisk = wąskie lub podwójne okno;
- pod listą **statystyka sesji**: okresy z pingami, pingi znalezione i zdekodowane (%), linie, średni i najdłuższy czas trwania, najlepszy sygnał;
- **lewy klik** na pingu = wąskie dekodowanie, **prawy klik** = szersze dekodowanie, zawsze z maksymalną głębokością;
- pole **Auto (sieć neuronowa)**: mała sieć rozpoznaje meteory, samoloty, iskry i nośne i sama wybiera strefy do ponownego dekodowania, przy ułamku CPU.

Od wersji 1.11.0 okno wyświetlacza MS jest o jedną trzecią mniejsze, z tym samym rozmiarem tekstu.

## FSK441, JTMS, ISCAT, JT6M, FSK315 i MSKMS

Te emisje używają **dekoderów i generatorów MSHV** wewnątrz NBMODES, w odbiorze i nadawaniu. Emisję wybiera się w wyświetlaczu MS. Linie trafiają do Aktywności pasma i ALL.TXT z nazwą emisji. Dekoder MSHV już pokazuje wszystkie pingi.

## Gorące punkty

Na liniach emisji MS pojawiają się **kąty gorących punktów** A i B (azymut bezpośredni ± δ, tabela AMS), jak w MSHV.

## Makra jak w MSHV

Makra Tx1–Tx7 jak w MSHV (także dla MSK144, FT8, FT4, Q65 i JT65) są w zakładce **Makra TX** w Ustawieniach; **☰ › Narzędzia › MS macros (as MSHV)…** (makra MS jak w MSHV) ją otwiera. Domyślne makra dają te same wiadomości co wcześniej.

# EME

- **Q65 Pile-up** (*Dekoduj › Q65 Pile-up (DXpedycja EME)*): lista wołających w karcie Q65, klik = wołaj, # = odebrał Cię, wielokrotne FTOL.
- **Okno EME…** (*Akcesoria › EME*): tabela spotów VHF+ z azymutem i elewacją Księżyca dla Ciebie i DX, Dgrd i znacznikiem ✓, gdy Księżyc jest widoczny dla obu. Dwuklik = znak DX.
- **Otwórz czat EME (emechat.com)**: otwiera się w zewnętrznej przeglądarce (Edge). Jeśli Edge lub WebView2 sprawiają problemy, użyj **Napraw Edge / WebView2…**.
- **Temperatury szumów EME…**: temperatura szumów odbiornika dla każdego pasma, używana do obliczania Dgrd.

# VHF: tropo, samoloty, czat i rotor

## Aircraft scatter

**Akcesoria › Aircraft scatter**: od 144 MHz w górę, z lokatorem DX, NBMODES czyta pozycje samolotów (adsb.fi, zapasowo OpenSky) i ostrzega, gdy samolot przecina wspólną objętość. Okienko pokazuje samolot, wysokość (FL i metry), początek i czas trwania okna oraz Doppler. Opcje wykluczają samoloty poniżej Twojego horyzontu i te ze zbyt dużym kątem przyjścia; okna można wysłać do DX przez KST. Okno **☰ › Narzędzia › Aircraft data (exchange with the services)…** (dane samolotów: wymiana z serwisami) pokazuje każdą wymianę danych z adsb.fi, VHF e Superiori i OpenSky.

## Czat KST

**Akcesoria › Chat & Cluster › Czat KST…**: klient ON4KST w trzech panelach (wiadomości, stacje, pisanie), z odległością i azymutem każdej stacji, kropką samolotu (fioletowa = teraz, czerwona = w ciągu 3 minut) i zielonym kwadratem, jeśli stacja jest potwierdzona w PSK Reporter. Hasło zostaje tylko w magazynie kluczy Windows. Na 160/80 m używa pokoju Low Band.

## DX cluster

**Akcesoria › Chat & Cluster › DX cluster…**: okno z filtrami pasm i emisji; klik = QSY i znak DX, dwuklik = wołaj. Prawym przyciskiem na dekodowaniu możesz wysłać spot do clustra lub do DXSummit (zawsze z potwierdzeniem). Okno **Telnet cluster** pokazuje tekst serwera.

**Cluster DM4X** (dm4x.ddns.net:8500, spoty PSK Reporter): łączy się sam, gdy podkreślenie PSK Reporter jest włączone, z Twoim znakiem i «-7». Kto Cię spotuje, jest od razu podkreślony na żółto przez 30 minut; 6-znakowy lokator zadeklarowany przez spotującego poprawia CALL3.TXT. Na połączenie program czeka do 60 s, nowe próby co 60 s lub rzadziej.

## Kto mnie słyszy i alarm tropo/Es

- **Akcesoria › Okna › Kto mnie słyszy (PSK Reporter)…**: kraj, stacje, odległość, SNR i azymut z ostatniego pół godziny.
- **Alarm tropo/Es**: jeśli Twoje dekodowania pokazują odległości ponad 800 km na 2 m albo ponad 1500 km na 6 m, NBMODES ostrzega Cię, podając kierunek i stacje. Używa tylko Twoich dekodowań, bez sieci.

## Rotor

**Narzędzia › Rotor (rotctld)…**: z serwerem rotctld z Hamlib dwuklik na dekodowaniu obraca antenę w stronę DX; ostrzeżenie mówi, kiedy DX jest poza wiązką. Do aircraft scatter jest też PstRotator przez UDP (port 12040). **☰ › Narzędzia › Station (rotator, power, SWR)…** (stacja: rotor, moc, SWR) łączy w jednym oknie rotor (Turn, Stop, To DX, Long path) i miernik mocy z radia. W emisjach meteor scatter rotor może kierować antenę na gorące punkty A/B.

# Satelity i crossband

**Narzędzia › Crossband RX/TX (satelity, split)...** służy do odbioru i nadawania na różnych pasmach:

- **QO-100** (FT8/FT4, nieodwracający);
- **RS-44** (odwracający: uplink idzie w LSB);
- **160 m Azja** (split 1840/1908 kHz);
- **para własna**.

Jak to działa:

1. Potrzebna jest **Praca split «Radio» lub «Fake It»**: RX i TX idą do radia osobno.
2. Oscylatory transwerterów, konwerterów lub LNB wpisuje się w **Ustawienia › Częstotliwości**: przesunięcie RX na paśmie downlinku, przesunięcie TX na paśmie uplinku.
3. Para jest aktywna tylko wtedy, gdy częstotliwość RX jest blisko jej częstotliwości. Pod częstotliwością pojawia się «⇄ TX … MHz» (pomarańczowe, jeśli TX zostałby odrzucony).
4. **Nadawanie nigdy nie jest automatyczne** i jest odrzucane, jeśli radio nie jest na obliczonej częstotliwości TX albo uplink jest poza transponderem.
5. QSO jest logowane tak, jak chce LoTW: uplink w FREQ/BAND, downlink w FREQ_RX/BAND_RX, PROP_MODE SAT i SAT_NAME.

**Korekta RX** kompensuje dryft LNB dla QO-100: ustaw ją tak, aby beacon wypadał tam, gdzie powinien.

# SDR i nasłuch szerokopasmowy

## Źródła SDR

**Plik › Źródło odbioru SDR…** podłącza SDR zamiast audio radia (albo obok niego):

- **SDRplay** (RSP1 i rodzina) z osobno zainstalowanym API SDRplay;
- **TCI I/Q** (ExpertSDR, SunSDR);
- **ExtIO** dla HDSDR, w tym wyjście I/Q IC-7610 z DLL Icoma; DLL musi mieć tę samą architekturę co NBMODES (DLL 64-bitowa z wersją x64, 32-bitowa z wersją x86);
- **KiwiSDR** (I/Q lub audio) przez sieć, tylko odbiór;
- **SpyServer** (Airspy, HF+, RTL-SDR) przez sieć, tylko odbiór;
- **RTL-SDR przez sieć (rtl_tcp)**: adres i opcje w polu «Plik lub DLL», na przykład `192.168.1.20:1234 gain=30 ppm=-2`; puste = 127.0.0.1:1234;
- **SDRangel** przez REST API.

SDR, których NBMODES nie obsługuje bezpośrednio, steruje się przez SDRangel.

### Podwójny nasłuch

Z tego samego strumienia I/Q NBMODES może słuchać **dwóch częstotliwości naraz** (na przykład MSK144 na 144,360 i FSK441 na 144,370), z dwoma dekoderami i dwoma wyświetlaczami MS. Nadawanie jest wciąż jedno, z radia.

## Szerokopasmowy nasłuch KF

**Narzędzia › Szerokopasmowy nasłuch HF (SDR)…** dekoduje wiele kanałów naraz, aby znaleźć, gdzie pracują DXpedycje:

- wpisz częstotliwości oddzielone przecinkami, także z emisją (`14.074, 14.080 FT4, 14.090 FT8+FT4`), albo użyj **Wypełnij**, aby mieć kanał co 2,8 kHz w całym segmencie cyfrowym;
- emisje mogą być FT8, FT4, FT2 albo mieszane (FT8+FT4, FT8+FT4+FT2);
- zakładka **Słyszane DX** wyróżnia nowe DXCC; spoty do clustra lub DXSummit zawsze wymagają potwierdzenia; PSK Reporter jest opcjonalny i wyłączony;
- zakładka **DX alerts** (alarmy DX) ma jeden wiersz na każdy DX do zawołania, z pasmami i emisjami, na których jest słyszany;
- mała sieć neuronowa patrzy na widmo każdego kanału i daje pierwszeństwo tym z sygnałem.

**Ile kanałów?** Na starym komputerze (2 rdzenie, 4 GB): najwyżej około **8 kanałów FT8 lub FT4, albo 4 FT2, albo 4 FT8+FT4**. Na nowym komputerze: do 20 kanałów FT8 lub FT4. Jeśli komputer nie nadąża, linia stanu mówi «N pominiętych okresów».

# Log i usługi sieciowe

- **Log ADIF**: jak w WSJT-X. «Wcześniej zrobione» jest czytane wprost z logu ADIF.
- **QRZ Logbook i Club Log**: *Plik › Log › Wysyłanie logu (QRZ, Club Log)*. Na koniec QSO jest wysyłane; dane logowania zostają w magazynie kluczy; jeśli wysyłka się nie uda, zostaje w kolejce.
- **Opcje z JTDX** (domyślnie wyłączone): odległość w komentarzu QSO, dwuklik kopiujący znak, puste DX Call i Grid przy wyjściu.
- **Plan pasm FT8**: 24-godzinna tabela UTC z pasmem na każdą godzinę; zmiana nigdy nie następuje podczas TX ani QSO.
- **CALL3.TXT i LoTW**: *Plik › Listy i bazy danych* aktualizuje CALL3.TXT i listę LoTW, także codziennie, i uzupełnia brakujące lokatory z G7VRD. CALL3.TXT instalowany z programem zawiera już stałe lokatory z logów IC8TEM (blok `// [NBMODES-FISSI]`), vhf.csv i call3 z JTDX; przy pierwszym uruchomieniu nowej wersji Twój CALL3.TXT jest jeden raz nadpisywany (poprzedni zostaje w CALL3.bak). Twoje ręczne wpisy mają pierwszeństwo przed wszystkim. Od wersji 1.11.0 CALL3.TXT jest wczytywany w ułamku sekundy; nauczone lokatory są zapisywane najwyżej raz na godzinę i przy zamknięciu, a gdy lista jest wczytywana ponownie, linia stanu pokazuje «Preparing the callsign list…» (przygotowanie listy znaków…).
- **Zmienione lokatory**: gdy stacja nadaje lokator inny niż w CALL3 przez co najmniej 3 okresy w 2 różnych minutach, NBMODES go aktualizuje. Mała sieć uczy się na prawdziwych wynikach i może stać się tylko bardziej surowa.

# Narzędzia kontrolne

## Szczegółowy log

Każda wersja testowa zapisuje szczegółowy log `NBMODES-verbose.log` w folderze danych (`%LOCALAPPDATA%\NBMODES-IC8TEM`), z czasem w **UTC**. Zawiera dane komputera, każde dekodowanie, każdą auto sekwencję, każdy wybór Multi Answer, Polowania i późnej fazy, każdą zmienioną opcję (przed → po) i pomiary zasobów. To pierwsza rzecz do wysłania, gdy coś idzie źle.

Stare linie trafiają do folderu `verbose-archive`, jeden plik na dzień; od wersji 1.11.0 pliki starsze niż **Trzymaj w archiwum** (domyślnie 30 dni) usuwają się same. Bieżący plik nigdy nie jest usuwany.

## Zgłoś problem

**Pomoc › Zgłoś problem…** przygotowuje zip ze szczegółowym logiem, ALL.TXT i zrzutami ekranu do wysłania IC8TEM.

## Gdy NBMODES nie odpowiada

Od wersji 1.11.0 NBMODES pilnuje własnego okna. Jeśli pozostaje zamrożony przez **60 sekund** (dłużej zaraz po uruchomieniu, przy otwartym oknie dialogowym lub podczas długich operacji), sam przygotowuje paczkę wsparcia i zapisuje ją na **Pulpicie** (albo w Dokumentach), a potem otwiera okno **«NBMODES is not responding»** (NBMODES nie odpowiada), które pokazuje, gdzie zapisał paczkę; wyślij ją IC8TEM z kilkoma słowami o tym, co robiłeś. Wybierz **Wait** (czekaj; jeśli NBMODES dojdzie do siebie, okno samo zniknie) albo **Zamknij** (NBMODES zamyka się od razu). NBMODES nigdy nie zamyka się sam.

## Zasoby

**Pomoc › Zasoby (RAM i CPU)…** pokazuje RAM i CPU każdego procesu jako procent komputera. Powyżej 30% (średnia z 60 s) pojawia się ostrzeżenie. Te same pomiary są w logu (linie `RISORSE`) co 5 minut.

## Automatyczne aktualizacje

**Pomoc › Automatyczne aktualizacje…** (tylko Windows): NBMODES sprawdza GitHub około 90 sekund po **każdym uruchomieniu**, a potem, dopóki jest otwarty, **co 24 godziny**, patrząc tylko na wersje oficjalne. Jeśli GitHub nie odpowiada, próbuje znowu po godzinie; **Sprawdź teraz** działa zawsze. NBMODES sam pobiera nową wersję, sprawdza ją (SHA-256) i pyta «**Install now?**» (zainstalować teraz?). Po wybraniu **Install now** (zainstaluj teraz), jeśli stacja jest bezczynna, NBMODES **od razu** się zamyka i uruchamia ponownie z tym samym radiem. Jeśli nadajesz, Włącz TX jest włączone albo otwarte jest inne okno, komunikat mówi, co zrobić; jeśli nic nie zrobisz, aktualizacja rusza sama po 2 minutach bezczynności stacji, myszy i klawiatury; po wybraniu **Później** pyta znowu przy następnym uruchomieniu. Przed instalacją robi kopię zapasową i wraca do poprzedniej wersji, jeśli coś pójdzie źle. Kopia zapasowa (folder `.nbm-old`) jest usuwana przy pierwszym udanym uruchomieniu nowej wersji; jeśli nowa wersja się nie uruchamia, zainstaluj ponownie poprzednią ze strony wydań. Nigdy nie przerywa nadawania. Token GitHub nie jest potrzebny. Z wersji 1.9.0 lub 1.10.0 zainstaluj 1.19.0 raz ręcznie (zob. «Jak przejść na 1.11.0»). Opcja nazywa się **Check, download and verify by itself, then ask before installing** (sprawdź, pobierz i zweryfikuj samodzielnie, potem zapytaj przed instalacją; domyślnie włączona).

## Zapisane pliki

«Usuwaj zapisane pliki po 30 dniach» i «Zachowuj zapisane pliki WAV» usuwają tylko pliki o nazwach, które nadaje im program, nigdy inne pliki w folderze. Od wersji 1.19.0 zapisane pliki WAV zajmują najwyżej **5 GB**: powyżej tego limitu usuwane są najstarsze, a za pierwszym razem ostrzeżenie pojawia się trzy dni wcześniej. Limit zmienia się w **☰ › Plik › Zapis › Maksymalne miejsce na zapisane pliki WAV**.

## Test porównawczy dekoderów FT8

**Widok › Test porównawczy dekoderów FT8…** pokazuje dla każdego okresu FT8, skąd pochodzi każde dekodowanie:

| Kolumna | Znaczenie |
|---|---|
| Data i godzina UTC, pasmo, MHz, emisja | okres |
| Dekoder | *beta8* (dekoder jednowątkowy) albo *wielowątkowy* |
| Razem | wszystkie linie okresu |
| b8 przejście 1, 2, 3 i b8 razem | trzy przejścia dekodera FT8 z WSJT-X 3.3.0-beta8 |
| SD | dekoder SD dekodera wielowątkowego |
| BP+OSD | zwykłe LDPC dekodera wielowątkowego |
| FT8S | dekoder FT8S dekodera wielowątkowego |
| Inne | odzysk dryftu, NB2, a7, a8 |

Przejścia beta8 istnieją tylko przy dekoderze jednowątkowym; SD, BP+OSD i FT8S tylko przy wielowątkowym. Sumy są na dole okna. Te same dane trafiają do pliku **NBMODES-decoder-benchmark.csv** (obok ALL.TXT, otwiera się w Excelu lub LibreOffice) i do szczegółowego logu (linie `BENCHMARK DECODER`). Dekodowania późnej fazy nie są tu liczone: mają własne linie `FASE TARDIVA`.

## JTDX równolegle

**Narzędzia › Testy i porównania › JTDX równolegle (porównanie)**: otwiera JTDX bez CAT i PTT na tym samym audio i porównuje dekodowania okres po okresie. Po zamknięciu wszystko wraca do stanu poprzedniego.

# Typowe problemy

| Objaw | Co sprawdzić |
|---|---|
| Brak dekodowań | Karta Stan: czy jest audio? Czerwony zegar? (odchyłka NTP powyżej 0,5 s) |
| Spóźnione dekodowania, utracone okresy | *Dekoduj › Wydajność PC*: zostaw przerzedzanie kandydatów na Automatyczny; zamknij inne programy; zobacz linie `NBM decode load level` |
| «CAT: missing replies» | Inny program używa tego samego portu CAT: podłącz go do serwera rigctld NBMODES |
| TX nie startuje | Watchdog minął? Za późno w okresie (ponad 4,5 s w FT8)? Crossband aktywny bez splitu? |
| Pasmo odrzucone przez radio | Radio nie ma tego pasma: wybierz inną częstotliwość albo transwerter |
| Linie AP pojawiają się późno | To filtr a priori: poczekaj na potwierdzenie albo obniż próg w teście |
| Okno nie mieści się na ekranie | *Widok › Układ okna głównego › Automatyczny* i, poniżej 1600×900, *Mały ekran*; albo widok kompaktowy lub JTDX |
| Drugi NBMODES nie może nadawać («tylko nasłuch») | Inny NBMODES steruje tym samym radiem: zamknij go i uruchom ten ponownie |
| Radio nie odpowiada, czerwona ramka po 45 s | Odłącz kabel USB radia na kilka sekund (albo wyłącz i włącz radio): NBMODES sam łączy się ponownie |
| Program się zamyka lub zawiesza | Jeśli zamarznie na 60 s, okno «NBMODES is not responding» (NBMODES nie odpowiada) przygotowuje zip na Pulpicie: wyślij go IC8TEM. W przeciwnym razie *Pomoc › Zgłoś problem…* i wyślij zip |
| Aktualizacje nie przychodzą (1.9.0 lub 1.10.0) | Zainstaluj 1.19.0 raz ręcznie instalatorem x64 lub x86 z GitHuba |

# Przydatne skróty

| Klawisz | Działanie |
|---|---|
| F1 | Instrukcja WSJT-X online |
| F2 | Ustawienia |
| F3 | Skróty klawiaturowe |
| Ctrl+Shift+M | Menu ☰ (każdy widok) |
| Esc | Zatrzymaj TX |
| Alt+F1…F6 | Włącz TX i nadaj Tx1…Tx6 |
| Ctrl+Shift+P | Widok kompaktowy |

Pełna lista jest w **Pomoc › Skróty klawiaturowe** i **Pomoc › Specjalne polecenia myszy**.

# Podziękowania

NBMODES-IC8TEM to wolne oprogramowanie (GPL-3.0) autorstwa **IC8TEM**, oparte na:

- **WSJT-X** autorstwa K1JT, K9AN, G4WJS i zespołu WSJT;
- **JTDX** (kolory, filtry, auto sekwencja, tłumaczenia);
- **MSHV** autorstwa LZ2HV (Multi Answer, emisje meteor scatter, dekodery FT8/FT4);
- **WSJT-Z** i jego forkach (Polowanie WP+);
- **VU2CPL** (pomysły na wspólną bazę);
- **MadModem** autorstwa IZ6NNH (odzysk dryftu).

Szczególne podziękowania dla **beta testerów**:

- **Pierluigi, IK0NHT (ex IU0DHV)**
- **Giuseppe, IK7FPV**
- **Johan, IW2DNI**
- **Fabio, IZ7NLJ**
- Davide, IU2SLB · Erwin, DK5EW · Davide, IW1DQS · Tamara, IU1TKT · Ivan, IZ0JNY · Cristian, IU6PPX · Giuseppe, IT9FTP · Luigi, IZ8DSX · Simona, IU5HIU · Giacobbe, IC8FAX · Claudio, IU8RYQ · Mario, IU1DOF · Mauro, IK0CHU · Emiliano, IK3BNO · Luca, IK5AEQ · Simone, IZ0BTV · Angelo, IK3JLT · Francesco, IZ7AUH · Carmelo, IT9RWB · Maurizio, IU1MJS · Claudio, IV3DXW · Paolo, IW1ACL · Fabrizio, IZ1DNQ · Gaetano, IK0LYL · Gianni, IU8MHG · Stefano, IK2JUG · Salvo, IT9SVJ · Oreste, IZ8EDJ · Luca, IZ5MMT · I2SVA · Rick, DV6YDG · Carlo, IZ1KGY · Massimo, I5MZY · Felipe, CE3SX · Paolino, IK6BFH · IK4ICZ · Steffen, DD0VF · Davide, IZ8ESX; Francesco, IK0XBX · Andrea, IW0QOX · Mario, IC8AIK

oraz dla wszystkich krótkofalowców, którzy próbują wersji testowych i przysyłają swoje logi.
