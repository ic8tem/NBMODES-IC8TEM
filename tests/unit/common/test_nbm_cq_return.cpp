// IC8TEM-Claude (11/12, voce 350, IC8TEM: «mi serve un bottone per il rientro sulla frequenza di CQ»):
// decisioni pure del pulsante «Rientro CQ» (widgets/NbmCqReturn.hpp). Caso reale della schermata: CQ in MSK144 su
// 2 m, sked con PD4DX su 144,325 dalla chat KST, poi ritorno al dial del CQ.
#include <QtTest>
#include <QFile>
#include "widgets/NbmCqReturn.hpp"

using namespace nbm::cqret;

namespace
{
  Now at (qint64 dial, QString const& mode = QStringLiteral ("MSK144"), QString const& band = QStringLiteral ("2m"),
          int tx = 1500, int rx = 1500, bool busy = false)
  {
    Now n;
    n.dialHz = dial;
    n.txHz = tx;
    n.rxHz = rx;
    n.mode = mode;
    n.band = band;
    n.busy = busy;
    return n;
  }
}

class TestNbmCqReturn : public QObject
{
  Q_OBJECT

private slots:
  void cqMessages ()
  {
    QVERIFY (isCq ("CQ IZ7NLJ JN81"));
    QVERIFY (isCq ("  cq 325 IZ7NLJ JN81 "));
    QVERIFY (isCq ("CQ DX IC8TEM JN70"));
    QVERIFY (isCq ("CQ"));
    QVERIFY (!isCq ("PD4DX IZ7NLJ 73"));
    QVERIFY (!isCq ("PD4DX IZ7NLJ RR73"));
    QVERIFY (!isCq ("CQCQ IZ7NLJ"));
    QVERIFY (!isCq (""));
  }

  void noMemoUntilACqIsSent ()
  {
    Memo m;
    QCOMPARE (state (m, at (144325000)), State::NoMemo);
    // il 73 dello sked non e' un CQ: niente memoria
    QVERIFY (!memorize (m, at (144325000), "PD4DX IZ7NLJ 73"));
    QCOMPARE (state (m, at (144325000)), State::NoMemo);
  }

  void skedAndBack ()
  {
    Memo m;
    QVERIFY (memorize (m, at (144360000), "CQ IZ7NLJ JN81"));
    QCOMPARE (m.dialHz, qint64 (144360000));
    // sul dial del CQ: gia' li'
    QCOMPARE (state (m, at (144360000)), State::AlreadyThere);
    // QSY allo sked con PD4DX: il pulsante si accende
    QCOMPARE (state (m, at (144325000)), State::Ready);
    // durante la TX dello sked: spento
    QCOMPARE (state (m, at (144325000, "MSK144", "2m", 1500, 1500, true)), State::Busy);
    // stesso dial ma frequenze audio diverse: si torna anche a quelle
    QCOMPARE (state (m, at (144360000, "MSK144", "2m", 1200, 1500)), State::Ready);
  }

  void sameCqDoesNotRewrite ()
  {
    Memo m;
    QVERIFY (memorize (m, at (144360000), "CQ IZ7NLJ JN81"));
    QVERIFY (!memorize (m, at (144360000), "CQ IZ7NLJ JN81"));   // niente scrittura nelle impostazioni a ogni CQ
    QVERIFY (memorize (m, at (144370000, "FSK441"), "CQ IZ7NLJ JN81"));
    QCOMPARE (m.mode, QStringLiteral ("FSK441"));
  }

  void otherBandOrMode ()
  {
    Memo m;
    QVERIFY (memorize (m, at (144360000), "CQ IZ7NLJ JN81"));
    QCOMPARE (state (m, at (50280000, "MSK144", "6m")), State::OtherBand);
    QCOMPARE (state (m, at (144174000, "FT8", "2m")), State::OtherMode);
    // una TX in corso conta piu' della banda: spento comunque
    QCOMPARE (state (m, at (50280000, "MSK144", "6m", 1500, 1500, true)), State::Busy);
  }

  void unknownBand ()
  {
    Memo m;
    QVERIFY (memorize (m, at (144360000, "MSK144", ""), "CQ IZ7NLJ JN81"));
    QCOMPARE (state (m, at (144325000, "MSK144", "")), State::Ready);
    QCOMPARE (state (m, at (146500000, "MSK144", "")), State::OtherBand);
  }

