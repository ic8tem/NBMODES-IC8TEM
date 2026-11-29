# N1 – rete che riconosce i segmenti del display MS

1. `python3 gen_ms_periods.py <seme> <quanti> <cartella>`: periodi MSK144 di 30 s simulati con meteore
   (salita 2-12 ms, coda 20-600 ms), aerei (inviluppo lento, Doppler lineare 5-40 Hz/s), scintille e portanti,
   con le etichette in `labels_<seme>.json`. Serve `base/000000_000001.wav` da `msk144sim ... 30 1500 30 40 1`.
2. `nbm_ping_features <wav...> > train.csv`: caratteristiche dei segmenti, lo stesso codice C++ del programma.
3. `python3 train_pingnet.py`: rete 12-24-5 (ReLU, softmax, pesi per classe), scrive `lib/nbm_pingnet_weights.hpp`.

Prima versione (29/11), 150 periodi di prova: meteore 75% (81% meteora o aereo), scintille 93%, portanti 90%,
aereo 64% (il resto quasi tutto "rumore": frammenti deboli ai bordi del passaggio).
