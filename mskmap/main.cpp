// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (29/12, voce 820, IC8TEM: «per la 1.18 studia se sia possibile realizzazione un esecutivo a parte per msk144 che
// sia simile ad un map65 o al qmap, e che quindi mi mostri le decodifiche sulle altre frequenze fuori dalla freq di chiamata o
// sintonizzata al momento»): MSKMAP. L'I/Q arriva come a MAP65 e QMAP: da NBMODES (--nbmodes-iq=PORTA), da un ricevitore scelto nel
// popup d'avvio, o da Linrad. Non trasmette e non parla con la radio.
#include <QApplication>
#include <QDir>
#include <QMessageBox>
#include <QStandardPaths>

#include "Network/NbmIqLaunch.hpp"
#include "Network/NbmQsyLink.hpp"
#include "mskmap/window.hpp"
#include "widgets/NbmIqSource.hpp"

int main (int argc, char * argv[])
{
  auto& launch = NbmIqLaunch::current ();
  launch = NbmIqLaunch::parse (argc, argv);
  if (launch.testMode) QStandardPaths::setTestModeEnabled (true);
  QApplication::setAttribute (Qt::AA_EnableHighDpiScaling);
  QApplication a {argc, argv};
  a.setApplicationName (QStringLiteral ("MSKMAP"));
  a.setAttribute (Qt::AA_DontUseNativeMenuBar);

  QString const dir = QStandardPaths::writableLocation (QStandardPaths::AppLocalDataLocation);
  if (!QDir {}.mkpath (dir))
    {
      QMessageBox::critical (nullptr, QStringLiteral ("MSKMAP"), QStringLiteral ("Unable to create the folder: ") + QDir::toNativeSeparators (dir));
      return 1;
    }
  auto const ini = QDir {dir}.filePath (QStringLiteral ("mskmap.ini"));
  nbm::IqSource source {ini, nbm::IqProgram::Mskmap, QApplication::applicationDirPath (), launch.testMode};
  source.start ();

  // da Linrad: la porta di serie e' sua, MAP65 e QMAP possono essere aperti anche loro
  int const port = launch.active () ? launch.port : QSettings {ini, QSettings::IniFormat}.value ("UDPport", 50006).toInt ();
  nbm::mskmap::Window w {ini, QDir {dir}.filePath (QStringLiteral ("mskmap_ALL.TXT")), port, launch.active (),
                         launch.qsyServer.isEmpty () ? nbm::qsylink::serverName ({}, launch.testMode) : launch.qsyServer};
  w.setWindowTitle (launch.active () ? QStringLiteral ("MSKMAP - ") + launch.title () : QStringLiteral ("MSKMAP - UDP %1").arg (port));
  w.show ();
  source.attach (&w);
  return a.exec ();
}