  // revisione: dopo aver chiamato PD4DX sullo sked, il CQ che il programma riprende da solo li' non conta
  void automaticCqOnSkedDoesNotOverwrite ()
  {
    Memo m;
    FirstTx f;
    auto const tx = [&] (qint64 dial, QString const& msg) {
      return firstTxWasCq (f, dial, msg) && memorize (m, at (dial), msg);
    };
    QVERIFY (tx (144360000, "CQ IZ7NLJ JN81"));
    QVERIFY (!tx (144360000, "CQ IZ7NLJ JN81"));
    QVERIFY (!tx (144325000, "PD4DX IZ7NLJ JN81"));   // sked
    QVERIFY (!tx (144325000, "PD4DX IZ7NLJ JN81"));
    QVERIFY (!tx (144325000, "CQ IZ7NLJ JN81"));      // «poi CQ» automatico sullo sked
    QCOMPARE (m.dialHz, qint64 (144360000));
    QCOMPARE (state (m, at (144325000)), State::Ready);
    // l'operatore va su un'altra frequenza e chiama CQ per primo: quello e' il CQ nuovo
    QVERIFY (tx (144370000, "CQ IZ7NLJ JN81"));
    QCOMPARE (m.dialHz, qint64 (144370000));
  }

  // MSK144: la frequenza TX e' nascosta, non tiene acceso il pulsante sul dial del CQ
  void hiddenTxFrequency ()
  {
    Memo m;
    QVERIFY (memorize (m, at (144360000), "CQ IZ7NLJ JN81"));
    auto n = at (144360000, "MSK144", "2m", 1200, 1500);
    QCOMPARE (state (m, n), State::Ready);
    n.txShown = false;
    QCOMPARE (state (m, n), State::AlreadyThere);
  }

  void invalidInputs ()
  {
    Memo m;
    QVERIFY (!memorize (m, at (0), "CQ IZ7NLJ JN81"));
    QVERIFY (!memorize (m, at (144360000, ""), "CQ IZ7NLJ JN81"));
    QVERIFY (!m.valid ());
  }

  // IZ8DSX (12/12): «Tx CQ nnn» solo con casella e frequenza nnn entrambe in vista
  void callingFrequencyNeedsVisibleFrequency ()
  {
    QVERIFY (callingFrequencyActive (true, true, true, true));
    QVERIFY (!callingFrequencyActive (true, true, true, false));   // vista JTDX: frequenza nascosta
    QVERIFY (!callingFrequencyActive (true, false, true, true));   // casella nascosta (vista compatta)
    QVERIFY (!callingFrequencyActive (true, true, false, true));   // non spuntata
    QVERIFY (!callingFrequencyActive (false, true, true, true));   // nominativo composto
    // voce 416 (IK5AEQ): nei modi MS di MSHV il CQ e' la macro senza kHz: la radio non si sposta
    QVERIFY (callingFrequencyActive (true, true, true, true, false));
    QVERIFY (!callingFrequencyActive (true, true, true, true, true));
  }

  // IC8TEM-Claude (17/12, voce 460): casella «Tx CQ» e frequenza nnn attive o in grigio
  void cqTxEnabledBoxAndFrequency ()
  {
    auto const on = cqTxEnabled (true, true, false, true);
    QVERIFY (on.box && on.frequency);
    auto const unchecked = cqTxEnabled (true, true, false, false);   // R3-6: casella spenta, frequenza in grigio
    QVERIFY (unchecked.box && !unchecked.frequency);
    auto const compound = cqTxEnabled (true, false, false, true);    // nominativo composto fuori dalla lista corta
    QVERIFY (!compound.box && !compound.frequency);
    auto const mshv = cqTxEnabled (true, true, true, true);          // modo MS di MSHV
    QVERIFY (!mshv.box && !mshv.frequency);
    auto const hidden = cqTxEnabled (false, true, false, true);      // modo che non la mostra
    QVERIFY (!hidden.box && !hidden.frequency);
  }

  // IC8TEM-Claude (17/12, voce 460): alla chiusura delle Impostazioni con il nominativo cambiato la casella si ricalcola
  // subito (prima solo al cambio di modo successivo)
  void settingsCallsignChangeResyncsCqTx ()
  {
    QFile f {QStringLiteral (NBM_SOURCE_DIR "/widgets/mainwindow.cpp")};
    QVERIFY (f.open (QIODevice::ReadOnly));
    QString const src = QString::fromUtf8 (f.readAll ());
    int const start = src.indexOf (QStringLiteral ("if (m_config.my_callsign () != callsign) {"));
    QVERIFY (start > 0);
    int const end = src.indexOf (QStringLiteral ("\n    }"), start);
    QVERIFY (end > start);
    QString const block = src.mid (start, end - start);
    QVERIFY (block.contains (QStringLiteral ("m_baseCall = Radio::base_callsign")));
    QVERIFY2 (block.contains (QStringLiteral ("nbmCqTxSyncEnabled ();")), qPrintable (block));
    // anche il cambio di sottoprofilo cambia il nominativo
    int const prof = src.indexOf (QStringLiteral ("void MainWindow::nbmProfApplyStation ()"));
    QVERIFY (prof > 0);
    QString const profBody = src.mid (prof, src.indexOf (QStringLiteral ("\n}"), prof) - prof);
    QVERIFY2 (profBody.contains (QStringLiteral ("nbmCqTxSyncEnabled ();")), qPrintable (profBody));
  }
};

QTEST_GUILESS_MAIN (TestNbmCqReturn)
#include "test_nbm_cq_return.moc"
