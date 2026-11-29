// SPDX-License-Identifier: GPL-3.0-or-later
// NBMODES-IC8TEM (R7): server rigctld (protocollo di Hamlib NET rigctl, modello 2) per gli
// altri programmi della stazione (log, rotore, mappe): leggono e impostano la frequenza di
// NBMODES senza aprire a loro volta la porta CAT della radio. Il PTT resta di NBMODES.
#ifndef NBM_RIG_SERVER_HPP
#define NBM_RIG_SERVER_HPP

#include <QObject>
#include <QPointer>
#include <QString>
#include <functional>

class QTcpServer;
class QTcpSocket;

namespace nbm
{
  struct RigView
  {
    std::function<qint64 ()> frequency;        // frequenza nominale (Hz)
    std::function<bool (qint64)> setFrequency; // false se non accettata
    std::function<QString ()> mode;            // es. "PKTUSB"
    std::function<bool ()> ptt;
  };

  class RigctlServer final : public QObject
  {
    Q_OBJECT
  public:
    RigctlServer (RigView view, QObject * parent = nullptr);
    bool start (quint16 port);
    void stop ();
    bool running () const;
    quint16 port () const;
    // una riga di comando -> risposta (anche piu' righe); vuota per "q"
    QString reply (QString const& line);
  private:
    void onConnection ();
    RigView view_;
    QTcpServer * server_;
  };
}

#endif
