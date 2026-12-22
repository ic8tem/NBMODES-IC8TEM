// SPDX-License-Identifier: GPL-3.0-or-later
// NBMODES-IC8TEM, voce 581 (IC8TEM 22/12/2026, dai registri di IK0NHT; bozzetto approvato docs/bozzetti/V581-proposta.html):
// gli avvisi brevi di WSJT-X e NBMODES finiscono nella barra di stato, che si vede solo nella vista JTDX. Qui si ascolta
// quella barra (anche nascosta: chi scrive gli avvisi non cambia) e l'avviso copre per qualche secondo una scritta che c'e'
// gia', senza spostare niente. Rifiuti ed errori in rosso. Si tengono gli ultimi 20. Nessun suono.
#ifndef NBM_NOTICES_HPP__
#define NBM_NOTICES_HPP__

#include <functional>

#include <QDateTime>
#include <QDialog>
#include <QLabel>
#include <QList>
#include <QObject>
#include <QPointer>
#include <QStringList>
#include <QTimer>

class QListWidget;
class QProgressBar;
class QStatusBar;

namespace nbm
{
  namespace notices
  {
    int constexpr kKept = 20;
    int constexpr kLongestMs = 30000;   // gli avvisi senza scadenza («resta fino al prossimo») non coprono la scritta per sempre

    struct Notice
    {
      QDateTime when;
      QString text;
      bool red {false};
    };

    // come QStatusBar::showMessage, per un rifiuto o un errore. Nella barra di stato (vista JTDX) non cambia niente
    void showRed (QStatusBar *, QString const& text, int ms = 0);

    // un conto alla rovescia («… 12 s», «… 11 s») e' un avviso solo: stesso testo a parte i numeri
    bool sameButNumbers (QString const& a, QString const& b);

    // l'etichetta che copre la scritta: larga da «dopo» a «prima di» (nomi di oggetti dentro lo stesso riquadro)
    class Strip final
      : public QLabel
    {
      Q_OBJECT

    public:
      Strip (QWidget * host, QString const& after, QStringList const& before);
      void present (Notice const&);
      void withdraw ();
      void place ();
      Q_SIGNAL void clicked ();

    protected:
      void mouseReleaseEvent (QMouseEvent *) override;

    private:
      void write ();
      void coverBar (bool on);
      QString after_;
      QStringList before_;
      Notice notice_;
      QPointer<QProgressBar> bar_;   // sulla barra del periodo: sfondo trasparente, la parte verde continua ad avanzare
    };

    class Board final
      : public QObject
    {
      Q_OBJECT

    public:
      explicit Board (QStatusBar *, QObject * parent = nullptr);
      // i posti in ordine: l'avviso va nel primo che si vede
      void addPlace (QWidget * host, QString const& after = {}, QStringList const& before = {}, bool first = false);
      void setClock (std::function<QDateTime ()> clock) {clock_ = std::move (clock);}
      QList<Notice> const& history () const {return history_;}   // dal piu' recente
      Q_SIGNAL void changed ();
      Q_SIGNAL void clicked ();

    protected:
      bool eventFilter (QObject *, QEvent *) override;

    private:
      void message (QString const& text);
      bool tip_ {false};   // suggerimento del mouse (QStatusTipEvent), non un avviso
      void refresh ();
      QPointer<QStatusBar> bar_;
      QList<QPointer<Strip>> strips_;
      QList<Notice> history_;
      std::function<QDateTime ()> clock_;
      QTimer longest_;
      bool active_ {false};
      bool refreshPending_ {false};
    };

    // «Ultimi avvisi»
    class Window final
      : public QDialog
    {
      Q_OBJECT

    public:
      Window (Board *, QWidget * parent);

    private:
      void fill ();
      QPointer<Board> board_;
      QListWidget * list_;
    };
  }
}

#endif
