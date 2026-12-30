// IC8TEM-Claude (7/12): file delle impostazioni di serie (defaults/nbmodes-defaults.ini)
#include <QtTest>
#include <QDir>
#include <QFile>
#include "widgets/NbmDefaults.hpp"

using namespace nbm::defaults;

class TestNbmDefaults : public QObject
{
  Q_OBJECT
private Q_SLOTS:
  void parsesFile ()
  {
    auto const f = parse (QStringLiteral ("; commento\n[Revisione]\nnumero = 3\n\n[Colori]\n!colore.chiaro.DXCC.sfondo = #ff6fff ; nuovo DXCC\n"
                                          "NBM/Notify/DXCC/Beep = false\nriga senza uguale\n"));
    QCOMPARE (f.revision, 3);
    QCOMPARE (f.entries.size (), 2);
    QCOMPARE (f.entries[0].key, QStringLiteral ("colore.chiaro.DXCC.sfondo"));
    QVERIFY (f.entries[0].forced);
    QCOMPARE (f.entries[0].value, QStringLiteral ("#ff6fff"));
    QVERIFY (!f.entries[1].forced);
    QCOMPARE (f.errors.size (), 1);
  }
  void typedValues ()
  {
    QCOMPARE (typed ("true").toBool (), true);
    QCOMPARE (typed ("#00ff00").value<QColor> (), QColor (0, 0xff, 0));
    QCOMPARE (typed ("12").toInt (), 12);
    QCOMPARE (typed ("FT8,FT4").toString (), QStringLiteral ("FT8,FT4"));
  }
  void applyRule ()
  {
    Entry e; e.key = "NBM/X"; e.value = "true";
    QVERIFY (shouldApply (e, {}, {}));                               // mai scelta: si applica
    QVERIFY (!shouldApply (e, QVariant {"false"}, {}));             // scelta dall'operatore: resta
    QVERIFY (shouldApply (e, QVariant {"false"}, QVariant {false}));   // ancora quella di serie: si aggiorna
    QVERIFY (!shouldApply (e, QVariant {"true"}, QVariant {false}));   // cambiata dopo la serie: resta
    e.forced = true;
    QVERIFY (shouldApply (e, QVariant {"false"}, {}));              // obbligatoria
    QVERIFY (same (QVariant {QColor {"#ff6fff"}}, typed ("#FF6FFF")));
  }
  void shippedFileIsValid ()
  {
    QFile in {QStringLiteral (NBM_SOURCE_DIR "/defaults/nbmodes-defaults.ini")};
    QVERIFY (in.open (QIODevice::ReadOnly | QIODevice::Text));
    auto const f = parse (QString::fromUtf8 (in.readAll ()));
    QVERIFY (f.revision >= 1);
    QVERIFY (f.errors.isEmpty ());
    QVERIFY (f.entries.size () > 40);
    for (auto const& e : f.entries)
      if (e.key.startsWith ("colore."))
        QVERIFY2 (typed (e.value).value<QColor> ().isValid (), qPrintable (e.key));
  }

  // IC8TEM-Claude (30/12, voce 847, IK3BNO): «Colore su tutte le righe» acceso di serie, nel file e in ogni lettura del
  // codice: un solo valore rimasto indietro farebbe vedere spunta e colori diversi
  void everyLineColouredByDefault ()
  {
    QFile in {QStringLiteral (NBM_SOURCE_DIR "/defaults/nbmodes-defaults.ini")};
    QVERIFY (in.open (QIODevice::ReadOnly | QIODevice::Text));
    int found = 0;
    for (auto const& e : parse (QString::fromUtf8 (in.readAll ())).entries)
      if (e.key == QLatin1String ("NBM/ColorEveryLine")) {++found; QCOMPARE (typed (e.value), QVariant {true});}
    QCOMPARE (found, 1);
    for (auto const * name : {"mainwindow.cpp", "mainwindow_nbmlayout.cpp", "NbmNotifyPage.cpp"})
      {
        QFile src {QStringLiteral (NBM_SOURCE_DIR "/widgets/") + QLatin1String (name)};
        QVERIFY2 (src.open (QIODevice::ReadOnly | QIODevice::Text), name);
        auto const text = QString::fromUtf8 (src.readAll ());
        QVERIFY2 (text.contains (QLatin1String ("\"NBM/ColorEveryLine\", true)")), name);
        QVERIFY2 (!text.contains (QLatin1String ("\"NBM/ColorEveryLine\", false)")), name);
      }
  }

