// SPDX-License-Identifier: GPL-3.0-or-later
// NBMODES-IC8TEM (T2): ascolto FT8/FT4 a banda larga in HF dall'SDR, per scoprire dove lavorano
// le spedizioni (anche in F/H fuori dalle frequenze standard). Ogni frequenza dell'elenco e' un
// canale I/Q a 12 kHz; a fine periodo i canali vanno in fila al decoder FT8 di MSHV (uno solo,
// per non moltiplicare la RAM). Le stazioni nuove (DXCC) e chi chiama CQ con prefisso raro sono
// in evidenza; doppio clic = porta la radio su quella frequenza.
#ifndef NBM_WIDE_WATCH_HPP
#define NBM_WIDE_WATCH_HPP

#include "widgets/NbmStationRole.hpp"

#include <QPointer>
#include <QQueue>
#include <QVector>
#include <QWidget>
#include <functional>

class QTableWidget;
class QLineEdit;
class QLabel;
class QComboBox;
class QCheckBox;
class QPoint;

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
    // IC8TEM-Claude (4/12, T2): con la banda (dalla frequenza del segnale) e il modo della finestra:
    // newDxcc = DXCC mai lavorato, newBand = DXCC lavorato ma non su questa banda
    std::function<QString (QString const& call, double rfHz, QString const& mode, QString * band, bool * newDxcc, bool * newBand)> countryOf;
    // IC8TEM-Claude (4/12, T2): la voce "Spot a DXSummit" c'e' solo se l'operatore l'ha abilitata (NBM/DxSummit/Enabled)
    std::function<bool ()> dxSummitEnabled;
    // IC8TEM-Claude (4/12, T2): casella "Segnala a PSK Reporter" (spenta di serie, la salva la finestra principale)
    void setPskReporting (bool on);
    bool pskReporting () const;
    // IC8TEM-Claude (4/12, T2): nome, locatore (solo se e' un locatore vero) dal testo del messaggio
    static void callGridOf (QString const& message, QString& call, QString& grid);
    Q_SIGNAL void dialsChanged (QList<double> dialsHz, QString mode);
    Q_SIGNAL void tuneRequested (double rfHz, int audioHz, QString call);
    // T2: spot a mano, sempre con la finestra di conferma; rfHz = dial + audio (la frequenza vera del segnale)
    Q_SIGNAL void spotRequested (double rfHz, QString call, QString grid, QString mode, int db, bool dxSummit);
    Q_SIGNAL void spotted (QString utc, double rfHz, int db, QString message, QString mode);   // rfHz = dial + audio
    Q_SIGNAL void pskReportingChanged (bool on);

  private:
    void decodeNext ();
    void onDecoded (QString const& utc, int db, int df, QString const& message);
    // IC8TEM-Claude (4/12, T2): elenco dei DX sentiti (un rigo per nominativo e banda) e menu dello spot
    struct RowInfo {double dialHz {0}; int audio {0}; int db {0}; QString call, grid, mode;};
    bool rowInfo (QTableWidget * t, int r, RowInfo& out) const;
    void contextMenu (QTableWidget * t, QPoint const& p);
    void updateHeard (QString const& call, QString const& grid, QString const& band, QString const& country,
                      bool newDxcc, bool newBand, QString const& utc, double dialHz, int audio, int db, QString const& mode,
                      StationRole role);
    // IC8TEM-Claude (4/12, T2): la dial e il modo del canale si fissano quando il periodo entra in coda; un Apply
    // durante la decodifica cambia dials_ e mode_, ma le decodifiche in corso restano del canale e del modo veri
    struct Job {int index; QString utc; QVector<short> samples; float x[4] {1, 0, 0, 0}; double p {0.5}; double dialHz {0}; QString mode;};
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
    QTableWidget * heard_;
    QCheckBox * psk_;
    QLineEdit * edit_;
    QComboBox * modeBox_;
    QLabel * status_;
    int decodes_ {0};
    StationRoleTracker roles_;   // IC8TEM-Claude (5/12, T4): CQ/TEST/UP/QSO per nominativo e banda, 10 minuti
  };
}

#endif
