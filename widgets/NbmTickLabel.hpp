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

    // IC8TEM-Claude (18/12, voce 500, IU1DOF: foto della vista normale a 1680x940, «:3:50:54», l'ora tagliata a sinistra):
    // la larghezza minima si calcolava con un QFont «Courier New» fatto a mano; se il carattere vero dell'etichetta (foglio
    // di stile, sostituzioni di Windows, DPI) e' piu' largo, la colonna stretta della scheda la schiacciava fin li' e le cifre
    // uscivano dal riquadro. Ora il minimo e' il campione scritto col carattere vero, piu' bordo e margini del foglio di stile
    // (extraPx), e si rifa' quando cambiano carattere o stile
    void setSampleExtra (int extraPx)
    {
      extra_ = extraPx;
      fitSample ();
    }

  protected:
    void changeEvent (QEvent * e) override
    {
      QLabel::changeEvent (e);
      if (extra_ >= 0 && (e->type () == QEvent::FontChange || e->type () == QEvent::StyleChange)) fitSample ();
    }

    void paintEvent (QPaintEvent * e) override
    {
      // voce 500: anche qui (DPI cambiati col desktop remoto o col monitor, senza FontChange): il minimo cresce e basta
      if (extra_ >= 0 && fontMetrics ().horizontalAdvance (text ()) + extra_ > minimumWidth ()) fitSample ();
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
    void fitSample ()
    {
      ensurePolished ();
      int const w = fontMetrics ().horizontalAdvance (text ()) + extra_;
      if (w > minimumWidth ()) setMinimumWidth (w);
    }

    QString tick_;
    int extra_ {-1};
  };
}

#endif
