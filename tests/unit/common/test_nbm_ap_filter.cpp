// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (5/12, filtro a priori): marca AP, mittente, risposta PSKReporter (esempi in scatola) e macchina
// a stati trattenuta/confermata/dubbia con un orologio finto. Niente decoder, rete o finestre.
#include "widgets/NbmApFilter.hpp"
#include "widgets/NbmPskConfirm.hpp"

#include <QDir>
#include <QFile>
#include <QSettings>
#include <QTemporaryDir>
#include <QtTest>

using namespace nbm;

namespace
{
  QString const kBand = QStringLiteral ("FT8 14074");

  ApDecode ft8 (QString const& utc, int freq, QString const& msg, QString const& tag, QString const& band = kBand)
  {
    ApDecode d;
    d.utc = utc;
    d.mode = QStringLiteral ("FT8");
    d.tag = tag;
    d.message = msg;
    d.band = band;
    d.freq = freq;
    d.snr = -20;
    d.periodS = 15;
    d.line = utc + QStringLiteral (" -20  0.2 ") + QString::number (freq) + QStringLiteral (" ~  ") + msg.leftJustified (37) + ' ' + tag;
    return d;
  }

  ApContext ctx (QString const& dx = {}, bool on = true)
  {
    ApContext c;
    c.myCall = QStringLiteral ("IC8TEM");
    c.dxCall = dx;
    c.filterOn = on;
    return c;
  }

  // risposta vera di retrieve.pskreporter.info (accorciata), 5/12/2026
  QByteArray const kXml {
    "<?xml version=\"1.0\"?>\n<receptionReports >\n"
    "  <lastSequenceNumber value=\"75588685307\"/>\n  <maxFlowStartSeconds value=\"1796462277\"/>\n"
    "  <receptionReport receiverCallsign=\"K5TR-1\" receiverLocator=\"EM00UF\" senderCallsign=\"II2ZME/9\" senderLocator=\"JN62ks\" "
    "frequency=\"14075248\" flowStartSeconds=\"1796462272\" mode=\"FT8\" senderDXCC=\"Italy\" senderDXCCCode=\"I\" senderDXCCLocator=\"JN62\" sNR=\"-22\" />\n"
    "  <receptionReport receiverCallsign=\"SP3DOF\" receiverLocator=\"JO72or66\" senderCallsign=\"F4MAK\" senderLocator=\"JN18TV\" "
    "frequency=\"14076247\" flowStartSeconds=\"1796462266\" mode=\"FT8\" senderDXCC=\"France\" sNR=\"0\" />\n"
    "  <receptionReport receiverCallsign=\"M0CRT\" receiverLocator=\"IO93JJ\" senderCallsign=\"5B4ATR\" senderLocator=\"KM64ft55\" "
    "frequency=\"14074552\" flowStartSeconds=\"1796462190\" mode=\"FT8\" senderDXCC=\"Cyprus\" sNR=\"-15\" />\n"
    "  <receptionReport receiverCallsign=\"GM0UDL\" receiverLocator=\"IO77vo\" senderCallsign=\"F4MAK\" senderLocator=\"JN18TV\" "
    "frequency=\"14076247\" flowStartSeconds=\"1796462181\" mode=\"FT8\" sNR=\"-10\" />\n"
    "</receptionReports>\n"};
}

namespace
{
  // IC8TEM-Claude (9/12, voce 12): risposta PSKReporter finta (stringa) -> insieme dei mittenti
  QSet<QString> fakeAnswer (QByteArray const& xml)
  {
    ApPskParser p;
    p.reset ();
    p.feed (xml);
    p.finish ();
    return p.ok () ? p.senders () : QSet<QString> {};
  }
}

class TestNbmApFilter : public QObject
{
  Q_OBJECT

private slots:
  void tags_data ()
  {
    QTest::addColumn<QString> ("line");
    QTest::addColumn<QString> ("tag");
    QTest::newRow ("ft8 a1") << "120015 -21  0.2  640 ~  CQ VK9ZZZ QH70                        a1" << "a1";
    QTest::newRow ("ft8 normale") << "120015 -11  0.2  640 ~  CQ VK9ZZZ QH70" << "";
    QTest::newRow ("ft8 a3 con ?") << "120015 -24  0.1 1500 ~  IC8TEM JA1XYZ R-15                  ? a3" << "a3";
    QTest::newRow ("ft4 a2") << "120007 -15  0.1 1500 +  IC8TEM K1ABC FN42                     a2" << "a2";
    QTest::newRow ("drift d") << "120015 -21  0.2  640 ~  CQ VK9ZZZ QH70                        d" << "";
    // voce 541: riga del drift trovata con un aiuto a priori («aN d»): il filtro deve vedere la sigla AP
    QTest::newRow ("drift con AP") << "120015 -24  0.2 1500 ~  IC8TEM K1ABC -15                      a3 d" << "a3";
    QTest::newRow ("drift con AP e ?") << "120015 -25  0.2 1500 ~  IC8TEM K1ABC -15                    ? a3 d" << "a3";
    QTest::newRow ("drift con AP tardiva") << "120015 -24  0.2 1500 ~  IC8TEM K1ABC -15                      a1 d (L)" << "a1";
    QTest::newRow ("tardiva L") << "120015 -21  0.2  640 ~  CQ VK9ZZZ QH70                        a1 L" << "a1";
    QTest::newRow ("q65 q0") << "120000 -21  0.2  640 :  CQ VK9ZZZ QH70                        q0" << "";
    QTest::newRow ("q65 q3") << "120000 -21  0.2  640 :  IC8TEM VK9ZZZ -15                     q3" << "q3";
    QTest::newRow ("q65 q32#") << "1200 -21  0.2  640 :  IC8TEM VK9ZZZ -15                     q32#" << "q32#";
    QTest::newRow ("q65 q1 Bessel") << "1200 -27  2.5  640 :  CQ VK9ZZZ QH70                        q1 (B)" << "q1";   // voce 716
    QTest::newRow ("q65 q0 Bessel") << "1200 -27  2.5  640 :  CQ VK9ZZZ QH70                        q0 (B)" << "";
    QTest::newRow ("jt65 a13") << "1200 -21  0.2  640 #  IC8TEM VK9ZZZ -15      a13" << "a13";
    QTest::newRow ("jt65 f") << "1200 -21  0.2  640 #  IC8TEM VK9ZZZ -15      f" << "";
    QTest::newRow ("fst4 a1 e spread") << "1200 -21  0.2  640 `  CQ VK9ZZZ QH70                        a1  0.123  0.456" << "a1";
    QTest::newRow ("marca di conferma") << "120015 -21  0.2  640 ~  CQ VK9ZZZ QH70                        a1  [PSK]" << "a1";
  }

  void tags ()
  {
    QFETCH (QString, line);
    QFETCH (QString, tag);
    QCOMPARE (apTagOf (line), tag);
  }

  // voce 541: la sigla «d» non entra nella chiave del messaggio (la ripetizione senza drift conferma)
  void driftApMessageKey ()
  {
    QCOMPARE (apMessageKey ("IC8TEM K1ABC -15 a3 d"), QString {"IC8TEM K1ABC -15"});
    QCOMPARE (apMessageKey ("IC8TEM K1ABC -15 ? a3 d"), QString {"IC8TEM K1ABC -15"});
  }

  // voce 541: AP col tuo nominativo del multithread (lapmyc) accese dalla TX FT8, spente 2 minuti dopo l ultima
  void apMyCallWindow ()
  {
    QVERIFY (apMyCallStarts (false, "FT8"));
    QVERIFY (!apMyCallStarts (true, "FT8"));      // Tune
    QVERIFY (!apMyCallStarts (false, "FT4"));
    qint64 const end = 1000000;
    QVERIFY (!apMyCallExpired (false, end + 60000, end));
    QVERIFY (!apMyCallExpired (false, end + 120000, end));
    QVERIFY (apMyCallExpired (false, end + 120001, end));
    QVERIFY (!apMyCallExpired (true, end + 600000, end));   // mentre trasmetti resta accesa
    QVERIFY (apMyCallExpired (false, end - 1000, end));     // orologio portato indietro
    // voce 541, «Scelta A»: «Abilita AP» accesa di serie (chi non ha la chiave FT8AP non perde le AP del multithread)
    QVERIFY (kFt8ApDefault);
  }

