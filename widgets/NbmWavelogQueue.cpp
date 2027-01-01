// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (10/12, voce 203): coda dei QSO per Wavelog/Cloudlog, vedi NbmWavelogQueue.hpp
#include "widgets/NbmWavelogQueue.hpp"

#include <QDateTime>
#include <QFile>
#include <QSaveFile>
#include <QTimer>
#include "Network/CloudlogConfiguration.hpp"

namespace nbm
{
  namespace wavelog
  {
    QStringList loadQueue (QString const& file)
    {
      QStringList out;
      QFile f {file};
      if (f.open (QIODevice::ReadOnly))
        for (auto l : QString::fromUtf8 (f.readAll ()).split (QLatin1Char ('\n'), Qt::SkipEmptyParts))
          {
            if (l.endsWith (QLatin1Char ('\r'))) l.chop (1);
            if (!l.trimmed ().isEmpty ()) out << l;   // gli spazi in fondo restano: possono far parte del campo
          }
      return out;
    }

    bool saveQueue (QString const& file, QStringList const& records)
    {
      if (records.isEmpty ())
        {
          QFile::remove (file);
          return true;
        }
      QSaveFile f {file};
      if (!f.open (QIODevice::WriteOnly)) return false;
      f.write (records.join (QLatin1Char ('\n')).toUtf8 () + '\n');
      return f.commit ();
    }

    Queue::Queue (Cloudlog * cloudlog, CloudlogConfiguration const * config, std::function<bool ()> enabled,
                  QString const& queueFile, QObject * parent)
      : QObject {parent}
      , cloudlog_ {cloudlog}
      , config_ {config}
      , enabled_ {std::move (enabled)}
      , file_ {queueFile}
      , records_ {loadQueue (queueFile)}
      , timer_ {new QTimer {this}}
    {
      timer_->setSingleShot (true);
      connect (timer_, &QTimer::timeout, this, &Queue::pump);
      connect (cloudlog_, &Cloudlog::qso_upload_finished, this, &Queue::finished);
    }

    void Queue::submit (QByteArray const& adif)
    {
      auto const r = oneLine (adif);
      if (r.trimmed ().isEmpty ()) return;
      records_ << r;
      save ();
      retries_ = 0;   // un QSO nuovo: si riprova subito anche quelli fermi
      pump ();
    }

    void Queue::resend (QStringList const& records)
    {
      auto already = qsofix::waiting (records_, flight_);
      for (auto const& record : records)
        {
          auto const k = qsofix::key (record);
          if (already.contains (k)) continue;
          already << k;
          records_ << oneLine (qsofix::closed (record).toUtf8 ());
        }
      save ();
      retries_ = 0;
      pump ();
    }

    void Queue::save ()
    {
      QStringList lines;
      for (int i = 0; i < records_.size (); ++i) lines << qsofix::onDisk (records_, flight_, i);
      saveQueue (file_, lines);
    }

    QSet<QString> Queue::correct (qsofix::Fixes const& fixes)
    {
      auto const done = qsofix::replace (records_, flight_, fixes);
      save ();   // anche la correzione di un QSO in viaggio
      return done;
    }

    void Queue::pump ()
    {
      if (records_.isEmpty ()) return;
      if (!enabled_ || !enabled_ ())
        {
          // invio spento nelle Impostazioni: si guarda di nuovo fra 2 minuti (riacceso, la coda riparte da sola)
          if (!timer_->isActive ()) timer_->start (retryDelayMs (0));
          return;
        }
      auto const now = QDateTime::currentMSecsSinceEpoch ();
      if (busy_ && now - busySinceMs_ < 120000) return;   // uno alla volta
      timer_->stop ();
      if (qsofix::land (records_, flight_)) save ();   // risposta mai arrivata
      flight_.count = 1;
      busy_ = true;
      busySinceMs_ = now;
      cloudlog_->logQso (records_.first ().toUtf8 ());
    }

    void Queue::finished (Cloudlog::UploadResult const& result)
    {
      if (!busy_) return;   // risposta di un invio non nostro, o arrivata dopo i 2 minuti
      busy_ = false;
      auto const key = config_ ? config_->cloudlog_api_key () : QString {};
      auto message = result.message;
      if (!result.detail.isEmpty ()) message += QStringLiteral (" — ") + result.detail;
      message = redact (message, key);
      if (Cloudlog::UploadStatus::UnexpectedResponse == result.status) ++oddTries_;
      switch (outcome (result.status, result.httpStatusCode, oddTries_))
        {
        case Outcome::Done:
          flight_ = {};
          if (!records_.isEmpty ()) records_.removeFirst ();
          save ();
          retries_ = 0;
          oddTries_ = 0;
          Q_EMIT status (true, message, records_.size ());
          pump ();
          break;
        case Outcome::Drop:
          // rifiutata la versione sbagliata, corretta mentre era in viaggio: adesso si prova quella giusta
          if (!qsofix::land (records_, flight_) && !records_.isEmpty ()) records_.removeFirst ();
          save ();
          oddTries_ = 0;
          message = tr ("QSO discarded: %1").arg (message);
          Q_EMIT status (false, message, records_.size ());
          pump ();
          break;
        case Outcome::Retry:
          if (qsofix::land (records_, flight_)) save ();
          Q_EMIT status (false, message, records_.size ());
          scheduleRetry ();
          break;
        }
    }

    void Queue::scheduleRetry ()
    {
      timer_->start (retryDelayMs (retries_));
      if (retries_ < 10) ++retries_;
    }
  }
}

#include "moc_NbmWavelogQueue.cpp"
