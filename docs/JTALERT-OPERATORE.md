# JTAlert con NBMODES-IC8TEM / JTAlert with NBMODES-IC8TEM

Voce 501, 18/12/2026. Procedura provata da IC8TEM con JTAlert 2.100 o successivo. Lo studio completo è in
`docs/STUDIO-JTALERT.md`.

## Italiano (paragrafo per il manuale)

### Usare JTAlert con NBMODES-IC8TEM

JTAlert non conosce ancora NBMODES-IC8TEM per nome. Quando si avvia cerca il programma WSJT-X (`wsjtx.exe`) e dalle sue
impostazioni prende la porta UDP. Dopo l'aggancio gli bastano i messaggi UDP. Per questo basta far partire WSJT-X
una volta sola, prima di NBMODES.

1. In WSJT-X, in **Impostazioni › Segnalazione**, guarda «UDP Server» e la porta (di solito `127.0.0.1` e `2237`).
   Lascia acceso «Accetta richieste UDP».
2. In NBMODES, nella stessa scheda, metti **lo stesso indirizzo e la stessa porta**, accendi «Accetta richieste UDP»
   e accendi «Presentati come WSJT-X sulla UDP». Chiudi NBMODES.
3. Avvia WSJT-X. Avvia JTAlert e aspetta che si agganci (in alto compaiono banda e modo di WSJT-X).
4. Chiudi WSJT-X. **Non chiudere JTAlert.**
5. Apri NBMODES. Dopo pochi secondi JTAlert riceve le decodifiche, gli avvisi e i QSO registrati. Il doppio clic su
   un nominativo in JTAlert risponde in NBMODES.

Avvertenze:

- **Mai WSJT-X e NBMODES aperti insieme** sulla stessa porta UDP o sulla stessa radio (CAT e audio).
- La porta deve essere uguale nei due programmi. JTAlert la legge solo quando parte: se la cambi, chiudi tutto e rifai da capo.
- Se riavvii JTAlert, rifai i passi 3, 4 e 5.
- «Presentati come WSJT-X sulla UDP»: tienila accesa. Così NBMODES si presenta sulla UDP con lo stesso nome di WSJT-X
  («WSJT-X») e JTAlert non vede un programma diverso da quello a cui si è agganciato. Cambiala solo con JTAlert chiuso:
  quando cambia, NBMODES manda «chiuso» col nome vecchio.
- Se usi `--rig-name`, avvia WSJT-X e NBMODES con **lo stesso** `--rig-name`. Il nome UDP diventa «WSJT-X - <nome>» in tutti e due.
- Con JTAlert, GridTracker e un log insieme usa il multicast, impostato uguale nei due programmi, oppure la lista «UDP in più» di NBMODES.
- I modi che JTAlert non conosce (per esempio alcuni modi meteor scatter di NBMODES) possono comparire come modo sconosciuto.
- Le versioni di JTAlert dalla 2.100 in poi non girano su Windows 7 e 8 (vogliono .NET 10). Su Windows 7 si usa un JTAlert precedente,
  con la stessa procedura (non ancora provata da noi).

## English (manual paragraph)

### Using JTAlert with NBMODES-IC8TEM

JTAlert does not know NBMODES-IC8TEM by name yet. At start-up it looks for the WSJT-X program (`wsjtx.exe`) and reads the
UDP port from its settings. Once it is attached, the UDP messages are all it needs. So you only need to start WSJT-X once,
before NBMODES.

1. In WSJT-X, **Settings › Reporting**, note the «UDP Server» address and port (usually `127.0.0.1` and `2237`).
   Leave «Accept UDP requests» on.
2. In NBMODES, same tab, set **the same address and port**, turn on «Accept UDP requests» and turn on
   «Identify as WSJT-X over UDP». Close NBMODES.
3. Start WSJT-X. Start JTAlert and wait until it attaches (WSJT-X band and mode appear at the top).
4. Close WSJT-X. **Leave JTAlert running.**
5. Open NBMODES. After a few seconds JTAlert receives the decodes, alerts and logged QSOs. Double-clicking a callsign
   in JTAlert answers it in NBMODES.

Notes:

- **Never run WSJT-X and NBMODES at the same time** on the same UDP port or the same radio (CAT and audio).
- The port must be the same in both programs. JTAlert reads it only at start-up: if you change it, close everything and start again.
- If you restart JTAlert, repeat steps 3, 4 and 5.
- «Identify as WSJT-X over UDP»: keep it on. NBMODES then uses the same UDP name as WSJT-X («WSJT-X»), so JTAlert does not see
  a different program from the one it attached to. Change it only while JTAlert is closed: when it changes, NBMODES sends
  «closed» under the old name.
- If you use `--rig-name`, start WSJT-X and NBMODES with **the same** `--rig-name`. The UDP name becomes «WSJT-X - <name>» in both.
- For JTAlert, GridTracker and a logger together, use multicast, set the same way in both programs, or the NBMODES «extra UDP» list.
- Modes that JTAlert does not know (for example some NBMODES meteor scatter modes) may show as an unknown mode.
- JTAlert 2.100 and later do not run on Windows 7 or 8 (they need .NET 10). On Windows 7 use an earlier JTAlert with the same
  procedure (not tested by us yet).

## Perché «Presentati come WSJT-X» acceso (dal codice)

- NBMODES accetta i comandi UDP (Reply, Halt Tx, Free Text, Configure, …) **con qualsiasi id**.
  `MessageClient::impl::parse_message` non confronta l'id. Lo controlla solo il messaggio di blocco TX
  (`parse_tx_inhibit`), che JTAlert non usa. Quindi per NBMODES l'id non conta.
- Conta invece per JTAlert. Si aggancia a un'istanza che si è presentata come `WSJT-X` (o `WSJT-X - <rig>`).
  Se poi arrivano messaggi con id `NBMODES-IC8TEM`, è un client nuovo, e il codice di JTAlert non è pubblico:
  non si sa se lo accetta. Con l'opzione accesa l'id è identico a quello di WSJT-X, senza `--rig-name` `WSJT-X`,
  quindi non c'è niente da indovinare.
- Da chiedere a IC8TEM: con quale stato della casella ha fatto la prova. Se funziona anche spenta, l'avvertenza può dire
  «consigliata» invece di «tienila accesa».