  // voce 577: «AP storico» si riaccende una volta sola per profilo, poi vale la scelta salvata
  void apHistoryMigration ()
  {
    using namespace nbm;
    QTemporaryDir dir;
    QVERIFY (dir.isValid ());
    QString const ini = dir.filePath (QStringLiteral ("nbmodes.ini"));
    QCOMPARE (apHistoryKey (), QStringLiteral ("NBM/ApHistory"));   // la chiave gia' salvata nei profili non cambia
    QString const marca = apHistoryMigrationKey ();
    QCOMPARE (marca, QStringLiteral ("NBM/ApHistoryMigrated1130"));

    {   // profilo nuovo: accesa, anche al riavvio
      for (int avvio = 0; avvio < 2; ++avvio)
        {
          QSettings s {ini, QSettings::IniFormat};
          QVERIFY (loadApHistorySetting (s));
          QVERIFY (s.value (marca).toBool ());
        }
    }
    {   // spenta prima dell'aggiornamento: accesa una volta, scritta subito nel file
      {
        QSettings s {ini, QSettings::IniFormat};
        s.clear ();
        s.setValue (apHistoryKey (), false);
      }
      {
        QSettings s {ini, QSettings::IniFormat};
        QVERIFY (loadApHistorySetting (s));
      }
      QSettings rilettura {ini, QSettings::IniFormat};
      QVERIFY (rilettura.value (apHistoryKey ()).toBool ());
      QVERIFY (rilettura.value (marca).toBool ());
    }
    {   // rispenta dall'operatore dopo l'aggiornamento: resta spenta a ogni riavvio
      {
        QSettings s {ini, QSettings::IniFormat};
        s.setValue (apHistoryKey (), false);
      }
      for (int avvio = 0; avvio < 3; ++avvio)
        {
          QSettings s {ini, QSettings::IniFormat};
          QVERIFY (!loadApHistorySetting (s));
        }
    }
    {   // le due riaccensioni non si confondono: la marca di «Abilita AP» non vale per «AP storico»
      QSettings s {ini, QSettings::IniFormat};
      s.clear ();
      s.setValue (ft8ApMigrationKey (), true);
      s.setValue (apHistoryKey (), false);
      QVERIFY (loadApHistorySetting (s));
    }
  }

  // voce 541, IC8TEM «Sì, accendila»: alla 1.12.0 FT8AP si accende una volta sola, poi vale la scelta salvata
  void ft8ApMigration ()
  {
    using namespace nbm;
    QTemporaryDir dir;
    QVERIFY (dir.isValid ());
    QString const ini = dir.filePath (QStringLiteral ("nbmodes.ini"));
    QString const marca = ft8ApMigrationKey ();
    QCOMPARE (marca, QStringLiteral ("FT8APMigrated1120"));

    {   // 1) chiave assente (prima installazione): accesa, e la marca si scrive
      QSettings s {ini, QSettings::IniFormat};
      s.clear ();
      QVERIFY (loadFt8ApSetting (s));
      QVERIFY (s.value (marca).toBool ());
      QVERIFY (s.value (QStringLiteral ("FT8AP")).toBool ());
    }
    {   // 2) salvata spenta senza la marca (chi aggiorna): accesa una volta, scritta subito nel file
      {
        QSettings s {ini, QSettings::IniFormat};
        s.clear ();
        s.setValue (QStringLiteral ("FT8AP"), false);
      }
      {
        QSettings s {ini, QSettings::IniFormat};
        QVERIFY (loadFt8ApSetting (s));
      }
      QSettings rilettura {ini, QSettings::IniFormat};
      QVERIFY (rilettura.value (QStringLiteral ("FT8AP")).toBool ());
      QVERIFY (rilettura.value (marca).toBool ());
    }
    {   // 3) salvata spenta con la marca (l'operatore l'ha rispenta dopo la 1.12.0): resta spenta, anche ai riavvii
      {
        QSettings s {ini, QSettings::IniFormat};
        s.setValue (QStringLiteral ("FT8AP"), false);
        s.setValue (marca, true);
      }
      for (int avvio = 0; avvio < 2; ++avvio)
        {
          QSettings s {ini, QSettings::IniFormat};
          QVERIFY (!loadFt8ApSetting (s));
          QVERIFY (!s.value (QStringLiteral ("FT8AP")).toBool ());
        }
    }
    {   // dentro un gruppo del .ini le chiavi restano nel gruppo
      QSettings s {ini, QSettings::IniFormat};
      s.clear ();
      s.beginGroup (QStringLiteral ("Common"));
      s.setValue (QStringLiteral ("FT8AP"), false);
      QVERIFY (loadFt8ApSetting (s));
      s.endGroup ();
      QVERIFY (s.value (QStringLiteral ("Common/") + marca).toBool ());
      QVERIFY (!s.contains (marca));
    }
  }

  void tagKey ()
  {
    QCOMPARE (apTagKey ("q32#"), QString {"q3"});
    QCOMPARE (apTagKey ("a13"), QString {"a1"});
    QCOMPARE (apTagKey ("a7"), QString {"a7"});
  }

  void parties_data ()
  {
    QTest::addColumn<QString> ("message");
    QTest::addColumn<QString> ("sender");
    QTest::addColumn<QStringList> ("to");
    QTest::addColumn<bool> ("hashed");
    QTest::addColumn<bool> ("cq");
    QTest::newRow ("cq") << "CQ K1ABC FN42" << "K1ABC" << QStringList {} << false << true;
    QTest::newRow ("cq dx") << "CQ DX K1ABC FN42" << "K1ABC" << QStringList {} << false << true;
    QTest::newRow ("cq 290") << "CQ 290 K1ABC FN42" << "K1ABC" << QStringList {} << false << true;
    QTest::newRow ("cq pota") << "CQ POTA K1ABC" << "K1ABC" << QStringList {} << false << true;
    QTest::newRow ("risposta") << "K1ABC W9XYZ R-12" << "W9XYZ" << QStringList {"K1ABC"} << false << false;
    QTest::newRow ("a me") << "IC8TEM JA1XYZ R-15" << "JA1XYZ" << QStringList {"IC8TEM"} << false << false;
    QTest::newRow ("hash mittente") << "K1ABC <...> -10" << "<...>" << QStringList {"K1ABC"} << true << false;
    QTest::newRow ("hash senza parentesi") << "K1ABC ... -10" << "<...>" << QStringList {"K1ABC"} << true << false;
    QTest::newRow ("hash destinatario") << "<...> W9XYZ RR73" << "W9XYZ" << QStringList {} << false << false;
    QTest::newRow ("risolto") << "<K1ABC> W9XYZ -10" << "W9XYZ" << QStringList {"K1ABC"} << false << false;
    QTest::newRow ("fox") << "K1ABC RR73; IC8TEM <KH7Z> -08" << "KH7Z" << QStringList {"K1ABC", "IC8TEM"} << false << false;
    QTest::newRow ("barra") << "EA8/DL1ABC IC8TEM/P JN70" << "IC8TEM/P" << QStringList {"EA8/DL1ABC"} << false << false;
    QTest::newRow ("testo libero") << "TNX BOB 73 GL" << "" << QStringList {} << false << false;
    QTest::newRow ("tu") << "TU; K1ABC W9XYZ R 579 0001" << "W9XYZ" << QStringList {"K1ABC"} << false << false;
    QTest::newRow ("con marca") << "CQ K1ABC FN42 a1" << "K1ABC" << QStringList {} << false << true;
  }

  void parties ()
  {
    QFETCH (QString, message);
    QFETCH (QString, sender);
    QFETCH (QStringList, to);
    QFETCH (bool, hashed);
    QFETCH (bool, cq);
    auto const p = apPartiesOf (message);
    QCOMPARE (p.sender, sender);
    QCOMPARE (p.to, to);
    QCOMPARE (p.hashed, hashed);
    QCOMPARE (p.cq, cq);
  }

  void baseCallAndKey ()
  {
    QCOMPARE (apBaseCall ("EA8/DL1ABC"), QString {"DL1ABC"});
    QCOMPARE (apBaseCall ("k1abc/p"), QString {"K1ABC"});
    QCOMPARE (apBaseCall ("VP2V/WE9G"), QString {"WE9G"});     // voce 702
    QCOMPARE (apBaseCall ("K1A/QRP"), QString {"K1A"});
    QCOMPARE (apBaseCall ("<II2ZME/9>"), QString {"II2ZME"});
    QCOMPARE (apBaseCall ("K1ABC"), QString {"K1ABC"});
    QCOMPARE (apMessageKey ("CQ  K1ABC   FN42 a1"), QString {"CQ K1ABC FN42"});
    QCOMPARE (apMessageKey ("CQ K1ABC FN42 q1 (B)"), QString {"CQ K1ABC FN42"});   // voce 716
    QCOMPARE (apMessageKey ("<K1ABC> W9XYZ -10"), QString {"K1ABC W9XYZ -10"});
    QCOMPARE (apMessageKey ("IC8TEM JA1XYZ R-15 ? a3"), QString {"IC8TEM JA1XYZ R-15"});
    QCOMPARE (apMessageKey ("CQ K1ABC FN42 q32#"), QString {"CQ K1ABC FN42"});
  }

  void pskParserChunks ()
  {
    ApPskParser p;
    for (int i = 0; i < kXml.size (); i += 7) p.feed (kXml.mid (i, 7));   // a pezzi piccoli come dalla rete
    p.finish ();
    QVERIFY2 (p.ok (), qPrintable (p.errorText ()));
    QCOMPARE (p.reports (), 4);
    QVERIFY (p.senders ().contains ("II2ZME/9"));
    QVERIFY (p.senders ().contains ("II2ZME"));
    QVERIFY (p.senders ().contains ("F4MAK"));
    QVERIFY (p.senders ().contains ("5B4ATR"));
    QVERIFY (!p.senders ().contains ("K5TR-1"));                // i ricevitori non contano
    QCOMPARE (p.newestFlowS () - p.oldestFlowS (), qint64 {91});
  }

