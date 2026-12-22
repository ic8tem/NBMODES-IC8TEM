// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (22/12, voci 639-641, revisione della voce 565): MAP65 e QMAP su questo PC (widgets/NbmIqPrograms.hpp).
// Nessun programma vero: le porte sono a caso e solo di questo PC (su tutte le interfacce comparirebbe la domanda del
// firewall), i blocchi di memoria hanno un nome loro (un MAP65 dell'operatore potrebbe essere aperto) e il programma avviato
// e' questa stessa prova con --figlio, che finisce da sola dopo 3 secondi. Su Linux e Mac non si prova niente.
#include <QtTest>
#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QHostAddress>
#include <QProcess>
#include <QTemporaryDir>
#include <QUdpSocket>
#if defined (Q_OS_WIN)
#include <windows.h>
#endif
#include "widgets/NbmIqPrograms.hpp"

using namespace nbm::iqprograms;

#if defined (Q_OS_WIN)
namespace
{
  // MAP65 finto: il blocco col nome ricevuto dice a chi guarda da fuori che e' vivo
  int child (QString const& block)
  {
    HANDLE const h = CreateFileMappingW (INVALID_HANDLE_VALUE, nullptr, PAGE_READWRITE, 0, 64, block.toStdWString ().c_str ());
    Sleep (3000);
    CloseHandle (h);
    return 0;
  }

  QString blockName (char const * what)
  {
    return QStringLiteral ("NBM_PROVA_%1_%2").arg (QCoreApplication::applicationPid ()).arg (QLatin1String (what));
  }

  bool alive (QString const& block) {return map65Running (block.toStdWString ().c_str ());}
}
#endif

class TestNbmIqPrograms : public QObject
{
  Q_OBJECT

private slots:
  void initTestCase ()
  {
#if !defined (Q_OS_WIN)
    QSKIP ("solo Windows");
#endif
  }

  void ports_data ()
  {
    QTest::addColumn<QString> ("address");
    QTest::newRow ("IPv4") << "127.0.0.1";
    QTest::newRow ("IPv6") << "::1";
  }

  void ports ()
  {
#if defined (Q_OS_WIN)
    QFETCH (QString, address);
    QUdpSocket socket;
    bool const open = socket.bind (QHostAddress {address}, 0);
    if (!open && address == "::1") QSKIP ("questo PC non ha IPv6");
    QVERIFY2 (open, qPrintable (socket.errorString ()));
    int const port = socket.localPort ();
    auto const self = QFileInfo {QCoreApplication::applicationFilePath ()}.completeBaseName ();
    QVERIFY (portBusy (port));
    QVERIFY (portOwnedBy (port, {self}));
    QVERIFY (portOwnedBy (port, {"map65", self.toUpper ()}));
    QVERIFY (!portOwnedBy (port, {"map65", "qmap"}));
    socket.close ();
    QVERIFY (!portBusy (port));
    QVERIFY (!portOwnedBy (port, {self}));
#endif
  }

  void map65 ()
  {
#if defined (Q_OS_WIN)
    auto const block = blockName ("map65");
    QVERIFY (!alive (block));
    // il secondo blocco non si lascia aprire da nessuno, come puo' fare quello di un MAP65 aperto da amministratore
    ACL nobody;
    SECURITY_DESCRIPTOR closed;
    QVERIFY (InitializeAcl (&nobody, sizeof nobody, ACL_REVISION) && InitializeSecurityDescriptor (&closed, SECURITY_DESCRIPTOR_REVISION)
             && SetSecurityDescriptorDacl (&closed, TRUE, &nobody, FALSE));
    SECURITY_ATTRIBUTES sa {sizeof sa, &closed, FALSE};
    for (auto * security : {static_cast<SECURITY_ATTRIBUTES *> (nullptr), &sa})
      {
        HANDLE const h = CreateFileMappingW (INVALID_HANDLE_VALUE, security, PAGE_READWRITE, 0, 64, block.toStdWString ().c_str ());
        QVERIFY (h);
        QVERIFY (alive (block));
        CloseHandle (h);
        QVERIFY (!alive (block));
      }
#endif
  }

  void openFiles_data ()
  {
    QTest::addColumn<bool> ("ours");
    QTest::newRow ("QProcess::startDetached, com'era prima") << false;
    QTest::newRow ("launch") << true;
  }

  // Un file di NBMODES aperto come il registro: chiuso da NBMODES, si deve poter cancellare anche col programma ancora vivo
  void openFiles ()
  {
#if defined (Q_OS_WIN)
    QFETCH (bool, ours);
    QTemporaryDir dir;
    auto const file = dir.filePath ("registro.log");
    SECURITY_ATTRIBUTES inheritable {sizeof inheritable, nullptr, TRUE};
    HANDLE const h = CreateFileW (QDir::toNativeSeparators (file).toStdWString ().c_str (), GENERIC_WRITE, 0, &inheritable,
                                  CREATE_NEW, FILE_ATTRIBUTE_NORMAL, nullptr);
    QVERIFY (h != INVALID_HANDLE_VALUE);
    auto const block = blockName (ours ? "nuovo" : "vecchio");
    auto const self = QCoreApplication::applicationFilePath ();
    QStringList const args {"--figlio", block};
    bool const started = ours ? launch (self, args) : QProcess::startDetached (self, args);
    CloseHandle (h);
    QVERIFY (started);
    QTRY_VERIFY_WITH_TIMEOUT (alive (block), 20000);
    bool removed = false;
    for (int i = 0; i < 10 && !(removed = QFile::remove (file)); ++i) QTest::qSleep (100);   // un antivirus lo tiene un attimo
    QVERIFY (alive (block));
    QCOMPARE (removed, ours);
    QTRY_VERIFY_WITH_TIMEOUT (!alive (block), 20000);
    QTRY_VERIFY (!QFile::exists (file) || QFile::remove (file));   // era proprio il programma a tenerlo
#endif
  }

  // MAP65 resta aperto quando NBMODES si chiude: qui chi lo avvia finisce subito
  void staysOpen ()
  {
#if defined (Q_OS_WIN)
    auto const block = blockName ("resta");
    QCOMPARE (QProcess::execute (QCoreApplication::applicationFilePath (), {"--avvia", block}), 0);
    QTRY_VERIFY_WITH_TIMEOUT (alive (block), 20000);
    QTest::qSleep (500);
    QVERIFY (alive (block));
    QTRY_VERIFY_WITH_TIMEOUT (!alive (block), 20000);
    QVERIFY (!launch (QCoreApplication::applicationDirPath () + "/non esiste/map65.exe", {}));
#endif
  }
};

int main (int argc, char * argv[])
{
  QCoreApplication app {argc, argv};
#if defined (Q_OS_WIN)
  auto const args = app.arguments ();
  if (args.value (1) == "--figlio") return child (args.value (2));
  if (args.value (1) == "--avvia") return launch (app.applicationFilePath (), {"--figlio", args.value (2)}) ? 0 : 1;
#endif
  TestNbmIqPrograms t;
  return QTest::qExec (&t, argc, argv);
}

#include "test_nbm_iq_programs.moc"
