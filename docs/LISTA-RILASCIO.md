# NBMODES-IC8TEM – lista di rilascio

Voce 469, 17/12. IC8TEM ha risposto «si procedi» alla proposta 2 di `docs/CRITICITA-E-LEZIONI.md`, sezione 13.

Questi passi valgono per **ogni** versione intera (1.11.0, 1.12.0 …). Si fanno in quest'ordine e nessuno si salta.
Ogni passo finito lascia una riga con data e commit in `docs/COMMIT-MANCANTI.md`, nella sezione della versione.

1. **Rami uniti e compilati.** Tutti i rami della versione sono uniti in rel (oggi `rel1100`) e compilati col turno
   comune (`turno-build.sh`, -j 3). Le patch parcheggiate per `mainwindow_nbmlayout.cpp` sono applicate.
   Nessuna voce resta «a metà».
2. **Secondo giro**, sul commit di rel del passo 1. Le due sessioni lavorano insieme e la compilazione finale aspetta
   i loro esiti.
   - **461, errori:** errori e avvisi di compilazione, test (`build-tests.sh`), API non disponibili su Windows 7
     (`controlla-win7.sh`) e costi sui PC vecchi (Windows 7, 4 GB, 2 core).
     - Va provata anche la **32 bit**: run `nbmodes-win32.yml`, che compila e, dalla voce 470, fa girare i test
       veloci a 32 bit con Wine.
     - Sul PC non si può: MSYS2 non ha la toolchain mingw32.
     - La run parte col push sul ramo `win32-pacchetti` o a mano da GitHub. È un push, quindi serve il via di
       IC8TEM.
     - Anche le run di Mac e Linux (`nbmodes-macos.yml`, `nbmodes-linux.yml`, rami `macos-pacchetti` e `linux-pacchetti`)
       dalla voce 549 fanno girare, dopo il caricamento, quattro prove: decoder rimasto vivo e registro verboso. Il pacchetto
       c'è anche se il passo è rosso: va guardato prima di pubblicare.
     - Dalla voce 604 la run del Mac avvia anche NBMODES (passo «Prova di avvio vera»): guardare il riepilogo e le foto
       negli artefatti `avvio-macos-arm64` e `avvio-macos-x86_64`.
     - Dalla voce 706 le run di 32 bit, Linux e Mac mettono nel pacchetto anche QMAP, lo aprono e gli fanno decodificare
       cinque ricevitori finti. Che cosa guardare e come tornare indietro: `docs/MAP65-QMAP-DA-SDR.md`.
   - **462, misure:** CPU, GPU e RAM confrontate con il giro precedente, con i numeri. Una voce che costa di più sui
     PC vecchi si segnala prima della compilazione finale.
3. **Correzioni.** I difetti confermati al passo 2 si correggono, ciascuno sulla sua voce, con la revisione
   avversaria. Poi si ricompila e si rifanno i test toccati.
4. **Compilazione finale e installatori.** La generale compila la versione e consegna a IC8TEM, per ogni pacchetto,
   il percorso e lo SHA-256 (`installer\SHA256.txt`): 64 bit, 32 bit (dalla run del passo 2), Mac e Linux.
5. **«Sì, pubblica» di IC8TEM**, per quella versione. Senza questa frase niente push, niente tag e niente release.
6. **Pubblicazione e annunci.**
   - Push su `collaudo` e tag.
   - Release con `carica-release`: tutti e due i pacchetti `.nbmpkg2`, x64 e x86, e le impronte confrontate prima
     della pubblicazione.
   - Dalla voce 816 le RUNS sono cinque (win64, win32, macos, linux, archlinux). Guardare i lavori «prova» e l'avviso
     «Pacchetti che mancano»: un pacchetto secondario che manca non ferma la release, si aggiunge dopo rilanciando.
     Nelle note servono le righe `@TABELLA_IT@` e `@TABELLA_EN@`.
   - Poi sito e Facebook.

Prima di mandare in pubblicazione: la versione è nelle note? I tester nominati sono in Informazioni e nel README?
