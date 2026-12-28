// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (28/12, voce 808, IU1DOF Mario e IK6BFH Paolino; IC8TEM: «Metti in tabella»): le righe del riquadro «Chi mi
// riceve» in colonne vere: nominativo, dB, distanza (o paese), azimut, minuti. Prima erano testo con spazi: con nominativi
// lunghi i numeri non erano in colonna. Se la larghezza non basta cedono nell'ordine minuti, azimut, distanza e dB: il
// nominativo mai. Si disegnano solo le righe che il riquadro mostra, senza un oggetto per riga (PC a 2 core).
// Solo Qt e funzioni inline, senza Q_OBJECT: la prova tests/unit/common/test_heard_table.cpp, senza il programma.
#ifndef NBM_HEARD_LINES_HPP
#define NBM_HEARD_LINES_HPP

#include <QLabel>
#include <QPainter>
#include <QString>
#include <QStyle>
#include <QStyleOption>
#include <QVector>
#include <algorithm>
#include <functional>

#include "nbm_heard_table.hpp"

namespace nbm
{
  namespace heard
  {
    enum LineColumn {LineCall, LineSnr, LineDistance, LineAzimuth, LineAge, LineColumns};

    struct Line
    {
      QString cell[LineColumns];   // vuota = dato che manca
      QString country;             // senza distanza: il paese, al posto di distanza e azimut
      bool operator== (Line const& o) const
      {
        return country == o.country && std::equal (cell, cell + LineColumns, o.cell);
      }
    };

    inline Line lineOf (Entry const& e, qint64 nowS, bool miles, QString const& country)
    {
      Line l;
      l.cell[LineCall] = e.call;
      if (e.hasSnr) l.cell[LineSnr] = QString::number (e.snr);
      if (e.km >= 0) l.cell[LineDistance] = distanceText (e.km, miles);
      else l.country = country;
      if (e.az >= 0) l.cell[LineAzimuth] = azimuthText (e.az);
      l.cell[LineAge] = QString::number (minutesAgo (nowS, e.t)) + QLatin1Char ('\'');
      return l;
    }

    struct LinePlan
    {
      bool shown[LineColumns] {};
      int x[LineColumns] {};
      int w[LineColumns] {};
    };

    // colonne che entrano in room px: larghe quanto il dato piu' largo, distanti almeno gap; lo spazio che avanza si divide
    // fra le colonne fino a 3 volte gap (oltre, l'occhio perde la riga). Una colonna senza dati non occupa posto
    inline LinePlan planLines (int const (&need)[LineColumns], int room, int gap)
    {
      LinePlan p;
      for (int c = 0; c < LineColumns; ++c) p.shown[c] = c == LineCall || need[c] > 0;
      auto const total = [&] {
          int w = 0;
          for (int c = 0; c < LineColumns; ++c) if (p.shown[c]) w += need[c] + (c == LineCall ? 0 : gap);
          return w;
        };
      for (int c : {int (LineAge), int (LineAzimuth), int (LineDistance), int (LineSnr)})
        if (total () > room) p.shown[c] = false;
      int const others = int (std::count (p.shown, p.shown + LineColumns, true)) - 1;
      int const step = others ? gap + std::max (0, std::min (2 * gap, (room - total ()) / others)) : 0;
      int x = 0;
      for (int c = 0; c < LineColumns; ++c)
        if (p.shown[c])
          {
            if (c != LineCall) x += step;
            p.x[c] = x;
            p.w[c] = need[c];
            x += need[c];
          }
      return p;
    }

    inline LinePlan planLines (QVector<Line> const& lines, std::function<int (QString const&)> const& width, int room, int gap)
    {
      int need[LineColumns] {};
      for (auto const& l : lines)
        for (int c = 0; c < LineColumns; ++c) need[c] = std::max (need[c], width (l.cell[c]));
      // solo paesi, nessuna distanza: la colonna ci vuole lo stesso
      if (!need[LineDistance] && std::any_of (lines.cbegin (), lines.cend (), [] (Line const& l) {return !l.country.isEmpty ();}))
        need[LineDistance] = width (QStringLiteral ("19999 km"));
      return planLines (need, room, gap);
    }

    // Il testo dell'etichetta resta quello che da' le misure al layout (altezza delle righe, larghezza minima), come prima
    // della voce 808; con le righe della tabella qui cambia solo il disegno. Senza righe e' un'etichetta normale (messaggi)
    class LinesLabel final : public QLabel
    {
    public:
      using QLabel::QLabel;

      void setLines (QVector<Line> const& lines)
      {
        if (lines == lines_) return;   // niente ridisegno se non cambia niente
        lines_ = lines;
        update ();
      }
      QVector<Line> const& lines () const {return lines_;}

    protected:
      void paintEvent (QPaintEvent * e) override
      {
        if (lines_.isEmpty ()) {QLabel::paintEvent (e); return;}
        QPainter p {this};
        drawFrame (&p);
        QStyleOption o;
        o.initFrom (this);
        QRect const r = contentsRect ();
        QFontMetrics const fm {font ()};
        auto const width = [&fm] (QString const& s) {return s.isEmpty () ? 0 : fm.horizontalAdvance (s);};
        auto const plan = planLines (lines_, width, r.width (), fm.horizontalAdvance (QLatin1Char ('0')));
        int const h = fm.lineSpacing ();
        auto const draw = [&] (int x, int y, int w, int side, QString const& s) {
            style ()->drawItemText (&p, QRect {r.left () + x, y, w, h}, side | Qt::AlignTop | Qt::TextSingleLine, o.palette, isEnabled (), s, foregroundRole ());
          };
        for (int i = 0, y = r.top (); i < lines_.size () && y < r.bottom (); ++i, y += h)
          {
            auto const& l = lines_[i];
            for (int c = 0; c < LineColumns; ++c)
              if (plan.shown[c] && !l.cell[c].isEmpty ()) draw (plan.x[c], y, plan.w[c], c == LineCall ? Qt::AlignLeft : Qt::AlignRight, l.cell[c]);
            if (plan.shown[LineDistance] && !l.country.isEmpty ())
              {
                int const last = plan.shown[LineAzimuth] ? LineAzimuth : LineDistance;
                int const w = plan.x[last] + plan.w[last] - plan.x[LineDistance];
                draw (plan.x[LineDistance], y, w, Qt::AlignRight, fm.elidedText (l.country, Qt::ElideRight, w));
              }
          }
      }

    private:
      QVector<Line> lines_;
    };
  }
}

#endif
