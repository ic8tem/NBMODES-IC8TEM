// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (9/12, QO-100): linguetta «QO-100» delle Impostazioni (bozzetto QO100-proposta, parti 1-2).
// Frequenze in uso (RX, all'SDR, beacon, TX, alla radio, audio TX), satellite, aggancio al beacon e le stesse
// opzioni della finestra «Sorgente SDR in ricezione…» (stesse chiavi NBM/Sdr/*). Si salva solo con OK.
#ifndef NBM_QO100_PAGE_HPP
#define NBM_QO100_PAGE_HPP

#include <QVariantMap>
#include <QWidget>
#include <functional>

class QSettings;
class QCheckBox;
class QComboBox;
class QDoubleSpinBox;
class QLineEdit;
class QLabel;
class QSpinBox;

namespace nbm
{
  class Qo100Page final : public QWidget
  {
    Q_OBJECT
  public:
    Qo100Page (QSettings * settings, QWidget * parent = nullptr);
    void load ();
    bool save ();                      // true se qualcosa e' cambiato
    // stato dalla finestra principale: dialHz, driftHz, snrDb, found, locked, inBand, sdrLabel, rateSps,
    // txAudioHz, rigName, splitText, rigTxHz (frequenza TX alla radio, se nota)
    void setStatus (QVariantMap const& status);
    // offset del transverter TX per una frequenza (dalla tabella Stazioni in modifica)
    std::function<qint64 (qint64)> txOffsetFor;
    Q_SIGNAL void openWideView ();
    Q_SIGNAL void resetDrift ();

  private:
    void refresh ();
    QVariantMap sdrShown () const;     // le opzioni NBM/Sdr/* come si vedono adesso nella pagina
    QSettings * settings_;
    QVariantMap status_;
    QVariantMap sdrLoaded_;            // quelle mostrate all'ultima load (): save () scrive solo le differenze (voce 705)
    QCheckBox * enabled_;
    QComboBox * start_;
    QDoubleSpinBox * lnb_;
    QCheckBox * track_;
    QComboBox * search_;
    QComboBox * noBeacon_;
    QLabel * drift_;
    QCheckBox * sdrOn_;
    QComboBox * backend_;
    QLineEdit * device_;
    QComboBox * rate_;
    QDoubleSpinBox * gain_;
    QSpinBox * lna_;
    QSpinBox * gr_;
    QCheckBox * agc_;
    QCheckBox * nbs_;
    QLabel * center_;
    QLabel * rx_;
    QLabel * rxSub_;
    QLabel * sdr_;
    QLabel * sdrSub_;
    QLabel * beacon_;
    QLabel * beaconSub_;
    QLabel * tx_;
    QLabel * txSub_;
    QLabel * radio_;
    QLabel * radioSub_;
    QLabel * audio_;
    QLabel * audioSub_;
    QLabel * arrowRx_;
    QLabel * arrowTx_;
  };
}

#endif
