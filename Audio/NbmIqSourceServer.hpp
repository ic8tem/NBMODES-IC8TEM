// SPDX-License-Identifier: GPL-3.0-or-later
#ifndef NBM_IQ_SOURCE_SERVER_HPP
#define NBM_IQ_SOURCE_SERVER_HPP
// IC8TEM-Claude (29/12, voce 813): il lato che tiene aperto il ricevitore, vedi NbmIqSourceLink.hpp
#include <QJsonArray>
#include <QJsonObject>
#include <QHash>
#include <QLocalServer>
#include <QObject>
#include <QTimer>
#include <QVariantMap>
#include <memory>
#include "Audio/NbmSdrInput.hpp"

class QLocalSocket;

namespace nbm
{
  class IqSourceServer final : public QObject
  {
    Q_OBJECT
  public:
    explicit IqSourceServer (QObject * parent = nullptr);
    ~IqSourceServer ();
    bool listen (QString const& name);         // falso: ce n'e' gia' uno
    Q_SIGNAL void idle ();                     // nessun programma collegato da un po': si puo' finire

  private:
    void accept ();
    void obey (QLocalSocket * from, QJsonObject const& order);
    void leave (QLocalSocket * who);
    void apply (bool again);
    void tell (QJsonObject const& what);       // a tutti

    QLocalServer server_;
    std::unique_ptr<SdrAudioInput> sdr_;
    QHash<QLocalSocket *, bool> clients_;      // vero: vuole le due antenne
    QVariantMap wanted_;                       // l'ultima configurazione chiesta, senza dualPol
    QVariantMap applied_;
    QJsonArray tap_;                           // voce 821: SdrAudioInput::iqOutTap
    QJsonObject status_, controls_, error_;    // le ultime, per chi si collega dopo
    QTimer idle_;
  };

  // nbmodes --iq-source: torna quando non serve piu'
  int iqSourceMain (int argc, char * argv[]);
}

#endif
