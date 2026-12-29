#ifndef NBM_LIVECQ_READ_HPP_
#define NBM_LIVECQ_READ_HPP_

// IC8TEM-Claude (29/12, voce 824, IC8TEM: «Tutte e due», «esplora il sito, ma direi di procedere comunque»): legge da LiveCQ di
// N6NU (https://livecq.n6nu.org) chi si sta sentendo sulla banda in uso. Al massimo una domanda al minuto, solo mentre la
// finestra e' aperta, mai durante decodifica o TX. L'indirizzo e' quello della pagina web del sito e non e' documentato: se cambia,
// qui si tace e si rallenta. Tutto cio' che arriva e' controllato prima di uscire da parse(). Prova: test_nbm_livecq_read

#include <functional>

#include <QByteArray>
#include <QDateTime>
#include <QElapsedTimer>
#include <QNetworkRequest>
#include <QObject>
#include <QPointer>
#include <QString>
#include <QTimer>
#include <QUrl>
#include <QVector>

class QNetworkReply;

namespace nbm
{
  namespace livecq
  {
    struct Report
    {
      QDateTime utc;
      QString call;
      QString grid;          // vuoto se manca
      QString mode;
      QString to;            // vuoto = CQ o QRZ
      bool qrz {false};
      int dB {0};
      double dt {0.};
      quint64 dialHz {0};
      QString spotter;
      QString spotterGrid;
      QString app;
    };

    // il numero con cui il sito chiama la banda (144139000 -> 144, 10450000000 -> 10368); 0 se non la tiene
    int siteBand (quint64 dialHz);

    QUrl reportsUrl (int band, int minutes, int rows);

    // Le righe buone, dalla piu' nuova; quelle con un campo strano si saltano. ok falso se la risposta non e' quella attesa
    QVector<Report> parse (QByteArray const& body, QDateTime const& nowUtc, int maxRows, bool * ok);

    class Reader final
      : public QObject
    {
      Q_OBJECT

    public:
      struct Limits
      {
        int tickMs {2000};
        int everyMs {60000};       // fra una domanda e l'altra, anche chiudendo e riaprendo la finestra
        int spreadMs {3000};       // ritardo a caso: non tutti insieme sul sito
        int retryMaxMs {900000};   // dopo un errore 2, 4, 8 minuti... fino a questo
        int timeoutMs {15000};
        int maxBytes {262144};
        int rows {100};             // il massimo della pagina web del sito
        int minutes {60};
      };
      enum class State {Off, NoBand, Waiting, Ok, Failing};
      using Get = std::function<QNetworkReply * (QNetworkRequest const&)>;

      Reader (QByteArray const& userAgent, Get get, std::function<quint64 ()> dialHz, std::function<bool ()> busy,
              Limits const& limits, QObject * parent = nullptr);
      ~Reader () override;

      void setActive (bool);       // vero solo con la casella accesa e la finestra a schermo
      State state () const {return state_;}
      int band () const {return band_;}
      int msToNext () const;       // quanto manca alla prossima domanda possibile

      Q_SIGNAL void stateChanged ();
      Q_SIGNAL void reports (QVector<nbm::livecq::Report> const&);   // vuoto quando cambia la banda
      Q_SIGNAL void failed (QString const& reason);                  // solo il primo errore di fila
      Q_SIGNAL void recovered ();

    private:
      void tick ();
      void ask ();
      void finish ();
      void fail (QString const& reason);
      void drop ();
      void setState (State);

      QByteArray const userAgent_;
      Get const get_;
      std::function<quint64 ()> const dialHz_;
      std::function<bool ()> const busy_;
      Limits const limits_;
      QTimer tick_;
      QTimer timeout_;
      QElapsedTimer clock_;        // non salta quando il PC corregge l'ora
      QPointer<QNetworkReply> reply_;
      State state_ {State::Off};
      int band_ {0};
      int failures_ {0};
      qint64 nextMs_ {0};
    };
  }
}

#endif
