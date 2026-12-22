// NBMODES-IC8TEM - pulsante «Abilita TX» con il conto alla rovescia (GPLv3)
// IC8TEM-Claude (22/12, voce 521): mentre la TX rimandata aspetta il pulsante mostra «TX in N s». La misura chiesta al
// layout resta quella della scritta normale (sizeHint), cosi' in nessuna vista i pulsanti vicini si spostano ogni secondo.
#ifndef NBM_WAIT_BUTTON_HPP
#define NBM_WAIT_BUTTON_HPP

#include <QFontMetrics>
#include <QPushButton>
#include <QString>

namespace nbm
{
  class WaitButton : public QPushButton
  {
  public:
    explicit WaitButton (QWidget * parent = nullptr) : QPushButton {parent} {}

    bool waiting () const {return waiting_;}
    QString normalText () const {return waiting_ ? normal_ : text ();}

    // shorter: al posto di full se il pulsante e' stretto (vista 1024). Riscrive solo se la scritta cambia
    void setWaitText (QString const& full, QString const& shorter)
    {
      if (!waiting_)
        {
          hint_ = QPushButton::sizeHint ();
          normal_ = text ();
          waiting_ = true;
        }
      auto const& wanted = fontMetrics ().horizontalAdvance (full) + 6 <= width () ? full : shorter;
      if (text () != wanted) setText (wanted);
    }

    void clearWaitText ()
    {
      if (!waiting_) return;
      waiting_ = false;
      setText (normal_);
    }

    // mai dentro il chiamante: GCC 16 le portava nei sizeHint () dei QPushButton normali (48 byte, senza waiting_) e la build
    // si fermava con «array subscript is partly outside array bounds» (avviso trattato da errore)
    Q_NEVER_INLINE QSize sizeHint () const override {return waiting_ ? hint_ : QPushButton::sizeHint ();}
    Q_NEVER_INLINE QSize minimumSizeHint () const override {return waiting_ ? hint_ : QPushButton::minimumSizeHint ();}

  private:
    bool waiting_ {false};
    QSize hint_;
    QString normal_;
  };
}

#endif
