// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (16/12, voce 446, IC8TEM: «si nota che in ft8 c'è un progressivo abbassamento del volume di
// ricezione»): nel registro di IC8TEM Vol RX era sceso a scatti di 3 dB (07/12 13:58:31 -9 -> -15, 08/12 07:07:58
// -15 -> -18, 11/12 22:52:47 9 -> -4) senza nessuna riga «Volume RX»: la rotella passata sopra il cursore o sopra il
// suo valore lo cambiava senza clic e senza traccia.
//
// Prove:
//  - la rotella su cursore e valore non cambia il volume senza clic (e, senza guardia, lo cambia: la prova vede il
//    difetto); dopo un clic lo cambia;
//  - ogni cambio fa una riga con la causa (rotella, cursore, tastiera, programma, Vol RX automatico), una sola per
//    piu' scatti ravvicinati;
//  - la media del livello audio: una riga ogni 5 minuti, la trasmissione non conta, banda o volume cambiati
//    chiudono la media in corso.
#include <QApplication>
#include <QLabel>
#include <QPointer>
#include <QPushButton>
#include <QScrollArea>
#include <QScrollBar>
#include <QSlider>
#include <QSpinBox>
#include <QStringList>
#include <QTest>
#include <QVBoxLayout>
#include <QWheelEvent>
#include <QtTest/qtestspontaneevent.h>

#include "widgets/NbmVolumeWatch.hpp"
#include "widgets/NbmWheelGuard.hpp"

namespace
{
  // come NbmSliderValue (mainwindow_nbmlayout.cpp): il valore in dB accanto al cursore, cambia con la rotella
  class ValueLabel final : public QLabel
  {
  public:
    explicit ValueLabel (QSlider * s) : s_ {s}
    {
      nbm::guardVolumeWheel (s, this);
      setText (QStringLiteral ("valore"));
      setMinimumSize (80, 30);
    }
  protected:
    void wheelEvent (QWheelEvent * e) override
    {
      int const d = e->angleDelta ().y ();
      if (!s_ || !d) {e->ignore (); return;}
      s_->setValue (s_->value () + (d > 0 ? 1 : -1) * std::max (1, s_->singleStep ()));
      e->accept ();
    }
  private:
    QPointer<QSlider> s_;
  };

  struct Page
  {
    QStringList lines;   // prima dell'area: il sorvegliante puo' scrivere l'ultima riga quando l'area si chiude
    QScrollArea area;
    QPushButton * start {nullptr};
    QSlider * slider {nullptr};
    ValueLabel * value {nullptr};
    QSpinBox * agcBox {nullptr};
    bool exposed {false};

    Page ()
    {
      auto * content = new QWidget;
      auto * layout = new QVBoxLayout {content};
      start = new QPushButton {QStringLiteral ("inizio")};
      layout->addWidget (start);
      slider = new QSlider {Qt::Horizontal};
      slider->setRange (-60, 20);
      slider->setValue (-9);
      slider->setPageStep (3);
      slider->setMinimumWidth (200);
      layout->addWidget (slider);
      value = new ValueLabel {slider};
      layout->addWidget (value);
      // come la casella AGC del riquadro comandi (vista G19): scrive nel cursore
      agcBox = new QSpinBox;
      agcBox->setObjectName (QStringLiteral ("nbmG19CmdAgc"));
      agcBox->setRange (-60, 20);
      agcBox->setValue (-9);
      QObject::connect (agcBox, QOverload<int>::of (&QSpinBox::valueChanged), slider, &QSlider::setValue);
      layout->addWidget (agcBox);
      layout->addSpacing (2000);   // la pagina scorre
      area.setWidget (content);
      area.setWidgetResizable (true);
      area.resize (320, 300);
      nbm::watchVolume (slider, QStringLiteral ("Volume RX"), 1., 0, [this] (QString const& l) {lines << l;}, 300);
      area.show ();
      area.activateWindow ();
      exposed = QTest::qWaitForWindowExposed (&area);
      start->setFocus (Qt::OtherFocusReason);
      QApplication::processEvents ();
    }

