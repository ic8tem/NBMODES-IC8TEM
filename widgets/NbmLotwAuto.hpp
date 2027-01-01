// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (28/12, voce 797, IC8TEM: «crea commit e compila» sulle idee dello studio di Signal DX, K9CJS): invio automatico a
// LoTW «con avviso se l'invio fallisce». Spento di serie. TQSL firma e manda: avviarlo a ogni QSO peserebbe sui PC vecchi, quindi
// i QSO vanno in una coda su disco (lotw-in-coda.adi) e partono insieme, 10 minuti dopo il primo e non piu' di una volta ogni 30.
// Un QSO esce dalla coda solo quando TQSL dice di averlo mandato (o che c'era gia'). Le regole qui sono pure, per i test.
// In --test-mode TQSL vero non parte mai: solo il programma finto in NBM_TEST_TQSL.
#ifndef NBM_LOTW_AUTO_HPP
#define NBM_LOTW_AUTO_HPP

#include <functional>
#include <QElapsedTimer>
#include <QObject>
#include <QPointer>
#include <QProcess>
#include <QString>
#include <QStringList>
#include <QTimer>
#include <QVector>

#include "widgets/NbmQsoFix.hpp"

class QTemporaryFile;

namespace nbm
{
  namespace lotwpolicy
  {
    constexpr qint64 kMinute = 60 * 1000;
    constexpr qint64 kStartDelayMs = 2 * kMinute;     // coda rimasta: non mentre il programma si apre
    constexpr qint64 kCollectMs = 10 * kMinute;       // dal primo QSO in coda
    constexpr qint64 kGapMs = 30 * kMinute;           // fra due avvii di TQSL
    constexpr qint64 kRunLimitMs = 5 * kMinute;       // oltre, TQSL aspetta una risposta che nessuno gli da' (password)
    constexpr int kMaxRecords = 500;

    enum class Outcome {Done, DoneSome, RetryLater, Stop};

    // codici di TQSL (lotw.arrl.org/lotw-help/cmdline): 0 mandati, 8 nessuno da mandare (gia' mandati o fuori dalle date del
    // certificato), 9 mandati solo alcuni, 3 risposta inattesa e 11 rete assente = si riprova; gli altri li risolve l'operatore
    inline Outcome outcome (int code)
    {
      if (code == 0) return Outcome::Done;
      if (code == 8 || code == 9) return Outcome::DoneSome;
      if (code == 3 || code == 11) return Outcome::RetryLater;
      return Outcome::Stop;
    }

    // il testo di TQSL parla di date: il certificato non copre i QSO. Se non lo si riconosce restano comunque in lotw-saltati.adi
    inline bool outsideDates (QString const& output)
    {
      return output.contains (QLatin1String ("date"), Qt::CaseInsensitive)
        && (output.contains (QLatin1String ("range"), Qt::CaseInsensitive) || output.contains (QLatin1String ("outside"), Qt::CaseInsensitive));
    }

    // 30, 60 minuti, poi 2 ore
    inline qint64 retryDelayMs (int attempts) {return attempts <= 1 ? kGapMs : attempts == 2 ? 2 * kGapMs : 4 * kGapMs;}

    struct State
    {
      bool busy {false}, stopped {false};
      int attempts {0};
      qint64 firstMs {-1};      // quando e' entrato il primo QSO in coda
      qint64 notBeforeMs {0};
    };

    // millisecondi da aspettare; 0 = adesso; -1 = niente da fare (e nessun timer)
    inline qint64 waitMs (State const& s, int queued, qint64 now)
    {
      if (queued <= 0 || s.busy || s.stopped) return -1;
      qint64 const due = qMax (s.notBeforeMs, s.firstMs < 0 ? 0 : s.firstMs + kCollectMs);
      return qMax<qint64> (0, due - now);
    }

    inline void apply (State& s, Outcome o, qint64 now)
    {
      s.busy = false;
      if (o == Outcome::Stop) {s.stopped = true; return;}
      if (o == Outcome::RetryLater) {++s.attempts; s.notBeforeMs = now + retryDelayMs (s.attempts); return;}
      s.attempts = 0;
      s.firstMs = now;          // quelli arrivati nel frattempo
      s.notBeforeMs = now + kGapMs;
    }
  }

  class LotwAuto final : public QObject
  {
    Q_OBJECT
  public:
    explicit LotwAuto (QString const& queueFile, QObject * parent = nullptr);
    ~LotwAuto ();
    // location: posizione di stazione di TQSL; call: il nominativo di quella posizione. Accendere riapre anche uno stop
    void setup (bool on, QString const& tqsl, QString const& location, QString const& call);
    bool enabled () const {return on_;}
    // vero = radio in trasmissione o decodifica in corso: TQSL non si avvia e si riguarda dopo un secondo
    void setBusyCheck (std::function<bool ()> f) {busy_ = std::move (f);}
    // myCall: vale se il record non ha STATION_CALLSIGN. Un QSO di un altro nominativo non si firma con questa posizione
    void submit (QString const& adifRecord, QString const& myCall);
    // voce 940: gli stessi QSO di nuovo, lo chiede l'operatore; quelli che aspettano gia' no
    void resend (QStringList const& records, QString const& myCall);
    // voce 940: QSO corretti nel log: quelli in coda si correggono li'; torna le loro chiavi
    QSet<QString> correct (qsofix::Fixes const& fixes);
    int queued () const {return queue_.size ();}
    QSet<QString> held () const {return qsofix::waiting (queue_, flight_, true);}   // voce 941: QSO in coda (qsofix::key)
    bool stopped () const {return state_.stopped;}
    static QString stationCall (QString const& adifRecord);   // vuoto se manca
    static QStringList arguments (QString const& location, QString const& file);
    Q_SLOT void sendNow ();                                    // salta l'attesa (prove)
    Q_SIGNAL void result (bool ok, QString detail);            // riga di stato
    Q_SIGNAL void failed (QString detail);                     // un avviso solo per serie di errori
  private:
    struct Entry {QString location, record;};
    friend QString& textOf (Entry& e) {return e.record;}   // qsofix
    friend QString const& textOf (Entry const& e) {return e.record;}
    void put (QStringList const& records, QString const& myCall);
    void pump ();
    void run ();
    void ended (int code, QString const& output);
    void save ();
    QString skippedFile () const;
    bool keepSkipped (QString const& why);
    QString queueFile_;
    QVector<Entry> queue_;
    bool on_ {false};
    QString tqsl_, location_, call_;
    lotwpolicy::State state_;
    int sent_ {0};
    qsofix::Flight flight_;   // voce 940
    std::function<bool ()> busy_;
    QPointer<QProcess> process_;
    QTemporaryFile * file_ {nullptr};
    QElapsedTimer clock_;
    QTimer timer_, limit_;
  };
}

#endif
