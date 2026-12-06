// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (5/12, T3 multimodo): parti pure dell'ascolto a banda larga con piu' modi insieme (FT8+FT4, FT2),
// fuori da WideWatch per provarle senza MSHV (tests/unit/common/test_nbm_wide_modes.cpp).
#ifndef NBM_WIDE_MODES_HPP
#define NBM_WIDE_MODES_HPP

#include <QList>
#include <QRegularExpression>
#include <QString>
#include <QStringList>
#include <QVector>
#include <cmath>
#include <functional>

namespace nbm
{
  namespace wide
  {
    // modi da testo ("FT8+FT4", "ft4", "FT8 FT4"): solo FT8/FT4/FT2, senza doppioni, sempre nell'ordine FT8, FT4, FT2
    inline QStringList parseModes (QString const& text)
    {
      QStringList out;
      QString const t = text.toUpper ();
      for (auto const& m : {QStringLiteral ("FT8"), QStringLiteral ("FT4"), QStringLiteral ("FT2")})
        if (t.contains (QRegularExpression {"(^|[^A-Z0-9])" + m + "($|[^A-Z0-9])"})) out << m;
      return out;
    }

    // campo Frequenze: "14.074, 14.080 FT4, 14.090 FT8+FT4" (anche separati solo da spazi, come prima).
    // Un numero apre un canale, le parole con un modo che lo seguono sono i suoi modi (vuoti = modo della finestra).
    inline void parseDials (QString const& text, QList<double>& dialsHz, QList<QStringList>& modes)
    {
      dialsHz.clear ();
      modes.clear ();
      bool open = false;   // i modi valgono solo dopo una frequenza accettata
#if QT_VERSION >= QT_VERSION_CHECK (5, 15, 0)
      auto const parts = text.split (QRegularExpression {"[,; ]+"}, Qt::SkipEmptyParts);
#else
      auto const parts = text.split (QRegularExpression {"[,; ]+"}, QString::SkipEmptyParts);
#endif
      for (auto const& t : parts)
        {
          bool ok = false;
          double const mhz = t.toDouble (&ok);
          if (ok)
            {
              open = mhz > 0.1;
              // a passi di 100 Hz: il testo (4 decimali) e la chiave dei modi salvati restano gli stessi
              if (open) {dialsHz << qRound64 (mhz * 1e4) * 100.0; modes << QStringList {};}
              continue;
            }
          if (open) modes.last () << parseModes (t);
        }
      for (auto& m : modes) m = parseModes (m.join ('+'));
    }

    // MHz con 4 decimali se servono (canali del segmento a passi di 2,8 kHz), almeno 3
    inline QString formatMHz (double hz)
    {
      QString f = QString::number (hz / 1e6, 'f', 4);
      if (f.endsWith ('0')) f.chop (1);
      return f;
    }

    // il testo del campo Frequenze dai canali; il modo si scrive solo dove e' stato scelto a mano
    inline QString formatDials (QList<double> const& dialsHz, QList<QStringList> const& explicitModes)
    {
      QStringList t;
      for (int i = 0; i < dialsHz.size (); ++i)
        {
          QStringList const m = explicitModes.value (i);
          t << (m.isEmpty () ? formatMHz (dialsHz[i]) : formatMHz (dialsHz[i]) + ' ' + m.join ('+'));
        }
      return t.join (", ");
    }

    inline qint64 periodMs (QString const& mode)
    {
      return mode == "FT4" ? 7500 : mode == "FT2" ? 3750 : 15000;
    }

    // una corsia (canale e modo): aggiunge l'audio a 12 kHz e, quando cambia il periodo, consegna quello finito
    // se ha almeno l'80% dei campioni (il primo, preso a meta', di solito no)
    inline void laneAdd (QVector<short>& buf, qint64& period, QString const& mode, QVector<short> const& x, qint64 utcMs,
                         std::function<void (qint64 periodStartMs, QVector<short> const& samples)> const& onPeriod)
    {
      qint64 const per = periodMs (mode);
      qint64 const idx = utcMs / per;
      if (period >= 0 && idx != period)
        {
          if (buf.size () > int (per * 12 * 0.8)) onPeriod (period * per, buf);
          buf.clear ();
        }
      period = idx;
      buf += x;
    }

    // IC8TEM-Claude (7/12, voce 22, IC8TEM: «con Riempi a passi di 2,8 kHz un segnale … si vede anche nel canale
    // sotto»): due canali vicini si sovrappongono (2,8 kHz di passo, 3 kHz di audio), quindi lo stesso segnale arriva
    // da tutti e due. Una riga e' doppia se nello stesso periodo c'e' gia' lo stesso messaggio a meno di 50 Hz di RF
    // (dial + DF): resta la prima, non si ripete nell'elenco ne' negli spot.
    class DupFilter
    {
    public:
      bool seen (QString const& utc, QString const& message, double rfHz, double toleranceHz = 50.0)
      {
        if (utc != utc_) {utc_ = utc; rows_.clear ();}
        for (auto const& r : rows_)
          if (r.message == message && std::abs (r.rfHz - rfHz) <= toleranceHz) return true;
        rows_.append ({message, rfHz});
        return false;
      }
    private:
      struct Row {QString message; double rfHz;};
      QString utc_;
      QVector<Row> rows_;
    };
  }
}

#endif
