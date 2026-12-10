# Voce 92 e 93 – offset del transverter e QO-100

## Percorso della frequenza
- `FrequencyAdapter` (Projection): encode = valore + offset, decode = valore − offset.
- `OperatingFrequency`: frequenza nominale (dial) più `desiredCorrection` per percorso RX e TX. Target = nominale + correzione.
- `Configuration::request_frequency` applica l'offset della stazione, cercato per banda (tabella Stazioni). Dalla R5 c'è un offset TX separato (`tx_offset`).
- `EmulateSplitTransceiver` (split «Fake It") manda la RX mentre si riceve e la TX in trasmissione, sullo stesso VFO.
- `StationList::offset` e `tx_offset` cercano la banda con `Bands::find` sul valore. Una banda senza riga = offset 0.

## Segno dell'offset
- L'offset è «radio − RF». Esempio 13cm con la radio a 432: 2400,040 − 1968 = 432,040, quindi offset −1968 MHz.
- La voce 92 era un offset scritto +1967 MHz: la RX andava a 4367,040 MHz.
- Correzione della voce 92 (commit 31a03069f, ramo `v92-qo100-offset`): la frequenza decodificata non si avvolge più sotto zero.
- Attenzione ai conti: con offset −1968 il dial alla radio è 432,040, non 4368,04.

## QO-100 (voce 93), ramo `v93-qo100-banda`, cartella `src-v93`
- Commit e472f2bab (in corso) e 98c17c062 (finale), niente push. Script `build-v93.sh`, build `wsjtx-build-v93`.
- Banda «QO-100» 10489,500-10490,000 messa PRIMA di 3cm in `models/Bands.cpp`: `Bands::find` prende il primo intervallo.
- Nell'ADIF QO-100 diventa 3cm (AdifQso band e band_rx). Offset Stazioni: senza riga QO-100 vale la riga 3cm.
- Salita = discesa − 8089,5 MHz (`nbm::qo100::kConversion`). Beacon PSK 10489,750. FT8 e FT4 a 10489,540.
- RX con l'SDR sull'illuminatore, TX con la radio via CAT. Con l'SDR la correzione RX della coppia crossband diventa −8089,5 MHz (solo in memoria), così la radio resta sulla salita anche col Fake It.
- La finestra Crossband limita la correzione a ±200 kHz: non scrivere −8089,5 MHz nelle impostazioni.
- Deriva dell'LNB: misurata sul beacon dentro `SdrAudioInput` e sommata al LO (`lo()`). Si sposta solo l'SDR, non la radio. Salvata in `NBM/Qo100/DriftHz`.
- Linguetta Impostazioni `widgets/NbmQo100Page.*`: usa le stesse chiavi `NBM/Sdr/*` della finestra Sorgente SDR.
- Vista larga `widgets/NbmQo100View.*`. Liste FT8/FT4 in `widgets/mainwindow_qo100.cpp`: il modo compagno si decodifica con `MshvEngine`, sull'audio di `Detector::audioBlock`.
- Prova a vista: `NBM_TEST_GUI=1 NBM_QO100_GRAB=<cartella> bash avvia-prova.sh wsjtx-build-v93 --test-mode --rig-name=qo100prova` salva main.png, view.png e page.png.

## Stato (9/12 sera)
- Prova a vista fatta e corretta. Commit finale 98c17c062 sopra e472f2bab, niente push.
- Foto in `NBMODES-build/foto-v93-qo100/` (main.png, view.png, page.png).
- Bozzetto approvato da IC8TEM (9/12); commit finale 98c17c062, unito in lavoro-locale con c290bdf2b: va nella 1.7.1 (non nella 1.7.0, già consegnata).

## Passo successivo
1. Provare l'aggancio al beacon con un SDR vero, solo in ascolto.

## Trappole
- Una banda nuova che sta dentro un'altra va messa prima nella tabella, e va rimappata nell'ADIF.
- `std::vector<double> p (size_t (n));` è una dichiarazione di funzione (vexing parse, -Werror): usare `static_cast`.
- `mainwindow_*.cpp` deve includere `models/StationList.hpp` se usa `stations ()`.
- Le pillole delle bande nel gruppo HF si nascondono in `check_button_color`: la pillola nuova va trattata lì.
- In `wsjtx_it.ts` i contesti si possono ripetere; per il codice dentro `Configuration::impl` il contesto è `Configuration::impl`.
- Una prima compilazione da zero con -j3 è lunga: va lanciata in background.
- Con il PC carico la prova a vista ha bisogno di timeout 75 s, non 30.
