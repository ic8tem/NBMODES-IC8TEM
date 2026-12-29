#ifndef NBM_LIVECQ_HPP_
#define NBM_LIVECQ_HPP_

// IC8TEM-Claude (29/12, voce 811, IC8TEM: «deve poter scaricare le decodifiche sul sito livecq n6nu»): le decodifiche Q65 e
// JT65 al sito LiveCQ di N6NU (https://livecq.n6nu.org). Indirizzo, campi e significato dei segni sono quelli che il sito
// riceve gia' da WS, QMAP e MAP65; qui il codice e' scritto da zero. Prova: test_nbm_livecq

#include <functional>

#include <QDateTime>
#include <QHash>
#include <QObject>
#include <QQueue>
#include <QString>
#include <QTimer>
#include <QUrlQuery>

#include "Network/LiveCQUpload.hpp"

class DecodedText;

namespace nbm
{
  namespace livecq
  {
    // la stazione che riceve e il periodo della riga (DecodeOperatingContext)
    struct Reception
    {
      QString mode;                 // «Q65», «JT65»
      int submode {0};              // 0 = A
      double trPeriod {0.};
      quint64 dialHz {0};
      QString myCall;
      QString myGrid;
    };

    // Q65 su ogni banda, JT65 solo da 50 MHz in su: il sito e' per l'EME, il JT65 in HF non c'entra
    bool modeWanted (QString const& mode, quint64 dialHz);

    // vuoto se la riga non va mandata: modo non accettato, riga dubbia, testo libero, nominativo non valido, la mia
    // stazione, nominativo o locatore mio mancanti
    QUrlQuery spot (DecodedText const& line, Reception const& rx, QDateTime const& nowUtc);

    // Coda e invio. Tutto sul giro degli eventi, una richiesta per volta; mentre busy() e' vero (decodifica, TX) aspetta.
    // Senza rete tace e riprova sempre piu' di rado; gli spot vecchi si buttano. Finche' non arriva il primo spot non
    // esiste nessun oggetto di rete.
    class Sender final
      : public QObject
    {
      Q_OBJECT

    public:
      struct Limits
      {
        int queue {200};            // oltre si butta il piu' vecchio
        int attempts {3};           // per ogni spot
        int busyPollMs {2000};
        int timeoutMs {15000};
        int retryFirstMs {30000};   // poi il doppio ogni volta
        int retryMaxMs {300000};
        qint64 maxAgeMs {900000};   // il sito mostra l'attivita' del momento
      };

      explicit Sender (QByteArray const& userAgent, std::function<bool ()> busy, QObject * parent = nullptr);
      // per le prove: transport con un server finto, resta di chi lo crea
      Sender (QByteArray const& userAgent, std::function<bool ()> busy, LiveCQUpload::Transport *, Limits const&,
              QObject * parent = nullptr);

      // falso se non entra in coda: stessa stazione gia' mandata in questo periodo, o --test-mode
      bool add (QUrlQuery const&, double trPeriod);
      void clear ();
      int pending () const {return queue_.size ();}

      Q_SIGNAL void failed (QString const& reason, int pending);   // solo il primo errore di fila
      Q_SIGNAL void recovered ();

    private:
      struct Item {QUrlQuery query; qint64 addedMs; int attempts;};

      void pump ();
      void wait (qint64 ms);
      void done ();
      void error (QString const& reason);

      QByteArray const userAgent_;
      std::function<bool ()> const busy_;
      LiveCQUpload::Transport * const transport_;
      Limits const limits_;
      LiveCQUpload * upload_ {nullptr};
      QQueue<Item> queue_;
      QHash<QString, qint64> sentPeriod_;
      QTimer next_;
      QTimer timeout_;
      bool inFlight_ {false};
      int failures_ {0};
      qint64 retryAtMs_ {0};
    };
  }
}

#endif