    // un passo di rotella «vero» (spontaneo), come in test_nbm_wheel_guard
    static void wheel (QWidget * field, int dy = -120)
    {
      QPoint const centre = field->rect ().center ();
      QPointF const global = field->mapToGlobal (centre);
      QWheelEvent event {QPointF {centre}, global, {}, QPoint {0, dy}, Qt::NoButton, Qt::NoModifier, Qt::NoScrollPhase, false};
      QSpontaneKeyEvent::setSpontaneous (&event);
      qApp->notify (field, &event);
      QApplication::processEvents ();
    }
  };
}

class NbmVolumeWatchTest : public QObject
{
  Q_OBJECT

  QPointer<QObject> guard_;

  void install (bool block)
  {
    delete guard_;
    guard_ = nbm::createWheelGuard (qApp, block);
    qApp->installEventFilter (guard_);
  }

private Q_SLOTS:
  void init () {install (true);}
  void cleanup () {delete guard_;}

  // senza guardia la rotella cambia il volume senza clic: il difetto visto nel registro di IC8TEM
  void senzaGuardiaLaRotellaCambia ()
  {
    install (false);
    Page page;
    QVERIFY (page.exposed);
    Page::wheel (page.slider);
    QVERIFY (page.slider->value () != -9);
    QTRY_COMPARE (page.lines.size (), 1);
    QVERIFY2 (page.lines[0].endsWith (QStringLiteral ("(rotella)")), qPrintable (page.lines[0]));
  }

  void rotellaSenzaClicNonCambia ()
  {
    Page page;
    QVERIFY (page.exposed);
    QVERIFY (!page.slider->hasFocus ());
    Page::wheel (page.slider);
    Page::wheel (page.slider, 120);
    Page::wheel (page.value);
    QCOMPARE (page.slider->value (), -9);
    QVERIFY (!page.slider->hasFocus ());   // la rotella da sola non da' il fuoco
    // col fuoco arrivato col Tab, senza clic, la rotella resta bloccata
    page.slider->setFocus (Qt::TabFocusReason);
    Page::wheel (page.slider);
    QCOMPARE (page.slider->value (), -9);
    QTest::qWait (400);
    QVERIFY2 (page.lines.isEmpty (), qPrintable (page.lines.join ('\n')));
  }

  void dopoIlClicCambiaUnaRiga ()
  {
    Page page;
    QVERIFY (page.exposed);
    QTest::mouseClick (page.value, Qt::LeftButton);   // il clic (qui sul valore: non cambia il volume)
    for (int i = 0; i < 2; ++i) Page::wheel (page.slider);   // due scatti: 3 dB ciascuno (singleStep x 3 righe)
    QVERIFY (page.slider->value () < -9);
    int const after = page.slider->value ();
    QTRY_COMPARE (page.lines.size (), 1);   // una riga sola per gli scatti ravvicinati
    QCOMPARE (page.lines[0], QStringLiteral ("Volume RX cambiato: -9 -> %1 dB (rotella)").arg (after));
  }

  void clicSulValoreArmaLaRotella ()
  {
    Page page;
    QVERIFY (page.exposed);
    Page::wheel (page.value);
    QCOMPARE (page.slider->value (), -9);
    QTest::mouseClick (page.value, Qt::RightButton);   // il tasto destro non arma
    Page::wheel (page.value);
    QCOMPARE (page.slider->value (), -9);
    QTest::mouseClick (page.value, Qt::LeftButton);
    QVERIFY (page.area.focusWidget () != page.slider);   // il clic sul valore non sposta il fuoco sul cursore
    Page::wheel (page.value);
    QCOMPARE (page.slider->value (), -10);
    QTRY_COMPARE (page.lines.size (), 1);
    QCOMPARE (page.lines[0], QStringLiteral ("Volume RX cambiato: -9 -> -10 dB (rotella)"));
    // un clic altrove blocca di nuovo la rotella
    QTest::mouseClick (page.start, Qt::LeftButton);
    Page::wheel (page.value);
    Page::wheel (page.slider);
    QCOMPARE (page.slider->value (), -10);
  }

