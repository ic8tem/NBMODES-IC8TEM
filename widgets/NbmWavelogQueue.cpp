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
        for (auto const& l : QString::fromUtf8 (f.readAll ()).split (QLatin1Char ('\n'), Qt::SkipEmptyParts))
          {
            auto const r = l.trimmed ();
            if (!r.isEmpty ()) out << r;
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
      if (r.isEmpty ()) return;
      records_ << r;
      saveQueue (file_, records_);
      retries_ = 0;   // un QSO nuovo: si riprova subito anche quelli fermi
      pump ();
    }

    void Queue::pump ()
    {
      if (records_.isEmpty () || !enabled_ || !enabled_ ()) return;
      auto const now = QDateTime::currentMSecsSinceEpoch ();
      if (busy_ && now - busySinceMs_ < 120000) return;   // uno alla volta
      timer_->stop ();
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
      switch (outcome (result.status, result.httpStatusCode))
        {
        case Outcome::Done:
          if (!records_.isEmpty ()) records_.removeFirst ();
          saveQueue (file_, records_);
          retries_ = 0;
          Q_EMIT status (true, message, records_.size ());
          pump ();
          break;
        case Outcome::Drop:
          if (!records_.isEmpty ()) records_.removeFirst ();
          saveQueue (file_, records_);
          Q_EMIT status (false, message, records_.size ());
          pump ();
          break;
        case Outcome::Retry:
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
