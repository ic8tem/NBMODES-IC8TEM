// SPDX-License-Identifier: GPL-3.0-or-later
#ifndef NBM_MA_LOG_READ_HPP
#define NBM_MA_LOG_READ_HPP
// IC8TEM-Claude (22/12, voce 595): col log diviso della Multi Answer (voce 553) i QSO stanno solo nei file ADIF della
// cartella MultiAnswer. Qui quello che serve per non perderli dove il programma legge il log di sempre:
//  - filesSince: i file delle sessioni toccati da un certo momento in poi (estratto dell'FT8 Activity, wsjtx.log);
//  - txLogLines: i loro QSO come righe di wsjtx.log, il testo che usano «lavorate oggi/ieri» (NbmTxLogIndex.hpp) e le scelte
//    del W&P che saltano chi e' gia' nel log (tutto il testo, non solo oggi);
//  - attachLines: attacca quelle righe in fondo al testo letto da wsjtx.log, che si rilegge dopo ogni QSO.
// Provate da test_nbm_txlog_index e test_nbm_band_rules.
#include <QDate>
#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QRegularExpression>
#include <QString>
#include <QStringList>
#include <QTime>

#include "logbook/NbmMaLogFile.hpp"
#include "widgets/NbmBandRules.hpp"

namespace nbm
{
  namespace malog
  {
    // un giorno di margine: l'ora di un file su un disco di rete o su una chiavetta puo' non essere precisa
    inline QStringList filesSince (QString const& logPath, QDateTime const& sinceUtc)
    {
      QStringList out;
      QDir const dir {folder (logPath)};
      auto const limit = sinceUtc.toUTC ().addDays (-1);
      for (auto const& info : dir.entryInfoList ({QStringLiteral ("multianswer_*.adi")}, QDir::Files, QDir::Name))
        if (info.lastModified ().toUTC () >= limit) out.append (info.absoluteFilePath ());
      return out;
    }

    // «data_on,ora_on,data_off,ora_off,CALL,GRID,,MODO,» come LogQSO::accept; vuota se mancano nominativo, data o ora.
    // Senza data e ora di fine valgono quelle d'inizio. Solo i QSO finiti da sinceUtc in poi
    inline QString txLogLines (QString const& adif, QDateTime const& sinceUtc)
    {
      QString out;
      QRegularExpression const eor {QStringLiteral ("<eor>"), QRegularExpression::CaseInsensitiveOption};
      int pos = 0;
      auto const time = [] (QString t) {
        if (t.size () == 4) t += QStringLiteral ("00");
        return QTime::fromString (t, QStringLiteral ("HHmmss"));
      };
      for (auto it = eor.globalMatch (adif); it.hasNext (); )
        {
          auto const m = it.next ();
          auto const rec = adifRecordBody (adif.mid (pos, m.capturedStart () - pos));
          pos = m.capturedEnd ();
          auto const call = adifField (rec, QStringLiteral ("call")).trimmed ().toUpper ();
          auto const dOn = QDate::fromString (adifField (rec, QStringLiteral ("qso_date")), QStringLiteral ("yyyyMMdd"));
          auto const tOn = time (adifField (rec, QStringLiteral ("time_on")));
          if (call.isEmpty () || !dOn.isValid () || !tOn.isValid ()) continue;
          auto dOff = QDate::fromString (adifField (rec, QStringLiteral ("qso_date_off")), QStringLiteral ("yyyyMMdd"));
          auto tOff = time (adifField (rec, QStringLiteral ("time_off")));
          if (!dOff.isValid () || !tOff.isValid ()) {dOff = dOn; tOff = tOn;}
          if (QDateTime {dOff, tOff, Qt::UTC} < sinceUtc.toUTC ()) continue;
          auto const day = QStringLiteral ("yyyy-MM-dd");
          auto const hour = QStringLiteral ("HH:mm:ss");
          out += QStringList {dOn.toString (day), tOn.toString (hour), dOff.toString (day), tOff.toString (hour), call
                              , adifField (rec, QStringLiteral ("gridsquare")), QString {}
                              , adifField (rec, QStringLiteral ("mode")), QString {}}.join (',') + '\n';
        }
      return out;
    }

    // text: il testo di wsjtx.log; attached: le righe gia' attaccate in fondo; fresh: text e' appena stato riletto
    inline void attachLines (QString& text, QString& attached, QString const& lines, bool fresh)
    {
      if (fresh) attached.clear ();
      if (attached == lines) return;   // niente di nuovo: il testo non cambia e l'indice di «lavorate oggi» non si rifa'
      if (text.endsWith (attached)) text.chop (attached.size ());
      if (!text.isEmpty () && !text.endsWith ('\n')) text += '\n';
      text += lines;
      attached = lines;
    }

    // i QSO divisi delle sessioni di prima, per l'avvio (legge dischi: da chiamare fuori dal thread della finestra)
    inline QString earlierTxLogLines (QString const& logPath, QDateTime const& sinceUtc)
    {
      QString out;
      for (auto const& path : filesSince (logPath, sinceUtc))
        {
          QFile in {path};
          if (in.open (QIODevice::ReadOnly | QIODevice::Text)) out += txLogLines (QString::fromUtf8 (in.readAll ()), sinceUtc);
        }
      return out;
    }
  }
}
#endif
