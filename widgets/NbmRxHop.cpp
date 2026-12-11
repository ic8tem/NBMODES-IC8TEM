// SPDX-License-Identifier: GPL-3.0-or-later
// NBMODES-IC8TEM - Ascolto a rotazione delle bande (solo RX), finestra delle opzioni. Vedi NbmRxHop.hpp.
// IC8TEM-Claude (10/12, voce 202, idea di sq5wbw/BANDHOPPER, codice riscritto): tabella bande x parti del giorno
// come la griglia del band hopping WSPR di WSJT-X, con alba e tramonto di oggi calcolati sul mio locatore.
#include "widgets/NbmRxHop.hpp"

#include <QCheckBox>
#include <QDateTime>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QSpinBox>
#include <QVBoxLayout>

namespace nbm
{
  namespace rxhop
  {
    namespace
    {
      QString hhmm (int minutes)
      {
        return QStringLiteral ("%1:%2").arg (minutes / 60, 2, 10, QChar {'0'}).arg (minutes % 60, 2, 10, QChar {'0'});
      }
    }

    Dialog::Dialog (Settings * s, QStringList const& allBands, QString const& myGrid, QWidget * parent)
      : QDialog {parent, Qt::Tool}
      , s_ {s}
    {
      setWindowTitle (tr ("Band rotation listening (RX only)"));
      setMinimumWidth (420);
      auto * v = new QVBoxLayout {this};
      v->setSpacing (6);
      auto * title = new QLabel {tr ("Band rotation listening (RX only)"), this};
      QFont tf = title->font (); tf.setBold (true); tf.setPointSizeF (tf.pointSizeF () * 1.15); title->setFont (tf);
      v->addWidget (title);
      auto * sub = new QLabel {tr ("For unattended listening (for example at night, with spots on PSK Reporter): the band "
                                   "changes every N periods, chosen by night, day and grey line at your locator. "
                                   "Idea of BANDHOPPER by SQ5WBW."), this};
      sub->setObjectName ("nbmMuted");
      sub->setWordWrap (true);
      v->addWidget (sub);
      // alba e tramonto di oggi al mio locatore
      {
        double lat {0.0}, lon {0.0};
        QString text;
        if (solar::gridToLatLon (myGrid, lat, lon))
          {
            auto const now = QDateTime::currentDateTimeUtc ();
            auto const t = solar::sunTimes (now.date (), lat, lon);
            auto const part = solar::dayPart (now.toMSecsSinceEpoch (), lat, lon, s_->greyMinutes);
            static char const * const names[4] {QT_TR_NOOP ("night"), QT_TR_NOOP ("sunrise grey line"),
                                                 QT_TR_NOOP ("day"), QT_TR_NOOP ("sunset grey line")};
            if (t.polarDay || t.polarNight)
              text = tr ("Locator %1: the sun does not rise or set today. Now: %2.").arg (myGrid, tr (names[int (part)]));
            else
              text = tr ("Locator %1: sunrise %2 UTC, sunset %3 UTC. Now: %4.")
                .arg (myGrid, hhmm (t.sunriseMin), hhmm (t.sunsetMin), tr (names[int (part)]));
          }
        else text = tr ("Set your locator in Settings › General: it is needed for sunrise and sunset.");
        auto * sun = new QLabel {text, this};
        sun->setWordWrap (true);
        v->addWidget (sun);
      }
      auto spinRow = [&] (QString const& label, int lo, int hi, int * value, QString const& suffix) {
          auto * h = new QHBoxLayout;
          h->addWidget (new QLabel {label, this});
          auto * sp = new QSpinBox {this};
          sp->setRange (lo, hi);
          sp->setSuffix (suffix);
          sp->setValue (*value);
          connect (sp, QOverload<int>::of (&QSpinBox::valueChanged), this, [this, value] (int x) {*value = x; Q_EMIT changed ();});
          h->addWidget (sp);
          h->addStretch (1);
          v->addLayout (h);
        };
      spinRow (tr ("Periods on each band"), 1, 40, &s_->periods, QString {});
      spinRow (tr ("Grey line around sunrise and sunset"), 0, 120, &s_->greyMinutes, tr (" min"));
      // griglia: una riga per banda, una colonna per parte del giorno
      auto * grid = new QGridLayout;
      grid->setHorizontalSpacing (14);
      static char const * const heads[4] {QT_TR_NOOP ("Night"), QT_TR_NOOP ("Sunrise"), QT_TR_NOOP ("Day"), QT_TR_NOOP ("Sunset")};
      for (int c = 0; c < 4; ++c)
        {
          auto * l = new QLabel {tr (heads[c]), this};
          QFont f = l->font (); f.setBold (true); l->setFont (f);
          grid->addWidget (l, 0, c + 1, Qt::AlignHCenter);
        }
      int row = 1;
      for (auto const& band : allBands)
        {
          grid->addWidget (new QLabel {band, this}, row, 0);
          for (int c = 0; c < 4; ++c)
            {
              auto * cb = new QCheckBox {this};
              cb->setChecked (s_->bands[c].contains (band));
              connect (cb, &QCheckBox::toggled, this, [this, c, band, allBands] (bool on) {
                  // la lista resta nell'ordine della tabella delle bande (dalla piu' bassa)
                  QStringList out;
                  for (auto const& b : allBands)
                    if (b == band ? on : s_->bands[c].contains (b)) out << b;
                  s_->bands[c] = out;
                  Q_EMIT changed ();
                });
              grid->addWidget (cb, row, c + 1, Qt::AlignHCenter);
            }
          ++row;
        }
      v->addLayout (grid);
      auto * warn = new QLabel {tr ("While band rotation listening is on, transmission is blocked: Enable Tx, Tune and CQ "
                                    "are off. The band changes only after the last decode of the period, never while "
                                    "transmitting."), this};
      warn->setWordWrap (true);
      warn->setStyleSheet ("QLabel {color: #8a5a00; background: #fff6e0; border: 1px solid #f0d28a; border-radius: 6px; padding: 6px 9px;}");
      v->addWidget (warn);
    }
  }
}