  void pskParserTruncatedAndBad ()
  {
    ApPskParser cut;
    cut.feed (kXml.left (kXml.indexOf ("M0CRT")));               // risposta tagliata dal nostro tetto
    cut.finish ();
    QVERIFY (cut.ok ());
    QCOMPARE (cut.reports (), 2);

    ApPskParser html;
    html.feed ("<html><body>Too many requests</body></html>");
    html.finish ();
    QVERIFY (!html.ok ());

    ApPskParser text;
    text.feed ("Rate limited");
    text.finish ();
    QVERIFY (!text.ok ());

    ApPskParser empty;
    empty.feed ("<?xml version=\"1.0\"?>\n<receptionReports>\n</receptionReports>\n");
    empty.finish ();
    QVERIFY (empty.ok ());
    QCOMPARE (empty.reports (), 0);

    // riutilizzo dopo reset
    html.reset ();
    html.feed (kXml);
    html.finish ();
    QVERIFY (html.ok ());
    QCOMPARE (html.reports (), 4);
  }

  void nonApPasses ()
  {
    ApFilterCore c;
    auto const r = c.onDecode (ft8 ("120000", 1200, "CQ K1ABC FN42", {}), ctx (), 1000);
    QCOMPARE (r.action, ApResult::Action::Pass);
    QCOMPARE (c.totals ().total, 0);
  }

  void holdThenPskConfirms ()
  {
    ApFilterCore c;
    qint64 t = 1000000;
    auto const r = c.onDecode (ft8 ("120015", 640, "CQ VK9ZZZ QH70", "a1"), ctx (), t);
    QCOMPARE (r.action, ApResult::Action::Hold);
    QCOMPARE (c.waitingCount (), 1);
    QVERIFY (c.wantsQuery (kBand));
    QVERIFY (!c.wantsQuery ("FT8 7074"));
    auto const rel = c.onPskAnswer ({"VK9ZZZ", "K1ABC"}, kBand, t + 800, t + 900);
    QCOMPARE (rel.size (), 1);
    QCOMPARE (rel.first ().outcome, ApOutcome::ConfirmedPsk);
    QCOMPARE (rel.first ().d.utc, QString {"120015"});                  // mostrata con l'ora originale
    QCOMPARE (c.waitingCount (), 0);
    QCOMPARE (c.totals ().confirmedPsk, 1);
    QCOMPARE (c.totals ().waiting, 0);
    QCOMPARE (c.perTag ().value ("FT8 a1").confirmedPsk, 1);
  }

  void freshSetShowsAtOnce ()
  {
    ApFilterCore c;
    qint64 t = 1000000;
    c.onPskAnswer ({"VK9ZZZ"}, kBand, t, t);
    auto r = c.onDecode (ft8 ("120015", 640, "CQ VK9ZZZ QH70", "a1"), ctx (), t + 4 * 60 * 1000);
    QCOMPARE (r.action, ApResult::Action::Show);
    QCOMPARE (r.outcome, ApOutcome::ShownActive);
    // elenco vecchio di piu' di 5 minuti: si trattiene
    r = c.onDecode (ft8 ("121015", 640, "CQ VK9ZZZ QH70", "a1"), ctx (), t + 6 * 60 * 1000);
    QCOMPARE (r.action, ApResult::Action::Hold);
    // elenco di un'altra banda: si trattiene
    ApFilterCore c2;
    c2.onPskAnswer ({"VK9ZZZ"}, "FT8 7074", t, t);
    QCOMPARE (c2.onDecode (ft8 ("120015", 640, "CQ VK9ZZZ QH70", "a1"), ctx (), t + 1000).action, ApResult::Action::Hold);
    // il nominativo base vale anche con il suffisso
    ApFilterCore c3;
    c3.onPskAnswer ({"II2ZME/9", "II2ZME"}, kBand, t, t);
    QCOMPARE (c3.onDecode (ft8 ("120015", 640, "CQ II2ZME JN62", "a1"), ctx (), t + 1000).outcome, ApOutcome::ShownActive);
  }

  void repeatByApInNextPeriod ()
  {
    ApFilterCore c;
    qint64 t = 1000000;
    QCOMPARE (c.onDecode (ft8 ("120015", 640, "CQ VK9ZZZ QH70", "a1"), ctx (), t).action, ApResult::Action::Hold);
    // stessa riga nella passata finale dello stesso periodo: doppione, niente conteggio doppio
    auto dup = c.onDecode (ft8 ("120015", 641, "CQ VK9ZZZ QH70", "a1"), ctx (), t + 1500);
    QCOMPARE (dup.action, ApResult::Action::Hold);
    QCOMPARE (c.totals ().total, 1);
    // periodo successivo della stessa parita' (30 s dopo), 20 Hz piu' in la'
    auto const r = c.onDecode (ft8 ("120045", 660, "CQ VK9ZZZ QH70", "a1"), ctx (), t + 30000);
    QCOMPARE (r.action, ApResult::Action::Show);
    QCOMPARE (r.outcome, ApOutcome::ConfirmedRepeat);
    QCOMPARE (r.released.size (), 1);
    QCOMPARE (r.released.first ().d.utc, QString {"120015"});
    QCOMPARE (c.totals ().total, 2);
    QCOMPARE (c.totals ().confirmedRepeat, 2);
    QCOMPARE (c.waitingCount (), 0);
  }

  void repeatByNormalDecode ()
  {
    ApFilterCore c;
    qint64 t = 1000000;
    c.onDecode (ft8 ("120015", 640, "CQ VK9ZZZ QH70", "a1"), ctx (), t);
    auto const r = c.onDecode (ft8 ("120045", 645, "CQ VK9ZZZ QH70", {}), ctx (), t + 30000);
    QCOMPARE (r.action, ApResult::Action::Pass);           // la normale passa come sempre
    QCOMPARE (r.released.size (), 1);                       // e libera la trattenuta
    QCOMPARE (c.totals ().confirmedRepeat, 1);
  }

  void repeatTooFarOrTooLate ()
  {
    ApFilterCore c;
    qint64 t = 1000000;
    c.onDecode (ft8 ("120015", 640, "CQ VK9ZZZ QH70", "a1"), ctx (), t);
    // frequenza lontana: non e' una ripetizione
    QCOMPARE (c.onDecode (ft8 ("120045", 1500, "CQ VK9ZZZ QH70", {}), ctx (), t + 30000).released.size (), 0);
    // oltre due periodi e mezzo: troppo tardi
    QCOMPARE (c.onDecode (ft8 ("120115", 640, "CQ VK9ZZZ QH70", {}), ctx (), t + 60000).released.size (), 0);
    QCOMPARE (c.waitingCount (), 1);
  }

  void earlierNormalDecodeConfirms ()
  {
    ApFilterCore c;
    qint64 t = 1000000;
    c.onDecode (ft8 ("120000", 1200, "CQ DL1ABC JO62", {}), ctx (), t);
    auto const r = c.onDecode (ft8 ("120030", 1201, "CQ DL1ABC JO62", "a1"), ctx (), t + 30000);
    QCOMPARE (r.action, ApResult::Action::Show);
    QCOMPARE (r.outcome, ApOutcome::ConfirmedRepeat);
    // normale nello stesso periodo (gia' mostrata): la a priori si mostra come senza filtro
    ApFilterCore c2;
    c2.onDecode (ft8 ("120000", 1200, "CQ DL1ABC JO62", {}), ctx (), t);
    auto const r2 = c2.onDecode (ft8 ("120000", 1200, "CQ DL1ABC JO62", "a1"), ctx (), t + 500);
    QCOMPARE (r2.action, ApResult::Action::Show);
    QCOMPARE (r2.outcome, ApOutcome::ConfirmedRepeat);
  }

  void samePeriodNormalClosesWithoutReprint ()
  {
    // passata anticipata a priori (trattenuta), finale dello stesso periodo senza a priori (mostrata normale)
    ApFilterCore c;
    qint64 t = 1000000;
    QCOMPARE (c.onDecode (ft8 ("120015", 640, "CQ VK9ZZZ QH70", "a1"), ctx (), t).action, ApResult::Action::Hold);
    auto const r = c.onDecode (ft8 ("120015", 641, "CQ VK9ZZZ QH70", {}), ctx (), t + 2000);
    QCOMPARE (r.action, ApResult::Action::Pass);
    QCOMPARE (r.released.size (), 0);                         // niente doppione in Attivita' di banda
    QCOMPARE (r.closed.size (), 1);
    QCOMPARE (c.waitingCount (), 0);
    QCOMPARE (c.totals ().confirmedRepeat, 1);
    // una risposta PSKReporter dopo non la ristampa
    QCOMPARE (c.onPskAnswer ({"VK9ZZZ"}, kBand, t + 3000, t + 3000).size (), 0);
  }

