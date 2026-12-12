// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (12/12, voce 393, IC8TEM: «1 2 3» sulle funzioni di JTSkimmer di VE3NEA, gruppo 2): parti pure delle
// uscite per gli altri programmi (riga «DX de» del server cluster, doppioni per 5 minuti, riga di ALL_WIDE), senza rete
// ne' finestre, cosi' si provano in tests/unit/common/test_nbm_spot_format.cpp. Il formato della riga «DX de» e' quello
// comune dei cluster (DXSpider, AR-Cluster, RBN), con la stessa idea di JTSkimmer (modo, dB e nota nel commento);
// il codice e' nostro.
#ifndef NBM_SPOT_FORMAT_HPP
#define NBM_SPOT_FORMAT_HPP

#include <QDate>
#include <QHash>
#include <QString>

namespace nbm
{
  namespace spot
  {
    // «DX de IC8TEM-#:   14075.2  K1ABC        FT8 -12 dB 1234 Hz CQ FN42 1234Z»: colonne fisse come i cluster
    // (frequenza che finisce alla colonna 24, nominativo dalla 27, ora in fondo). spotter senza ':'.
    inline QString dxLine (QString const& spotter, double rfHz, QString const& call, QString const& comment, QString const& hhmm)
    {
      QString const de = (QStringLiteral ("DX de ") + spotter + QLatin1Char {':'}).leftJustified (15) + QLatin1Char {' '};
      QString const khz = QString::number (rfHz / 1000.0, 'f', 1).rightJustified (8);
      QString c = call.leftJustified (12);
      if (call.size () >= 12) c += QLatin1Char {' '};
      // revisione: commento di 30 e uno spazio prima dell'ora (riga di 75 come DXSpider e RBN, ora alla colonna 71):
      // prima un commento di 29 si attaccava all'ora («…JN701234Z») e chi divide per spazi la perdeva
      return de + khz + QStringLiteral ("  ") + c + QLatin1Char {' '} + comment.left (30).leftJustified (30) + QLatin1Char {' '}
        + hhmm.left (4) + QLatin1Char {'Z'};
    }

    // commento: «FT8 -12 dB 1234 Hz», piu' «CQ» e il locatore se ci sono
    inline QString comment (QString const& mode, int db, int audioHz, bool cq, QString const& grid)
    {
      QString t = QStringLiteral ("%1 %2 dB %3 Hz").arg (mode).arg (db).arg (audioHz);
      if (cq) t += QStringLiteral (" CQ");
      if (!grid.isEmpty ()) t += QLatin1Char {' '} + grid;
      return t;
    }

    // lo stesso nominativo sulla stessa banda e nello stesso modo si annuncia una volta ogni 5 minuti (come JTSkimmer)
    class Recent
    {
    public:
      bool fresh (QString const& key, qint64 nowMs, qint64 windowMs = 5 * 60000)
      {
        if (nowMs - lastPurge_ > windowMs)
          {
            for (auto it = seen_.begin (); it != seen_.end ();)
              if (nowMs - it.value () >= windowMs) it = seen_.erase (it);
              else ++it;
            lastPurge_ = nowMs;
          }
        auto it = seen_.find (key);
        if (it != seen_.end () && nowMs - it.value () < windowMs) return false;
        seen_.insert (key, nowMs);
        return true;
      }
      int size () const {return seen_.size ();}
    private:
      QHash<QString, qint64> seen_;
      qint64 lastPurge_ {0};
    };

    // banda grossolana per i doppioni (MHz interi): 14.074 e 14.090 contano come la stessa banda
    inline QString bandKey (double rfHz) {return QString::number (qint64 (rfHz / 1e6));}

    // riga di ALL_WIDE come quella di ALL.TXT: «251212_120000    14.0740 Rx FT8     -12  0.0 1234 CQ K1ABC FN42»
    inline QString allWideLine (QDate const& date, QString const& utc, double dialHz, QString const& mode, int db, int audioHz,
                                QString const& message)
    {
      return date.toString (QStringLiteral ("yyMMdd")) + QLatin1Char {'_'} + utc.left (6)
        + QString::asprintf (" %10.4f Rx ", dialHz / 1e6) + mode.leftJustified (6)
        + QString::asprintf ("%4d  0.0 %4d ", db, audioHz) + message;
    }

    // data della riga: un periodo che finisce dopo la mezzanotte (decodifica delle 23:59:45 scritta alle 00:00:05)
    // appartiene al giorno prima
    inline QDate dateOf (QString const& utc, QDate const& todayUtc, int nowHourUtc)
    {
      int const h = utc.left (2).toInt ();
      return (h == 23 && nowHourUtc == 0) ? todayUtc.addDays (-1) : todayUtc;
    }
  }
}

#endif
