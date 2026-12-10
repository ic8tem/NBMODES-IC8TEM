# Voce 92: QO-100, offset del transverter e RX 4367,040

Ramo `v92-qo100-offset` (worktree src-v92, build wsjtx-build-v92), da lavoro-locale e134a447c.

## Cosa dice davvero il log (sola lettura)
- La tabella `Station(13cm, -1968 MHz)` viene dal dump delle impostazioni dell'avvio delle **14:14:55**, non dall'ora del difetto (14:03).
- Tra le 14:03 e le 14:13 l'offset in memoria era **+1967 MHz**:
  - RX 2400,040 + 1967 = 4367,040 (14:03:33);
  - più tardi la TX 4367,0395 = 2400,040 − 500 Hz (XIT) + 1967;
  - alle 14:13:30 la radio rilegge 432,041, che decodificato dà 432,041 − 1967 = −1534,959 MHz. Da intero senza segno diventa 18446744072174,59 MHz: è la riga BENCHMARK con la banda vuota. La nuova prova dà esattamente 18446744072174592616 Hz.
- Quindi il codice ha applicato l'offset impostato in quel momento: era sbagliato di segno e di 1 MHz (vale offset = dial della radio − frequenza mostrata = 432 − 2400 = −1968). Con −1968 la catena è giusta.

## Prove
- test_configuration_radio::qo100TransverterOffsetWithEmulatedSplit: TCI simulato, split emulato, stazione 13cm −1968, radio su 432,041, richiesta 2400,040. Viene inviato 432,040 e il risultato torna 2400,040. È **verde già prima** della correzione: il caso descritto non è riproducibile.
- test_frequency_adapter::qo100TransverterOffsetRoundTrips: verde.
- test_frequency_adapter::negativeDecodedFrequencyIsUnknownNotWrapped: **rossa prima, verde dopo**.

## Correzione
FrequencyAdapter::Projection::decode: un risultato ≤ 0 ora vale 0, cioè frequenza non nota, che OperatingFrequency::observe e reconcile già scartano. Prima si avvolgeva a ~1,8e19 Hz e finiva sul display e nei rapporti. Senza offset, o con un offset sensato, non cambia nulla.

## Da fare dopo (non fatto qui)
- encode può ancora andare sotto zero con offset assurdi (radio comandata a ~1,8e19 Hz): servirebbe un rifiuto in request_frequency.
- Interfaccia: nella linguetta Stazione si potrebbe spiegare o validare il segno («offset = frequenza della radio − frequenza mostrata»), oppure avvisare quando la frequenza mandata alla radio cade fuori dalle bande note.