  void qsoExempt ()
  {
    ApFilterCore c;
    qint64 t = 1000000;
    auto r = c.onDecode (ft8 ("120015", 2210, "IC8TEM JA1XYZ R-15", "a3"), ctx ("JA1XYZ"), t);
    QCOMPARE (r.action, ApResult::Action::Show);
    QCOMPARE (r.outcome, ApOutcome::QsoExempt);
    // suffisso nel corrispondente
    r = c.onDecode (ft8 ("120045", 2210, "IC8TEM JA1XYZ/P RR73", "a3"), ctx ("JA1XYZ/P"), t + 30000);
    QCOMPARE (r.outcome, ApOutcome::QsoExempt);
    // il corrispondente che scrive a un altro: non esente
    QCOMPARE (c.onDecode (ft8 ("120115", 2210, "W1AW JA1XYZ -05", "a2"), ctx ("JA1XYZ"), t + 60000).action, ApResult::Action::Hold);
    // un altro che scrive a me mentre sono in QSO: non esente
    QCOMPARE (c.onDecode (ft8 ("120115", 900, "IC8TEM K1ABC FN42", "a2"), ctx ("JA1XYZ"), t + 60000).action, ApResult::Action::Hold);
    // senza QSO in corso: non esente
    QCOMPARE (c.onDecode (ft8 ("120145", 1900, "IC8TEM JA1XYZ R-15", "a3"), ctx (), t + 90000).action, ApResult::Action::Hold);
    // Hound: la Fox che scrive a me nel messaggio composto
    QCOMPARE (c.onDecode (ft8 ("120215", 300, "K1ABC RR73; IC8TEM <KH7Z> -08", "a3"), ctx ("KH7Z"), t + 120000).outcome, ApOutcome::QsoExempt);
    QCOMPARE (c.totals ().qsoExempt, 3);
  }

  void filterOffShows ()
  {
    ApFilterCore c;
    auto const r = c.onDecode (ft8 ("120015", 640, "CQ VK9ZZZ QH70", "a1"), ctx ({}, false), 1000);
    QCOMPARE (r.action, ApResult::Action::Show);
    QCOMPARE (r.outcome, ApOutcome::FilterOff);
    QCOMPARE (c.totals ().filterOff, 1);
  }

  void expireToDoubtful ()
  {
    ApFilterCore c;
    qint64 t = 1000000;
    c.onDecode (ft8 ("120015", 640, "CQ VK9ZZZ QH70", "a1"), ctx (), t);
    // finestra della ripetizione chiusa, ma PSKReporter non ha ancora risposto: si aspetta
    QCOMPARE (c.expire (t + 40000).size (), 0);
    // risposta posteriore senza il mittente: dubbia
    QCOMPARE (c.onPskAnswer ({"K1ABC"}, kBand, t + 50000, t + 50500).size (), 0);
    auto const d = c.expire (t + 51000);
    QCOMPARE (d.size (), 1);
    QCOMPARE (d.first ().outcome, ApOutcome::Doubtful);
    QCOMPARE (c.totals ().doubtful, 1);
    QCOMPARE (c.totals ().waiting, 0);
    QVERIFY (!c.wantsQuery (kBand));
  }

  void expireWithoutAnswer ()
  {
    ApFilterCore c;
    qint64 t = 1000000;
    c.onDecode (ft8 ("120015", 640, "CQ VK9ZZZ QH70", "a1"), ctx (), t);
    QCOMPARE (c.expire (t + ApFilterCore::kMaxPskWaitMs - 1000).size (), 0);
    QCOMPARE (c.expire (t + ApFilterCore::kMaxPskWaitMs + 1000).size (), 1);   // PSKReporter mai arrivato
    // errore di rete: si smette di aspettare PSKReporter, resta solo la finestra della ripetizione
    ApFilterCore c2;
    c2.onDecode (ft8 ("120015", 640, "CQ VK9ZZZ QH70", "a1"), ctx (), t);
    c2.onPskFailed (t + 500);
    QCOMPARE (c2.expire (t + 20000).size (), 0);
    QCOMPARE (c2.expire (t + 40000).size (), 1);
  }

  void hashedOnlyRepeat ()
  {
    ApFilterCore c;
    qint64 t = 1000000;
    auto const r = c.onDecode (ft8 ("120015", 1990, "W1AW ... -12", "a2"), ctx (), t);
    QCOMPARE (r.action, ApResult::Action::Hold);
    QVERIFY (!c.wantsQuery (kBand));                         // niente richiesta: non verificabile
    QCOMPARE (c.onPskAnswer ({"W1AW"}, kBand, t + 100, t + 200).size (), 0);
    QCOMPARE (c.expire (t + 40000).size (), 1);
  }

  void bandChangeStopsPskWait ()
  {
    ApFilterCore c;
    qint64 t = 1000000;
    c.onDecode (ft8 ("120015", 640, "CQ VK9ZZZ QH70", "a1"), ctx (), t);
    QCOMPARE (c.onPskAnswer ({"VK9ZZZ"}, "FT8 7074", t + 1000, t + 1000).size (), 0);   // altra banda: non conferma
    QCOMPARE (c.expire (t + 40000).size (), 1);
  }

  void byHandAndTrust ()
  {
    ApFilterCore c;
    qint64 t = 1000000;
    auto const a = c.onDecode (ft8 ("120015", 640, "CQ VK9ZZZ QH70", "a1"), ctx (), t).id;
    auto const b = c.onDecode (ft8 ("120015", 900, "CQ P5ABC PM38", "a1"), ctx (), t).id;
    c.onDecode (ft8 ("120045", 1300, "IC8TEM P5ABC PM38", "a2"), ctx (), t + 30000);
    c.expire (t + 10 * 60 * 1000);
    QCOMPARE (c.totals ().doubtful, 3);
    auto rel = c.releaseByHand ({a}, t + 11 * 60 * 1000);
    QCOMPARE (rel.size (), 1);
    QCOMPARE (rel.first ().outcome, ApOutcome::ReleasedByHand);
    QCOMPARE (c.releaseByHand ({a}, t + 11 * 60 * 1000).size (), 0);     // gia' mostrata
    QCOMPARE (c.totals ().releasedByHand, 1);
    // fiducia: le prossime del nominativo passano subito
    c.trust ("P5ABC", t + 12 * 60 * 1000);
    QVERIFY (c.trusted ("P5ABC/P"));
    auto const r = c.onDecode (ft8 ("121500", 900, "CQ P5ABC PM38", "a1"), ctx (), t + 13 * 60 * 1000);
    QCOMPARE (r.outcome, ApOutcome::Trusted);
    QVERIFY (c.entry (b));
    QCOMPARE (c.entry (b)->outcome, ApOutcome::Doubtful);               // le dubbie restano tali
    // fiducia con una trattenuta in attesa: si libera
    c.onDecode (ft8 ("121515", 1500, "CQ 3Y0Z JD15", "a1"), ctx (), t + 14 * 60 * 1000);
    QCOMPARE (c.trust ("3Y0Z", t + 14 * 60 * 1000 + 10).size (), 1);
    QCOMPARE (c.totals ().waiting, 0);
  }

  void clearKeepsWaiting ()
  {
    ApFilterCore c;
    qint64 t = 1000000;
    c.onDecode (ft8 ("120015", 640, "CQ VK9ZZZ QH70", "a1"), ctx (), t);
    c.expire (t + 10 * 60 * 1000);
    c.onDecode (ft8 ("121015", 640, "CQ 3Y0Z JD15", "a2"), ctx (), t + 10 * 60 * 1000);
    auto const rev = c.revision ();
    c.clearStats ();
    QVERIFY (c.revision () != rev);
    QCOMPARE (c.totals ().total, 1);
    QCOMPARE (c.totals ().waiting, 1);
    QCOMPARE (c.totals ().doubtful, 0);
    QCOMPARE (c.listed ().size (), 1);
    QCOMPARE (c.perTag ().value ("FT8 a2").waiting, 1);
  }

  void countsAddUp ()
  {
    ApFilterCore c;
    qint64 t = 1000000;
    c.onPskAnswer ({"EA8ZZ"}, kBand, t, t);
    for (int i = 0; i < 40; ++i)
      {
        auto const utc = QString::asprintf ("12%02d%02d", i / 4, (i % 4) * 15);
        c.onDecode (ft8 (utc, 300 + 50 * i, QStringLiteral ("CQ ZL%1QQ RF80").arg (i % 7), i % 3 ? "a1" : "a2"), ctx (), t + i * 15000);
        if (i % 5 == 0) c.onDecode (ft8 (utc, 100, "CQ EA8ZZ IL18", "a1"), ctx (), t + i * 15000);
        c.expire (t + i * 15000);
      }
    auto const s = c.totals ();
    QCOMPARE (s.total, s.shownActive + s.confirmedPsk + s.confirmedRepeat + s.qsoExempt + s.trusted + s.filterOff
              + s.waiting + s.doubtful + s.releasedByHand);
    int perTagTotal = 0;
    for (auto const& v : c.perTag ()) perTagTotal += v.total;
    QCOMPARE (perTagTotal, s.total);
    QVERIFY (c.listed ().size () <= ApFilterCore::kMaxListed);
  }

  void listBounded ()
  {
    ApFilterCore c;
    qint64 t = 1000000;
    for (int i = 0; i < ApFilterCore::kMaxListed + 50; ++i)
      {
        c.onDecode (ft8 (QString::number (100000 + i), 300, QStringLiteral ("CQ K%1AA FN42").arg (i), "a1"), ctx (), t);
        t += 15000;
        c.expire (t + 10 * 60 * 1000);
      }
    QVERIFY (c.listed ().size () <= ApFilterCore::kMaxListed);
  }

  // ---------------------------------------------------------------- IC8TEM-Claude (5/12, filtro a priori, revisione)

