// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (16/12, voce 409, bozzetto approvato da IC8TEM il 14/12): finestra «Telnet cluster». Testo del
// DX cluster com'e' arrivato (accesso, annunci, WWV, risposte a sh/dx), righe inviate con «>», riga di comando con
// storia sulle frecce. Usa lo stesso nbm::ClusterClient della tabella DX cluster: mai un secondo accesso.
// Costo: esiste solo da aperta (si distrugge alla chiusura); al massimo 1000 righe a schermo e 1000 in attesa.
#ifndef NBM_TELNET_WINDOW_HPP
#define NBM_TELNET_WINDOW_HPP

#include <QFont>
#include <QStringList>
#include <QWidget>

#include <functional>

#include "NbmCluster.hpp"
#include "NbmTelnet.hpp"

class QCheckBox;
class QLabel;
class QLineEdit;
class QPlainTextEdit;
class QPushButton;
class QScrollArea;
class QSettings;
class QSplitter;

namespace nbm
{
  class ClusterSettingsPanel;

  class TelnetWindow final : public QWidget
  {
    Q_OBJECT
  public:
    static int constexpr kMaxLines = 1000;

    TelnetWindow (ClusterClient * client, QSettings * settings, QWidget * parent);
    ~TelnetWindow () override;
    static TelnetWindow * find (QObject * parent);   // la finestra aperta, se c'e'

    // voce 839 (IC8FAX): impostazioni del cluster accanto al testo; il riquadro nasce alla prima apertura
    void setMyCall (std::function<QString ()> myCall) {myCall_ = std::move (myCall);}
    void showSettings (bool on);
    // voce 839: carattere del testo. Di serie Courier New; dove manca, quello a larghezza fissa del sistema
    static QFont defaultFont ();
    static QFont savedFont (QSettings const * settings);
    void setTextFont (QFont const& font);

    // per le prove: righe a schermo (senza l'ora)
    QStringList shownLines () const;

    Q_SIGNAL void settingsSaved ();                      // impostazioni del cluster scritte: MainWindow le passa al client
    Q_SIGNAL void toggleConnection ();                   // Connetti/Scollega, come nella tabella DX cluster
    Q_SIGNAL void spotActivated (nbm::ClusterSpot const&);   // doppio clic su una riga «DX de»: solo QSY e nominativo

  protected:
    bool eventFilter (QObject * watched, QEvent * event) override;
    void closeEvent (QCloseEvent * event) override;
    void changeEvent (QEvent * event) override;

  private:
    void appendLine (QString const& text, QChar mark);
    void onFragment (QString const& text);
    void flush ();
    void send ();
    void updateState (QString const& state = {});
    void chooseFont ();
    void setTabs ();

    ClusterClient * client_;
    QSettings * settings_;
    QLabel * state_;
    QPushButton * link_;
    QPlainTextEdit * view_ {nullptr};
    QSplitter * split_;
    QPushButton * settingsButton_;
    QScrollArea * panelArea_ {nullptr};
    ClusterSettingsPanel * panel_ {nullptr};
    std::function<QString ()> myCall_;
    int widened_ {0};            // quanto si e' allargata la finestra per le impostazioni
    QLineEdit * command_;
    QCheckBox * pause_;
    telnet::History history_;
    QStringList waiting_;        // righe arrivate con lo scorrimento fermo (al massimo kMaxLines)
    QString partial_;            // invito mostrato senza a capo: la riga intera lo sostituisce
    bool secret_ {false};        // il server ha chiesto una password: la riga si scrive coperta e non va nella storia
  };
}

#endif
