#ifndef NBM_TICK_LABEL_HPP
#define NBM_TICK_LABEL_HPP

// IC8TEM-Claude (12/12, voce 390 A2, IC8TEM: «studia se è ancora possibile ottenere ottimizzazioni dell'uso di CPU e
// RAM, senza distruggere le prestazioni dell'intero programma»): etichetta per un testo che cambia ogni secondo ma
// non cambia misura (l'orologio UTC grande, carattere a passo fisso). QLabel::setText chiama sempre updateGeometry:
// a ogni secondo il layout di tutta la finestra si rifaceva (QLayout::activate 17-40% della CPU della GUI a riposo
// nelle misure). Qui il testo di QLabel resta il campione «00:00:00», che decide la misura come prima, e il testo
// vero si disegna sopra: cambiarlo costa solo un ridisegno dell'etichetta.

#include <QLabel>
#include <QPainter>
#include <QStyle>
#include <QStyleOption>

namespace nbm
{
  class TickLabel : public QLabel
  {
  public:
    explicit TickLabel (QString const& sample, QWidget * parent = nullptr)
      : QLabel {sample, parent}
    {
      setTextFormat (Qt::PlainText);
    }

    void setTick (QString const& t)
    {
      if (t == tick_) return;
      tick_ = t;
      setAccessibleName (t);   // revisione: text() resta il campione, i lettori di schermo leggono l'ora vera
      update ();
    }
    QString tick () const {return tick_;}

  protected:
    void paintEvent (QPaintEvent * e) override
    {
      QFrame::paintEvent (e);   // bordo del foglio di stile (lo sfondo lo disegna già Qt)
      QPainter p {this};
      QStyleOption opt;
      opt.initFrom (this);
      QRect cr = contentsRect ();
      int const m = margin ();
      cr.adjust (m, m, -m, -m);
      int const align = QStyle::visualAlignment (layoutDirection (), alignment ());
      style ()->drawItemText (&p, cr, align, opt.palette, isEnabled (), tick_, foregroundRole ());
    }

  private:
    QString tick_;
  };
}

#endif