  void parserMaxFlow ()
  {
    ApPskParser p;
    p.feed (kXml);
    p.finish ();
    QCOMPARE (p.maxFlowS (), qint64 {1796462277});
    QCOMPARE (p.maxFlowS () - p.oldestFlowS (), qint64 {96});
  }

  void partialAnswerIsNotNegative ()
  {
    // elenco troncato dal server (1505 rapporti in 91 s): chi manca resta in attesa, non diventa "non attivo"
    ApFilterCore c;
    qint64 t = 1000000;
    QCOMPARE (c.onDecode (ft8 ("120015", 640, "CQ VK9ZZZ QH70", "a1"), ctx (), t).action, ApResult::Action::Hold);
    QCOMPARE (c.onPskAnswer ({"K1ABC"}, kBand, t + 1000, t + 1500, false, 91).size (), 0);
    auto const* e = c.entry (c.listed ().first ().id);
    QVERIFY (e && !e->pskChecked);
    QVERIFY2 (e->reason.contains ("91 s"), qPrintable (e->reason));
    QVERIFY (!e->reason.contains ("5 minuti"));
    QCOMPARE (c.expire (t + 40000).size (), 0);                      // finestra della ripetizione chiusa: aspetta ancora
    QVERIFY (c.wantsQuery (kBand));                                   // la richiesta dopo puo' ancora confermarlo
    // nuova decodifica con l'elenco parziale ancora "fresco": la ragione non dice "5 minuti"
    auto const r = c.onDecode (ft8 ("120100", 900, "CQ 3Y0Z JD15", "a1"), ctx (), t + 50000);
    QCOMPARE (r.action, ApResult::Action::Hold);
    QVERIFY2 (!r.reason.contains ("5 minuti"), qPrintable (r.reason));
    // la richiesta successiva (parziale anch'essa) lo trova: confermato
    auto const rel = c.onPskAnswer ({"VK9ZZZ"}, kBand, t + 300000, t + 300500, false, 80);
    QCOMPARE (rel.size (), 1);
    QCOMPARE (rel.first ().outcome, ApOutcome::ConfirmedPsk);
    // senza conferme, scaduto il tempo massimo diventa dubbia
    auto const gone = c.expire (t + 50000 + ApFilterCore::kMaxPskWaitMs + 1000);
    QCOMPARE (gone.size (), 1);
    QCOMPARE (gone.first ().outcome, ApOutcome::Doubtful);
    // quando una risposta e' parziale
    QVERIFY (apPskAnswerPartial (false, 1505, 91));                    // il caso vero del 5/12 (20 m FT8)
    QVERIFY (apPskAnswerPartial (true, 200, 300));                     // tagliata dal nostro tetto
    QVERIFY (!apPskAnswerPartial (false, 1505, 290));
    QVERIFY (!apPskAnswerPartial (false, 40, 91));                     // banda tranquilla: pochi rapporti, completo
  }

  void a7NotConfirmedByEarlierOrA7 ()
  {
    qint64 t = 1000000;
    // decodifica normale a N-2, "a7" a N (fantasma dopo il QSY): trattenuta, non confermata dalla decodifica prima
    ApFilterCore c;
    c.onDecode (ft8 ("120000", 1200, "CQ K1ABC FN42", {}), ctx (), t);
    auto const r = c.onDecode (ft8 ("120030", 1200, "CQ K1ABC FN42", "a7"), ctx (), t + 30000);
    QCOMPARE (r.action, ApResult::Action::Hold);
    // un'altra "a7" a N+2 non conferma (le a7 nascono dalle decodifiche del periodo prima, anche a7)
    auto const r2 = c.onDecode (ft8 ("120100", 1201, "CQ K1ABC FN42", "a7"), ctx (), t + 60000);
    QCOMPARE (r2.released.size (), 0);
    QCOMPARE (r2.action, ApResult::Action::Hold);
    // una decodifica normale dopo conferma entrambe
    auto const r3 = c.onDecode (ft8 ("120130", 1199, "CQ K1ABC FN42", {}), ctx (), t + 75000);
    QCOMPARE (r3.released.size (), 1);
    QCOMPARE (r3.released.first ().d.utc, QString {"120100"});
    QCOMPARE (c.waitingCount (), 1);                                    // quella di 120030 e' ormai fuori finestra
    // stesso periodo: normale e a7 insieme = vera
    ApFilterCore c2;
    c2.onDecode (ft8 ("120000", 1200, "CQ K1ABC FN42", {}), ctx (), t);
    QCOMPARE (c2.onDecode (ft8 ("120000", 1200, "CQ K1ABC FN42", "a7"), ctx (), t + 500).action, ApResult::Action::Show);
    // a1 dopo una normale di prima: confermata come prima
    ApFilterCore c3;
    c3.onDecode (ft8 ("120000", 1200, "CQ K1ABC FN42", {}), ctx (), t);
    QCOMPARE (c3.onDecode (ft8 ("120030", 1200, "CQ K1ABC FN42", "a1"), ctx (), t + 30000).action, ApResult::Action::Show);
  }

  void multiAnswerSlotsExempt ()
  {
    ApFilterCore c;
    auto x = ctx ("K1ABC");
    x.qsoCalls << "W9XYZ" << "JA1AAA";
    auto const r = c.onDecode (ft8 ("120015", 900, "IC8TEM W9XYZ R-15", "a2"), x, 1000);
    QCOMPARE (r.action, ApResult::Action::Show);
    QCOMPARE (r.outcome, ApOutcome::QsoExempt);
    // slot che scrive a un altro: trattenuta
    QCOMPARE (c.onDecode (ft8 ("120015", 950, "DL1ABC W9XYZ R-15", "a1"), x, 1000).action, ApResult::Action::Hold);
    // non in uno slot: trattenuta
    QCOMPARE (c.onDecode (ft8 ("120015", 1300, "IC8TEM VK2ABC -12", "a2"), x, 1000).action, ApResult::Action::Hold);
    QCOMPARE (c.totals ().qsoExempt, 1);
  }

  // voce 703: una riga trattenuta e' una sola volta in ALL.TXT, dal decoder normale come dalla fase tardiva
  void heldLineOnceInAllTxt ()
  {
    ApFilterCore c;
    auto const first = c.onDecode (ft8 ("120000", 640, "CQ VK9ZZZ QH70", "a1"), ctx (), 1000);
    auto const again = c.onDecode (ft8 ("120000", 640, "CQ VK9ZZZ QH70", "a3"), ctx (), 2000);
    QCOMPARE (int (again.action), int (ApResult::Action::Hold));
    QVERIFY (first.reason != QLatin1String ("doppione dello stesso periodo"));
    QCOMPARE (again.reason, QString {"doppione dello stesso periodo"});   // quello che guarda ApFilterService::lastHoldDuplicate
    for (auto const * name : {"mainwindow.cpp", "mainwindow_late.cpp"})
      {
        QFile f {QStringLiteral (NBM_SOURCE_DIR "/widgets/") + name};
        QVERIFY (f.open (QIODevice::ReadOnly));
        QVERIFY2 (f.readAll ().contains ("if (!m_nbmApf->lastHoldDuplicate ())"), name);
      }
  }

  // voce 701: in Fox sono esenti i QSO dei suoi slot, e la riga confermata dopo non entra nella coda di chi chiama
  void foxSlotsExempt ()
  {
    ApFilterCore c;
    auto x = ctx ("");
    x.qsoCalls << "DL1ABC" << "EA8/K1ABC";
    QCOMPARE (c.onDecode (ft8 ("120015", 900, "IC8TEM DL1ABC R-12", "a2"), x, 1000).outcome, ApOutcome::QsoExempt);
    QCOMPARE (c.onDecode (ft8 ("120015", 960, "IC8TEM K1ABC R-12", "a2"), x, 1000).outcome, ApOutcome::QsoExempt);
    QCOMPARE (c.onDecode (ft8 ("120015", 1300, "IC8TEM VK2ABC R-12", "a2"), x, 1000).action, ApResult::Action::Hold);

    auto const source = [] (char const * name) {
        QFile f {QStringLiteral (NBM_SOURCE_DIR "/widgets/") + name};
        return f.open (QIODevice::ReadOnly) ? f.readAll () : QByteArray {};
      };
    auto const ap = source ("mainwindow_apfilter.cpp");
    QVERIFY (ap.contains ("if (SpecOp::FOX == m_specOp) c.qsoCalls << m_foxQSO.keys () << m_foxQSOinProgress;"));
    QVERIFY (ap.contains ("if (view == nbm::LineView::Everywhere && !nbmFoxQueueLeft ())"));
    QVERIFY (source ("mainwindow.cpp").contains ("      && !nbmFoxQueueLeft ()) {"));
  }

