# MS-dB (sessione laterale, 5/12)
Commit badac0987 «MS-dB: doppia passata MSK144, dB di MSHV sulla scala di WSJT-X».
- Banco: target nbm_msk144_dbcal (CMake/Mshv.cmake, solo WSJT_ENABLE_TESTS, EXCLUDE_FROM_ALL), exe in NBMODES-build/wsjtx-tests.
  Uso: nbm_msk144_dbcal [-ftol N] [-rx F] [-depth D] *.wav  (PATH con fftw-prefix/bin, hamlib-prefix/bin, /ucrt64/bin)
- Dati: C:/Users/IC8TEM/AppData/Local/Temp/claude/s/688560377487/scratchpad/msdb/ (one.tsv, weak.tsv, all.tsv, real.tsv; WAV in one/ weak/ sim/ real/ base/)
- I WAV in AppData/Local/NBMODES-*/save sono tutti FT8: MSK144 reali solo samples/MSK144 (2).
- Seguiti possibili (non fatti): secondo canale SDR stessa frequenza (m_nbmMshv2, righe senza sorgente) resta in dB MSHV;
  parser DF di MshvEngine (NbmMshvEngine.cpp ~56) da' DF 0 quando l'identificatore MSHV non e' '*' (es. '^').
