// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (11/12, voce 174): le finestre di Airscatter per i locatori della tabella KST si calcolano in un
// thread di lavoro, non piu' nel thread della finestra. Prima (voce 19) il primo elenco utenti dopo ogni giro di
// Airscatter (ogni 30 s) riempiva GridWindowsCache nel thread della GUI: con centinaia di utenti e di aerei la
// finestra restava ferma per secondi (docs/V19-PROCESSO-ESTERNO.md, 150 aerei x 100 utenti = 19 s senza prefiltro).
// PC vecchi (2 core): un solo lotto alla volta, in un pool proprio a un thread che scade da solo (nessun thread
// sempre vivo; il pool globale resta alla decodifica), a priorita' bassa; si passano solo copie a condivisione implicita (aerei e locatori, nessuna copia grande).
#ifndef NBM_AIRCRAFT_ASYNC_HPP
#define NBM_AIRCRAFT_ASYNC_HPP

#include <QList>
#include <QString>
#include <QStringList>
#include <atomic>
#include <functional>
#include <memory>

#include "NbmAircraft.hpp"

namespace nbm
{
  namespace aircraft
  {
    class GridWindowsJob
    {
    public:
      // chiamata nel thread di chi ha creato il lavoro quando un lotto e' entrato nella cache (chiavi dei locatori,
      // millisecondi di calcolo nel thread di lavoro)
      using Ready = std::function<void (QStringList const& grids, int elapsedMs)>;

      explicit GridWindowsJob (Ready ready = {});
      ~GridWindowsJob ();   // ferma il lotto in corso fra un locatore e l'altro; il risultato non arriva piu'
      GridWindowsJob (GridWindowsJob const&) = delete;
      GridWindowsJob & operator = (GridWindowsJob const&) = delete;

      // Finestre del locatore se sono gia' pronte per questo giro (generazione), mio locatore e corridoio.
      // Altrimenti falso, senza calcolare: il locatore va nel prossimo lotto, che parte al ritorno nell'event loop
      // (tutti i locatori di un elenco utenti in un lotto solo). Un locatore gia' nel lotto in corso non si ripete.
      bool windows (GeoPoint const& me, QString const& grid, QList<Aircraft> const& planes, quint64 generation,
                    QDateTime const& now, double corridorKm, QList<AsWindow> * out);

      // finestra KST chiusa o Airscatter spento: ferma il lotto in corso e scarta richieste e risultati
      void cancel ();

      bool running () const;
      int pending () const;
      GridWindowsCache const& cache () const;

      // per le prove: lotti partiti, lotti interrotti, massimo di lotti contemporanei (in tutto il programma)
      static int batches ();
      static int cancelledBatches ();
      static int maxParallel ();
      static void resetCounters ();
      static bool waitForDone (int ms = -1);   // aspetta il thread del pool proprio (per le prove)

    private:
      void start ();
      struct Impl;
      std::unique_ptr<Impl> d_;
    };

    // IC8TEM-Claude (24/12, IC8TEM: «porta le correzioni nella 1.14 di nbmodes», revisione): finestre verso il DX in
    // un thread di lavoro. Corrette le quote, il primo giro verso un DX nuovo legge da 11 a 30 mila pagine sparse dei
    // riquadri del terreno: fino a 3,2 s di finestra ferma sul PC di sviluppo, di piu' con un disco rigido lento.
    // Pool proprio a un thread: un lotto KST lungo non ritarda l'avviso, e i lavori girano uno dopo l'altro, quindi
    // cio' che solo loro toccano (riquadri e terreno gia' letti) non ha bisogno di mutex.
    class PathWindowsJob
    {
    public:
      struct Result
      {
        QList<AsWindow> windows;
        QString note;                          // modello usato, per il registro
        int ms {0};                            // calcolo nel thread di lavoro
      };
      using Work = std::function<Result (std::atomic_bool const& cancel)>;   // nel thread di lavoro
      using Done = std::function<void (Result const&)>;                      // nel thread di chi ha creato il lavoro

      PathWindowsJob ();
      ~PathWindowsJob ();                      // come cancel ()
      PathWindowsJob (PathWindowsJob const&) = delete;
      PathWindowsJob & operator = (PathWindowsJob const&) = delete;

      void start (Work work, Done done);       // un lavoro ancora in corso si annulla
      void cancel ();                          // done non arriva piu'
      bool running () const;
      static bool waitForDone (int ms = -1);   // per le prove

    private:
      struct Impl;
      std::unique_ptr<Impl> d_;
    };
  }
}

#endif
