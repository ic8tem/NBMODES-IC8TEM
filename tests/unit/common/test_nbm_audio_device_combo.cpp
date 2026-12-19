// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (16/12, voce 449, IW1ACL: «quando abilito la visualizzazione di tutte le schede audio LINUX: forse appare
// una finestra trasparente ma vuota; tuttavia le schede si possono vedere una ad una tramite le frecce su giù»):
// filtro ALSA CARD, riga del registro e tendina delle schede audio con 80 dispositivi finti, con lo stile Fusion
// (quello dei pacchetti Linux) e con lo stile di Windows, sotto il tema NBMODES «Chiaro».
#include <QtTest>
#include <QAbstractItemView>
#include <QApplication>
#include <QComboBox>
#include <QDialog>
#include <QScrollBar>
#include <QStyle>
#include <QStyleFactory>
#include <QVBoxLayout>

#include "widgets/NbmAudioDeviceCombo.hpp"
#include "widgets/NbmTheme.hpp"

using namespace nbm::audiolist;

namespace nbm
{
  bool isSmallScreen () { return false; }   // in NBMODES sta in un altro file; qui basta lo schermo normale
}

namespace
{
  // Nomi come quelli del plugin ALSA di Qt con «Nascondi i sottodispositivi ALSA CARD» spenta: per ogni scheda
  // sysdefault, front, surround*, iec958, hdmi, dmix, dsnoop, hw, plughw. 8 schede x 10 nomi = 80 voci.
  QStringList fakeAlsaDevices ()
  {
    QStringList names {"default", "pulse", "pipewire"};
    QStringList const cards {"PCH", "HDMI", "NVidia", "Device", "CODEC", "USB", "U0x41e0x30d3", "Loopback"};
    QStringList const kinds {"sysdefault:CARD=%1", "front:CARD=%1,DEV=0", "surround21:CARD=%1,DEV=0",
                             "surround40:CARD=%1,DEV=0", "surround51:CARD=%1,DEV=0", "surround71:CARD=%1,DEV=0",
                             "iec958:CARD=%1,DEV=0", "hdmi:CARD=%1,DEV=3", "dmix:CARD=%1,DEV=0",
                             "plughw:CARD=%1,DEV=0"};
    for (auto const& c : cards)
      for (auto const& k : kinds)
        names << k.arg (c);
    names << "Burr-Brown from TI USB Audio CODEC, USB Audio, analog input with a very long description for the test";
    return names;
  }

  struct Popup
  {
    int rows {0};          // righe visibili nel popup
    int height {0};
    int width {0};
    int comboWidth {0};
    bool scrollBar {false};
    bool translucent {true};
    bool filled {false};
    bool visible {false};
  };

  Popup openPopup (QString const& style, bool withFix)
  {
    Popup r;
    QApplication::setStyle (QStyleFactory::create (style));
    QDialog dialog;
    auto * layout = new QVBoxLayout {&dialog};
    auto * combo = new QComboBox {&dialog};
    combo->setFixedWidth (300);
    layout->addWidget (combo);
    if (withFix) setupDeviceCombo (combo);
    combo->addItems (fakeAlsaDevices ());
    if (withFix) setFullNameTooltips (combo);
    combo->setCurrentIndex (40);
    dialog.resize (360, 80);
    dialog.show ();
    if (!QTest::qWaitForWindowExposed (&dialog)) return r;
    combo->showPopup ();
    QApplication::processEvents ();
    auto * view = combo->view ();
    auto * popup = view->window ();
    r.visible = popup->isVisible ();
    r.height = popup->height ();
    r.width = popup->width ();
    r.comboWidth = combo->width ();
    auto const row = qMax (1, view->sizeHintForRow (0));
    r.rows = view->viewport ()->height () / row;
    r.scrollBar = view->verticalScrollBar ()->isVisible () && view->verticalScrollBar ()->maximum () > 0;
    r.translucent = popup->testAttribute (Qt::WA_TranslucentBackground);
    r.filled = popup->autoFillBackground ();
    combo->hidePopup ();
    return r;
  }
}

class TestNbmAudioDeviceCombo final : public QObject
{
  Q_OBJECT

private Q_SLOTS:
  void initTestCase ()
  {
    qApp->setStyleSheet (nbm::applyThemeTo (QString {}, QStringLiteral ("Chiaro")));   // voci alte 26 px
  }

  void cardFilter ()
  {
    QVERIFY (isAlsaCardSubdevice ("front:CARD=PCH,DEV=0"));
    QVERIFY (!isAlsaCardSubdevice ("default"));
    QVERIFY (!isAlsaCardSubdevice ("Altoparlanti (Realtek High Definition Audio)"));
    // si nasconde solo con la casella accesa e solo dove il filtro ALSA esiste (non su Windows)
    QVERIFY (hiddenByCardFilter ("hw:CARD=USB,DEV=0", true, true));
    QVERIFY (!hiddenByCardFilter ("hw:CARD=USB,DEV=0", false, true));
    QVERIFY (!hiddenByCardFilter ("hw:CARD=USB,DEV=0", true, false));
    QVERIFY (!hiddenByCardFilter ("pulse", true, true));
    int hidden = 0;
    for (auto const& n : fakeAlsaDevices ()) hidden += hiddenByCardFilter (n, true, true);
    QCOMPARE (hidden, 80);
  }

