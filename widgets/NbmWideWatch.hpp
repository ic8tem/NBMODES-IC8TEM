// SPDX-License-Identifier: GPL-3.0-or-later
// NBMODES-IC8TEM (T2): ascolto FT8/FT4 a banda larga in HF dall'SDR, per scoprire dove lavorano
// le spedizioni (anche in F/H fuori dalle frequenze standard). Ogni frequenza dell'elenco e' un
// canale I/Q a 12 kHz; a fine periodo i canali vanno in fila al decoder FT8 di MSHV (uno solo,
// per non moltiplicare la RAM). Le stazioni nuove (DXCC) e chi chiama CQ con prefisso raro sono
// in evidenza; doppio clic = porta la radio su quella frequenza.
#ifndef NBM_WIDE_WATCH_HPP
#define NBM_WIDE_WATCH_HPP

#include <QPointer>
#include <QQueue>
#include <QVector>
#include <QWidget>
#include <functional>

class QTableWidget;
class QLineEdit;
class QLabel;
class QComboBox;

namespace nbm
{
  class MshvEngine;

  class WideWatch final : public QWidget
  {
    Q_OBJECT
  public:
    explicit WideWatch (QWidget * parent = nullptr);
    ~WideWatch () override;
    static QList<double> defaultDialsMHz ();             // frequenze FT8 standard e F/H delle spedizioni
    QList<double> dialsHz () const {return dials_;}
    void setDialsHz (QList<double> const&);
    QString mode () const {return mode_;}
    // audio a 12 kHz del canale index (stesso ordine di dialsHz)
    void addSamples (int index, QVector<short> const& samples12k, qint64 utcMs);
    // DXCC e "nuovo" per un nominativo (dal logbook della finestra principale)
    std::function<QString (QString const& call, bool * isNew)> countryOf;
    Q_SIGNAL void dialsChanged (QList<double> dialsHz, QString mode);
    Q_SIGNAL void tuneRequested (double rfHz, int audioHz, QString call);
    Q_SIGNAL void spotRequested (double rfHz, QString call, QString message, int db);   // T2: spot al cluster, a mano
    Q_SIGNAL void spotted (QString utc, double rfHz, int db, QString message);

  private:
    void decodeNext ();
    void onDecoded (QString const& utc, int db, int df, QString const& message);
    struct Job {int index; QString utc; QVector<short> samples; float x[4] {1, 0, 0, 0}; double p {0.5};};
    // N6: rete leggera (un neurone, apprendimento in linea) che guarda lo spettro del canale e da' la precedenza a quelli con segnale
    void n6Features (Job& job) const;
    double n6Score (float const * x) const;
    void n6Learn (Job const& job, int decodes);
    double w6_[4] {-5.0, 8.0, 0.12, 5.0};
    Job cur_;
    int curDecodes_ {0};
    int n6Dropped_ {0};
    int n6Explore_ {0};
    QList<double> dials_;
    QString mode_ {"FT8"};
    QVector<QVector<short>> bufs_;
    QVector<qint64> periods_;
    QQueue<Job> jobs_;
    int skipped_ {0};
    int current_ {-1};
    QPointer<MshvEngine> engine_;
    QTableWidget * table_;
    QLineEdit * edit_;
    QComboBox * modeBox_;
    QLabel * status_;
    int decodes_ {0};
  };
}

#endif
