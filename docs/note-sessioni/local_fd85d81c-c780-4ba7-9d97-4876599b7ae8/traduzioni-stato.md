# Traduzioni — stato (sessione di unione)

19 lingue straniere unite e committate; poi 4 passate di rilettura per i "testi misti" (agenti + verifica avversaria), 2107 correzioni in tutto, un commit per lingua e per passata. Tutte: 0 scartate dai controlli, lrelease senza voci non finite.

Trovato nel CODICE (non toccato, fuori dal mio compito):
- widgets/mainwindow.cpp:13361, widgets/mainwindow_slots.cpp:606 e :657 fanno ui->tuneButton->setText("Tune") senza tr(): dopo ogni Tune il pulsante torna in inglese in tutte le lingue. Probabilmente ci sono altri setText/QString letterali senza tr() che causano testi misti a schermo.

Italiano fatto: ffd5675d3 (439 nuove + 255 correzioni, unione per contesto+sorgente, 4159 voci 0 non finite).
Strumenti in tr/tools: verify.py sample.py mixed*.py itcheck.py same.py latin.py labels.py revin.py run.sh commit*.sh
