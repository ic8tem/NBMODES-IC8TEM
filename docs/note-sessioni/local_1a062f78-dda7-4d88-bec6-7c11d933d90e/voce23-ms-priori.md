# Voce 23 (#12 riconoscitore MS a priori) — FATTA: commit 2b414aac7 sul ramo v23-ms-priori (worktree src-v23), niente push

Scelte di IC8TEM (8/12): pezzi FSK441 completati («?IC8TEM» in fondo alla riga, testo invariato); candidati nell'ordine
DX del QSO (+ mio nominativo, slot MA) -> attivi PSKReporter (pskValidated + pskHeardMe + elenco banda del filtro AP)
-> CALL3.TXT locale; riga sospetta mostrata, grigia con «?», niente auto-sequenza/Wait/risposta automatica/pskPost;
CPU senza limite.

File toccati (per il merge):
- nuovi: widgets/NbmMsPriori.{hpp,cpp}, widgets/mainwindow_mspriori.cpp, tests/unit/common/test_nbm_ms_priori.cpp,
  tools/mshv_ms/ms_priori_bench.cpp
- widgets/mainwindow.cpp: include + blocco in nbmFastDecodeLine subito dopo m_decodedGridHistory.observe;
  `!nbmMsDoubt` su processWaitReplyCall, updateRespondTarget, auto_sequence, pskPost (stessa funzione)
- widgets/mainwindow.h: forward decl + 4 membri dopo m_nbmApf
- widgets/displaytext.cpp: include + blocco subito dopo il segno (W)/(M)/(WM) (decodeSourceMark), NON vicino a N2
- widgets/NbmApFilter.hpp: accessore activeCalls() (una riga)
- CMake/Sources.cmake (2 righe), CMake/Mshv.cmake (blocco nuovo in fondo), tests/unit/common/CMakeLists.txt
- docs/COMMIT-MANCANTI.md voce 23
Nessuna stringa nuova per l'interfaccia (solo registro): nessun .ts cambiato.

Per la voce 24 (N5): NbmFalseDecode.* non toccati. Il mio segno grigio e' nbm::msPrioriMark() (struct text+doubtful),
azzerato a ogni riga; se N5 segna le stesse righe MS, i due segni si sommano in fondo alla riga.
Per la voce 10 (FSK441): le righe FSK441 della radio oggi vanno solo al display MS (lambda MshvEngine::decoded in
mainwindow_nbmlayout.cpp manda a nbmFastDecodeLine solo MSK144). Il riconoscitore agisce su tutto cio' che passa da
nbmFastDecodeLine con m_nbmFastModeLabel/m_mode di un modo MS: se la voce 10 manda le righe FSK441 li', sono coperte.
