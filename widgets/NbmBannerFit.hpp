// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (9/12, voce 89): riquadro rosso degli errori della scheda (prima NbmBannerLabel dentro
// mainwindow_nbmlayout.cpp, voce 60), qui perche' la prova QtTest usi la classe vera.
//
// Perche' (misura del 9/12, 1.6.0 in --test-mode, vista compatta, nessuna decodifica): nbmodes.exe usava
// 80-110 % di un core a riposo; il campionatore di pile dava il 37 % dei campioni dentro questo paintEvent e
// quasi tutto il resto nel disegno della finestra. QLabel::heightForWidth su testo ricco reimposta la
// larghezza del documento interno, e il documento chiede un nuovo disegno (update): ogni paintEvent ne
// chiamava un altro, senza fine, anche col riquadro fermo. Ora l'altezza si ricalcola solo quando cambiano
// larghezza, testo, carattere o stile; il valore e' lo stesso di prima (stessa heightForWidth, stessi dati).
#pragma once

#include <algorithm>

#include <QEvent>
#include <QLabel>
#include <QPaintEvent>
#include <QTimer>

namespace nbm
{
  // IC8TEM-Claude (9/12, voce 60): riquadro senza «altezza per larghezza» verso la colonna: la sua altezza vera
  // la mette nbmFitMainArrangement (minimo = heightForWidth alla larghezza della colonna). Con l'altezza per
  // larghezza attiva la colonna sinistra dava al divisore meno del suo minimo (13 px nella vista compatta:
  // pulsanti sopra Tx3-Tx6). heightForWidth resta quella di QLabel.
  class BannerLabel : public QLabel
  {
  public:
    using QLabel::QLabel;
    bool hasHeightForWidth () const override {return false;}

    // IC8TEM-Claude (9/12, voce 89, segnalazione della voce 60): altezza vera del testo alla larghezza w.
    // QLabel::heightForWidth non scende mai sotto minimumHeight (Qt 5: sizeForWidth ... expandedTo (minimumSize)),
    // e dopo il primo setFixedHeight il riquadro poteva solo crescere: compatta allargata da 950 a 1500 px, il
    // riquadro restava alto come da stretto (~100 px). C'era gia' nella 1.6.0. Qui si misura senza il minimo.
    int naturalHeightFor (int w) const
    {
      int const minH = minimumHeight ();
      if (minH <= 0) return tallest (w, heightForWidth (w));
      auto * self = const_cast<BannerLabel *> (this);
      self->setMinimumHeight (0);
      int const h = heightForWidth (w);
      self->setMinimumHeight (minH);
      return tallest (w, h);
    }

    // IC8TEM-Claude (31/12, voce 874): con piu' avvisi a turno il riquadro resta alto quanto il piu' lungo gia' visto, se no
    // la finestra e i pannelli delle decodifiche salterebbero a ogni cambio. Tornato uno solo, di nuovo l'altezza vera
    void setKeepTallest (bool on)
    {
      if (on == keep_) return;
      keep_ = on;
      keepW_ = -1;
      cacheW_ = -1;
      update ();
    }

    // naturalHeightFor (w), ricalcolata solo se larghezza, testo, carattere o stile sono cambiati
    int textHeightFor (int w) const
    {
      if (w != cacheW_ || text () != cacheText_)
        {
          cacheW_ = w;
          cacheText_ = text ();
          cacheH_ = naturalHeightFor (w);
        }
      return cacheH_;
    }
  protected:
    // altezza = quella vera del testo alla larghezza attuale (testo nuovo o larghezza cambiata), messa dopo il
    // disegno; fissa anche il massimo, se no lo spazio che avanza nella colonna finiva qui (vista JTDX)
    void paintEvent (QPaintEvent * e) override
    {
      QLabel::paintEvent (e);
      int const h = textHeightFor (width ());
      if (h > 0 && (h != minimumHeight () || h != maximumHeight ()))
        QTimer::singleShot (0, this, [this] {
            int const hh = textHeightFor (width ());
            if (hh > 0 && (hh != minimumHeight () || hh != maximumHeight ())) setFixedHeight (hh);
          });
    }
    void changeEvent (QEvent * e) override
    {
      cacheW_ = -1;   // carattere, stile (padding del foglio di stile), lingua...: si rimisura
      QLabel::changeEvent (e);
    }
  private:
    int tallest (int w, int h) const
    {
      if (!keep_) return h;
      if (w != keepW_) {keepW_ = w; keepH_ = 0;}
      return keepH_ = std::max (keepH_, h);
    }
    bool keep_ {false};
    mutable int keepW_ {-1};
    mutable int keepH_ {0};
    mutable int cacheW_ {-1};
    mutable int cacheH_ {0};
    mutable QString cacheText_;
  };
}
