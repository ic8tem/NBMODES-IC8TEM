// SPDX-License-Identifier: GPL-3.0-or-later
// NBMODES-IC8TEM (D5): ponte verso i decoder MS di MSHV (LZ2HV) – FSK441, FSK315, JTMS, ISCAT-A/B,
// JT6M. Il decoder (117 MB di buffer) si crea solo quando serve e si libera con release ().
// L'audio di NBMODES (12000 Hz) si ricampiona a 11025 Hz per i modi FSK/JTMS/ISCAT/JT6M di MSHV.
#ifndef NBM_MSHV_ENGINE_HPP
#define NBM_MSHV_ENGINE_HPP

#include <QObject>
#include <QString>
#include <QStringList>
#include <QVector>
#include <vector>

class DecoderMs;

namespace nbm
{
  class MshvEngine final : public QObject
  {
    Q_OBJECT
  public:
    explicit MshvEngine (QObject * parent = nullptr);
    ~MshvEngine () override;
    static QStringList modes ();             // nomi dei modi disponibili
    static int mshvModeId (QString const&);  // id del modo in MSHV (-1 se non c'e')
    bool setMode (QString const& name);
    QString mode () const {return mode_;}
    // un periodo intero (fine periodo) o una zona cliccata (sinistro = stretta, destro = doppia)
    void decodePeriod (short const * samples12k, int n, QString const& utc);
    void decodePick (short const * samples12k, int n, double t0, double t1, bool wide, QString const& utc);
    void setAllowMsk144 (bool on) {allowMsk144_ = on;}   // secondo canale SDR: anche MSK144 col decoder di MSHV
    void release ();                          // libera il decoder (cambio a un modo non MSHV)
    static std::vector<int> resample12kTo11025 (short const * x, int n);

    // utc, t (s), durata (ms), dB, DF (Hz), messaggio
    Q_SIGNAL void decoded (QString const& utc, double t, int ms, int db, int df, QString const& message, bool picked);
    Q_SIGNAL void finished ();               // fine di una decodifica (per mettere in fila piu' periodi o canali)
    bool busy () const {return busy_;}

  private:
    void ensure ();
    DecoderMs * dec_ {nullptr};
    QString mode_;
    bool picking_ {false};
    bool allowMsk144_ {false};
    bool busy_ {false};
    std::vector<int> buf_;
  };
}

#endif
