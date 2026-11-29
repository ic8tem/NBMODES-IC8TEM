# N1 – rete che riconosce i segmenti del display MS

1. `python3 gen_ms_periods.py <seme> <quanti> <cartella>`: periodi MSK144 di 30 s simulati con meteore
   (salita 2-12 ms, coda 20-600 ms), aerei (inviluppo lento, Doppler lineare 5-40 Hz/s), scintille e portanti,
   con le etichette in `labels_<seme>.json`. Serve `base/000000_000001.wav` da `msk144sim ... 30 1500 30 40 1`.
2. `nbm_ping_features <wav...> > train.csv`: caratteristiche dei segmenti, lo stesso codice C++ del programma.
3. `python3 train_pingnet.py`: rete 12-32-5 (ReLU, softmax, pesi per classe, Adam), scrive `lib/nbm_pingnet_weights.hpp`.

Seconda versione (29/11, 1600 periodi di addestramento, 150 di prova): meteore 79% (85% meteora o aereo), scintille 93%, portanti 88%,
aereo 64% (il resto quasi tutto "rumore": frammenti deboli ai bordi del passaggio).
