# Voce 55 – decodifica lo stesso con pochi blocchi audio mancanti (ramo v55-blocchi, worktree src-v55)

- Politica pura: `Audio/ShortPeriodDecodePolicy.hpp` (blocco = passo symspec 0,288 s; FT8 52 per periodo,
  decodifica se ricevuti >= 46 e < m_hsymStop; FT4 26 per periodo, soglia 20 con passo 21).
- `ReceiveAudioBlock::periodAligned`: vero solo per periodi nati al cambio di periodo dell'orologio
  (Detector::writeData -> resetPeriodBuffer(true)); periodi nati da Monitor/cambio scheda/modo: falso.
- `MainWindow::nbmTryShortPeriodDecode()`: chiamata al primo blocco del periodo nuovo (prima di accept)
  e nel ramo «audio arrivato dopo il cambio di periodo». Riempie di zeri i blocchi mancanti, li passa a
  dataSink() fino a m_hsymStop -> decodifica finale normale (niente anticipate, niente fase tardiva D9).
  Orologio della decodifica (`nbmDecodeClockMs`) riportato a 50 ms prima della fine del periodo finito:
  m_dateTimeSeqStart, currentFt8DecodePeriod e `now` in dataSink usano quello.
- Registro: «Decodifica con N/52 blocchi audio ...»; barra di stato tradotta.
- Da collaudare in aria: non c'e' modo semplice di perdere blocchi in --test-mode.
