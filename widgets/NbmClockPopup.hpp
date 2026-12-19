#ifndef NBM_CLOCK_POPUP_HPP
#define NBM_CLOCK_POPUP_HPP

// IC8TEM-Claude (17/12, IC8TEM: «con un popup che non compare nella righe di decodifica, ma un popup esterno puoi
// segnalare se il computer abbia un errore di orario»): finestrella esterna per l'orologio, al posto della riga
// che stava dentro Attivita' di banda. Non modale, non prende la tastiera (chi sta scrivendo un messaggio continua),
// senza pulsante predefinito (Invio non corregge), sempre sopra la finestra principale, in alto a destra, e la segue.
// - «applicata»: la correzione e' partita da sola; si chiude da sola dopo 30 s (o con la ✕); c'e' «Togli».
// - «avviso»: l'orologio e' fuori e la correzione non parte da sola; resta finche' non si corregge o si chiude.
// Le regole (quando, da dove, di quanto) stanno in widgets/NbmClockFix.hpp; qui c'e' solo la finestra.

#include <QFrame>
#include <QPointer>

class QLabel;
class QPushButton;
class QCheckBox;
class QTimer;

namespace nbm
{
  class ClockPopup : public QFrame
  {
    Q_OBJECT
  public:
    explicit ClockPopup (QWidget * mainWindow);
    void showApplied (QString const& title, QString const& detail);
    void showWarn (QString const& title, QString const& detail, QString const& fixText, bool canFix);
    void setUndoVisible (bool on);
    void setAutoFix (bool on);
    void setDetailTip (QString const& tip);
  Q_SIGNALS:
    void fixClicked ();
    void undoClicked ();
    void closedByUser ();
    void autoFixChanged (bool on);
  protected:
    bool eventFilter (QObject * o, QEvent * e) override;
  private:
    void present (bool warn);
    void place ();
    QPointer<QWidget> main_;
    QLabel * title_;
    QLabel * detail_;
    QPushButton * fix_;
    QPushButton * undo_;
    QPushButton * close_;
    QCheckBox * auto_;
    QTimer * autoClose_;
  };
}

#endif