  // voce 646 (IC8TEM: «bypass supera tutte le filtrazioni a prescindere»): con Bypass la riga trattenuta si vede, ma resta
  // trattenuta per il resto; la conferma non la scrive una seconda volta
  void bypassShowsWithoutConfirming ()
  {
    auto c = ctx ();
    c.bypass = true;
    ApFilterCore core;
    auto r = core.onDecode (ft8 ("120000", 640, "CQ VK9ZZZ QH70", "a1"), c, 1000);
    QCOMPARE (int (r.action), int (ApResult::Action::Hold));                 // chi chiama non la usa
    QCOMPARE (core.waitingCount (), 1);
    // a schermo una volta sola, anche se un'altra passata dello stesso periodo la ritrova
    QVERIFY (core.markSeen (r.id));
    auto const again = core.onDecode (ft8 ("120000", 640, "CQ VK9ZZZ QH70", "a3"), c, 2000);
    QCOMPARE (int (again.action), int (ApResult::Action::Hold));
    QCOMPARE (again.id, r.id);
    QVERIFY (!core.markSeen (again.id));
    QVERIFY (!core.markSeen (again.id + 1));                                 // mai trattenuta
    // lo stesso messaggio nel periodo dopo: la prima riga e' confermata, e si sa che era a schermo in grigio
    r = core.onDecode (ft8 ("120030", 642, "CQ VK9ZZZ QH70", "a1"), c, 31000);
    QCOMPARE (int (r.action), int (ApResult::Action::Show));
    QCOMPARE (r.released.size (), 1);
    QVERIFY (r.released.first ().seen);
    // ritrovata senza a priori nello stesso periodo: si chiude, e si sa che quella grigia va tolta
    r = core.onDecode (ft8 ("120045", 1200, "CQ W9XYZ EN37", "a1"), c, 45000);
    QVERIFY (core.markSeen (r.id));
    r = core.onDecode (ft8 ("120045", 1201, "CQ W9XYZ EN37", ""), c, 46000);
    QCOMPARE (r.closed.size (), 1);
    QVERIFY (r.closed.first ().seen);

    // confermate da PSKReporter: una a schermo in grigio, l'altra no
    r = core.onDecode (ft8 ("120100", 900, "CQ F4MAK JN18", "a1"), c, 61000);
    QVERIFY (core.markSeen (r.id));
    c.bypass = false;
    core.onDecode (ft8 ("120100", 1500, "CQ 5B4ATR KM64", "a1"), c, 61000);
    auto const out = core.onPskAnswer ({"F4MAK", "5B4ATR"}, kBand, 62000, 63000);
    QCOMPARE (out.size (), 2);
    for (auto const& e : out) QCOMPARE (e.seen, e.parties.sender == "F4MAK");
    // voce 597, seguito: PSK Reporter puo' rispondere dopo 5 minuti, e la riga di allora non comincia un periodo
    QVERIFY (out.first ().startsPeriod (63000) && out.first ().startsPeriod (120999));
    QVERIFY (!out.first ().startsPeriod (121000) && !out.first ().startsPeriod (61000 + 3600000));

    QFile f {QStringLiteral (NBM_SOURCE_DIR "/widgets/mainwindow_apfilter.cpp")};
    QVERIFY (f.open (QIODevice::ReadOnly));
    auto const source = f.readAll ();
    QVERIFY (source.contains ("c.bypass = ui->cbBypass->isChecked () && SpecOp::FOX != m_specOp;"));
    // la fase tardiva deve poter confermare la riga che si vede solo per il Bypass: non e' «gia' vista»
    QVERIFY (source.contains ("bool const held = nbm::apHeldMark (mark);") && source.contains ("if (!held) nbmLateNoteDecode (e.d.message);"));
    // si scrive solo se e' ancora in attesa: confermata nello stesso gruppo di righe, quella buona c'e' gia'
    QVERIFY (source.contains ("if (now && now->outcome == nbm::ApOutcome::Waiting) nbmApShowReleased (e, mark);"));
    // e' solo la vista: niente sequenza, risposte, spot, altri programmi
    auto const shown = source.mid (source.indexOf ("void MainWindow::nbmApShowReleased"));
    for (auto const * never : {"auto_sequence", "processWaitReplyCall", "nbmMaCollect", "pskPost", "postDecode", "write_all"})
      QVERIFY2 (!shown.contains (never), never);
    QFile main {QStringLiteral (NBM_SOURCE_DIR "/widgets/mainwindow.cpp")};
    QVERIFY (main.open (QIODevice::ReadOnly));
    auto const all = main.readAll ();
    auto const replay = all.mid (all.indexOf ("void MainWindow::replayDecodes ()"), 1200);
    QVERIFY (replay.contains ("if (DisplayText::nbmHeldRow (block)) continue;"));
    QVERIFY (replay.contains ("auto message = DisplayText::nbmLineText (block);"));   // le colonne di WSJT-X, dove taglia postDecode
  }

  // voce 938 (IC8TEM: «In grigio col ?»): senza un elenco PSKReporter fresco la trattenuta indirizzata a me si vede col «?»,
  // ma resta trattenuta: chi chiama non la usa per risposte, Multi Answer, log e avvisi
  void unverifiedToMeIsShownWithoutConfirming ()
  {
    ApFilterCore core;
    auto const c = ctx ("");
    // mai avuto un elenco (senza rete)
    auto r = core.onDecode (ft8 ("120000", 900, "IC8TEM VK2ABC R-12", "a2"), c, 1000);
    QCOMPARE (int (r.action), int (ApResult::Action::Hold));
    QVERIFY (r.unverified);
    QCOMPARE (core.waitingCount (), 1);
    QCOMPARE (core.totals ().waiting, 1);
    // una passata dopo la ritrova: a schermo una volta sola
    QVERIFY (core.markSeen (r.id));
    auto const again = core.onDecode (ft8 ("120000", 900, "IC8TEM VK2ABC R-12", "a3"), c, 2000);
    QCOMPARE (again.id, r.id);
    QVERIFY (!core.markSeen (again.id));
    // mittente non risolto: PSKReporter non lo puo' confermare, ma e' per me
    QVERIFY (core.onDecode (ft8 ("120000", 1300, "IC8TEM <...> -12", "a2"), c, 1000).unverified);
    // non per me: resta nascosta, come prima
    r = core.onDecode (ft8 ("120000", 640, "CQ VK9ZZZ QH70", "a1"), c, 1000);
    QVERIFY (r.action == ApResult::Action::Hold && !r.unverified);
    r = core.onDecode (ft8 ("120000", 700, "W1AW VK9ZZZ QH70", "a1"), c, 1000);
    QVERIFY (r.action == ApResult::Action::Hold && !r.unverified);
    // in Fox no
    auto fox = c;
    fox.showUnverified = false;
    QVERIFY (!core.onDecode (ft8 ("120000", 1700, "IC8TEM F4MAK JN18", "a2"), fox, 1000).unverified);

    // elenco fallito: non c'e' un elenco fresco
    core.onPskFailed (3000);
    QVERIFY (core.onDecode (ft8 ("120015", 2000, "IC8TEM DL1ABC JO62", "a2"), c, 15000).unverified);
    // elenco fresco, anche parziale, che non lo contiene: nascosta, come prima
    core.onPskAnswer ({"F4MAK"}, kBand, 20000, 21000, false, 90);
    r = core.onDecode (ft8 ("120030", 2100, "IC8TEM DL2ABC JO62", "a2"), c, 30000);
    QVERIFY (r.action == ApResult::Action::Hold && !r.unverified);
    // elenco vecchio, o di un'altra banda: di nuovo col «?»
    qint64 const old = 20000 + ApFilterCore::kFreshMs + 1;
    QVERIFY (core.onDecode (ft8 ("120530", 2200, "IC8TEM DL3ABC JO62", "a2"), c, old).unverified);
    core.onPskAnswer ({"F4MAK"}, "FT8 7074", old, old);
    QVERIFY (core.onDecode (ft8 ("120545", 2300, "IC8TEM DL4ABC JO62", "a2"), c, old + 15000).unverified);

    // la conferma arriva dopo: si sa che c'e' la grigia da togliere; mai confermata: dubbia
    r = core.onDecode (ft8 ("121000", 2400, "IC8TEM DL5ABC JO62", "a2"), c, 600000);
    QVERIFY (r.unverified && core.markSeen (r.id));
    auto const out = core.onPskAnswer ({"DL5ABC"}, kBand, 601000, 602000);
    QCOMPARE (out.size (), 1);
    QVERIFY (out.first ().seen && out.first ().toMe);

    // le due marche che restano trattenute, e solo quelle
    QVERIFY (apHeldMark ("[BYP]") && apHeldMark ("[?]") && apHeldMark (apUnverifiedMark ()));
    for (auto const * m : {"[PSK]", "[BIS]", "[MAN]", "[FID]", "[OFF]", ""}) QVERIFY2 (!apHeldMark (m), m);

    auto const source = [] (char const * name) {
        QFile f {QStringLiteral (NBM_SOURCE_DIR "/widgets/") + name};
        return f.open (QIODevice::ReadOnly) ? f.readAll () : QByteArray {};
      };
    auto const window = source ("mainwindow_apfilter.cpp");
    QVERIFY (window.contains ("c.showUnverified = SpecOp::FOX != m_specOp;"));
    QVERIFY (window.contains ("if (nbm::apHeldMark (mark))"));
    // si vede, ma chi ha chiamato check () riceve ancora «trattenuta»
    auto const service = source ("NbmApBenchmark.cpp");
    int const shown = service.indexOf ("if ((ctx.bypass || r.unverified) && core_.markSeen (r.id))");
    QVERIFY (shown > 0);
    QVERIFY (service.indexOf ("return true;", shown) < service.indexOf ("void ApFilterService::maybeQuery", shown));
  }

