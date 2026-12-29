// SPDX-License-Identifier: GPL-3.0-or-later
#ifndef NBM_IQ_SOURCE_HPP
#define NBM_IQ_SOURCE_HPP
// IC8TEM-Claude (29/12, voce 813, IC8TEM: «sia in map65, sia in qmap deve partire un popup con la fonte scelta e
// l'assegnazione della polarizzazione» e «devi mantenere la compatibilità con linrad»): il popup d'avvio di MAP65 e QMAP.
// La fonte di serie resta la rete, cioe' Linrad o un altro programma, con la porta e i valori di sempre; poi la scheda audio di
// MAP65 e tutti gli SDR di NBMODES, aperti da nbmodes --iq-source (Audio/NbmIqSourceLink.hpp). Aperto da NBMODES la fonte e'
// NBMODES. La stessa finestra si riapre da File › Source and polarization, con lo stato del ricevitore e i suoi guadagni.
// Provato in tests/unit/common/test_nbm_iq_source.cpp
#include <QDialog>
#include <QElapsedTimer>
#include <QJsonArray>
#include <QJsonObject>
#include <QLocalSocket>
#include <QLockFile>
#include <QPointer>
#include <QSettings>
#include <QString>
#include <QTimer>
#include <QVariantMap>
#include <memory>
#include "widgets/NbmIfTapRow.hpp"

class QCheckBox;
class QComboBox;
class QDoubleSpinBox;
class QGroupBox;
class QLabel;
class QLineEdit;
class QMainWindow;
class QPushButton;

namespace nbm
{
  class IqControlsRow;

  enum class IqProgram {Map65, Qmap, Mskmap};   // Mskmap (voce 820): come QMAP, un canale solo e niente scheda audio

  // quello che si sceglie nel popup
  struct IqChoice
  {
    enum Kind {Network, Card, Sdr};            // Card: solo MAP65, la scheda delle sue impostazioni
    // MAP65: One, Plus (0 e 90 gradi), Cross (45 e 135). QMAP: One, First, Second, Plus45, Minus45
    enum Map65Antennas {One, Plus, Cross};
    enum QmapReceive {Single, First, Second, Plus45, Minus45};

    Kind kind {Network};
    QString backend {QStringLiteral ("sdrplay")};
    QString device;
    int rate {192000};
    double centerMHz {144.125}, loMHz {0};
    bool dllWindow {false};
    int antennas {0};                          // One.. o Single..
    bool swapped {false};                      // MAP65: il primo canale e' l'antenna a 90 (o 135) gradi
    bool ask {true};                           // popup a ogni avvio
    IfTapChoice tap;                           // voce 821: il ricevitore e' sull'uscita IF della radio
    bool canTwo {true};                        // la tendina delle antenne era attiva: se no quello che dice non si salva

    bool two () const {return antennas > 0;}

    // dal .ini del programma: gruppo NbmSource, e per rete e scheda le voci di sempre di MAP65 (Common/NetworkInput, Xpol, XpolX)
    static IqChoice load (QSettings const&, IqProgram, bool fixed = false);
    // antenne e primo canale: uno per Linrad, uno per gli SDR e uno per NBMODES, che hanno cavi diversi
    void loadPolarization (QSettings const&, IqProgram, bool fixed);
    void saveCommon (QSettings&) const;        // MAP65, rete o scheda: le voci di sempre
    // fixed: aperto da NBMODES, la fonte non si tocca
    void save (QSettings&, IqProgram, bool fixed) const;
    QVariantMap sdrConfig (QSettings const&) const;     // per nbmodes --iq-source
  };

  // collegamento con nbmodes --iq-source: lo avvia se non c'e', e se cade lo riapre
  class IqSourceClient final : public QObject
  {
    Q_OBJECT
  public:
    IqSourceClient (QString program, bool testMode, QObject * parent = nullptr);
    ~IqSourceClient () override;
    QVariantMap running (int waitMs);          // il ricevitore gia' aperto dall'altro programma; vuoto = non c'e'
    void open (QVariantMap const& config);
    void setControl (QString const& id, int option);
    void close ();
    QJsonObject const& status () const {return status_;}
    QJsonArray const& controls () const {return controls_;}
    QString const& error () const {return error_;}
    Q_SIGNAL void changed ();
    Q_SIGNAL void failed (QString text);

  private:
    void read ();
    void tryAgain ();
    void send (QJsonObject const&);
    void fail (QString const& text);

    QString program_;
    bool testMode_;
    QLocalSocket socket_;
    QTimer retry_;
    int tries_ {0};
    int restarts_ {0};
    QElapsedTimer sending_;                    // da quando arrivano i campioni
    bool wanted_ {false};
    QVariantMap config_, running_;
    QJsonObject status_;
    QJsonArray controls_;
    QString error_;
  };

  class IqSourceDialog final : public QDialog
  {
    Q_OBJECT
  public:
    // fixedSource: NBMODES e il suo ricevitore, o vuoto; live: il programma e' gia' aperto, si cambia mentre va
    IqSourceDialog (QSettings *, IqProgram, QString const& programDir, QString const& fixedSource, int fixedChannels,
                    IqSourceClient *, bool live, QWidget * parent = nullptr);
    IqChoice choice () const;
    void showError (QString const&);

  private:
    void fill (IqChoice const&);
    void fillDevice ();
    void fillAntennas (int wanted);
    void fillReceiver (IqChoice const&);
    IqChoice::Kind kind () const;
    void refresh ();
    void refreshControls ();
    QString bandKey (char const *) const;

    QSettings * settings_;
    IqProgram program_;
    QString programDir_, fixed_;
    int fixedChannels_;
    IqSourceClient * client_;
    bool live_, loading_ {false};
    QString backend_;
    QComboBox * source_, * rate_, * band_, * antennas_, * first_;
    IfTapRow * tap_;                           // voce 821
    QLabel * tapInfo_, * centerLabel_, * loLabel_;
    QGroupBox * receiverBox_, * controlsBox_;
    IqControlsRow * controls_;
    QLabel * deviceLabel_, * needs_, * hint_, * status_, * if_, * firstLabel_;
    QLineEdit * device_;
    QPushButton * browse_, * start_;
    QCheckBox * dllWindow_, * ask_;
    QDoubleSpinBox * center_, * lo_;
    QString error_;
  };

  // tutto insieme, per main () di MAP65 e QMAP. Va creato prima della finestra principale: deve finire dopo di lei
  class IqSource final : public QObject
  {
    Q_OBJECT
  public:
    IqSource (QString const& settingsFile, IqProgram, QString const& programDir, bool testMode);
    ~IqSource () override;
    void start ();                             // dopo QApplication e prima di leggere campionamento e impostazioni
    void attach (QMainWindow *);               // voce nel menu File, avvisi

  private:
    void take (IqChoice const&, bool first);
    void showLive (QString const& error);

    QSettings settings_;
    IqProgram program_;
    QString programDir_, fixed_;
    int fixedChannels_ {1};
    IqSourceClient client_;
    IqChoice now_;
    std::unique_ptr<IqChoice> pending_;        // rete o scheda di MAP65 scelta mentre va: si scrive all'uscita
    std::unique_ptr<QLockFile> starting_;      // iqprograms::starting
    QPointer<QMainWindow> window_;
    QPointer<IqSourceDialog> dialog_;
  };
}

#endif
