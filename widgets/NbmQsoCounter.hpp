// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (29/12, voce 818): il contatore dei QSO e dei quadrati a video. La barra di stato di WSJT-X si vede solo nella
// vista JTDX; nelle altre viste c'e' la riga in basso (compatta), la legenda (normale) o solo la barra dei menu. Il contatore
// non entra in nessuna disposizione: e' una scritta appoggiata nello spazio vuoto fra quello che c'e' gia'. Non allarga la
// finestra e non copre pulsanti; se il posto non basta si accorcia, poi sparisce.
#ifndef NBM_QSO_COUNTER_HPP__
#define NBM_QSO_COUNTER_HPP__

#include <QDateTime>
#include <QDialog>
#include <QLabel>
#include <QList>
#include <QObject>
#include <QPair>
#include <QPointer>
#include <QTimer>

class QCheckBox;
class QDateTimeEdit;
class QRadioButton;

namespace nbm
{
  namespace qsocount
  {
    // il tratto libero piu' largo fra 0 e width; taken = (inizio, fine esclusa) di quello che c'e' gia'. (0, 0) = niente
    QPair<int, int> widestGap (int width, QList<QPair<int, int>> taken);

    class Label final
      : public QLabel
    {
      Q_OBJECT

    public:
      explicit Label (QWidget * host);
      Q_SIGNAL void clicked ();

    protected:
      void mousePressEvent (QMouseEvent *) override;
      void mouseReleaseEvent (QMouseEvent *) override;
    };

    class Counter final
      : public QObject
    {
      Q_OBJECT

    public:
      explicit Counter (QObject * parent = nullptr);
      // i posti in ordine: il primo dove entra la scritta intera, se no il primo dove entra quella corta
      void addPlace (QWidget * host, bool first = false);
      void present (QString const& full, QString const& brief, QString const& tip);   // full vuoto = niente
      void refresh ();
      Q_SIGNAL void clicked ();

    protected:
      bool eventFilter (QObject *, QEvent *) override;

    private:
      void refreshSoon ();
      void watch (QObject * child);
      bool put (Label *, QString const& text);
      QList<QPointer<Label>> labels_;
      QString full_, brief_, tip_;
      QTimer soon_;
    };

    struct Choice
    {
      bool on {true};
      QDateTime from;   // non valida = tutto il log
    };

    class Window final
      : public QDialog
    {
      Q_OBJECT

    public:
      // counts = i conti di adesso, che cosi' si leggono anche dove la scritta non ha posto
      Window (Choice const&, QDateTime const& now, QWidget * parent, QString const& counts = {});
      Choice choice () const;

    private:
      QCheckBox * on_;
      QRadioButton * all_;
      QRadioButton * since_;
      QDateTimeEdit * from_;
    };
  }
}

#endif
