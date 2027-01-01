// SPDX-License-Identifier: GPL-3.0-or-later
#include "widgets/NbmLotwAuto.hpp"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QRegularExpression>
#include <QSaveFile>
#include <QTemporaryFile>
#include <climits>

#include "Logger.hpp"
#include "widgets/NbmLogBatchUpload.hpp"
#include "widgets/NbmNotSent.hpp"
#include "moc_NbmLotwAuto.cpp"

#ifdef Q_OS_WIN
#include <windows.h>
#endif

namespace nbm
{
  using namespace lotwpolicy;

  LotwAuto::LotwAuto (QString const& queueFile, QObject * parent)
    : QObject {parent}
    , queueFile_ {queueFile}
  {
    QFile f {queueFile_};
    if (f.open (QIODevice::ReadOnly | QIODevice::Text))
      for (auto const& l : QString::fromUtf8 (f.readAll ()).split ('\n', Qt::SkipEmptyParts))
        {
          int const tab = l.indexOf ('\t');
          if (tab >= 0 && tab + 1 < l.size ()) queue_ << Entry {l.left (tab), l.mid (tab + 1)};
        }
    clock_.start ();
    state_.notBeforeMs = kStartDelayMs;
    timer_.setSingleShot (true);
    limit_.setSingleShot (true);
    connect (&timer_, &QTimer::timeout, this, &LotwAuto::run);
    connect (&limit_, &QTimer::timeout, this, [this] {
        if (!process_) return;
        // e' il processo avviato qui: si chiude quello e basta
        process_->disconnect (this);
        process_->kill ();
        process_->deleteLater ();
        process_ = nullptr;
        ended (-2, tr ("TQSL did not finish in 5 minutes: maybe the certificate asks for a password"));
      });
  }

  LotwAuto::~LotwAuto ()
  {
    // alla chiusura i QSO restano in coda: se TQSL li aveva gia' mandati, la prossima volta li salta da solo
    if (process_)
      {
        process_->disconnect (this);
        process_->kill ();
        process_->waitForFinished (1000);
      }
    delete file_;
  }

  void LotwAuto::setup (bool on, QString const& tqsl, QString const& location, QString const& call)
  {
    on_ = on;
    tqsl_ = tqsl;
    location_ = location;
    call_ = call.trimmed ().toUpper ();
    if (on) {state_.stopped = false; state_.attempts = 0;}
    pump ();
  }

  QString LotwAuto::stationCall (QString const& record)
  {
    static QRegularExpression const re {QStringLiteral ("<STATION_CALLSIGN:(\\d+)(?::[A-Za-z])?>"), QRegularExpression::CaseInsensitiveOption};
    auto const m = re.match (record);
    return m.hasMatch () ? record.mid (m.capturedEnd (0), m.captured (1).toInt ()).trimmed ().toUpper () : QString {};
  }

  // come l'invio a mano (NbmLogBatchUpload): -q ed -x senza finestre, -a compliant salta i QSO gia' mandati, -d niente date, -u manda
  QStringList LotwAuto::arguments (QString const& location, QString const& file)
  {
    return {"-q", "-l", location, "-a", "compliant", "-u", "-d", "-x", file};
  }

  void LotwAuto::submit (QString const& adifRecord, QString const& myCall) {put ({adifRecord}, myCall);}

  void LotwAuto::resend (QStringList const& records, QString const& myCall)
  {
    auto already = qsofix::waiting (queue_, flight_);
    QStringList go;
    for (auto const& r : records)
      if (auto const k = qsofix::key (r); !already.contains (k)) {already << k; go << qsofix::closed (r);}
    put (go, myCall);
  }