  void casellaAgc ()
  {
    Page page;
    QVERIFY (page.exposed);
    page.agcBox->setFocus (Qt::MouseFocusReason);
    QTest::keyClick (page.agcBox, Qt::Key_Up);
    QCOMPARE (page.slider->value (), -8);
    QTRY_COMPARE (page.lines.size (), 1);
    QCOMPARE (page.lines[0], QStringLiteral ("Volume RX cambiato: -9 -> -8 dB (casella)"));
  }

  void tastieraEProgramma ()
  {
    Page page;
    QVERIFY (page.exposed);
    page.slider->setFocus (Qt::MouseFocusReason);
    QTest::keyClick (page.slider, Qt::Key_Right);
    QTRY_COMPARE (page.lines.size (), 1);
    QCOMPARE (page.lines[0], QStringLiteral ("Volume RX cambiato: -9 -> -8 dB (tastiera)"));
    QTest::qWait (1100);   // il gesto e' vecchio: il prossimo cambio e' del programma
    page.slider->setValue (-11);
    QTRY_COMPARE (page.lines.size (), 2);
    QCOMPARE (page.lines[1], QStringLiteral ("Volume RX cambiato: -8 -> -11 dB (programma)"));
    {
      nbm::VolumeCauseScope const cause {"Vol RX automatico"};
      page.slider->setValue (-14);
    }
    QTRY_COMPARE (page.lines.size (), 3);
    QCOMPARE (page.lines[2], QStringLiteral ("Volume RX cambiato: -11 -> -14 dB (Vol RX automatico)"));
    QCOMPARE (QString::fromLatin1 (nbm::volumeChangeCause ()), QStringLiteral ("programma"));
  }

  void trascinamento ()
  {
    Page page;
    QVERIFY (page.exposed);
    QPoint const a {10, page.slider->height () / 2};
    QTest::mousePress (page.slider, Qt::LeftButton, Qt::NoModifier, a);   // clic sul solco: un passo di pagina
    QTest::mouseRelease (page.slider, Qt::LeftButton, Qt::NoModifier, a);
    QTRY_COMPARE (page.lines.size (), 1);
    QVERIFY2 (page.lines[0].endsWith (QStringLiteral ("(cursore)")), qPrintable (page.lines[0]));
    // dopo il clic sul cursore la rotella vale
    Page::wheel (page.slider);
    QTRY_COMPARE (page.lines.size (), 2);
    QVERIFY2 (page.lines[1].endsWith (QStringLiteral ("(rotella)")), qPrintable (page.lines[1]));
    // un gesto vecchio non vale per i cambi del programma, nemmeno col tasto del mouse giu' altrove
    QTest::qWait (1100);
    QTest::mousePress (page.start, Qt::LeftButton);
    page.slider->setValue (0);
    QTest::mouseRelease (page.start, Qt::LeftButton);
    QTRY_COMPARE (page.lines.size (), 3);
    QVERIFY2 (page.lines[2].endsWith (QStringLiteral ("(programma)")), qPrintable (page.lines[2]));
  }

  // AGC software ricaricata per banda con i segnali bloccati: il valore di prima non e' noto, si scrive «?»
  void agcCambioDiBanda ()
  {
    QSlider atten {Qt::Horizontal};
    atten.setRange (-80, 0);
    atten.setProperty ("nbmBand", QStringLiteral ("40m"));
    QStringList lines;
    nbm::watchVolume (&atten, QStringLiteral ("AGC"), 1., 0, [&lines] (QString const& l) {lines << l;}, 20);
    nbm::watchVolume (&atten, QStringLiteral ("AGC"), 1., 0, [&lines] (QString const& l) {lines << l;}, 20);   // una sola volta
    atten.setProperty ("nbmBand", QStringLiteral ("20m"));
    {QSignalBlocker b {&atten}; atten.setValue (-20);}
    atten.setValue (-30);
    QTRY_COMPARE (lines.size (), 1);
    QCOMPARE (lines[0], QStringLiteral ("AGC cambiato: ? -> -30 dB (programma)"));
  }

