// -*- Mode: C++ -*-
#ifndef ASTRO_H
#define ASTRO_H

#include <utility>

#include <QDialog>
#include <QScopedPointer>

#include "Radio.hpp"

class QSettings;
class Configuration;
namespace Ui {
  class Astro;
}

class Astro final
  : public QDialog
{
  Q_OBJECT;

public:
  using Frequency = Radio::Frequency;
  using FrequencyDelta = Radio::FrequencyDelta;

  explicit Astro(QSettings * settings, Configuration const *, QWidget * parent = nullptr);
  ~Astro ();
  double getDgrd() const;  // added for Bob KA1GT
  
  struct Correction
  {
    Correction ()
      : rx {0}
      , tx {0}
      , dop {0}
      , width {0}
      , techo {0}
      , dop00 {0}
      , shift {0}
    {}
    Correction (Correction const&) = default;
    Correction& operator = (Correction const&) = default;

    // testing facility used to test Doppler corrections on
    // terrestrial links
    void reverse ()
    {
      std::swap (rx, tx);
    }

    FrequencyDelta rx;
    FrequencyDelta tx;
    double dop;
    double width;
    double techo;
    double dop00;   // voce 27: Doppler della propria eco (Hz), sempre, anche con locatore DX
    FrequencyDelta shift;   // Tx Shift (transverter) gia' compreso in tx: non sposta l'eco in audio
  };

  Correction astroUpdate(QDateTime const& t,
                         QString const& mygrid,
                         QString const& hisgrid,
                         bool use_home_coordinates,
                         double home_latitude,
                         double home_longitude,
                         Frequency frequency,
                         bool dx_is_self,
                         bool bTx,
                         bool bAuto,
                         bool no_tx_QSY,
                         double TR_period);

  // voce 25: correzioni RX/TX (Hz) di un metodo di Doppler tracking, senza interfaccia
  static void dopplerCorrection (qint32 method, int dop, int dop00, int shift, bool echoMode,
                                 FrequencyDelta& rx, FrequencyDelta& tx);

  // voce 27: arrotonda una correzione al passo della radio (al piu' vicino,
  // simmetrico sui negativi) o la tronca verso zero (truncate true)
  static FrequencyDelta roundToStep (FrequencyDelta x, int step, bool truncate);

  // voce 27: dove cade la propria eco rispetto al tono trasmesso (Hz audio),
  // date le correzioni RX/TX davvero date alla radio; shift = Tx Shift del
  // transverter compreso in tx, che non sposta l'eco e quindi si toglie
  static int echoAudioOffset (double dop00, FrequencyDelta rx, FrequencyDelta tx,
                              FrequencyDelta shift = 0);

  bool doppler_tracking () const;
  bool bDither();
  void selectOwnEcho();
  void selectOnDxEcho();
  void setSkedFreq(double freqMHz);
  qint32 nfRIT();
  qint32 DopplerMethod();
  qint32 largeOffset();

  Q_SLOT void nominal_frequency (Frequency rx, Frequency tx);
  Q_SIGNAL void tracking_update () const;
  Q_SIGNAL void skedFreq(double freqMHz) const;

protected:
  void showEvent (QShowEvent *) override;
  void resizeEvent (QResizeEvent *) override;
  void hideEvent (QHideEvent *) override;
  void closeEvent (QCloseEvent *) override;

private slots:
  void on_rbConstFreqOnMoon_clicked(bool);
  void on_rbFullTrack_clicked(bool);
  void on_rbNoDoppler_clicked(bool);
  void on_rbOwnEcho_clicked(bool);
  void on_rbOnDxEcho_clicked(bool);
  void on_rbCallDx_clicked(bool);
  void on_cbDopplerTracking_toggled(bool);
  void on_pbSet_clicked();

private:
  void read_settings ();
  void write_settings ();
  void check_split ();
  void ensure_visible ();

  QSettings * settings_;
  Configuration const * configuration_;
  QScopedPointer<Ui::Astro> ui_;

  double m_skedFreq {1296.065};
  qint32 m_DopplerMethod;
  int m_dop;
  int m_dop00;
  int m_ephemeris_result {-1};
  int ibShift {0};   // voce 80: prima non inizializzato
  Frequency m_skedRx {0};   // voce 80: ultimo sked mostrato, per ridisegnare la riga Tx col Tx Shift
  Frequency m_skedTx {0};
  void show_sked_tx ();
  //int m_dx_two_way_dop;
  bool astroStart = true;
  double m_dgrd = 0.0; // added for Bob KA1GT 
};

inline
bool operator == (Astro::Correction const& lhs, Astro::Correction const& rhs)
{
  return lhs.rx == rhs.rx && lhs.tx == rhs.tx;
}

inline
bool operator != (Astro::Correction const& lhs, Astro::Correction const& rhs)
{
  return !(lhs == rhs);
}

#endif // ASTRO_H
