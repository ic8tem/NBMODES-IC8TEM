// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (29/12, voce 832): indirizzo della pagina web incollato com'e', ricevitori usati e preferiti, elenco pubblico
// aperto nel browser dell'operatore (qui preso da un gestore finto). Nessun collegamento in rete.
#include "widgets/NbmKiwiPanel.hpp"

#include <QComboBox>
#include <QDesktopServices>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QToolButton>
#include <QUrl>
#include <QtTest>

using namespace nbm;

class TestNbmKiwiPanel : public QObject
{
  Q_OBJECT

public Q_SLOTS:
  void opened (QUrl const& url) {urls_ << url;}

private Q_SLOTS:
  void pastedPage_data ()
  {
    QTest::addColumn<QString> ("text");
    QTest::addColumn<QString> ("clean");
    QTest::addColumn<QString> ("key");
    QTest::newRow ("pagina") << "http://kiwi.example.org:8073/" << "http://kiwi.example.org:8073/" << "kiwi.example.org:8073";
    QTest::newRow ("frequenza e modo") << "http://kiwi.example.org:8073/?f=14074.00usbz10" << "http://kiwi.example.org:8073/" << "kiwi.example.org:8073";
    QTest::newRow ("parametri mai visti") << " http://Kiwi.example.org:8074/?f=7074/0,3000usb&ext=ft8,20m&mute&x=a=b#top \n"
                                          << "http://Kiwi.example.org:8074/" << "kiwi.example.org:8074";
    QTest::newRow ("senza http") << "kiwi.example.org:8073/?f=14074usbz10&abc=1" << "kiwi.example.org:8073/" << "kiwi.example.org:8073";
    QTest::newRow ("http senza porta") << "http://kiwi.example.org/?f=14074usb" << "http://kiwi.example.org/" << "kiwi.example.org:80";
    QTest::newRow ("https senza porta") << "https://kiwi.example.org/?f=14074usb" << "https://kiwi.example.org/" << "kiwi.example.org:443";
    QTest::newRow ("solo nome") << "kiwi.example.org" << "kiwi.example.org" << "kiwi.example.org:8073";
    QTest::newRow ("opzioni") << "http://kiwi.example.org:8073/?f=14074usb  pwd=Segreto ritardo=0,8"
                              << "http://kiwi.example.org:8073/ pwd=Segreto ritardo=0,8" << "kiwi.example.org:8073";
    QTest::newRow ("password nella pagina") << "http://kiwi.example.org:8073/?pwd=a%40b&f=14074usb" << "http://kiwi.example.org:8073/ pwd=a@b" << "kiwi.example.org:8073";
    QTest::newRow ("pagina di un WebSDR") << "http://websdr.example.org:8901/?tune=7074usb" << "http://websdr.example.org:8901/" << "websdr.example.org:8901";
    QTest::newRow ("vuoto") << "" << "" << "";
    QTest::newRow ("file") << "C:\\iq\\prova.wav" << "C:\\iq\\prova.wav" << "";
  }

  void pastedPage ()
  {
    QFETCH (QString, text);
    QFETCH (QString, clean);
    QFETCH (QString, key);
    QCOMPARE (kiwi::withoutPage (text), clean);
    QCOMPARE (kiwi::withoutPage (clean), clean);
    QCOMPARE (kiwilist::key (text), key);
    QCOMPARE (kiwilist::key (clean), key);
  }

  void pagePasswordAndTls ()
  {
    QCOMPARE (kiwi::parseDevice ("http://k.example.org:8073/?pwd=a%40b&f=1usb").password, QString {"a@b"});
    QVERIFY (kiwi::parseDevice ("https://k.example.org/?f=14074usb").tls);
    QVERIFY (!kiwi::parseDevice ("http://k.example.org/?f=14074usb").tls);
  }

