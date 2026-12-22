#ifndef NBM_LAZY_ALLOC_HPP_
#define NBM_LAZY_ALLOC_HPP_
// NBMODES-IC8TEM: memoria a zeri "su richiesta" per le grandi aree audio (dec_data_t: 48 MB, di cui
// 43 MB per 30 minuti di audio, pensati per FST4W-1800). Il sistema operativo fornisce pagine già a
// zero e le rende residenti solo quando vengono scritte: in FT8 si usano i primi 15 secondi.
// Con new T{} invece tutte le pagine venivano scritte a zero all'avvio e restavano occupate.
#include <cstddef>

namespace nbm
{
  void * lazy_zero_alloc (std::size_t n);         // lancia std::bad_alloc se manca memoria
  void lazy_free (void * p, std::size_t n);

  // IC8TEM-Claude (17/12, voce 481 A9, IC8TEM: «Sì, stasera»): su Windows l'area e' solo riservata (MEM_RESERVE) e un
  // gestore delle eccezioni (AddVectoredExceptionHandler) impegna (MEM_COMMIT) a pezzi da 1 MB la parte che il programma
  // legge o scrive la prima volta: qualsiasi codice in modo utente (C++, Fortran, memcpy) funziona come prima, anche
  // oltre il periodo. Prima d2 (1800 s per FST4W-1800) era impegnato tutto: 43 MB per copia. Le pagine impegnate restano
  // fino alla chiusura (dopo un modo da 1800 s l'impegnata resta quella). Su Linux mmap e' gia' pigro.
  // ATTENZIONE: il kernel non passa dal gestore. Prima di dare una di queste aree a un'API di sistema (ReadFile,
  // WriteFile, fwrite, recv, buffer di waveIn/WASAPI) chiamare lazy_commit sulla parte usata e controllare il risultato,
  // altrimenti la chiamata fallisce con ERROR_NOACCESS senza nessun crash. Oggi nessun punto lo fa: si copia sempre prima.
  bool lazy_commit (void const * p, std::size_t n);   // falso se manca memoria impegnata
  // codice dell'eccezione sollevata quando Windows non da' altra memoria impegnata (STATUS_COMMITMENT_LIMIT)
  constexpr unsigned long kLazyCommitFailed = 0xC000012DUL;
  // azzera [p, p + n) toccando solo le pagine gia' impegnate (le altre sono gia' a zero): stesso risultato di memset,
  // senza impegnare memoria nuova
  void lazy_zero (void * p, std::size_t n);
  std::size_t lazy_committed_bytes (void const * base);   // solo per le prove: byte impegnati dell'area, 0 se non e' pigra

  template<typename T> struct LazyDelete
  {
    void operator () (T * p) const { lazy_free (p, sizeof (T)); }
  };

  // IC8TEM-Claude (20/12, voce 550, G1): come lazy_zero_alloc ma senza eccezioni, per chi la chiama dal Fortran
  // (nbm_foxwave_set_allocator in commons.h): NULL se manca memoria. Un'eccezione C++ non deve attraversare il Fortran.
  inline void * lazy_zero_alloc_or_null (std::size_t n) noexcept
  {
    try {return lazy_zero_alloc (n);} catch (...) {return nullptr;}
  }

  // Solo per tipi "plain old data": i byte a zero sono già un oggetto valido.
  template<typename T> T * lazy_zero_new () { return static_cast<T *> (lazy_zero_alloc (sizeof (T))); }
}
#endif
