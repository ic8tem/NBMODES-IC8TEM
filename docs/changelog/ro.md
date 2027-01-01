# NBMODES-IC8TEM · changelog

[Italiano](it.md) · [English](en.md) · [العربية](ar.md) · [Català](ca.md) · [Čeština](cs.md) · [Dansk](da.md) · [Deutsch](de.md) · [Ελληνικά](el.md) · [Español](es.md) · [Eesti](et.md) · [Français](fr.md) · [עברית](he.md) · [हिन्दी](hi.md) · [Hrvatski](hr.md) · [Magyar](hu.md) · [Bahasa Indonesia](id.md) · [Íslenska](is.md) · [日本語](ja.md) · [한국어](ko.md) · [Lietuvių](lt.md) · [Latviešu](lv.md) · [Norsk bokmål](nb.md) · [Nederlands](nl.md) · [Polski](pl.md) · [Português](pt.md) · [Português (Brasil)](pt_BR.md) · **Română** · [Русский](ru.md) · [Slovenčina](sk.md) · [Slovenščina](sl.md) · [Svenska](sv.md) · [ไทย](th.md) · [Türkçe](tr.md) · [Українська](uk.md) · [اردو](ur.md) · [简体中文](zh.md) · [繁體中文](zh_TW.md)

[GitHub Releases](https://github.com/ic8tem/NBMODES-IC8TEM/releases)

## Noutăți în 1.19.0

### Decodare

- **MSK144:** decodorul MSHV lucrează acum și în MSK144, alături de cel din WSJT-X. În plus: ajutor de la cele două indicative cunoscute (marcajul „a2”), căutarea semnalului slab de sub cel puternic și o corecție a erorilor mai profundă. Totul se adaugă la ce se decoda înainte.
- **FSK441:** o linie „(N)” întreagă, cu cele două indicative corecte, duce QSO-ul mai departe. Liniile fără nimic de recunoscut sunt gri. **Necitite: N** păstrează ultimele 20 de ping-uri care nu au fost citite: un clic le încearcă din nou.
- **FT8, mai multe semnale slabe:** mai multe treceri în faza târzie, cele mai grele doar pe PC-uri rapide. Semnalele la limită sunt gri, cu „?”: nu pornesc niciun răspuns automat și nu merg la PSK Reporter.
- **FT8, dB ca în WSJT-X:** rapoartele trimise stațiilor puternice sunt mai mari decât înainte.
- **FT4:** încă o trecere pentru semnalele slabe și mai puțină muncă pentru PC. Motorul sensibil este mereu activ și nu e nimic de ales.
- **QO-100 și sateliți:** cu **Recuperarea driftului** activată se recuperează semnalele FT8 care alunecă în frecvență, de la 144 MHz în sus. Dezactivată implicit, doar pentru PC-uri rapide.
- **Q65:** se vede câte perioade sunt însumate în medie. În EME apare un avertisment cu 10, 3 și 1 minut înainte de sfârșitul ferestrei comune a Lunii.
- **Cât de sigură este o linie:** ține mouse-ul pe o linie FT8 sau FT4, iar sugestia spune „sigură”, „bună” sau „la limită”.

### Siguranța transmisiei

- **Gardian PTT** (Windows): un mic program separat eliberează PTT-ul dacă NBMODES se blochează sau este închis forțat.
- **TX fără operator:** se oprește după minutele alese de tine. Dezactivat implicit, în Setări › General.
- **Decodor care nu repornește:** NBMODES rămâne deschis, oprește TX-ul și încearcă din nou după 5, 15 și 60 de secunde. În MSK144 poți transmite în continuare.
- **Multi Answer** este întotdeauna oprit când pornește NBMODES.
- **Închiderea în timpul unui QSO:** poți alege **Închide la sfârșitul QSO-ului**.
- **Hound:** minutele de apel se aleg în Setări.

### Ferestre

- **Meniul mereu la vedere** (IK0NHT, Pierluigi): caseta care îl ascundea nu mai există.
- **Stațiile deja lucrate sunt tăiate în fiecare mesaj** (IZ8EDJ, Oreste), nu doar în CQ și 73.
- **Avertismentul „te cheamă”** (IZ0BTV, Simone): cu „CQ: Niciunul” rămâne pe ecran cât timp te cheamă cineva. Dacă sunt mai multe avertismente, apar pe rând.
- **Două teme cu contrast ridicat**, negru și alb, și teme întunecate mai ușor de citit.
- **Ctrl și rotița mouse-ului** schimbă dimensiunea decodărilor. Liniile alternate sunt în meniul Vizualizare.
- **Ascultare dublă** (IK0NHT): „[S]” marchează liniile auzite doar de SDR. Ascultarea în bandă largă acoperă și benzile de 160 și 80 de metri.

### Jurnal, rețea și fișiere

- **eQSL, QRZ și Club Log:** fără rețea QSO-urile așteaptă și pleacă singure. **Netrimise**, în fereastra Jurnal, arată care lipsesc și de ce. După o corecție NBMODES întreabă dacă să trimită din nou QSO-ul.
- **Parola eQSL** în keychain-ul sistemului, nu mai este în text clar. Dacă revii la o versiune mai veche, trebuie să o scrii din nou.
- **Statele SUA pe benzi:** un tabel cu statele lucrate și confirmate, în meniul ferestrei Jurnal.
- **JTAlert și GridTracker** primesc și liniile ascunse de filtre. Un alt program nu mai poate închide NBMODES.
- **KiwiSDR:** ce aude el nu mai merge la PSK Reporter sau LiveCQ.
- **Fișiere WAV salvate:** cel mult 5 GB, sau cât alegi tu. Prima dată un avertisment vine cu trei zile înainte de orice ștergere.
- **Ultimele 10 minute de sunet** pentru a fi decodate din nou. Dezactivat implicit.
- **Setări deteriorate:** NBMODES pune singur la loc copia dintr-o zi anterioară și te anunță.
- **Configurațiile WSJT-X** pot fi importate ca profiluri complete.

### Mai ușor

- Motoarele MSHV rezervă cu 71-78 MB mai puțină memorie, iar jurnalul detaliat se scrie pe disc mult mai rar.

Aceste funcții au fost testate pe un PC, nu încă în aer. Dacă le folosești, spune-ne cum a mers.

---

## Noutăți în 1.18.0

### QSO și decodare

- **Multi Answer, TX care rămânea oprit** (IZ0BTV, Simone): NBMODES revine acum singur la CQ, și când cealaltă stație nu recepționează RR73-ul tău și repetă raportul. Jurnalul detaliat spune de ce s-a oprit TX-ul. RR73 este trimis din nou imediat, și cu „CQ:” dezactivat.
- **Multi Answer cu mai multe sloturi** (IW0QOX, Andrea): stațiile care au încheiat deja QSO-ul primesc 73, nu încă un RR73.
- **Locator îndoielnic:** în FT8 și FT4 un marcaj „⚠” arată un locator departe de țara indicativului. Linia rămâne, dar nu contează ca grilă nouă.
- **Indicativ și locator fără CQ** (IZ7NLJ, Fabio): „IZ0DZX JN61” nu mai apare ca Japonia; țara este cea a indicativului.
- **Dublu clic pe 73 de la un indicativ compus** (IZ7NLJ): pe o linie ca „IU5SEY/7 \<E21EIC\> 73” acum este chemat E21EIC. Înainte rămânea DX-ul precedent, care primea 73.
- **MSK144:** încă o încercare pe ping-urile la care faza semnalului se deplasează. Se adaugă la decodorul de dinainte, fără să îl schimbe.
- **FSK441, al doilea decodor (N):** acum este activat implicit și se activează o dată și la cei care actualizează. Dacă îl dezactivezi, rămâne dezactivat.
- **FT8, mai puține rapoarte greșite:** au dispărut cele pe care decodorul le aducea din perioada anterioară.
- **Avertisment Hound:** un mesaj te anunță dacă Hound sau SuperHound este activ pe frecvența normală de apel FT8.

### Ferestre

- **Ferestre care se adaptează mai bine:** la aceeași dimensiune aspectul este mereu același, iar butoanele se îngustează în loc să iasă din margine.
- **Aceleași comenzi în toate vizualizările.** Cele ale unui singur mod apar doar în acel mod.
- **Contor de QSO-uri și grile** pentru modul în uz.
- **Fereastra Jurnal ordonată după dată și oră** (IC8FAX).
- **Culoare pe toate liniile** (IK3BNO, Emiliano): activată implicit, și o dată și la cei care actualizează.
- **Cascada cu scala sus** (IC8AIK, Mario): la alegere, în butonul „Linii și timp” al spectrului.
- **Teme întunecate:** verdele pentru „lucrat înainte” este mai închis și textul se poate citi.
- **Indicative între \< \> mai mici** (IZ7NLJ): o opțiune din meniul Vizualizare, dezactivată implicit. Liniile lungi ocupă mai puțin loc și țara se citește mai ușor.
- **Lista de frecvențe** (IZ7NLJ): în Setări › General alegi fontul și alinierea ei. Pagina Frecvențe are trei file interne și filtrele Bandă și Mod și se poate citi chiar și la 1024x768.
- **Vizualizarea JTDX** (IZ7NLJ): bara dintre cele două ferestre de decodare poate fi trasă mai mult spre dreapta.

### Radio și SDR

- **Clic pe mod** (IK0NHT, Pierluigi): readuce radioul în modul de date dacă alt program l-a lăsat în LSB sau CW.
- **IC-7610 ca SDR** (IK0XBX): o singură intrare, „IC-7610 (automat)”, găsește singură calea potrivită.
- **KiwiSDR și SDR-uri în rețea:** lipești adresa paginii web; se păstrează receptoarele recente și cele favorite.
- **MAP65 și QMAP cu mai multe receptoare:** RTL-SDR, Airspy, HackRF, SoapySDR și HPSDR, și cu două antene. Linrad funcționează ca înainte. Urmăresc radioul chiar și cu SDR-ul pe ieșirea lui IF.
- **Banda largă în file** (IK0NHT): HF și 50 MHz, VHF cu transverter, MAP65 și QMAP, fiecare cu propriile canale.
- **MSKMAP, experimental:** un program separat care decodează MSK144 pe toată lățimea SDR-ului. Cu dublu clic pe o stație NBMODES merge acolo, cu indicativul deja completat; TX-ul îl pornești tu.
- **Profiluri** (DK5EW): indicativul și locatorul sunt deja completate, iar un buton creează profilul pentru alt radio. **Transformă în profil pentru o stație…** dă radio și audio proprii unui profil care schimba doar indicativul.

### Rețea și jurnal

- **LiveCQ de la N6NU:** poți trimite decodările tale și le poți citi pe ale altora. Dezactivat implicit.
- **DX cluster** (IC8FAX): font la alegere, setările în aceeași fereastră, spot automat pentru fiecare QSO (dezactivat implicit).
- **LoTW** (DD0VF, Steffen): o dată finală la alegere, iar opțiunile se deschid și din Filtre.
- **QRZ și Club Log** (IU8MHG, Gianni): spațiile copiate odată cu cheia sunt eliminate, iar cheia poate fi scrisă din nou din meniu.
- **Import de QSO-uri din Log4OM și CQRLOG:** frecvența, ziua și ora sunt corecte. Dacă importaseși deja din CQRLOG sau din alt jurnal SQLite, șterge acele QSO-uri înainte de un nou import, altfel le vei găsi de două ori.
- **Stat SUA mai exact:** când o grilă acoperă mai multe state se folosește locatorul din CALL3, iar statul intră și în jurnal. **Completează statele SUA lipsă…**, în meniul ferestrei Jurnal, completează QSO-urile vechi: întâi arată cifrele și întreabă.
- **Fișiere WAV salvate** și pentru numai **1 zi**: Fișier › Salvare › Păstrează fișierele WAV salvate.

### Mai ușor

- Salvarea din oră în oră a CALL3.TXT scade de la circa 3,5 la 0,3 secunde. Panoul de comenzi nu mai este măsurat din nou la fiecare început și sfârșit de TX. În afara FT8 și FT4 se eliberează circa 50 MB.

Aceste funcții au fost testate pe un PC, nu încă în aer. Dacă le folosești, spune-ne cum a mers.