  void volTxInDecimi ()
  {
    QSlider tx {Qt::Horizontal};
    tx.setRange (0, 450);
    tx.setValue (100);
    QStringList lines;
    nbm::watchVolume (&tx, QStringLiteral ("Vol TX (attenuazione)"), 10., 1, [&lines] (QString const& l) {lines << l;}, 20);
    tx.setValue (125);
    QTRY_COMPARE (lines.size (), 1);
    QCOMPARE (lines[0], QStringLiteral ("Vol TX (attenuazione) cambiato: 10.0 -> 12.5 dB (programma)"));
  }

  // ---- potenza RF via CAT ----------------------------------------------------------------------------------------

  void potenzaRf ()
  {
    nbm::RfPowerLog log;
    // nessuna lettura dalla radio ancora: niente «da»
    log.changed ("rotella");
    QCOMPARE (log.finish (40), QStringLiteral ("Potenza RF: 40% (rotella), comando alla radio"));
    log.baseline (50);   // letta dalla radio
    log.changed ("rotella");
    log.baseline (55);   // durante il gruppo la lettura non cambia il «da»
    log.changed ("cursore");
    log.changed ("rotella");
    QCOMPARE (log.finish (20), QStringLiteral ("Potenza RF: 50% -> 20% (rotella, cursore), comando alla radio"));
    // clic sul cursore senza muoverlo: si rimanda lo stesso valore
    QCOMPARE (log.finish (20), QStringLiteral ("Potenza RF: 20% (cursore), comando alla radio"));
    // radio chiusa entro 300 ms dal cambio (comando mai partito), poi riaperta a 80%: si riparte dalla radio
    log.changed ("rotella");
    log.reset ();
    log.baseline (80);
    log.changed ("cursore");
    QCOMPARE (log.finish (70), QStringLiteral ("Potenza RF: 80% -> 70% (cursore), comando alla radio"));
  }

  // il cursore Potenza ha due scritte senza rotella propria (QLabel): il clic su una arma il cursore
  void potenzaRfScritte ()
  {
    QWidget box;
    auto * lay = new QVBoxLayout {&box};
    auto * start = new QPushButton {QStringLiteral ("inizio"), &box};
    auto * label = new QLabel {QStringLiteral ("Potenza"), &box};
    auto * slider = new QSlider {Qt::Horizontal, &box};
    slider->setRange (0, 100);
    slider->setValue (50);
    lay->addWidget (start);
    lay->addWidget (label);
    lay->addWidget (slider);
    nbm::guardVolumeWheel (slider, label);
    box.show ();
    QVERIFY (QTest::qWaitForWindowExposed (&box));
    QTest::mouseClick (start, Qt::LeftButton);
    Page::wheel (slider);
    QCOMPARE (slider->value (), 50);
    QTest::mouseClick (label, Qt::LeftButton);
    Page::wheel (slider);
    QCOMPARE (slider->value (), 47);
  }

  // ---- media del livello audio ---------------------------------------------------------------------------------

  void mediaOgniCinqueMinuti ()
  {
    nbm::AudioAvg avg;
    nbm::AudioSetting const set {QStringLiteral ("40m"), QStringLiteral ("FT8"), -11, 0};
    nbm::AudioSummary s;
    int lines = 0;
    qint64 t = 0;
    // 6 minuti a 12 campioni al secondo: 40 dB, con 15 s di trasmissione a 80 dB che non devono contare
    for (; t < 6 * 60 * 1000; t += 83)
      {
        bool const tx = t >= 60000 && t < 75000;
        if (avg.feed (tx ? 80.f : 40.f, tx ? 90.f : 60.f, tx, set, t, &s))
          {
            ++lines;
            QVERIFY (t >= nbm::AudioAvg::periodMs);
            QCOMPARE (qRound (s.meanDb), 40);
            QCOMPARE (qRound (s.peakDb), 60);
          }
      }
    QCOMPARE (lines, 1);
    QCOMPARE (nbm::AudioAvg::line (s), QStringLiteral ("AUDIO media 5 min: 40 dB (da 40 a 40, picco 60), 40m FT8, Vol RX -11 dB, AGC 0 dB"));
  }

