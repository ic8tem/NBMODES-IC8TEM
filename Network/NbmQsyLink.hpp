// SPDX-License-Identifier: GPL-3.0-or-later
#ifndef NBM_QSY_LINK_HPP
#define NBM_QSY_LINK_HPP
// IC8TEM-Claude (29/12, voce 820, IC8TEM: «un esecutivo a parte per msk144 che sia simile ad un map65 o al qmap»): da MSKMAP a
// NBMODES, una richiesta: «vai su questa frequenza in MSK144». Niente messaggi e niente trasmissione: nella richiesta non c'e' proprio posto
// per chiederla. Voce 851 (30/12, IC8TEM: «Frequenza e nominativo», «Tutte le stazioni»): col doppio clic vanno anche nominativo e
// locatore, e MSKMAP dice a NBMODES ogni stazione sentita. Una riga JSON per parte su un QLocalSocket:
//   MSKMAP -> NBMODES   {"cmd":"qsy","hz":144362000,"call":"I1ABC","grid":"JN45"}      call e grid solo se si sanno
//   NBMODES -> MSKMAP   {"what":"qsy","ok":true}  oppure  {"what":"qsy","ok":false,"text":"..."}
//   MSKMAP -> NBMODES   {"cmd":"heard","hz":144362000,"df":100,"db":5,"call":"I1ABC","grid":"JN45"}      senza risposta
// Provato in tests/unit/mskmap/test_nbm_mskmap_window.cpp
#include <QByteArray>
#include <QCryptographicHash>
#include <QDir>
#include <QJsonDocument>
#include <QJsonObject>
#include <QRegularExpression>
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

    // una riga di MSKMAP. hz 0 = non si capisce. Solo dove l'MSK144 si usa: dai 28 MHz in su. Un nominativo o un locatore scritto
    // male resta vuoto: finirebbe nei campi del QSO
    struct Order {bool heard {false}; qint64 hz {0}; int df {0}, db {0}; QString call, grid;};
    inline Order parse (QByteArray const& l)
    {
      static QRegularExpression const callLike {QStringLiteral ("^(?=.*[0-9])(?=.*[A-Z])[A-Z0-9/]{3,13}$")}, gridLike {QStringLiteral ("^[A-R]{2}[0-9]{2}$")};
      auto const o = QJsonDocument::fromJson (l).object ();
      auto const cmd = o["cmd"].toString ();
      double const hz = o["hz"].toDouble ();
      Order r;
      if ((cmd != QLatin1String ("qsy") && cmd != QLatin1String ("heard")) || !(hz >= 28e6 && hz <= 50e9)) return r;
      if (callLike.match (o["call"].toString ()).hasMatch ()) r.call = o["call"].toString ();
      if (!r.call.isEmpty () && gridLike.match (o["grid"].toString ()).hasMatch ()) r.grid = o["grid"].toString ();
      r.heard = cmd == QLatin1String ("heard");
      if (r.heard && r.call.isEmpty ()) return r;
      r.hz = qint64 (std::llround (hz));
      r.df = qBound (-9999, o["df"].toInt (), 9999);
      r.db = qBound (-99, o["db"].toInt (), 99);
      return r;
    }

    // la frequenza chiesta, 0 = riga che non si capisce o che non e' una richiesta di spostarsi
    inline qint64 wanted (QByteArray const& l)
    {
      auto const o = parse (l);
      return o.heard ? 0 : o.hz;
    }

    // dove mettere la radio per una stazione sentita su mhz (centro del segnale meno 1500 Hz). IC8TEM, 29/12: il centro audio non e'
    // sempre 1500, c'e' il Doppler: centro a 144348,7 = radio su 144347 e audio a 1700, cioe' DF +200. Si chiama sui kHz interi,
    // quindi la radio va sul kHz piu' vicino e il resto e' DF. Oltre i 500 Hz il kHz giusto non si puo' sapere
    inline qint64 dialFor (double mhz) {return std::llround (mhz * 1e3) * 1000;}
    inline int dfOf (double mhz) {return int (std::llround (mhz * 1e6) - dialFor (mhz));}
  }
}

#endif
