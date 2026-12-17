// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (17/12, voce 456, IK0NHT): la finestra si ingrandisce da sola solo al primo avvio (NbmFirstStartWindow.hpp).
#include <QtTest>
#include <QSettings>
#include <QTemporaryDir>
#include "widgets/NbmFirstStartWindow.hpp"

using nbm::firststart::maximizeOnFirstStart;

class TestNbmFirstStartWindow : public QObject
{
  Q_OBJECT

private slots:
  void first_start_maximizes ()
  {
    QVERIFY (maximizeOnFirstStart (false, false));
  }

  void saved_geometry_is_left_alone ()
  {
    QVERIFY (!maximizeOnFirstStart (true, false));
  }

  void test_switch_turns_it_off ()
  {
    QVERIFY (!maximizeOnFirstStart (false, true));
    QVERIFY (!maximizeOnFirstStart (true, true));
  }

  // come fa readSettings: il gruppo MainWindow senza «geometry» (o con la chiave vuota) e' un primo avvio, con la chiave
  // scritta alla chiusura no
  void with_a_real_ini_file ()
  {
    QTemporaryDir dir;
    QVERIFY (dir.isValid ());
    QSettings s (dir.filePath ("t.ini"), QSettings::IniFormat);
    auto hasGeometry = [&s] {
      s.beginGroup ("MainWindow");
      bool const has = s.contains ("geometry") && !s.value ("geometry").toByteArray ().isEmpty ();
      s.endGroup ();
      return has;
    };
    QVERIFY (maximizeOnFirstStart (hasGeometry (), false));            // .ini vuoto
    s.setValue ("MainWindow/geometry", QByteArray {});
    QVERIFY (maximizeOnFirstStart (hasGeometry (), false));            // chiave vuota
    s.setValue ("MainWindow/geometry", QByteArray ("\x01\xd9\xd0\xcb", 4));
    QVERIFY (!maximizeOnFirstStart (hasGeometry (), false));           // salvata alla chiusura
  }
};

QTEST_APPLESS_MAIN (TestNbmFirstStartWindow)
#include "test_nbm_first_start_window.moc"
