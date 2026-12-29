# SDR online che non sono KiwiSDR (voce 832, 29/12/2026)

IC8TEM, sul collegamento diretto al KiwiSDR: «come si fa? a me serve per gli sdr online». Qui: WebSDR classici (tipo Twente) e OpenWebRX.
È uno studio, **senza codice**. Nessun ricevitore vero è stato aperto.

## Raccomandazione

**Per i WebSDR classici e per OpenWebRX: browser dell'operatore e cavo virtuale, che funzionano già oggi.** Nessun collegamento diretto per ora.
Se IC8TEM ne vuole uno, l'unico possibile è OpenWebRX, e solo dopo aver chiesto agli autori. Dove si può, meglio un KiwiSDR.

| | KiwiSDR | WebSDR classico | OpenWebRX e OpenWebRX+ |
|---|---|---|---|
| Collegamento diretto da NBMODES | **c'è** | no | possibile, non fatto |
| Programma del server | pubblico | **non pubblico** [1] | pubblico, AGPLv3 [2] |
| Modo scritto per programmi come il nostro | usato da anni (kiwiclient) | nessuno | solo pagine di stato (`/status.json`), niente audio [3] |
| Regole del gestore | limite di minuti e d'inattività, posti per i programmi | le domande frequenti non parlano né di limiti né di programmi [1] | OpenWebRX+: tempo massimo, pagina con le regole, blocco dei programmi automatici **acceso di serie** [4] |
| Sintonia | 0-30 MHz, libera | solo dentro la banda scelta dal gestore [1] | solo attorno al centro scelto dal gestore [5] |
| FT8 decodificato dal server | dipende dal gestore | no [1] | **sì, se il gestore lo accende**, e lo manda a PSK Reporter [6] |

## Perché niente collegamento diretto

- **WebSDR**: il server non è pubblico. Bisognerebbe ricostruirne il funzionamento dalla pagina, senza permesso, e si romperebbe a ogni modifica.
  Prima si chiede all'autore, PA3FWM.
- **OpenWebRX**: si potrebbe fare. La pagina riceve l'audio da un websocket, compresso in ADPCM come il KiwiSDR [5]. Ma non è un modo
  documentato per altri programmi, e OpenWebRX+ di serie blocca quelli che riconosce come automatici: entrare fingendosi un browser
  sarebbe un trucco, e non si fa. In più spesso non serve: molti server decodificano già l'FT8 da soli.

## Come si fa oggi, col browser

Serve un cavo audio virtuale, per esempio VB-CABLE (gratuito con offerta, da Windows XP a Windows 11, 32 e 64 bit [7]).

1. Installare il cavo e riavviare il PC.
2. Aprire la pagina del ricevitore, modo **USB**, frequenza dell'FT8 (per esempio 14074 kHz), filtro largo da circa 200 a 3000 Hz o di più.
   Spegnere riduzione del rumore e notch, e se si può la cascata: è quella che pesa sul processore.
3. Mandare il suono del browser al cavo. Windows 10 e 11: Impostazioni › Sistema › Audio › Volume app e preferenze dispositivo, uscita del
   browser = **CABLE Input**. Windows 7: il cavo diventa l'uscita audio di tutto il sistema, quindi ci finiscono anche gli altri suoni.
4. In NBMODES, File › Impostazioni › Audio: ingresso = **CABLE Output**. Annotare quello di prima, per rimetterlo.
5. In NBMODES scegliere la **stessa banda** della pagina: la pagina non dice la frequenza a NBMODES, e con la banda sbagliata gli spot vanno
   a PSK Reporter con la frequenza sbagliata. Con la radio collegata, tenere anche lei su quella frequenza.
6. Monitor acceso, **Abilita TX spento**. Livello audio verso i 30-50 dB.
7. Guardare il **DT**: se è quasi uguale per tutte le stazioni e lontano da zero, quello è il ritardo della pagina. Fino a 1 s si perde circa il 3% delle
   decodifiche, a 2 s il 21%, a 2,5 s quasi tutto (misure della voce 830). Se è troppo, cambiare ricevitore.

**Segnalazioni**: quello che si sente è l'antenna di un altro. Prima di cominciare togliere l'invio a PSK Reporter in Impostazioni ›
Segnalazione, altrimenti le stazioni risultano sentite dal proprio locatore. Vale anche per il KiwiSDR.

## Regole da rispettare

A tempo scaduto ci si ferma. Niente ricaricamenti automatici della pagina, niente programmi che cliccano al posto dell'operatore, niente cambi di
indirizzo. Chiudere la pagina quando si è finito: occupa un posto.

## DOVE POTREI SBAGLIARE

1. Il funzionamento di OpenWebRX l'ho letto nel codice della pagina, non provato. Che cosa riconosca come programma automatico non l'ho verificato.
2. I passi col cavo virtuale non li ho eseguiti su questo PC; i nomi delle finestre di Windows cambiano da una versione all'altra.

**L'obiezione più forte**: OpenWebRX è libero e copre VHF e UHF, dove il KiwiSDR non arriva. Un collegamento diretto sarebbe utile proprio lì.
Risposta: vero, ma prima serve il sì degli autori, perché il blocco dei programmi automatici è una scelta loro.

## Fonti (lette il 29/12/2026)

1. http://websdr.org/faq.html
2. https://github.com/jketterl/openwebrx
3. https://github.com/jketterl/openwebrx/wiki/API
4. https://github.com/luarvique/openwebrx e `owrx/config/defaults.py` (`session_timeout`, `usage_policy_url`, `bot_ban_enabled=True`)
5. `htdocs/openwebrx.js` e `htdocs/lib/AudioEngine.js` di OpenWebRX
6. https://github.com/jketterl/openwebrx/wiki/Background-decoding
7. https://vb-audio.com/Cable/
