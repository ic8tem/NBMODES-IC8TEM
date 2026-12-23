// IC8TEM-Claude (20/12, voce 552, IC8TEM: «si può usare update manager su linux per le distro?»): da dove e' stato
// installato NBMODES su Linux (deb, pacchetto Arch, AppImage o copia portatile), per dire nella finestra degli
// aggiornamenti chi lo aggiorna. Le prove usano una radice finta in una cartella temporanea.
#include <QtTest>
#include <QTemporaryDir>
#include "widgets/NbmInstallSource.hpp"

using nbm::InstallSource;
using nbm::installSource;

class TestNbmInstallSource : public QObject
{
  Q_OBJECT

  static void touch (QString const& path)
  {
    QDir {}.mkpath (QFileInfo {path}.path ());
    QFile f {path};
    QVERIFY (f.open (QIODevice::WriteOnly));
  }

private Q_SLOTS:
  void appImageWins ()
  {
    QTemporaryDir root;
    QVERIFY (root.isValid ());
    touch (root.filePath ("var/lib/dpkg/info/nbmodes-ic8tem.list"));
    QCOMPARE (installSource ("/tmp/.mount_NBMODEabc/usr/bin", "/home/a/NBMODES-IC8TEM-1.12.0-x86_64.AppImage", root.path ()),
              InstallSource::AppImage);
  }

  void debInOpt ()
  {
    QTemporaryDir root;
    QVERIFY (root.isValid ());
    touch (root.filePath ("var/lib/dpkg/info/nbmodes-ic8tem.list"));
    QCOMPARE (installSource ("/opt/nbmodes-ic8tem/bin", {}, root.path ()), InstallSource::Deb);
    QCOMPARE (installSource ("/opt/nbmodes-ic8tem/bin/", {}, root.path ()), InstallSource::Deb);
  }

  void pacmanInOpt ()
  {
    QTemporaryDir root;
    QVERIFY (root.isValid ());
    QVERIFY (QDir {}.mkpath (root.filePath ("var/lib/pacman/local/nbmodes-ic8tem-1.12.0-1")));
    QCOMPARE (installSource ("/opt/nbmodes-ic8tem/bin", {}, root.path ()), InstallSource::Pacman);
  }

  void pacmanOtherPackageIsNotUs ()
  {
    QTemporaryDir root;
    QVERIFY (root.isValid ());
    // un pacchetto dal nome che comincia allo stesso modo non e' NBMODES
    QVERIFY (QDir {}.mkpath (root.filePath ("var/lib/pacman/local/nbmodes-ic8tem-extra-2.0-1")));
    QCOMPARE (installSource ("/opt/nbmodes-ic8tem/bin", {}, root.path ()), InstallSource::Other);
  }

  void portableOrSelfBuilt ()
  {
    QTemporaryDir root;
    QVERIFY (root.isValid ());
    touch (root.filePath ("var/lib/dpkg/info/nbmodes-ic8tem.list"));
    // copia portatile (tar.gz) o compilata a mano: il .deb installato altrove non c'entra
    QCOMPARE (installSource ("/home/a/nbmodes-ic8tem-1.12.0/bin", {}, root.path ()), InstallSource::Other);
    QCOMPARE (installSource ("/opt/nbmodes-ic8tem-prova/bin", {}, root.path ()), InstallSource::Other);
  }

  void optWithoutPackageDb ()
  {
    QTemporaryDir root;
    QVERIFY (root.isValid ());
    QCOMPARE (installSource ("/opt/nbmodes-ic8tem/bin", {}, root.path ()), InstallSource::Other);
  }
};

QTEST_GUILESS_MAIN (TestNbmInstallSource)
#include "test_nbm_install_source.moc"
