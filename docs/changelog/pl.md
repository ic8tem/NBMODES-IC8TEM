# NBMODES-IC8TEM · changelog

[Italiano](it.md) · [English](en.md) · [العربية](ar.md) · [Català](ca.md) · [Čeština](cs.md) · [Dansk](da.md) · [Deutsch](de.md) · [Ελληνικά](el.md) · [Español](es.md) · [Eesti](et.md) · [Français](fr.md) · [עברית](he.md) · [हिन्दी](hi.md) · [Hrvatski](hr.md) · [Magyar](hu.md) · [Bahasa Indonesia](id.md) · [Íslenska](is.md) · [日本語](ja.md) · [한국어](ko.md) · [Lietuvių](lt.md) · [Latviešu](lv.md) · [Norsk bokmål](nb.md) · [Nederlands](nl.md) · **Polski** · [Português](pt.md) · [Português (Brasil)](pt_BR.md) · [Română](ro.md) · [Русский](ru.md) · [Slovenčina](sk.md) · [Slovenščina](sl.md) · [Svenska](sv.md) · [ไทย](th.md) · [Türkçe](tr.md) · [Українська](uk.md) · [اردو](ur.md) · [简体中文](zh.md) · [繁體中文](zh_TW.md)

[GitHub Releases](https://github.com/ic8tem/NBMODES-IC8TEM/releases)

## Co nowego w 1.19.0

### Dekodowanie

- **MSK144:** dekoder MSHV pracuje teraz także w MSK144, obok dekodera WSJT-X. Nowe są też: pomoc dwóch znanych znaków (znacznik «a2»), szukanie słabego sygnału pod silnym i głębsza korekcja błędów. Wszystko dodaje się do tego, co było dekodowane wcześniej.
- **FSK441:** pełna linia «(N)» z oboma poprawnymi znakami posuwa QSO naprzód. Linie, w których nie da się nic rozpoznać, są szare. **Nieodczytane: N** przechowuje ostatnie 20 nieodczytanych pingów: jedno kliknięcie próbuje ponownie.
- **FT8, więcej słabych sygnałów:** więcej przejść w późnej fazie, te cięższe tylko na szybkich komputerach. Sygnały na granicy są szare z «?»: nie uruchamiają żadnej automatycznej odpowiedzi i nie trafiają do PSK Reporter.
- **FT8, dB jak w WSJT-X:** raporty wysyłane do silnych stacji są wyższe niż wcześniej.
- **FT4:** jedno przejście więcej dla słabych sygnałów i mniej pracy dla komputera. Czuły silnik jest zawsze włączony i nie ma nic do wybierania.
- **QO-100 i satelity:** przy włączonym **Odzyskiwaniu dryftu** odzyskiwane są sygnały FT8, które przesuwają się w częstotliwości, od 144 MHz w górę. Domyślnie wyłączone, tylko szybkie komputery.
- **Q65:** widać, ile okresów jest uśrednianych. W EME ostrzeżenie pojawia się 10, 3 i 1 minutę przed końcem wspólnego okna Księżyca.
- **Jak pewna jest linia:** zatrzymaj mysz na linii FT8 lub FT4, a podpowiedź powie «pewna», «dobra» albo «na granicy».

### Bezpieczeństwo nadawania

- **Strażnik PTT** (Windows): mały osobny program zwalnia PTT, jeśli NBMODES ulegnie awarii lub zostanie zamknięty siłą.
- **TX bez operatora:** zatrzymuje się po wybranej przez Ciebie liczbie minut. Domyślnie wyłączone (Ustawienia › Ogólne).
- **Dekoder, który nie uruchamia się ponownie:** NBMODES pozostaje otwarty, zatrzymuje TX i próbuje znowu po 5, 15 i 60 sekundach. W MSK144 można nadawać dalej.
- **Multi Answer** jest zawsze wyłączony po uruchomieniu NBMODES.
- **Zamykanie podczas QSO:** możesz wybrać **Zamknij po zakończeniu QSO**.
- **Hound:** liczbę minut wołania ustawia się w Ustawieniach.

### Okna

- **Menu zawsze widoczne** (IK0NHT, Pierluigi): pola, które je ukrywało, już nie ma.
- **Zrobione stacje przekreślone w każdej wiadomości** (IZ8EDJ, Oreste), nie tylko w CQ i 73.
- **Ostrzeżenie «cię woła»** (IZ0BTV, Simone): przy «CQ: brak» pozostaje na ekranie, dopóki ktoś Cię woła. Jeśli ostrzeżeń jest kilka, pokazują się na zmianę.
- **Dwa motywy o wysokim kontraście**, czarny i biały, oraz czytelniejsze ciemne motywy.
- **Ctrl i kółko myszy** zmieniają rozmiar dekodowań. Cieniowanie co drugiego wiersza jest w menu Widok.
- **Podwójny nasłuch** (IK0NHT): «[S]» oznacza linie usłyszane tylko przez SDR. Nasłuch szerokopasmowy obejmuje też 160 i 80 metrów.

### Log, sieć i pliki

- **eQSL, QRZ i Club Log:** bez sieci QSO czekają i wychodzą same. **Niewysłane** w oknie Log pokazuje, których brakuje i dlaczego. Po poprawce NBMODES pyta, czy wysłać QSO ponownie.
- **Hasło eQSL** w systemowym pęku kluczy, już nie jawnym tekstem. Jeśli wrócisz do starszej wersji, musisz wpisać je ponownie.
- **Stany USA według pasm:** tabela zrobionych i potwierdzonych stanów, w menu okna Log.
- **JTAlert i GridTracker** dostają też linie ukryte przez filtry. Inny program nie może już zamknąć NBMODES.
- **KiwiSDR:** to, co słyszy, nie trafia już do PSK Reporter ani LiveCQ.
- **Zapisane pliki WAV:** najwyżej 5 GB albo tyle, ile wybierzesz. Za pierwszym razem ostrzeżenie pojawia się trzy dni przed usunięciem czegokolwiek.
- **Ostatnie 10 minut audio** do ponownego zdekodowania. Domyślnie wyłączone.
- **Uszkodzone ustawienia:** NBMODES sam przywraca kopię z wcześniejszego dnia i informuje o tym.
- **Konfiguracje WSJT-X** można zaimportować jako pełne profile.

### Lżej

- Silniki MSHV rezerwują o 71-78 MB mniej pamięci, a log jest zapisywany na dysk znacznie rzadziej.

Te funkcje zostały przetestowane na komputerze, jeszcze nie na paśmie. Jeśli z nich korzystasz, napisz nam, jak poszło.

---

## Co nowego w 1.18.0

### QSO i dekodowanie

- **Multi Answer, TX, który pozostawał wyłączony** (IZ0BTV, Simone): NBMODES teraz sam wraca do CQ, także wtedy, gdy druga stacja nie odbierze Twojego RR73 i powtarza raport. Log zapisuje, dlaczego TX się wyłączył. RR73 jest od razu wysyłane ponownie, także przy wyłączonym «CQ:».
- **Multi Answer z kilkoma slotami** (IW0QOX, Andrea): stacje, które już zakończyły QSO, dostają 73, a nie kolejne RR73.
- **Wątpliwy lokator:** w FT8 i FT4 znak «⚠» pokazuje lokator daleki od kraju znaku wywoławczego. Linia zostaje, ale nie liczy się jako nowy kwadrat.
- **Znak i lokator bez CQ** (IZ7NLJ, Fabio): «IZ0DZX JN61» nie jest już pokazywane jako Japonia; kraj wynika ze znaku.
- **Dwuklik na 73 znaku złożonego** (IZ7NLJ): na linii takiej jak «IU5SEY/7 \<E21EIC\> 73» wołany jest teraz E21EIC. Wcześniej zostawał poprzedni DX i to on dostawał 73.
- **MSK144:** jeszcze jedna próba dla pingów, w których faza sygnału się przesuwa. Dodaje się do dotychczasowego dekodera, nie zmieniając go.
- **FSK441, drugi dekoder (N):** teraz domyślnie włączony, raz także u aktualizujących. Jeśli go wyłączysz, pozostanie wyłączony.
- **FT8, mniej błędnych raportów:** zniknęły te, które dekoder przenosił z poprzedniego okresu.
- **Ostrzeżenie Hound:** komunikat informuje, czy Hound lub SuperHound jest włączony na zwykłej częstotliwości wywoławczej FT8.

### Okna

- **Okna lepiej się dopasowują:** ten sam rozmiar daje zawsze ten sam wygląd, a przyciski zwężają się, zamiast wychodzić poza krawędź.
- **Te same polecenia w każdym widoku.** Polecenia jednego trybu widać tylko w tym trybie.
- **Licznik QSO i kwadratów** dla używanego trybu.
- **Okno logu posortowane według daty i godziny** (IC8FAX).
- **Kolor we wszystkich wierszach** (IK3BNO, Emiliano): domyślnie włączony, raz także u aktualizujących.
- **Wodospad ze skalą u góry** (IC8AIK, Mario): do wyboru, w przycisku linii i czasu widma.
- **Ciemne motywy:** zieleń «już zrobione» jest ciemniejsza i tekst da się czytać.
- **Mniejsze znaki między \< \>** (IZ7NLJ): do wyboru w menu Widok, domyślnie wyłączone. Długie linie zajmują mniej miejsca, a kraj łatwiej przeczytać.
- **Lista częstotliwości** (IZ7NLJ): w Ustawienia › Ogólne wybierasz jej czcionkę i wyrównanie. Strona Częstotliwości ma trzy wewnętrzne zakładki oraz filtry Pasmo i Tryb i jest czytelna nawet przy 1024x768.
- **Widok JTDX** (IZ7NLJ): pasek między dwoma oknami dekodowań można przeciągnąć dalej w prawo.

### Radio i SDR

- **Kliknięcie na tryb** (IK0NHT, Pierluigi): przywraca radio do trybu danych, jeśli inny program zostawił je w LSB lub CW.
- **IC-7610 jako SDR** (IK0XBX): jedna pozycja, «IC-7610 (automatycznie)», sama znajduje właściwą drogę.
- **KiwiSDR i sieciowe SDR:** wklej adres strony WWW; ostatnie i ulubione odbiorniki są zapamiętywane.
- **MAP65 i QMAP z większą liczbą odbiorników:** RTL-SDR, Airspy, HackRF, SoapySDR i HPSDR, także z dwiema antenami. Linrad działa jak dotąd. Podążają za radiem nawet z SDR na jego wyjściu IF.
- **Szerokie pasmo w zakładkach** (IK0NHT): KF i 50 MHz, UKF z transwerterem, MAP65 i QMAP, każde z własnymi kanałami.
- **MSKMAP, eksperymentalny:** osobny program, który dekoduje MSK144 na całej szerokości SDR. Kliknij stację dwukrotnie, a NBMODES przejdzie na nią z wpisanym już znakiem; TX włączasz Ty.
- **Profile** (DK5EW): znak i lokator są już wpisane, a przycisk tworzy profil dla innego radia. **Zamień na profil dla jednego radia…** daje własne radio i audio profilowi, który zmieniał tylko znak.

### Sieć i log

- **LiveCQ od N6NU:** możesz wysyłać swoje dekodowania i czytać cudze. Domyślnie wyłączone.
- **DX cluster** (IC8FAX): wybór czcionki, ustawienia w tym samym oknie, automatyczny spot każdego QSO (domyślnie wyłączony).
- **LoTW** (DD0VF, Steffen): data końcowa do wyboru, a opcje otwierają się też z Filtrów.
- **QRZ i Club Log** (IU8MHG, Gianni): spacje skopiowane razem z kluczem są usuwane, a klucz można wpisać ponownie z menu.
- **Import QSO z Log4OM i CQRLOG:** częstotliwość, dzień i godzina są poprawne. Kto już importował z CQRLOG lub innego logu SQLite, niech usunie te QSO przed ponownym importem, inaczej będą podwójne.
- **Dokładniejszy stan USA:** gdy kwadrat obejmuje kilka stanów, używany jest lokator z CALL3, a stan trafia także do logu. **Uzupełnij brakujące stany USA…** w menu okna Log uzupełnia stare QSO: pokazuje liczby i najpierw pyta.
- **Zapisane pliki WAV** także tylko na **1 dzień**: Plik › Zapis › Zachowuj zapisane pliki WAV.

### Lżej

- Cogodzinny zapis CALL3.TXT skraca się z około 3,5 do 0,3 sekundy. Panel poleceń nie jest już mierzony od nowa przy każdym początku i końcu TX. Poza FT8 i FT4 zwalnia się około 50 MB.

Te funkcje zostały przetestowane na komputerze, jeszcze nie na paśmie. Jeśli z nich korzystasz, napisz nam, jak poszło.
