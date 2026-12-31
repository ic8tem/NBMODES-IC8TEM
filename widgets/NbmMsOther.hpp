// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (30/12, voce 903, IC8TEM): un ping forte che nessun decoder ha letto si riprova negli altri modi meteor
// scatter, perche' chi trasmette puo' essere in un altro modo. Spento di serie. Un motore di MSHV tutto suo, creato al primo
// ping e liberato quando non c'e' piu' niente da fare: il modo scelto dall'operatore e il suo motore non si toccano.
// Prova: test_nbm_ms_other.
#pragma once
#include <QList>
#include <QObject>
#include <QString>
#include <QStringList>
#include <QTimer>
#include <QVector>
#include <functional>
#include "widgets/NbmPingStats.hpp"

namespace nbm
{
  class MshvEngine;

  namespace msother
  {
    double constexpr kStrongDb = 10.0;   // picco sopra il rumore: sotto, il ping e' debole, non di un altro modo
    double constexpr kMinS = 0.08;       // un ping piu' corto non porta due nominativi in nessun modo
    int constexpr kPerPeriod = 3;        // i piu' forti di un periodo
    int constexpr kQueue = 12;           // prove in attesa (circa tre ping)
    QStringList modesFor (QString const& current);
    QVector<PingSeg> strong (QVector<PingSeg> const& unread);
    // I modi a caratteri scrivono lettere anche dal niente: vale solo una riga con due nominativi, o CQ e uno. MSK144 ha il
    // suo controllo (CRC) e vale sempre
    bool believable (QString const& mode, QString const& text);
  }

  class MsOtherModes final : public QObject
  {
    Q_OBJECT
  public:
    explicit MsOtherModes (QObject * parent = nullptr);
    ~MsOtherModes () override;
    // il motore dell'operatore sta lavorando: si aspetta
    std::function<bool ()> busy;
    void add (QVector<short> const& samples, QString const& utc, PingSeg const& seg, double trPeriod, QString const& currentMode);
    int waiting () const {return jobs_.size ();}
    void clear ();
    Q_SIGNAL void found (QString const& mode, QString const& utc, double t, int ms, int db, int df, QString const& text);
    Q_SIGNAL void idle ();
  private:
    struct Job {QVector<short> samples; QString utc, mode; double t0, t1;};
    void next ();
    QList<Job> jobs_;
    QString mode_;
    bool running_ {false};
    QTimer timer_, free_, guard_;
    MshvEngine * engine_ {nullptr};
  };
}
