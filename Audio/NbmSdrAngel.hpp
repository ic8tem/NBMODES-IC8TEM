// SPDX-License-Identifier: GPL-3.0-or-later
// NBMODES-IC8TEM (G4 popup 9): esito dei passi di avvio di SDRangel, per la finestra principale.
#ifndef NBM_SDR_ANGEL_HPP
#define NBM_SDR_ANGEL_HPP

#include <QObject>
#include <QStringList>
#include <memory>

namespace nbm
{
  class IqBackend;
  std::unique_ptr<IqBackend> makeSdrAngelBackend ();

  class SdrAngelStatus : public QObject
  {
    Q_OBJECT
  public:
    static SdrAngelStatus& instance ();
    Q_SIGNAL void progress (QStringList lines, QString logPath);
    Q_SIGNAL void failed (QStringList lines, QString logPath);
  };
}

#endif
