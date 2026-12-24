# NBMODES-IC8TEM: novità dalla 1.14.0 alla 1.15.0

Elenco per voce di lavoro. Fra parentesi chi l'ha chiesto. Le decisioni di IC8TEM sono in `docs/REQUISITI-IC8TEM.md`.

- **Voce 774 (IC8TEM):** Q65 e JT65 sempre abilitati, senza lucchetto. Le vecchie scelte salvate non contano più. Resta sperimentale, col lucchetto, solo JTTY.
- **Voce 775 (IC8TEM):** aircraft scatter, adsb.fi al posto di airplanes.live, che ora chiede una chiave. Riserve invariate: VHF e Superiori, poi OpenSky dopo 2 minuti. adsb.fi è citato col collegamento in «Dati aerei» e in Informazioni.
- **Voce 773 (IC8TEM):** aircraft scatter col terreno di LIVETROPOVHF. Quote lette giuste (prima sempre 0), rifrazione a strati dal profilo GFS per ogni stazione, 4/3 se i dati mancano o sono scaduti. Il calcolo gira in un thread a parte e si annulla se cambia il DX. L'avviso vale anche per l'aereo entrato durante il calcolo.
- **Voce 776 (IC8TEM):** aircraft scatter, deriva del Doppler di ogni passaggio in Hz/s, nell'avviso e nella finestra «Aircraft scatter: deriva dei passaggi (Q65)…». In Q65 anche lo spostamento in una trasmissione e il Max Drift consigliato, 0 o 50.
- **Voce 777:** Q65-120F, cercate anche le larghezze di C, D ed E (76-345 Hz) oltre a quelle di prima. Difetto ereditato da WSJT-X, trovato confrontando Q65Live di OZ9AAR. Prova `test_q65_120f_wide`.

Limite noto: la tabella della chat KST calcola ancora gli aerei con terra liscia.
