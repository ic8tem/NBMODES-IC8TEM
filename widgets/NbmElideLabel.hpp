// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (30/12, voce 819): etichetta con un testo che non dipende da NBMODES (nome dell'istanza, nome della radio).
// Prima la sua larghezza era un minimo: con un nome lungo («Istanza: CT-SP-windows-1600x900 - test», 267 px contro i 160 di
// un nome corto) la scheda dei comandi chiedeva fino a 39 px in piu', non entrava nella forma bassa e Frequenza RX perdeva 6-7
// righe. Ora la larghezza non conta nella disposizione: chi non ci sta si accorcia con «…» e il nome intero sta nel fumetto.
#ifndef NBM_ELIDE_LABEL_HPP
#define NBM_ELIDE_LABEL_HPP

#include <QEvent>
#include <QHelpEvent>
#include <QLabel>
#include <QPainter>
#include <QSizePolicy>
#include <QToolTip>

namespace nbm
{
  class ElideLabel final : public QLabel
  {
  public:
    explicit ElideLabel (QString const& text = {}, QWidget * parent = nullptr) : QLabel {text, parent}
    {
      setTextFormat (Qt::PlainText);
      // Ignored: per il layout ne' minimo ne' larghezza preferita, prende quella della colonna
      setSizePolicy (QSizePolicy::Ignored, QSizePolicy::Preferred);
    }
    QString shown () const {return fontMetrics ().elidedText (text (), Qt::ElideRight, contentsRect ().width ());}
    QSize minimumSizeHint () const override {return {0, QLabel::minimumSizeHint ().height ()};}

  protected:
    bool event (QEvent * e) override
    {
      if (e->type () == QEvent::ToolTip && shown () != text ())
        {
          QToolTip::showText (static_cast<QHelpEvent *> (e)->globalPos (), text (), this);
          return true;
        }
      return QLabel::event (e);
    }
    void paintEvent (QPaintEvent * e) override
    {
      auto const s = shown ();
      if (s == text ()) {QLabel::paintEvent (e); return;}
      QPainter p {this};
      p.setPen (palette ().color (isEnabled () ? QPalette::Active : QPalette::Disabled, foregroundRole ()));
      p.drawText (contentsRect (), int (alignment ()) | Qt::TextSingleLine, s);
    }
  };
}

#endif