  // voce 847, chi aggiorna: si accende una volta sola, dietro il suo segno, e dopo le impostazioni di serie
  void everyLineTurnedOnOnceForUpdaters ()
  {
    QFile src {QStringLiteral (NBM_SOURCE_DIR "/widgets/mainwindow_nbmlayout.cpp")};
    QVERIFY (src.open (QIODevice::ReadOnly | QIODevice::Text));
    auto const text = QString::fromUtf8 (src.readAll ());
    int const guard = text.indexOf (QLatin1String ("if (!m_settings->value (\"NBM/ColorEveryLineOnce\", false).toBool ())"));
    int const mark = text.indexOf (QLatin1String ("m_settings->setValue (\"NBM/ColorEveryLineOnce\", true);"));
    int const defaults = text.indexOf (QLatin1String ("        nbmApplyDefaults ();"));
    QVERIFY (defaults > 0);
    QVERIFY (guard > defaults);
    QVERIFY (mark > guard);
  }

  // IC8TEM-Claude (22/12, voce 672): unendo due rami git incollava due testi vicini in un solo <message>: Qt tiene l'ultimo e
  // l'altro usciva in inglese. Ne aveva 67, in 22 lingue. Un messaggio ha un testo e una traduzione
  void translationsKeepOneTextPerMessage ()
  {
    QDir const dir {QStringLiteral (NBM_SOURCE_DIR "/translations")};
    auto const files = dir.entryList ({QStringLiteral ("wsjtx_*.ts")}, QDir::Files);
    QVERIFY (files.size () > 20);
    for (auto const& name : files)
      {
        QFile in {dir.filePath (name)};
        QVERIFY2 (in.open (QIODevice::ReadOnly), qPrintable (name));
        int sources = 0, translations = 0, line = 0;
        while (!in.atEnd ())
          {
            auto const text = in.readLine ();
            ++line;
            if (text.contains ("<message")) sources = translations = 0;
            if (text.contains ("<source>")) ++sources;
            if (text.contains ("<translation")) ++translations;
            if (text.contains ("</message>"))
              QVERIFY2 (sources == 1 && translations <= 1, qPrintable (QStringLiteral ("%1:%2").arg (name).arg (line)));
          }
      }
  }

  // IC8TEM-Claude (22/12, voce 664): «AP storico» si mandava solo al decoder multithread: chi l'ha spento restava senza le
  // decodifiche a7, casella accesa o no. Si scrive una volta, prima del blocco del multithread
  void heardHistoryReachesBothEngines ()
  {
    QFile in {QStringLiteral (NBM_SOURCE_DIR "/widgets/mainwindow.cpp")};
    QVERIFY (in.open (QIODevice::ReadOnly | QIODevice::Text));
    auto const text = QString::fromUtf8 (in.readAll ());
    QCOMPARE (text.count ("dec_data.params.nhint="), 1);
    int const hint = text.indexOf ("dec_data.params.nhint=");
    int const multithread = text.indexOf ("\n  if(m_mode==\"FT8\" && m_multithreadFT8)");
    QVERIFY (multithread > 0 && hint < multithread);
    QVERIFY (hint > text.indexOf ("void MainWindow::decode()"));
  }
};

QTEST_GUILESS_MAIN (TestNbmDefaults)
#include "test_nbm_defaults.moc"