  // le marche nuove sono spiegate nella finestra Benchmark, in tutte le lingue
  void bypassTextInEveryLanguage_data ()
  {
    QTest::addColumn<QByteArray> ("text");
    QTest::addColumn<QByteArray> ("mark");
    QTest::newRow ("646") << QByteArray {"With Bypass on, a held decode is shown at once with the mark [BYP]."} << QByteArray {"[BYP]"};
    QTest::newRow ("938") << QByteArray {"Without a recent PSKReporter list, a held decode addressed to you is shown at once in grey with the mark [?]: no automatic reply and no alert."}
                          << QByteArray {"[?]"};
  }

  void bypassTextInEveryLanguage ()
  {
    QFETCH (QByteArray, text);
    QFETCH (QByteArray, mark);
    QFile window {QStringLiteral (NBM_SOURCE_DIR "/widgets/NbmApBenchmark.cpp")};
    QVERIFY (window.open (QIODevice::ReadOnly) && window.readAll ().contains ("tr (\"" + text + "\")"));
    QDir const dir {QStringLiteral (NBM_SOURCE_DIR "/translations")};
    auto files = dir.entryList ({"wsjtx_*.ts"}, QDir::Files);
    files.removeAll ("wsjtx_en.ts");
    QVERIFY (files.size () > 30);
    for (auto const& name : files)
      {
        QFile file {dir.filePath (name)};
        QVERIFY2 (file.open (QIODevice::ReadOnly), qPrintable (name));
        auto const all = file.readAll ();
        int const at = all.indexOf ("<source>" + text + "</source>", all.indexOf ("<name>nbm::ApBenchmark</name>"));
        if (at < 0 && name == "wsjtx_en_GB.ts") continue;   // le stringhe nuove li' restano in inglese
        QVERIFY2 (at > 0, qPrintable (name));
        int const from = all.indexOf ("<translation>", at) + 13;
        auto const words = all.mid (from, all.indexOf ("</translation>", from) - from);
        QVERIFY2 (from - at < text.size () + 130 && words.contains (mark) && (words != text || name == "wsjtx_en_GB.ts"), qPrintable (name));
      }
  }

  void releaseAllWhenFilterOff ()
  {
    ApFilterCore c;
    qint64 t = 1000000;
    c.onDecode (ft8 ("120015", 640, "CQ VK9ZZZ QH70", "a1"), ctx (), t);
    c.onDecode (ft8 ("120015", 1530, "CQ 3Y0Z JD15", "a1"), ctx (), t + 100);
    auto const rel = c.releaseAll (ApOutcome::FilterOff, "filtro spento", t + 5000);
    QCOMPARE (rel.size (), 2);
    QCOMPARE (rel.first ().d.message, QString {"CQ VK9ZZZ QH70"});         // in ordine di arrivo
    QCOMPARE (c.waitingCount (), 0);
    QVERIFY (!c.wantsQuery (kBand));
    QCOMPARE (c.totals ().filterOff, 2);
    QCOMPARE (c.totals ().waiting, 0);
    QCOMPARE (c.expire (t + 10 * 60 * 1000).size (), 0);
  }

  // IC8TEM-Claude (6/12): filtro spento di serie dai 50 MHz in su; marca della fase tardiva «(L)» dopo la marca a priori
  void vhfDefaultAndLateMark ()
  {
    setApFilterEnabled (true);
    setApFilterVhf (false);
    QVERIFY (apFilterActiveAt (0));                 // frequenza non nota: vale l'interruttore
    QVERIFY (apFilterActiveAt (28074000));
    QVERIFY (!apFilterActiveAt (50313000));
    QVERIFY (!apFilterActiveAt (144174000));
    setApFilterVhf (true);
    QVERIFY (apFilterActiveAt (144174000));
    setApFilterEnabled (false);
    QVERIFY (!apFilterActiveAt (28074000));
    setApFilterEnabled (true);
    setApFilterVhf (false);

    QCOMPARE (apTagOf ("100845 -17  0.1  739 ~  IC8TEM ON4YA -03                      a2 (L)"), QString {"a2"});
    QCOMPARE (apTagOf ("100845 -17  0.1  739 ~  IC8TEM ON4YA -03                      (L)"), QString {});

    // togliendo la spunta «anche dai 50 MHz» si rilasciano solo le trattenute dai 50 MHz in su
    ApFilterCore c;
    qint64 t = 1000000;
    auto hf = ft8 ("120015", 640, "CQ VK9ZZZ QH70", "a1");
    hf.dialHz = 28074000;
    auto vhf = ft8 ("120015", 1530, "CQ 3Y0Z JD15", "a1");
    vhf.dialHz = 50313000;
    c.onDecode (hf, ctx (), t);
    c.onDecode (vhf, ctx (), t + 100);
    QCOMPARE (c.waitingCount (), 2);
    auto const rel = c.releaseAll (ApOutcome::FilterOff, "filtro spento dai 50 MHz in su", t + 5000,
                                   [] (ApDecode const& x) {return x.dialHz >= kApFilterVhfHz;});
    QCOMPARE (rel.size (), 1);
    QCOMPARE (rel.first ().d.message, QString {"CQ 3Y0Z JD15"});
    QCOMPARE (c.waitingCount (), 1);
  }

  void mshvTag ()
  {
    QCOMPARE (apTagFromMshv ("AP7"), QString {"a7"});
    QCOMPARE (apTagFromMshv ("? AP1"), QString {"a1"});
    QCOMPARE (apTagFromMshv ("AP3s"), QString {"a3"});
    QCOMPARE (apTagFromMshv ("0"), QString {});
    QCOMPARE (apTagFromMshv ("? 0"), QString {});
    QCOMPARE (apTagFromMshv ("Avg"), QString {});
  }

  void repeatGate ()
  {
    ApRepeatGate g;
    qint64 t = 1000000;
    // a1 la prima volta: no; ripetuta nel periodo dopo (stessa parita'): si'
    QVERIFY (!g.pass ("14074000|FT8", "CQ K1ABC FN42", "a1", "120000", 15, t));
    QVERIFY (g.pass ("14074000|FT8", "CQ K1ABC FN42", "a1", "120030", 15, t + 30000));
    // dopo una normale di un altro periodo: si'; nello stesso periodo (doppione): no
    QVERIFY (g.pass ("14074000|FT8", "CQ DL1ABC JO62", {}, "120000", 15, t));
    QVERIFY (!g.pass ("14074000|FT8", "CQ DL1ABC JO62", "a2", "120000", 15, t + 500));
    QVERIFY (g.pass ("14074000|FT8", "CQ DL1ABC JO62", "a2", "120030", 15, t + 30000));
    // altro canale: non vale
    QVERIFY (!g.pass ("7074000|FT8", "CQ DL1ABC JO62", "a2", "120030", 15, t + 30000));
    // troppo tardi: no
    QVERIFY (!g.pass ("14074000|FT8", "CQ K1ABC FN42", "a1", "121000", 15, t + 10 * 60 * 1000));
    // a7: mai, nemmeno dopo una normale
    QVERIFY (g.pass ("14074000|FT8", "CQ W1AW FN31", {}, "120000", 15, t));
    QVERIFY (!g.pass ("14074000|FT8", "CQ W1AW FN31", "a7", "120030", 15, t + 30000));
  }
  // ---- IC8TEM-Claude (9/12, voce 12): archivio comune PSKReporter, solo conferma. Risposte finte, niente rete.
  void pskConfirmFromFakeAnswer ()
  {
    PskConfirmCache c;
    qint64 const t = 5000000;
    QCOMPARE (c.verdict ("F4MAK", kBand, t), PskVerdict::NoData);
    c.noteAnswer (kBand, fakeAnswer (kXml), t);
    QCOMPARE (c.verdict ("F4MAK", kBand, t + 1000), PskVerdict::Confirmed);
    QCOMPARE (c.verdict ("f4mak", kBand, t + 1000), PskVerdict::Confirmed);
    QCOMPARE (c.verdict ("II2ZME", kBand, t + 1000), PskVerdict::Confirmed);       // base di II2ZME/9
    QCOMPARE (c.verdict ("EA8/5B4ATR", kBand, t + 1000), PskVerdict::Confirmed);   // con prefisso
    QCOMPARE (c.verdict ("K5TR", kBand, t + 1000), PskVerdict::NotListed);         // solo ricevitore: non conferma
    QCOMPARE (c.verdict ("K1ABC", kBand, t + 1000), PskVerdict::NotListed);
    QCOMPARE (c.verdict ("F4MAK", QStringLiteral ("FT8 7074"), t + 1000), PskVerdict::NoData);   // altra banda
    // canale vicino della banda larga (stesso modo, entro 5 kHz): stesso elenco; piu' lontano o altro modo: no
    QCOMPARE (c.verdict ("F4MAK", QStringLiteral ("FT8 14076"), t + 1000), PskVerdict::Confirmed);
    QCOMPARE (c.verdict ("K1ABC", QStringLiteral ("FT8 14071"), t + 1000), PskVerdict::NotListed);
    QCOMPARE (c.verdict ("F4MAK", QStringLiteral ("FT8 14080"), t + 1000), PskVerdict::NoData);
    QCOMPARE (c.verdict ("F4MAK", QStringLiteral ("FT4 14074"), t + 1000), PskVerdict::NoData);
    QCOMPARE (c.verdict ("F4MAK", QStringLiteral ("FT8"), t + 1000), PskVerdict::NoData);
    QCOMPARE (c.verdict ("<...>", kBand, t + 1000), PskVerdict::Unverifiable);
    QCOMPARE (c.verdict ({}, kBand, t + 1000), PskVerdict::Unverifiable);
    // dati vecchi: oltre 5 minuti non conferma piu'
    QCOMPARE (c.verdict ("F4MAK", kBand, t + PskConfirmCache::kFreshMs), PskVerdict::Confirmed);
    QCOMPARE (c.verdict ("F4MAK", kBand, t + PskConfirmCache::kFreshMs + 1), PskVerdict::Stale);
    // risposta piu' vecchia arrivata dopo: ignorata
    c.noteAnswer (kBand, {QStringLiteral ("K1ABC")}, t - 1000);
    QCOMPARE (c.verdict ("K1ABC", kBand, t + 1000), PskVerdict::NotListed);
    QCOMPARE (c.verdict ("F4MAK", kBand, t + 1000), PskVerdict::Confirmed);
  }

