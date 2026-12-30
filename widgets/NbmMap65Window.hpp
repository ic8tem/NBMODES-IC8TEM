// SPDX-License-Identifier: GPL-3.0-or-later
#ifndef NBM_MAP65_WINDOW_HPP
#define NBM_MAP65_WINDOW_HPP
// IC8TEM-Claude (22/12, voce 565, IC8TEM: «poi ho ancora sempre da inserire sdrplay, le extio, ic7610 per uso di map65 e
// qmap»): un posto solo dove si sceglie il ricevitore e la banda e si apre MAP65 o QMAP gia' sulla porta giusta. L'I/Q lo
// manda Audio/NbmSdrInput.cpp (96 kHz, formato Linrad): qui si scrivono le chiavi NBM/Sdr/IqOut* e si avviano i programmi.
// Ricevitore, transverter e valori di ogni banda stanno in NBM/Map65/*: quelli di «Sorgente SDR in ricezione» non si toccano.
#include <QDialog>
#include <QElapsedTimer>
#include <QString>
#include <QStringList>
#include <QVariantMap>
#include <functional>
#include "Audio/NbmIqControl.hpp"
#include "widgets/NbmIqPrograms.hpp"

class QCheckBox;
class QComboBox;
class QDoubleSpinBox;
class QLabel;
class QLineEdit;
class QPushButton;
class QSettings;
class QTimer;

namespace nbm
{
  class IqControlsRow;
  class IfTapRow;
  class Map65Window final : public QDialog
  {
    Q_OBJECT
  public:
    using PortOwner = std::function<bool (int port, QStringList const& programs)>;
    struct Env
    {
      std::function<double (double rfHz)> stationOffsetHz;   // transverter delle Impostazioni: radio - frequenza mostrata, 0 = non c'e'
      QString programDir;                                    // cartella di map65 e qmap, la stessa di nbmodes
      bool testMode {false};
      std::function<bool ()> q65Mode;                        // NBMODES e' in Q65
      std::function<bool ()> radioKnown;                     // si sa dov'e' la radio (voce 579), e quindi l'I/Q dell'IC-7610
      std::function<bool ()> radioByHand;                    // radio «None»: la frequenza la mette l'operatore
      std::function<bool ()> transmitting;                   // chi riceve applyConfig aspetta che finisca
      // vuote = quelle di NbmIqPrograms.hpp
      std::function<bool (QString const& program, QStringList const& args)> launch;
      std::function<bool ()> map65Running;
      QString qsyServer;                                     // voce 820: a chi MSKMAP chiede di spostarsi
      PortOwner portOwnedBy;
    };

    Map65Window (QSettings * settings, Env env, QWidget * parent = nullptr);

    void load ();                  // rilegge le impostazioni, che un'altra finestra puo' aver cambiato

    // La parte di nbm::SdrAudioInput::setConfig che serve all'uscita I/Q. Mentre si manda, il ricevitore e' quello di questa
    // finestra; finito, la ricezione di NBMODES ritrova il suo. listening: vedi programListening; radioKnown: vedi Env
    static QVariantMap sdrConfig (QSettings const& settings, bool listening, bool radioKnown);
    // MAP65 o QMAP aspetta l'I/Q su questo PC. Se nessuno ascolta il ricevitore non si apre: lasciato acceso, a ogni avvio di
    // NBMODES occupava ricevitore e CPU anche con i due programmi chiusi
    static bool programListening (QSettings const& settings, PortOwner const& ownedBy = iqprograms::portOwnedBy);
    static bool thisComputer (QString const& host);   // NBM/Sdr/IqOutHost: vuoto, localhost, 127.x o un indirizzo di questo PC

    // impostazioni salvate; reopen: ricevitore da riaprire anche se la configurazione e' la stessa di prima
    Q_SIGNAL void applyConfig (bool reopen);
    // voce 813: una regolazione scelta nella riga del guadagno, da dare a SdrAudioInput::setControl
    Q_SIGNAL void controlAsked (QString id, int option);

    // SdrAudioInput::iqOutStatus, sdrError e sdrWarning
    Q_SLOT void setIqOutStatus (int state, QString const& receiver, double rateHz, double centerRfHz, double outRfHz,
                                double noiseDb, int packets);
    Q_SLOT void setSdrError (QString const& message);
    Q_SLOT void setIfTap (QList<int> items);           // voce 821: SdrAudioInput::iqOutTap
    Q_SLOT void setControls (nbm::IqControls list);   // voce 813: SdrAudioInput::controls
    Q_SLOT void setSdrWarning (QString const& message);

  protected:
    bool event (QEvent *) override;

  private:
    struct Program
    {
      enum Phase {Idle, Starting, Running};
      char const * name;
      int port {0};
      QPushButton * open {nullptr};
      QLabel * state {nullptr};
      Phase phase {Idle};
      bool failed {false};
      bool other {false};          // ce n'e' gia' uno aperto a mano, su un'altra porta
      QElapsedTimer since;         // dall'avvio
    };
    struct Status {int state {0}; QString receiver; double rateHz {0}, centerRfHz {0}, outRfHz {0}, noiseDb {0}; int packets {0};};

    void fillRates (int saved, bool keep);
    double transverterMHz (double mhz) const;
    QString bandKey (char const * what) const;
    QString hostText () const;     // vuoto = indirizzo non valido
    double ifHz () const;
    QString program (Program const&) const;
    void openProgram (Program&);
    void changed ();
    void commit (bool reopen);
    void refresh ();
    void refreshNeeds ();          // cerca i file: non a ogni scatto del centro
    void refreshPrograms ();
    void refreshStatus ();

    QSettings * settings_;
    Env env_;
    QComboBox * receiver_;
    QComboBox * rate_;
    QLabel * deviceLabel_;
    QLineEdit * device_;
    QPushButton * browse_;
    QCheckBox * dllWindow_;
    QLabel * needs_;
    QCheckBox * two_;              // voce 813: due antenne, due canali
    IqControlsRow * controls_;
    IfTapRow * tap_;               // voce 821: il ricevitore e' sull'uscita IF della radio
    QLabel * tapInfo_;
    QList<int> tapItems_;
    QComboBox * band_;
    QDoubleSpinBox * center_;
    QDoubleSpinBox * lo_;
    QLabel * if_;
    Program programs_[3];          // MAP65, QMAP e, voce 820, MSKMAP
    static bool starting (Program const& p);   // ferma alla sua finestra della fonte
    void useCentre (bool msk);     // il centro dell'MSK144 o quello dell'EME: due frequenze diverse della stessa banda
    bool msk_ {false};
    bool bandByHand_ {false};       // voce 851: banda scelta dall'operatore dopo aver aperto la finestra
    QCheckBox * send_;
    QCheckBox * hold_;
    QComboBox * computer_;
    QLineEdit * host_;
    QLabel * status_;
    QTimer * saveTimer_;
    QTimer * watchTimer_;          // solo a finestra aperta
    bool listening_ {false};       // programListening
    QString backend_;              // ricevitore mostrato
    Status last_;
    QString error_;                // il ricevitore non si e' aperto
    QString warning_;              // l'ultimo avviso del ricevitore: se non arrivano campioni il motivo e' questo
    bool loading_ {false};
  };
}

#endif