  void listOrderAndLimit ()
  {
    QList<kiwilist::Entry> l;
    for (int i = 0; i < 15; ++i) kiwilist::used (l, QString {"k%1.example.org"}.arg (i));
    QCOMPARE (l.size (), kiwilist::MaxRecent);
    QCOMPARE (l[0].text, QString {"k14.example.org"});
    kiwilist::put (l, "k10.example.org", true);
    kiwilist::put (l, "casa.example.org:8074 pwd=x", true);
    for (int i = 20; i < 40; ++i) kiwilist::used (l, QString {"k%1.example.org"}.arg (i));
    QCOMPARE (l.size (), kiwilist::MaxRecent + 2);              // i preferiti restano
    QVERIFY (l[0].favorite && l[1].favorite && !l[2].favorite);
    kiwilist::used (l, "K10.example.org:8073 ritardo=1");       // lo stesso ricevitore, scritto in altro modo
    QCOMPARE (l.size (), kiwilist::MaxRecent + 2);
    QCOMPARE (l[0].text, QString {"K10.example.org:8073 ritardo=1"});
    QVERIFY (l[0].favorite);
    kiwilist::used (l, "non e' un indirizzo");
    QCOMPARE (l.size (), kiwilist::MaxRecent + 2);
    auto const stored = kiwilist::write (l);
    QCOMPARE (kiwilist::write (kiwilist::read (stored)), stored);
    QCOMPARE (kiwilist::read ({"*", "", "a b c", "*ok.example.org", "ok.example.org"}).size (), 1);
  }

  void panel ()
  {
    QLineEdit address;
    KiwiPanel p {&address, {"*casa.example.org:8073 pwd=Segreto", "k1.example.org"}};
    auto * known = p.findChild<QComboBox *> ("nbmKiwiKnown");
    auto * favorite = p.findChild<QToolButton *> ("nbmKiwiFavorite");
    auto * remove = p.findChild<QToolButton *> ("nbmKiwiRemove");
    auto * state = p.findChild<QLabel *> ("nbmKiwiState");
    QVERIFY (known && favorite && remove && state);
    QCOMPARE (known->count (), 3);
    for (int i = 0; i < known->count (); ++i) QVERIFY (!known->itemText (i).contains ("Segreto"));
    QVERIFY (!favorite->isEnabled () && !remove->isEnabled ());

    known->setCurrentIndex (1);
    Q_EMIT known->activated (1);
    QCOMPARE (address.text (), QString {"casa.example.org:8073 pwd=Segreto"});
    QVERIFY (favorite->isChecked () && remove->isEnabled ());
    QVERIFY (!state->text ().contains ("Segreto"));

    address.setText ("http://nuovo.example.org:8075/?f=14074usbz10");
    QCOMPARE (state->text (), QString::fromUtf8 ("✓ nuovo.example.org:8075"));
    QCOMPARE (known->currentIndex (), 0);
    auto stored = p.accept ();
    QCOMPARE (address.text (), QString {"http://nuovo.example.org:8075/"});
    QCOMPARE (stored, (QStringList {"*casa.example.org:8073 pwd=Segreto", "http://nuovo.example.org:8075/", "k1.example.org"}));

    favorite->click ();
    stored = p.accept ();
    QCOMPARE (stored[0], QString {"*http://nuovo.example.org:8075/"});
    favorite->click ();
    QVERIFY (!favorite->isChecked ());
    remove->click ();
    QCOMPARE (known->count (), 3);
    QCOMPARE (address.text (), QString {"http://nuovo.example.org:8075/"});   // si toglie dall'elenco, non dal campo

    address.setText ("kiwi.example.org:99999");
    QVERIFY (!state->text ().startsWith (QString::fromUtf8 ("✓")) && !state->text ().isEmpty ());
    QCOMPARE (p.accept ().size (), 2);
  }

  void publicListOnlyInTheBrowser ()
  {
    QDesktopServices::setUrlHandler ("http", this, "opened");
    QLineEdit address;
    KiwiPanel p {&address, {}};
    QVERIFY (urls_.isEmpty ());
    p.findChild<QPushButton *> ("nbmKiwiPublic")->click ();
    QDesktopServices::unsetUrlHandler ("http");
    QCOMPARE (urls_, QList<QUrl> {QUrl {"http://rx.kiwisdr.com/"}});
  }

private:
  QList<QUrl> urls_;
};

QTEST_MAIN (TestNbmKiwiPanel)

#include "test_nbm_kiwi_panel.moc"