  void pskConfirmPartialAndEmpty ()
  {
    PskConfirmCache c;
    qint64 const t = 5000000;
    c.noteAnswer (kBand, fakeAnswer (kXml), t, false);   // elenco troncato dal server
    QCOMPARE (c.verdict ("F4MAK", kBand, t), PskVerdict::Confirmed);
    QCOMPARE (c.verdict ("K1ABC", kBand, t), PskVerdict::Partial);
    // risposta vuota (nessun rapporto) e risposta non valida: nessuno confermato
    c.noteAnswer (kBand, fakeAnswer ("<?xml version=\"1.0\"?>\n<receptionReports>\n</receptionReports>\n"), t + 1000);
    QCOMPARE (c.verdict ("F4MAK", kBand, t + 2000), PskVerdict::NotListed);
    c.noteAnswer (kBand, fakeAnswer ("<html><body>Too many requests</body></html>"), t + 3000);
    QCOMPARE (c.verdict ("F4MAK", kBand, t + 4000), PskVerdict::NotListed);
  }

  void pskConfirmNetworkDown ()
  {
    PskConfirmCache c;
    qint64 const t = 5000000;
    c.noteFailed (kBand, t);                     // rete assente, nessun dato
    QCOMPARE (c.verdict ("F4MAK", kBand, t + 1000), PskVerdict::NetworkDown);
    c.noteAnswer (kBand, fakeAnswer (kXml), t + 2000);
    QCOMPARE (c.verdict ("F4MAK", kBand, t + 3000), PskVerdict::Confirmed);
    // la rete cade dopo: l'elenco fresco vale ancora fino alla scadenza, chi manca resta non confermato
    c.noteFailed (kBand, t + 60000);
    QCOMPARE (c.verdict ("F4MAK", kBand, t + 61000), PskVerdict::Confirmed);
    QCOMPARE (c.verdict ("K1ABC", kBand, t + 61000), PskVerdict::NetworkDown);
    QCOMPARE (c.verdict ("F4MAK", kBand, t + 2000 + PskConfirmCache::kFreshMs + 1), PskVerdict::NetworkDown);
    // una risposta nuova cancella il guasto
    c.noteAnswer (kBand, {QStringLiteral ("K1ABC")}, t + 120000);
    QCOMPARE (c.verdict ("K1ABC", kBand, t + 121000), PskVerdict::Confirmed);
    QCOMPARE (c.verdict ("F4MAK", kBand, t + 121000), PskVerdict::NotListed);
  }

  void widePassConfirmsByPsk ()
  {
    PskConfirmCache c;
    ApRepeatGate g;
    qint64 const t = 5000000;
    QString const sc = QStringLiteral ("14074000|FT8");
    QString why;
    // niente dati: come prima, la prima a priori non passa
    QVERIFY (!apWidePass (g, c, sc, "CQ F4MAK JN18", "a1", "120000", 15, kBand, t, &why));
    QVERIFY (why.contains ("nessun elenco"));
    // elenco fresco con il mittente: passa al primo periodo
    c.noteAnswer (kBand, fakeAnswer (kXml), t);
    QVERIFY (apWidePass (g, c, sc, "CQ 5B4ATR KM64", "a1", "120015", 15, kBand, t + 1000, &why));
    QVERIFY (why.contains ("PSKReporter"));
    QVERIFY (apWidePass (g, c, sc, "IC8TEM F4MAK -18", "a2", "120015", 15, kBand, t + 1000, &why));
    // mittente assente: no (conferma, mai il contrario); a7: mai, anche se attivo
    QVERIFY (!apWidePass (g, c, sc, "CQ K1ABC FN42", "a1", "120015", 15, kBand, t + 1000, &why));
    QVERIFY (!apWidePass (g, c, sc, "CQ F4MAK JN18", "a7", "120030", 15, kBand, t + 2000, &why));
    QCOMPARE (why, QStringLiteral ("a7, mai"));
    // mittente <...>: no
    QVERIFY (!apWidePass (g, c, sc, "<...> IC8TEM JN70", "a2", "120015", 15, kBand, t + 1000, &why));
    // altra banda o elenco vecchio: no
    QVERIFY (!apWidePass (g, c, "7074000|FT8", "CQ F4MAK JN18", "a1", "120015", 15, QStringLiteral ("FT8 7074"), t + 1000, &why));
    QVERIFY (!apWidePass (g, c, sc, "CQ II2ZME JN62", "a1", "121000", 15, kBand, t + PskConfirmCache::kFreshMs + 5000, &why));
    QVERIFY (why.contains ("vecchio"));
    // rete assente e niente elenco: resta la ripetizione
    PskConfirmCache down;
    down.noteFailed (kBand, t);
    ApRepeatGate g2;
    QVERIFY (!apWidePass (g2, down, sc, "CQ F4MAK JN18", "a1", "120000", 15, kBand, t, &why));
    QVERIFY (why.contains ("non raggiungibile"));
    QVERIFY (apWidePass (g2, down, sc, "CQ F4MAK JN18", "a1", "120030", 15, kBand, t + 30000, &why));
    QVERIFY (why.contains ("ripetuta"));
    // righe normali passano sempre
    QVERIFY (apWidePass (g2, down, sc, "CQ K1ABC FN42", {}, "120030", 15, kBand, t + 30000, &why));
  }

  // IC8TEM-Claude (22/12, voce 522): nel registro solo le righe di cui il filtro si e' occupato davvero
  void onlyRealOutcomesAreLogged ()
  {
    ApFilterCore core;
    ApContext ctx;
    ctx.holdBelowSnr = -22;
    auto strong = ft8 (QStringLiteral ("120000"), 1200, QStringLiteral ("CQ K1ABC FN42"), QStringLiteral ("a1"));
    strong.snr = -10;     // sopra la soglia: mostrata, il filtro non c'entra
    auto const shown = core.onDecode (strong, ctx, 1000);
    QCOMPARE (shown.action, ApResult::Action::Show);
    QVERIFY (!apWorthALine (shown.outcome));
    for (auto o : {ApOutcome::Waiting, ApOutcome::ShownActive, ApOutcome::ConfirmedPsk, ApOutcome::ConfirmedRepeat, ApOutcome::QsoExempt,
                   ApOutcome::Trusted, ApOutcome::Doubtful, ApOutcome::ReleasedByHand})
      QVERIFY2 (apWorthALine (o), qPrintable (apOutcomeName (o)));
  }

  // voce 895, seguito: coi dB di WSJT-X la soglia di serie non deve trattenere piu' righe del multithread FT8 di prima
  void defaultThresholdHoldsNoMoreMultithreadLines ()
  {
    auto const held = [] (int chosen, int snr, bool mtd) {
        ApFilterCore core;
        ApContext ctx;
        auto d = ft8 (QStringLiteral ("120000"), 1200, QStringLiteral ("CQ K1ABC FN42"), QStringLiteral ("a1"));
        d.snr = snr;
        d.mtdFt8 = mtd;
        ctx.holdBelowSnr = apHoldThreshold (chosen, d);
        return core.onDecode (d, ctx, 1000).action == ApResult::Action::Hold;
      };
    QVERIFY (!held (-22, -23, true));
    QVERIFY (!held (-22, -25, true));    // il minimo mostrato
    QVERIFY (held (-22, -23, false));    // FT4, tardive, MSHV: come prima
    QVERIFY (!held (-22, -22, false));
    QVERIFY (held (-20, -21, true));     // soglia scelta a mano
    QVERIFY (held (-24, -25, true));
  }

  void sharedCacheIsOne ()
  {
    pskConfirmCache ().clear ();
    pskConfirmCache ().noteAnswer (kBand, {QStringLiteral ("K1ABC")}, 1000);
    QVERIFY (pskConfirmCache ().confirmed ("K1ABC", kBand, 2000));
    QCOMPARE (pskConfirmCache ().bands (), 1);
    pskConfirmCache ().clear ();
    QCOMPARE (pskConfirmCache ().bands (), 0);
  }
};

QTEST_MAIN (TestNbmApFilter)
#include "test_nbm_ap_filter.moc"