  void LotwAuto::put (QStringList const& records, QString const& myCall)
  {
    if (!on_) return;
    QStringList others;
    bool added = false;
    for (auto const& r : records)
      {
        auto const rec = r.simplified ();
        if (rec.isEmpty ()) continue;
        auto call = stationCall (rec);
        if (call.isEmpty ()) call = myCall.trimmed ().toUpper ();
        if (!call_.isEmpty () && call != call_)
          {
            LOG_INFO ("LOTW automatico: QSO di " << call.toStdString () << " non messo in coda, la posizione di TQSL e' di " << call_.toStdString ());
            if (!others.contains (call)) others << call;
            continue;
          }
        if (queue_.isEmpty ()) state_.firstMs = clock_.elapsed ();
        queue_ << Entry {location_, rec};
        added = true;
      }
    if (!others.isEmpty ())
      Q_EMIT result (false, tr ("QSO of %1 not sent to LoTW: the TQSL station location is for %2").arg (others.join (QStringLiteral (", ")), call_));
    if (!added) return;
    save ();
    pump ();
  }

  QSet<QString> LotwAuto::correct (qsofix::Fixes const& fixes)
  {
    auto const done = qsofix::replace (queue_, flight_, fixes);
    save ();   // anche la correzione di un QSO in viaggio
    return done;
  }

  void LotwAuto::save ()
  {
    if (queue_.isEmpty ()) {QFile::remove (queueFile_); return;}
    QSaveFile f {queueFile_};
    if (f.open (QIODevice::WriteOnly))
      {
        for (int i = 0; i < queue_.size (); ++i) f.write ((queue_[i].location + '\t' + qsofix::onDisk (queue_, flight_, i) + '\n').toUtf8 ());
        if (f.commit ()) return;
      }
    LOG_ERROR ("LOTW automatico: la coda non si scrive in " << queueFile_.toStdString ());
  }

  // TQSL usa gli stessi codici per «gia' mandati» e «fuori dalle date del certificato»: quei QSO si tengono da parte, non si perdono
  QString LotwAuto::skippedFile () const {return QFileInfo {queueFile_}.absoluteDir ().absoluteFilePath (QStringLiteral ("lotw-saltati.adi"));}

  // voce 941: col motivo, per la finestra «Non inviati»
  bool LotwAuto::keepSkipped (QString const& why)
  {
    QList<notsent::Entry> skipped;
    for (int i = 0; i < sent_ && i < queue_.size (); ++i) skipped << notsent::Entry {notsent::Kind::Lotw, queue_[i].record, why};
    if (!notsent::Store {QFileInfo {queueFile_}.absolutePath ()}.add (skipped))
      {
        LOG_ERROR ("LOTW automatico: non si scrive " << skippedFile ().toStdString () << ", i QSO restano in coda");
        return false;
      }
    return true;
  }

  void LotwAuto::pump ()
  {
    auto const wait = on_ ? waitMs (state_, queue_.size (), clock_.elapsed ()) : -1;
    if (wait < 0) timer_.stop ();
    else timer_.start (int (qMin<qint64> (wait, INT_MAX)));
  }

  void LotwAuto::sendNow ()
  {
    state_.notBeforeMs = 0;
    state_.firstMs = -1;
    pump ();
  }

