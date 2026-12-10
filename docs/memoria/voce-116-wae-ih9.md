# Voce 116 — WAE con IH9 e cty.dat vero (10/12)

- Voce 35 di COMMIT-MANCANTI. Ramo `v116-wae-ih9` (da rel172), worktree `src-v116`, build `wsjtx-build-v116`, script `build-v116.sh` (-j 1).
- Nel cty.dat del programma: IG9 e IH9 = WAE «African Italy» (prefisso principale *IG9, CQ 33, AF), DXCC «Italy»; IT9 = WAE «Sicily». La logica in `AD1CCty` era già giusta (prova sul cty.dat vero in `test_ad1c_cty`, 6/12).
- Regola: c'è una sola scelta dell'entità, `LogBook::entity_view()` (WAE se Impostazioni › «includi entità WAE», altrimenti DXCC). Chi mostra un nome di paese accanto a un «nuovo» calcolato con `LogBook::match` deve usare quella. L'avviso del desktop (ATNO/nuovo sulla banda) resta sempre DXCC: un WAE nuovo con l'Italia già lavorata colora la riga ma non avvisa.
- Errore trovato e corretto: «Info nominativo» scriveva sempre il nome DXCC («Italy») ma il «nuovo» veniva dal WAE: con le WAE accese IH9 in 20 m risultava «Italy — nuovo» con l'Italia già lavorata in 20 m. Ora mostra «African Italy (IG9)».
- Ritocco: Ricercati e DXpedition con l'entità fra virgolette accettano anche il nome WAE («"African Italy"», «"Sicily"»).
- Prova `test_nbm_wae_ih9` (tests/unit/common): cty.dat vero + log ADIF finto (IK0AAA 20 m, IH9BBB 40 m), WAE spente e accese; compila dentro anche `widgets/NbmCallInfo.cpp` e `NbmKeychain.cpp` per provare la finestra Info.
- Sulla riga decodificata e nel WAE si scrive il nome ABBREVIATO di cty.dat: IH9 con le WAE accese appare «AF Italy».
- Trappole della prova: la chiave delle impostazioni è `Configuration/IncludeWAEEntities` (non senza gruppo); Configuration rilegge le regole delle notifiche (`nbm::notifyRules()`), quindi gli avvisi del desktop vanno accesi DOPO averla costruita.
- Esito 10/12: commit 03686c8c9; test_nbm_wae_ih9 6/6 (controprova: senza la correzione di Info nominativo fallisce waeView), test_ad1c_cty 81/81, test_nbm_dxcc_alert 13/13, test_nbm_callinfo 11/11. Non provato a vista (exe non compilato), ctest completo non lanciato.
