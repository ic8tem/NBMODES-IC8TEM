// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (16/12, voce 409, bozzetto approvato da IC8TEM il 14/12): finestra «Telnet cluster». Testo del
// DX cluster com'e' arrivato (accesso, annunci, WWV, risposte a sh/dx), righe inviate con «>», riga di comando con
// storia sulle frecce. Usa lo stesso nbm::ClusterClient della tabella DX cluster: mai un secondo accesso.
// Costo: esiste solo da aperta (si distrugge alla chiusura); al massimo 1000 righe a schermo e 1000 in attesa.
#ifndef NBM_TELNET_WINDOW_HPP
#define NBM_TELNET_WINDOW_HPP

#include <QStringList>
#include <QWidget>

#include "NbmCluster.hpp"
#include "NbmTelnet.hpp"

class QCheckBox;
class QLabel;
class QLineEdit;
class QPlainTextEdit;
class QPushButton;
class QSettings;

namespace nbm
{
  class TelnetWindow final : public QWidget
  {
    Q_OBJECT
  public:
    static int constexpr kMaxLines = 1000;

    TelnetWindow (ClusterClient * client, QSettings * settings, QWidget * parent);
    ~TelnetWindow () override;
    static TelnetWindow * find (QObject * parent);   // la finestra aperta, se c'e'

    // per le prove: righe a schermo (senza l'ora)
    QStringList shownLines () const;

    Q_SIGNAL void toggleConnection ();                   // Connetti/Scollega, come nella tabella DX cluster
    Q_SIGNAL void spotActivated (nbm::ClusterSpot const&);   // doppio clic su una riga «DX de»: solo QSY e nominativo

  protected:
    bool eventFilter (QObject * watched, QEvent * event) override;
    void closeEvent (QCloseEvent * event) override;

  private:
    void appendLine (QString const& text, QChar mark);
    void onFragment (QString const& text);
    void flush ();
    void send ();
    void updateState (QString const& state = {});

    ClusterClient * client_;
    QSettings * settings_;
    QLabel * state_;
    QPushButton * link_;
    QPlainTextEdit * view_;
    QLineEdit * command_;
    QCheckBox * pause_;
    telnet::History history_;
    QStringList waiting_;        // righe arrivate con lo scorrimento fermo (al massimo kMaxLines)
    QString partial_;            // invito mostrato senza a capo: la riga intera lo sostituisce
    bool secret_ {false};        // il server ha chiesto una password: la riga si scrive coperta e non va nella storia
  };
}

#endif