  void LotwAuto::run ()
  {
    if (!on_ || state_.busy || state_.stopped || queue_.isEmpty ()) return;
    if (busy_ && busy_ ()) {timer_.start (1000); return;}
    state_.busy = true;
    if (tqsl_.isEmpty () || !QFile::exists (tqsl_)) {ended (-1, tr ("TQSL not found")); return;}
    // un avvio solo con QSO della stessa posizione: gli altri al giro dopo. Entrati senza posizione = quella di adesso
    for (auto& e : queue_) if (e.location.isEmpty ()) e.location = location_;
    auto const location = queue_.first ().location;
    if (location.isEmpty ()) {ended (-1, tr ("the TQSL station location is missing")); return;}
    QStringList records;
    while (records.size () < queue_.size () && records.size () < kMaxRecords && queue_[records.size ()].location == location)
      records << queue_[records.size ()].record;
    sent_ = records.size ();
    flight_ = {};
    flight_.count = sent_;
    delete file_;
    file_ = new QTemporaryFile {QDir::temp ().absoluteFilePath ("nbmodes-lotw-XXXXXX.adi")};
    auto const data = LogBatchUpload::adif (records).toUtf8 ();
    if (!file_->open () || file_->write (data) != data.size () || !file_->flush ())
      {
        ended (-1, tr ("cannot write the temporary file"));
        return;
      }
    file_->close ();
    process_ = new QProcess {this};
    process_->setProcessChannelMode (QProcess::MergedChannels);
#ifdef Q_OS_WIN
    // sotto la decodifica: su un PC con due core la firma non deve rubarle tempo
    process_->setCreateProcessArgumentsModifier ([] (QProcess::CreateProcessArguments * a) {a->flags |= BELOW_NORMAL_PRIORITY_CLASS;});
#endif
    connect (process_.data (), QOverload<int, QProcess::ExitStatus>::of (&QProcess::finished), this, [this] (int code, QProcess::ExitStatus status) {
        auto const out = QString::fromLocal8Bit (process_->readAll ()).simplified ();
        process_->deleteLater ();
        process_ = nullptr;
        ended (status == QProcess::NormalExit ? code : -1, out);
      });
    connect (process_.data (), &QProcess::errorOccurred, this, [this] (QProcess::ProcessError e) {
        if (e != QProcess::FailedToStart || !process_) return;   // gli altri errori arrivano anche da finished
        auto const why = process_->errorString ();
        process_->deleteLater ();
        process_ = nullptr;
        ended (-1, why);
      });
    LOG_INFO ("LOTW automatico: " << sent_ << " QSO a TQSL, " << queue_.size () << " in coda");
    limit_.start (int (kRunLimitMs));
    process_->start (tqsl_, arguments (location, file_->fileName ()));
  }

  void LotwAuto::ended (int code, QString const& output)
  {
    limit_.stop ();
    delete file_;
    file_ = nullptr;
    auto const o = outcome (code);
    apply (state_, o, clock_.elapsed ());
    // voce 940: QSO corretti mentre TQSL lavorava: da qui in poi (di nuovo in coda, o messi da parte) valgono corretti
    if (o == Outcome::Done) flight_ = {};
    else if (o == Outcome::DoneSome)
      {
        for (auto it = flight_.newer.constBegin (); it != flight_.newer.constEnd (); ++it) if (it.key () < queue_.size ()) queue_[it.key ()].record = it.value ();
        flight_ = {};
      }
    else if (qsofix::land (queue_, flight_)) save ();
    LOG_INFO ("LOTW automatico: TQSL codice " << code << " " << output.left (200).toStdString ());
    auto const detail = tr ("TQSL error %1: %2").arg (code).arg (output.left (160));
    switch (o)
      {
      case Outcome::Done:
      case Outcome::DoneSome:
        if (o == Outcome::DoneSome)
          {
            // disco pieno o file bloccato: restano in coda, e fra 30 minuti TQSL salta da solo quelli gia' mandati
            if (!keepSkipped (output)) {state_.firstMs = -1; Q_EMIT result (false, detail); break;}
          }
        else
          {
            QList<notsent::Entry> done;
            for (int i = 0; i < sent_ && i < queue_.size (); ++i) done << notsent::Entry {notsent::Kind::Lotw, queue_[i].record, {}};
            notsent::Store {QFileInfo {queueFile_}.absolutePath ()}.remove (done);
          }
        queue_.remove (0, qMin (sent_, int (queue_.size ())));
        save ();
        Q_EMIT result (true, o == Outcome::Done ? tr ("%1 QSOs signed and sent to LoTW").arg (sent_)
                                                : tr ("LoTW: some QSOs skipped by TQSL (already sent, or outside the dates of the certificate)"));
        if (o == Outcome::DoneSome && lotwpolicy::outsideDates (output))
          Q_EMIT failed (tr ("TQSL skipped QSOs outside the dates of the certificate: %1. They are kept in %2: send them by hand after renewing it.")
                           .arg (output.left (160), skippedFile ()));
        break;
      case Outcome::RetryLater:
        if (state_.attempts == 1) Q_EMIT failed (tr ("%1. The QSOs stay in the queue and NBMODES tries again by itself.").arg (detail));
        break;
      case Outcome::Stop:
        Q_EMIT failed (tr ("%1. The QSOs stay in the queue: they are sent again when you turn the option off and on, or at the next start.").arg (detail));
        break;
      }
    pump ();
  }
}
