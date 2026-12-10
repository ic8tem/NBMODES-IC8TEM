# Compilazione del 10/12 (1.7.2)

- Prove: `prove-172.sh` in `wsjtx-build-172` (ctest -j 2 --timeout 300, poi --rerun-failed -j 1). 968 prove; 8 rosse al primo giro col PC carico (tre voci in compilazione a -j1), 4 al secondo.
- Le 4 rimaste (configuration_dialog_layout x3, configuration_udp_destinations) dipendevano solo da `QT_QPA_FONTDIR=C:/Windows/Fonts` esportato a tutto ctest: con offscreen il carattere «Helvetica» non esiste e FreeType prende il primo installato in ordine alfabetico (qui AcadEref di AutoCAD), con 'X' larga ~36 px: tendina della lingua 698 px, scheda Generale 740 px > 660 della pagina; avviso UDP alto 42 px invece di 84. Senza la variabile: 4/4 verdi. Diagnosi confermata da due verifiche indipendenti sullo stesso eseguibile. Tolta da `prove-172.sh`.
- Pacchetto: `pacchetto-172.sh` (configure 1.7.2, -j 3, package): SHA-256 1d4a77849b776acb434d7ae8133d69c75af58f3c99a5a9adc0904cf2130517b3.
- Linux: GitHub Actions `.github/workflows/nbmodes-linux.yml` sul ramo `linux-pacchetti` (parte al push), run 48572001364 verde al primo colpo; artefatti AppImage e .deb.
- Release v1.7.2 creata con lo script node della sessione (API REST, token da `git credential fill`), quattro file: installatore, AppImage, .deb, SHA256-1.7.2.txt.
