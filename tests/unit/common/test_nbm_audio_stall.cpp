// IC8TEM-Claude (18/12, voce 495, IC8TEM: «Avviso dopo 5 s e riprova»): audio di ricezione fermo
#include <QtTest>
#include "widgets/NbmAudioStall.hpp"

using namespace nbm::audiostall;

class TestNbmAudioStall : public QObject
{
  Q_OBJECT
private Q_SLOTS:
  void fiveSecondsThreshold ()
  {
    QCOMPARE (kStallMs, qint64 {5000});
    auto d = decide (10000, 5000, true, false);   // 5 s esatti: ancora no
    QVERIFY (!d.stalled);
    QVERIFY (!d.warnNow);
    QVERIFY (!d.restartSoundcard);
    d = decide (10001, 5000, true, false);        // oltre 5 s: riquadro e scheda riaperta
    QVERIFY (d.stalled);
    QVERIFY (d.warnNow);
    QVERIFY (d.restartSoundcard);
  }

  void warnsOnlyOncePerGap ()
  {
    auto d = decide (20000, 1000, true, true);    // riquadro gia' mostrato: niente seconda riga, si riprova
    QVERIFY (d.stalled);
    QVERIFY (!d.warnNow);
    QVERIFY (d.restartSoundcard);
  }

  void tciAndSdrAreNotReopenedHere ()
  {
    // TCI (voce 485) e SDR hanno le loro regole: riquadro e TX ferma si', riapertura della scheda no
    auto const d = decide (20000, 1000, false, false);
    QVERIFY (d.stalled);
    QVERIFY (d.warnNow);
    QVERIFY (!d.restartSoundcard);
  }

  void audioFlowingIsNeverStalled ()
  {
    QVERIFY (!decide (1000, 1000, true, true).stalled);
    QVERIFY (!decide (1000, 2000, true, false).stalled);   // blocco piu' recente di «adesso» (orologi diversi)
  }

  void standbyGapIsNotLostAudio ()
  {
    QVERIFY (!checkGap (10000, 0));        // primo controllo
    QVERIFY (!checkGap (12000, 10000));    // giro normale (2 s)
    QVERIFY (!checkGap (15000, 10000));
    QVERIFY (checkGap (3600000, 10000));   // un'ora di standby fra due controlli
  }

  void sameCardFoundByName ()
  {
    QStringList const now {QStringLiteral ("Microfono (Realtek)"), QStringLiteral ("Microfono (USB Audio CODEC)")};
    // la scheda salvata c'e' ancora identica: quella
    QCOMPARE (pickByName (now, QStringLiteral ("Microfono (USB Audio CODEC)"), 1), 1);
    // cavo USB riattaccato: numero cambiato (non piu' identica), si ritrova per nome
    QCOMPARE (pickByName (now, QStringLiteral ("Microfono (USB Audio CODEC)"), -1), 1);
    // il numero vecchio ora e' di un'altra scheda: conta il nome
    QCOMPARE (pickByName (now, QStringLiteral ("Microfono (USB Audio CODEC)"), 0), 1);
    // grafia cambiata dal driver
    QCOMPARE (pickByName (now, QStringLiteral ("microfono (usb audio codec)"), -1), 1);
    // staccata: nessuna
    QCOMPARE (pickByName ({QStringLiteral ("Microfono (Realtek)")}, QStringLiteral ("Microfono (USB Audio CODEC)"), -1), -1);
    QCOMPARE (pickByName (now, QString {}, -1), -1);
  }
};

QTEST_GUILESS_MAIN (TestNbmAudioStall)
#include "test_nbm_audio_stall.moc"