  void countAndLogLine ()
  {
    auto const names = fakeAlsaDevices ();   // 84 nomi, 80 con CARD=
    auto c = countDevices (names, true, true);
    QCOMPARE (c.shown, 4);
    QCOMPARE (c.hidden, 80);
    c = countDevices (names, false, true);
    QCOMPARE (c.shown, 84);
    QCOMPARE (c.hidden, 0);
    c = countDevices (names, true, false);   // Windows: nessun filtro
    QCOMPARE (c.shown, 84);
    QCOMPARE (c.hidden, 0);
    QCOMPARE (countDevices ({}, true, true).shown, 0);

    QCOMPARE (cardFilterLogLine (false, true, {84, 0}, {90, 0}),
              QStringLiteral ("Schede audio (voce 449): casella «Nascondi i sottodispositivi ALSA CARD» spenta: trovati 84 "
                              "ingressi e 90 uscite, nell'elenco 84 e 90, nascosti 0 e 0"));
    QCOMPARE (cardFilterLogLine (true, true, {4, 80}, {5, 85}),
              QStringLiteral ("Schede audio (voce 449): casella «Nascondi i sottodispositivi ALSA CARD» accesa: trovati 84 "
                              "ingressi e 90 uscite, nell'elenco 4 e 5, nascosti 80 e 85"));
    QCOMPARE (cardFilterLogLine (true, false, {5, 0}, {6, 0}),
              QStringLiteral ("Schede audio (voce 449): casella «Nascondi i sottodispositivi ALSA CARD» accesa: trovati 5 "
                              "ingressi e 6 uscite (su Windows la casella non filtra niente)"));
    QVERIFY (cardFilterLogLine (false, true, {-1, -1}, {-2, 0}).contains ("trovati 0 ingressi e 0 uscite"));
  }

  void setupIsIdempotentAndKeepsOwnSheet ()
  {
    QComboBox combo;
    combo.setStyleSheet ("QComboBox { color: red; }");
    setupDeviceCombo (&combo);
    setupDeviceCombo (&combo);
    QCOMPARE (combo.styleSheet ().count ("combobox-popup: 0"), 1);
    QVERIFY (combo.styleSheet ().contains ("color: red"));
    QCOMPARE (combo.maxVisibleItems (), kMaxVisibleItems);
    QCOMPARE (combo.view ()->textElideMode (), Qt::ElideMiddle);
    setupDeviceCombo (nullptr);       // niente crash
    setFullNameTooltips (nullptr);
    combo.addItems (fakeAlsaDevices ());
    setFullNameTooltips (&combo);
    auto const last = combo.count () - 1;
    QCOMPARE (combo.itemData (last, Qt::ToolTipRole).toString (), combo.itemText (last));
  }

  // La causa probabile: con lo stile Fusion (Linux) la tendina senza rimedio ignora maxVisibleItems e prende
  // tutto lo schermo (in offscreen 800x600), anche in larghezza
  void fusionWithoutFixIsHuge ()
  {
    if (!QStyleFactory::keys ().contains ("Fusion", Qt::CaseInsensitive)) QSKIP ("stile Fusion assente");
    auto const p = openPopup ("Fusion", false);
    QVERIFY (p.visible);
    qInfo () << "Fusion senza rimedio: righe" << p.rows << "alto" << p.height << "largo" << p.width
             << "tendina" << p.comboWidth;
    QVERIFY2 (p.rows > kMaxVisibleItems + 2, "con Fusion il popup a menu dovrebbe superare 12 righe");
    QVERIFY (p.width > p.comboWidth);
  }

  void popupIsBounded_data ()
  {
    QTest::addColumn<QString> ("style");
    QTest::newRow ("Fusion (Linux)") << QStringLiteral ("Fusion");
    QTest::newRow ("Windows") << QStringLiteral ("Windows");
    if (QStyleFactory::keys ().contains ("windowsvista", Qt::CaseInsensitive))
      QTest::newRow ("windowsvista (Windows 7)") << QStringLiteral ("windowsvista");
  }

  void popupIsBounded ()
  {
    QFETCH (QString, style);
    if (!QStyleFactory::keys ().contains (style, Qt::CaseInsensitive)) QSKIP ("stile assente");
    auto const p = openPopup (style, true);
    qInfo () << style << "con rimedio: righe" << p.rows << "alto" << p.height << "largo" << p.width
             << "tendina" << p.comboWidth;
    QVERIFY (p.visible);
    // con Fusion restano 10-12 righe intere visibili (margini e padding del tema), comunque mai tutto lo schermo
    // (600 px in offscreen)
    QVERIFY2 (p.rows >= 8 && p.rows <= kMaxVisibleItems, qPrintable (QString::number (p.rows)));
    QVERIFY2 (p.height <= kMaxVisibleItems * 30 + 20, qPrintable (QString::number (p.height)));
    QVERIFY (p.scrollBar);                       // le altre voci si raggiungono scorrendo
    QVERIFY (p.width <= p.comboWidth + 2);       // non piu' largo della tendina
    QVERIFY (!p.translucent);
    QVERIFY (p.filled);
  }
};

QTEST_MAIN (TestNbmAudioDeviceCombo)
#include "test_nbm_audio_device_combo.moc"
