// SPDX-License-Identifier: GPL-3.0-or-later
#ifndef NBM_QSY_LINK_HPP
#define NBM_QSY_LINK_HPP
// IC8TEM-Claude (29/12, voce 820, IC8TEM: «un esecutivo a parte per msk144 che sia simile ad un map65 o al qmap»): da MSKMAP a
// NBMODES, una richiesta sola: «vai su questa frequenza in MSK144». Niente nominativi, niente messaggi e niente trasmissione: nella
// richiesta non c'e' proprio posto per chiederla. Una riga JSON per parte su un QLocalSocket:
//   MSKMAP -> NBMODES   {"cmd":"qsy","hz":144362000}
//   NBMODES -> MSKMAP   {"what":"qsy","ok":true}  oppure  {"what":"qsy","ok":false,"text":"..."}
// Provato in tests/unit/mskmap/test_nbm_mskmap_window.cpp
#include <QByteArray>
#include <QCryptographicHash>
#include <QDir>
#include <QJsonDocument>
#include <QJsonObject>
#include <QString>
#include <cmath>

namespace nbm
{
  namespace qsylink
  {
    // uno per ogni utente del PC e per ogni NBMODES (--rig-name): quello che apre MSKMAP gli passa il suo. instance vuota = il solito
    inline QString serverName (QString const& instance, bool testMode)
    {
      auto const who = QCryptographicHash::hash ((QDir::homePath () + '|' + instance).toUtf8 (), QCryptographicHash::Sha1).toHex ().left (12);
      return QStringLiteral ("nbmodes-qsy-") + QString::fromLatin1 (who) + (testMode ? QStringLiteral ("-test") : QString {});
    }

    inline QByteArray line (QJsonObject const& o) {return QJsonDocument {o}.toJson (QJsonDocument::Compact) + '\n';}

    // la frequenza chiesta, 0 = riga che non si capisce. Solo dove l'MSK144 si usa: dai 28 MHz in su
    inline qint64 wanted (QByteArray const& l)
    {
      auto const o = QJsonDocument::fromJson (l).object ();
      double const hz = o["hz"].toDouble ();
      if (o["cmd"].toString () != QLatin1String ("qsy") || !(hz >= 28e6 && hz <= 50e9)) return 0;
      return qint64 (std::llround (hz));
    }

    // dove mettere la radio per una stazione sentita su mhz (centro del segnale meno 1500 Hz). IC8TEM, 29/12: il centro audio non e'
    // sempre 1500, c'e' il Doppler: centro a 144348,7 = radio su 144347 e audio a 1700, cioe' DF +200. Si chiama sui kHz interi,
    // quindi la radio va sul kHz piu' vicino e il resto e' DF. Oltre i 500 Hz il kHz giusto non si puo' sapere
    inline qint64 dialFor (double mhz) {return std::llround (mhz * 1e3) * 1000;}
    inline int dfOf (double mhz) {return int (std::llround (mhz * 1e6) - dialFor (mhz));}
  }
}

#endif
