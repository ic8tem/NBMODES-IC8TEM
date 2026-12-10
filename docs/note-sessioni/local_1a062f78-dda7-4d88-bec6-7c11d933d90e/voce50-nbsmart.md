# Voce 50 — NB-smart (ramo locale `v50-nbsmart`, worktree `NBMODES-build/src-v50`, niente push)

Stato e numeri del banco: vedi in fondo (aggiornato a fine lavoro).

## Aggancio alla finestra «Sorgente SDR in ricezione…» (NON fatto: file fuori dal perimetro della voce 50)

`SdrAudioInput` legge gia' le chiavi `nbSmart` (bool) e `nbSmartDb` (soglia, 14 dB) dalla configurazione;
senza la chiave `nbSmart` vale la variabile d'ambiente `NBM_SDR_NBSMART`. Per la casella in Impostazioni
servono 6 righe in `widgets/mainwindow_nbmlayout.cpp` (da fare dopo l'unione, quando le sessioni 39/40 hanno finito):

```cpp
// nbmApplySdrConfig, dopo c["gainDb"]:
  c["nbSmart"] = m_settings->value ("NBM/Sdr/NbSmart", false).toBool ();
  c["nbSmartDb"] = m_settings->value ("NBM/Sdr/NbSmartDb", 14.0).toDouble ();
// finestra SDR, dopo la riga «Audio gain»:
  auto * nbs = new QCheckBox {tr ("NB-smart: remove short impulse noise from the I/Q (Linrad style)")};
  nbs->setChecked (m_settings->value ("NBM/Sdr/NbSmart", false).toBool ());
  form->addRow (tr ("Noise blanker"), nbs);
// al salvataggio:
  m_settings->setValue ("NBM/Sdr/NbSmart", nbs->isChecked ());
```
Attenzione: con la chiave presente (anche false) la variabile d'ambiente non vale piu'. Due stringhe nuove da tradurre.

## Stato 9/12 — commit 44fada7d4 su `v50-nbsmart` (da lavoro-locale cdd80da1d), niente push/unione
Build `wsjtx-build-v50` (-j3), script `NBMODES-build/build-v50.sh`. Avvio `avvia-prova.sh wsjtx-build-v50 --test-mode --rig-name=laytest-v50`: 25 s senza crash.
Banco `test_nbm_smart_blanker` 12/12 (con NBM_DECODER=nbmodes-decoder.exe), 192 kS/s, SNR portante debole in 3 kHz:
- 100 impulsi/s picco 2: pulito -5,0, impulsi -20,8, NB -5,1 dB (+15,7; perdita 0,08)
- con portante forte in banda, picco 4: pulito -8,2, impulsi -25,8, NB -9,0 (+16,9; perdita 0,8)
- 400 impulsi/s picco 1: +15,4 dB (perdita 0,37), 3,3% dei campioni interpolati
- senza impulsi: uscita identica bit per bit (48k, 192k, 2,048M; con/senza portante forte); segnale forte manipolato non toccato
- FT8 210703_133430 in I/Q 96 kS/s, 100 impulsi/s: 20 pulito, 5 con impulsi, 18 con NB, 0 inventate (perse K1BZM DK8NE -10, K1JT HA5WA 73)
- guardia: 0/20/60/150 us -> 18/17/17/13 decodifiche: allargare il tratto peggiora, scelti 10 us. Soglia 12 dB dava 1 falso su 768k campioni di rumore puro: alzata a 14.
Manuali: solo .md (pandoc assente: manual_it/en.html e PDF da rigenerare). wsjtx_it.ts non toccato (nessuna stringa tr nuova).