  void calo ()
  {
    // il caso del 15/12: livello che scende piano dentro la fascia OK (45 -> 25 dB), invisibile prima
    nbm::AudioAvg avg;
    nbm::AudioSetting const set {QStringLiteral ("40m"), QStringLiteral ("FT8"), -11, 0};
    nbm::AudioSummary s;
    QList<int> means;
    for (qint64 t = 0; t <= 21 * 60 * 1000; t += 83)
      {
        float const db = 45.f - 20.f * float (t) / (20 * 60 * 1000);
        if (avg.feed (db, db + 20.f, false, set, t, &s)) means << qRound (s.meanDb);
      }
    QCOMPARE (means.size (), 4);
    for (int i = 1; i < means.size (); ++i) QVERIFY (means[i] < means[i - 1]);
  }

  void codaDellaTxEJt65 ()
  {
    // JT65: 50 s di TX ogni minuto. La TX non chiude la media (non e' una pausa) e la sua coda non conta
    nbm::AudioAvg avg;
    nbm::AudioSetting const set {QStringLiteral ("20m"), QStringLiteral ("JT65"), 0, 0};
    nbm::AudioSummary s;
    int lines = 0;
    for (qint64 t = 0; t < 10 * 60 * 1000; t += 83)
      {
        qint64 const inMin = t % 60000;
        bool const tx = inMin >= 10000;
        // la radio resta muta 1 s dopo la TX (livello 0): non deve abbassare il minimo
        float const db = tx ? 70.f : (inMin < 1000 && t >= 60000) ? 0.f : 30.f;
        if (avg.feed (db, db + 15.f, tx, set, t, &s))
          {
            ++lines;
            QCOMPARE (qRound (s.minDb), 30);
            QCOMPARE (qRound (s.maxDb), 30);
          }
      }
    QCOMPARE (lines, 1);
  }

  void regolazioneCambiata ()
  {
    nbm::AudioAvg avg;
    nbm::AudioSetting set {QStringLiteral ("40m"), QStringLiteral ("FT8"), -11, 0};
    nbm::AudioSummary s;
    qint64 t = 0;
    for (; t < 60000; t += 83) QVERIFY (!avg.feed (20.f, 40.f, false, set, t, &s));
    set.rxGainDb = 9;   // l'operatore alza Vol RX: la media del minuto prima si chiude subito con -11
    QVERIFY (avg.feed (40.f, 60.f, false, set, t, &s));
    QCOMPARE (s.setting.rxGainDb, -11);
    QCOMPARE (qRound (s.meanDb), 20);
    QVERIFY (nbm::AudioAvg::line (s).startsWith (QStringLiteral ("AUDIO media 1 min: 20 dB")));
    // pochi campioni (meno di 2 s) non fanno una riga
    set.band = QStringLiteral ("20m");
    QVERIFY (!avg.feed (40.f, 60.f, false, set, t + 83, &s));
  }

  void pausaDelMonitor ()
  {
    nbm::AudioAvg avg;
    nbm::AudioSetting const set {QStringLiteral ("20m"), QStringLiteral ("FT8"), 0, 0};
    nbm::AudioSummary s;
    qint64 t = 0;
    for (; t < 120000; t += 83) QVERIFY (!avg.feed (35.f, 50.f, false, set, t, &s));
    // Monitor fermo per un'ora: alla ripresa la media dei 2 minuti si chiude con la sua durata vera
    QVERIFY (avg.feed (35.f, 50.f, false, set, t + 3600 * 1000, &s));
    QVERIFY (nbm::AudioAvg::line (s).startsWith (QStringLiteral ("AUDIO media 2 min: 35 dB")));
  }
};

QTEST_MAIN (NbmVolumeWatchTest)
#include "test_nbm_volume_watch.moc"
