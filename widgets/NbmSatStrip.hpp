// NBMODES-IC8TEM - riga della banda satellite, uguale in tutte le viste (GPLv3)
// IC8TEM-Claude (22/12, voci 659 e 660, IC8TEM: «tutto deve essere visibile in tutte le gui»): una riga sola sopra le
// decodifiche, nella colonna del riquadro degli avvisi, che c'e' in ogni vista. L'altezza non cambia mai: dove non entra la
// scritta lunga si mostra la piu' lunga che ci sta (nbm::satband::variantFor), e quella intera si legge nel fumetto.
#ifndef NBM_SAT_STRIP_HPP_
#define NBM_SAT_STRIP_HPP_

#include <functional>

#include <QFontMetrics>
#include <QLabel>
#include <QMouseEvent>
#include <QResizeEvent>
#include <QString>
#include <QStringList>
#include <QStyle>
#include <QVector>

#include "NbmSatBand.hpp"

namespace nbm
{
  class SatStrip final : public QLabel
  {
  public:
    explicit SatStrip (QWidget * parent)
      : QLabel {parent}
    {
      setObjectName ("nbmSatStrip");
      setTextFormat (Qt::PlainText);
      setSizePolicy (QSizePolicy::Ignored, QSizePolicy::Fixed);
      hide ();
    }

    std::function<void ()> onClick;
    std::function<void ()> onRightClick;   // voce 748

    // scritte dalla piu' lunga alla piu' corta; warn = in arancione (la TX sarebbe rifiutata, satellite sotto l'orizzonte)
    void setVariants (QStringList const& variants, bool warn, QString const& tip)
    {
      if (toolTip () != tip) setToolTip (tip);
      if (property ("nbmWarn").toBool () != warn)
        {
          setProperty ("nbmWarn", warn);
          style ()->unpolish (this);
          style ()->polish (this);
        }
      if (variants == variants_) return;
      variants_ = variants;
      choose ();
    }

  protected:
    void resizeEvent (QResizeEvent * e) override
    {
      QLabel::resizeEvent (e);
      choose ();
    }

    void mousePressEvent (QMouseEvent * e) override
    {
      if (onClick && e->button () == Qt::LeftButton) onClick ();
      else if (onRightClick && e->button () == Qt::RightButton) onRightClick ();
      else QLabel::mousePressEvent (e);
    }

  private:
    void choose ()
    {
      if (variants_.isEmpty ()) return;
      ensurePolished ();   // carattere e bordi del tema prima di misurare
      QFontMetrics const fm {font ()};
      QVector<int> widths;
      for (auto const& v : variants_) widths << fm.horizontalAdvance (v);
      auto const& best = variants_.at (satband::variantFor (widths, contentsRect ().width ()));
      if (text () != best) setText (best);
    }

    QStringList variants_;
  };
}

#endif
