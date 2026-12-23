// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (20/12, voce 552, IC8TEM: «si può usare update manager su linux per le distro?»): su Linux NBMODES
// non si aggiorna da solo (l'aggiornatore interno lavora solo su Windows). Da dove e' stato installato decide che
// cosa dire nella finestra «Aggiornamenti automatici»: col .deb gli aggiornamenti arrivano dal gestore della distro
// (repository APT di NBMODES), col pacchetto Arch da pacman, l'AppImage da AppImageUpdate o Gear Lever. Cosi'
// l'aggiornatore interno non si scontra mai con apt o pacman: non scarica e non tocca /opt/nbmodes-ic8tem.
// Senza dipendenze dalla finestra: si prova da solo in tests/unit/common/test_nbm_install_source.cpp.
#ifndef NBM_INSTALL_SOURCE_HPP
#define NBM_INSTALL_SOURCE_HPP

#include <QDir>
#include <QFileInfo>
#include <QString>
#include <QStringList>

namespace nbm
{
  enum class InstallSource {Other, Deb, Pacman, AppImage};

  // appDir: cartella dell'eseguibile (QCoreApplication::applicationDirPath); appImage: variabile APPIMAGE
  // (la mette il lanciatore dell'AppImage); root: radice del sistema ("/", un'altra solo nelle prove)
  inline InstallSource installSource (QString const& appDir, QString const& appImage, QString const& root = QStringLiteral ("/"))
  {
    if (!appImage.isEmpty ()) return InstallSource::AppImage;
    // il .deb e il pacchetto Arch mettono tutto in /opt/nbmodes-ic8tem; una copia portatile o compilata a mano no
    QString const dir = QDir::cleanPath (appDir);
    if (!(dir == QLatin1String ("/opt/nbmodes-ic8tem/bin") || dir.startsWith (QLatin1String ("/opt/nbmodes-ic8tem/"))))
      return InstallSource::Other;
    QDir const r {root};
    if (QFileInfo::exists (r.filePath (QStringLiteral ("var/lib/dpkg/info/nbmodes-ic8tem.list")))) return InstallSource::Deb;
    QDir const pacman {r.filePath (QStringLiteral ("var/lib/pacman/local"))};
    // cartelle «nbmodes-ic8tem-<pkgver>-<pkgrel>»: la versione comincia con una cifra (non «nbmodes-ic8tem-qualcosa»)
    for (auto const& name : pacman.entryList ({QStringLiteral ("nbmodes-ic8tem-*")}, QDir::Dirs | QDir::NoDotAndDotDot))
      if (name.size () > 15 && name.at (15).isDigit ()) return InstallSource::Pacman;
    return InstallSource::Other;
  }
}

#endif
