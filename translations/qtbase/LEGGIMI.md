# Traduzioni di base di Qt (qtbase_*.qm)

Pulsanti e dialoghi standard di Qt (OK, Annulla, Sì/No, Apri file…) nelle lingue di NBMODES.

- Origine: traduzioni ufficiali di Qt 5.15.13 (modulo qttranslations, licenza LGPLv3/GPLv2+ come Qt),
  copiate senza modifiche dalla cartella `apps/Qt5/translations` di un'installazione di QGIS 3.44
  (9/12, voce 45). Compatibili con Qt 5.15.19 di MSYS2: i testi di qtbase non cambiano tra le 5.15.x.
- Uso: `CMakeLists.txt` le prende solo se in `QT_TRANSLATIONS_DIR` manca il file della lingua
  (pacchetto MSYS2 `mingw-w64-ucrt-x86_64-qt5-translations` non installato). Con il pacchetto
  installato vincono i file del pacchetto.
- Lingue: ar, he, ca, cs, da, de, en, es, fr, hr, hu, it, ja, ko, lv, nl, pl, pt_BR (usato anche per pt),
  ru, sk, tr, uk, zh_CN (per zh), zh_TW. Qt 5.15 non ha et, sv, nb, ro, el, lt, hi, id, is, th, ur, sl.
  Per queste 12 i pulsanti standard (OK, Annulla, Sì, No, Salva…) sono nel contesto `QPlatformTheme` di
  `translations/wsjtx_<lingua>.ts` (voce 751, prova `test_nbm_qt_buttons`); il resto dei dialoghi di Qt è in inglese.
