// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (5/12, filtro a priori): finestra «Benchmark a priori» (menu Vista) e servizio che collega
// il filtro delle decodifiche a priori (NbmApFilter) alla richiesta PSKReporter per banda (NbmApPskQuery).
// La finestra non e' modale: statistiche dall'avvio (totali e per modo/marca AP), stato di PSKReporter,
// tabella delle righe trattenute o dubbie con i pulsanti per mostrarle a mano o fidarsi di un nominativo
// per la sessione, interruttore del filtro (salvato in NBM/ApFilter/Enabled, acceso di serie).
#ifndef NBM_AP_BENCHMARK_HPP
#define NBM_AP_BENCHMARK_HPP

#include <QList>
#include <QPointer>
#include <QString>
#include <QStringList>
#include <QDialog>
#include <QSpinBox>
#include <functional>

#include "NbmApFilter.hpp"
#include "NbmApPskQuery.hpp"

class QCheckBox;
class QLabel;
class QNetworkAccessManager;
class QPushButton;
class QSettings;
class QTableWidget;
class QTimer;

namespace nbm
{
  class ApBenchmark final : public QDialog
  {
    Q_OBJECT
  public:
    explicit ApBenchmark (QWidget * parent = nullptr);
    void refresh (ApFilterCore const& core, ApPskStatus const& psk, bool filterOn, qint64 nowMs);

    Q_SIGNAL void filterToggled (bool on);
    Q_SIGNAL void thresholdChanged (int db);   // IC8TEM-Claude (5/12, soglia a priori)
    void setThreshold (int db);
    Q_SIGNAL void vhfToggled (bool on);        // IC8TEM-Claude (6/12): filtro anche dai 50 MHz in su
    void setVhf (bool on);
    Q_SIGNAL void showRequested (QList<quint64> ids);
    Q_SIGNAL void trustRequested (QList<quint64> ids);
    Q_SIGNAL void clearRequested ();
    Q_SIGNAL void refreshRequested ();

  private:
    QList<quint64> selectedIds () const;
    QCheckBox * enabled_;
    QCheckBox * onlyOpen_;
    QSpinBox * holdBelow_ {nullptr};
    QCheckBox * vhf_ {nullptr};
    QLabel * totals_;
    QLabel * psk_;
    QLabel * trusted_;
    QTableWidget * perTag_;
    QTableWidget * list_;
    QPushButton * show_;
    QPushButton * trust_;
    QTimer * timer_;
    quint64 listRev_ {~quint64 (0)};
    bool listOnlyOpen_ {true};
  };

  class ApFilterService final : public QObject
  {
    Q_OBJECT
  public:
    ApFilterService (QNetworkAccessManager * nam, QSettings * settings, QWidget * windowParent, QObject * parent = nullptr);
    std::function<ApContext ()> context;      // mio nominativo, corrispondente del QSO, (filtro dal servizio)
    bool enabled () const {return enabled_;}
    int holdBelow () const {return holdBelow_;}
    bool vhf () const {return vhf_;}   // voce 567: anche dal menu AP e dal pannello «Altro»
    Q_SIGNAL void settingsChanged ();   // voce 410: acceso/spento o soglia cambiati (spunta del pannello «Altro»)
    void setEnabled (bool on);
    // ogni decodifica del percorso normale o della fase tardiva; true = trattenuta (solo ALL.TXT)
    bool check (ApDecode const& d, qint64 dialHz, bool late);
    // IC8TEM-Claude (5/12, filtro a priori, revisione): l'ultima riga trattenuta era un doppione dello stesso periodo
    // (la fase tardiva non la riscrive in ALL.TXT)
    bool lastHoldDuplicate () const {return lastDuplicate_;}
    void openWindow ();
    // prova (NBM_TEST_APBENCH): dati finti nel filtro e nella finestra, niente rete
    void fillTestData (qint64 nowMs);
    bool grabWindow (QString const& png);
    ApFilterCore const& core () const {return core_;}

    // riga da mostrare in Attivita' di banda con la marca della conferma ("[PSK]", "[BIS]", "[MAN]", "[FID]", "[OFF]"),
    // oppure "[BYP]": ancora trattenuta, si vede solo perche' e' acceso Bypass (voce 646)
    Q_SIGNAL void released (nbm::ApEntry e, QString mark);
    // voce 646: una riga gia' a schermo per il Bypass e' arrivata anche senza a priori nello stesso periodo: la riga buona la
    // scrive il percorso normale, quella grigia si toglie
    Q_SIGNAL void closed (quint64 id);

  private:
    void emitReleased (QList<ApEntry> const& list, QString const& mark, QString const& why);
    void maybeQuery (qint64 nowMs);
    void tick ();
    void refreshWindow ();
    // IC8TEM-Claude (5/12, filtro a priori, revisione): dal percorso delle decodifiche la finestra si aggiorna una
    // volta sola dopo la raffica di fine periodo (non una ricostruzione della tabella per ogni riga trattenuta)
    void refreshSoon ();
    ApFilterCore core_;
    ApPskQuery * query_;
    QSettings * settings_;
    QWidget * windowParent_;
    QPointer<ApBenchmark> window_;
    QTimer * tick_;
    QTimer * refresh_;
    bool lastDuplicate_ {false};
    qint64 dialHz_ {0};
    QString mode_;
    QString band_;
    int holdBelow_ {-22};   // IC8TEM-Claude (5/12, soglia a priori): NBM/ApFilter/HoldBelowSnr
  public:
    void setHoldBelow (int db);
    // IC8TEM-Claude (6/12, IC8TEM: «il blocco delle decodifiche apriori e' disattivato di default dai 50mhz a
    // salire»): dai 50 MHz in su il filtro agisce solo con NBM/ApFilter/Vhf (spento di serie)
    // revisione: lo stato vale per la frequenza della riga (apFilterActiveAt), non per la sola radio
    void setVhf (bool on);
  private:
    bool vhf_ {false};
    bool enabled_ {true};
    bool fakeStatus_ {false};
    ApPskStatus fake_;
  };
}

#endif
