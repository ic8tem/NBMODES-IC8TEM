// SPDX-License-Identifier: GPL-3.0-or-later
// Voci 230-237 (idee da Decodium 4, 11/12): prova della logica pura di widgets/NbmDecodiumIdeas.hpp.
#include <QtTest>

#include "widgets/NbmDecodiumIdeas.hpp"
#include "Audio/NbmTciAgc.hpp"

class TestNbmDecodium : public QObject
{
  Q_OBJECT

private slots:
  // ---- 230 taratura ALC ----
  void alcRaisesDriveWithoutAlc ()
  {
    nbm::alccal::State s;
    nbm::alccal::Params p;
    nbm::alccal::start (s, 0);
    int att = 200, next = 0;
    QCOMPARE (nbm::alccal::step (s, p, 0, att, &next, 1000), nbm::alccal::Result::Running);
    QCOMPARE (next, 190);   // ALC a zero: +1 dB di pilotaggio
  }

  void alcLowersDriveWhenHigh ()
  {
    nbm::alccal::State s;
    nbm::alccal::Params p;
    nbm::alccal::start (s, 0);
    int next = 0;
    QCOMPARE (nbm::alccal::step (s, p, 800, 100, &next, 1000), nbm::alccal::Result::Running);
    QCOMPARE (next, 120);   // ALC 80 %: al massimo 2 dB in piu' di attenuazione
    QCOMPARE (nbm::alccal::step (s, p, 300, 120, &next, 2000), nbm::alccal::Result::Running);
    QCOMPARE (next, 140);   // 30 %: err 10 -> 2 dB
  }

  void alcConvergesAfterStableReadings ()
  {
    nbm::alccal::State s;
    nbm::alccal::Params p;
    nbm::alccal::start (s, 0);
    int next = 0;
    QCOMPARE (nbm::alccal::step (s, p, 220, 150, &next, 1000), nbm::alccal::Result::Running);
    QCOMPARE (next, 150);
    QCOMPARE (nbm::alccal::step (s, p, 180, 150, &next, 2000), nbm::alccal::Result::Done);
  }

  void alcLimits ()
  {
    nbm::alccal::State s;
    nbm::alccal::Params p;
    nbm::alccal::start (s, 0);
    int next = -1;
    QCOMPARE (nbm::alccal::step (s, p, 50, 0, &next, 1000), nbm::alccal::Result::MaxDrive);   // ALC visto (5 %)
    QCOMPARE (next, 0);
    nbm::alccal::start (s, 0);
    QCOMPARE (nbm::alccal::step (s, p, 0, 0, &next, 1000), nbm::alccal::Result::NoAlc);   // mai visto: non «tarato»
    nbm::alccal::start (s, 0);
    QCOMPARE (nbm::alccal::step (s, p, 900, 450, &next, 1000), nbm::alccal::Result::MinDrive);
  }

  void alcTimeouts ()
  {
    nbm::alccal::State s;
    nbm::alccal::Params p;
    nbm::alccal::start (s, 0);
    QCOMPARE (nbm::alccal::tick (s, p, 5000), nbm::alccal::Result::Running);
    QCOMPARE (nbm::alccal::tick (s, p, p.noAlcMs + 1), nbm::alccal::Result::NoAlc);
    int next = 0;
    nbm::alccal::step (s, p, 0, 300, &next, 1000);   // una lettura: la radio manda i livelli
    QCOMPARE (nbm::alccal::tick (s, p, p.noAlcMs + 1), nbm::alccal::Result::Running);
    QCOMPARE (nbm::alccal::tick (s, p, p.timeoutMs + 1), nbm::alccal::Result::Timeout);
  }

  void alcNoAlcNearFullDrive ()
  {
    // revisione: partenza a -8 dB e ALC sempre 0: prima finiva «MaxDrive» col pilotaggio al massimo tenuto
    nbm::alccal::State s;
    nbm::alccal::Params p;
    nbm::alccal::start (s, 0);
    int att = 80, next = 0;
    auto r = nbm::alccal::Result::Running;
    for (int n = 0; r == nbm::alccal::Result::Running && n < 30; ++n)
      {
        r = nbm::alccal::step (s, p, 0, att, &next, 1000 + n);
        att = next;
      }
    QCOMPARE (r, nbm::alccal::Result::NoAlc);
  }

  void alcTimeoutAfterInBandIsDone ()
  {
    nbm::alccal::State s;
    nbm::alccal::Params p;
    nbm::alccal::start (s, 0);
    int next = 0;
    QCOMPARE (nbm::alccal::step (s, p, 200, 200, &next, 1000), nbm::alccal::Result::Running);   // una lettura nella fascia
    QCOMPARE (nbm::alccal::tick (s, p, p.timeoutMs + 1), nbm::alccal::Result::Done);
  }

  void udpRejectsNonPrograms ()
  {
    QStringList bad;
    auto const d = nbm::udpx::parse (QStringLiteral ("0.0.0.0:2237 192.168.1.255:2237 224.0.0.1:2237 [::]:2237 127.0.0.1:2238"), 3, &bad);
    QCOMPARE (d.size (), 1);
    QCOMPARE (d.at (0).host, QStringLiteral ("127.0.0.1"));
    QCOMPARE (bad.size (), 4);
  }

  void weakRr73NotForPlain73 ()
  {
    // revisione: il mio «DX IC8TEM 73» (Tx5) non si ripete
    nbm::weakrr73::Params p;
    p.enabled = true;
    nbm::weakrr73::Context c;
    c.mode = QStringLiteral ("FT8");
    c.autoTx = true;
    c.hisCall = QStringLiteral ("K1ABC");
    c.reportSent = QStringLiteral ("-20");
    c.rr73 = false;
    nbm::weakrr73::State s;
    QVERIFY (!nbm::weakrr73::holdOnSignoff (s, p, c, true));
  }

  void alcNeverReadStopsAfter12dB ()
  {
    nbm::alccal::State s;
    nbm::alccal::Params p;
    nbm::alccal::start (s, 0);
    int att = 300, next = 0;
    nbm::alccal::Result r = nbm::alccal::Result::Running;
    int n = 0;
    while (r == nbm::alccal::Result::Running && n < 50)
      {
        r = nbm::alccal::step (s, p, 0, att, &next, 1000 + n);
        att = next;
        ++n;
      }
    QCOMPARE (r, nbm::alccal::Result::NoAlc);
    QVERIFY (300 - att <= p.maxRaiseNoAlc);   // mai piu' di 12 dB sopra la partenza
  }

  // ---- 231 livello RX automatico (regolatore della voce 91) e saturazione ----
  void rxAutoStepsTowardTarget ()
  {
    nbm::tciagc::State s;
    nbm::tciagc::Params p;
    for (int period = 0; period < 2; ++period)
      {
        for (int i = 0; i < 50; ++i) nbm::tciagc::feed (s, 55.f, 60.f, false);
        int const step = nbm::tciagc::endPeriod (s, p, true);
        if (period == 1) QCOMPARE (step, -3);
        else QCOMPARE (step, 0);
      }
    QCOMPARE (nbm::tciagc::applyStep (-59, -3, -60, 20), -60);
  }

  void rxClipWarnsOncePerInterval ()
  {
    nbm::rxclip::State s;
    nbm::rxclip::Params p;
    QVERIFY (nbm::rxclip::clippedSample (32767));
    QVERIFY (nbm::rxclip::clippedSample (-32768));
    QVERIFY (!nbm::rxclip::clippedSample (30000));
    QVERIFY (!nbm::rxclip::endPeriod (s, p, 10, false, 0));
    QVERIFY (!nbm::rxclip::endPeriod (s, p, 500, true, 0));     // periodo con TX: niente
    QVERIFY (nbm::rxclip::endPeriod (s, p, 500, false, 1000));
    QVERIFY (!nbm::rxclip::endPeriod (s, p, 500, false, 2000));  // entro 5 minuti: niente
    QVERIFY (nbm::rxclip::endPeriod (s, p, 500, false, 1000 + p.repeatMs));
  }

  // ---- 233 ricerca nelle impostazioni ----
  void searchNormalizes ()
  {
    QCOMPARE (nbm::search::normalize (QStringLiteral ("&Velocità:")), QStringLiteral ("velocita"));
    QCOMPARE (nbm::search::normalize (QStringLiteral ("<b>PTT</b> method")), QStringLiteral ("ptt method"));
    QCOMPARE (nbm::search::normalize (QStringLiteral ("Rock && Roll")), QStringLiteral ("rock roll"));
  }

  void searchScores ()
  {
    using nbm::search::normalize;
    using nbm::search::score;
    QVERIFY (score (normalize ("ptt"), normalize ("Metodo PTT")) > 0);
    QVERIFY (score (normalize ("ptt porta"), normalize ("Porta del PTT")) > 0);
    QCOMPARE (score (normalize ("ptt cat"), normalize ("Metodo PTT")), 0);
    QVERIFY (score (normalize ("vel"), normalize ("Velocità della seriale")) > score (normalize ("vel"), normalize ("Livello")));
    QCOMPARE (score (normalize (""), normalize ("x")), 0);
  }

  // ---- 234 storico delle decodifiche ----
  void historyParsesAllTxt ()
  {
    auto const l = nbm::history::parse (QStringLiteral ("261211_123045    14.074 Rx FT8    -12  0.3 1234 CQ IC8TEM JN70"));
    QVERIFY (l.valid);
    QCOMPARE (l.utc, QDateTime (QDate (2026, 12, 11), QTime (12, 30, 45), Qt::UTC));
    QCOMPARE (l.mhz, 14.074);
    QVERIFY (!l.tx);
    QCOMPARE (l.mode, QStringLiteral ("FT8"));
    QCOMPARE (l.snr, -12);
    QCOMPARE (l.hz, 1234);
    QCOMPARE (l.message, QStringLiteral ("CQ IC8TEM JN70"));
    auto const t = nbm::history::parse (QStringLiteral ("261211_123100    14.074 Tx FT8      0  0.0 1500 IC8TEM K1ABC -05"));
    QVERIFY (t.valid && t.tx);
    auto const q = nbm::history::parse (QStringLiteral ("261211_1231   144.174 Rx Q65-60A -20  1.2  900 CQ IZ8XYZ JN70"));
    QVERIFY (q.valid);
    QCOMPARE (q.mode, QStringLiteral ("Q65-60A"));
    QVERIFY (!nbm::history::parse (QStringLiteral ("rubbish")).valid);
    QVERIFY (!nbm::history::parse (QStringLiteral ("261399_123045    14.074 Rx FT8    -12  0.3 1234 CQ")).valid);
  }

  void historyBands ()
  {
    QCOMPARE (nbm::history::band (14.074), QStringLiteral ("20m"));
    QCOMPARE (nbm::history::band (50.313), QStringLiteral ("6m"));
    QCOMPARE (nbm::history::band (144.174), QStringLiteral ("2m"));
    QCOMPARE (nbm::history::band (432.174), QStringLiteral ("70cm"));
    QCOMPARE (nbm::history::band (12.0), QString {});
  }

  void historyFilters ()
  {
    auto const l = nbm::history::parse (QStringLiteral ("261211_123045    14.074 Rx FT8    -12  0.3 1234 <IC8TEM/P> K1ABC R-05"));
    nbm::history::Filter f;
    f.text = QStringLiteral ("ic8tem");
    QVERIFY (nbm::history::accept (f, l));
    f.text = QStringLiteral ("IC8TE");
    QVERIFY (!nbm::history::accept (f, l));   // parola intera
    f.text.clear ();
    f.band = QStringLiteral ("20m");
    QVERIFY (nbm::history::accept (f, l));
    f.band = QStringLiteral ("40m");
    QVERIFY (!nbm::history::accept (f, l));
    f.band.clear ();
    f.mode = QStringLiteral ("ft4");
    QVERIFY (!nbm::history::accept (f, l));
    f.mode.clear ();
    f.from = QDate (2026, 12, 12);
    QVERIFY (!nbm::history::accept (f, l));
    f.from = QDate (2026, 12, 11);
    f.to = QDate (2026, 12, 11);
    QVERIFY (nbm::history::accept (f, l));
    f.text = QStringLiteral ("K1ABC");
    QVERIFY (!nbm::history::quickReject (f, QStringLiteral ("... K1ABC ...")));
    QVERIFY (nbm::history::quickReject (f, QStringLiteral ("... K1XYZ ...")));
  }

  // ---- 235 calendario DXpedition ----
  void dxcalParses ()
  {
    QString const ics = QStringLiteral (
      "BEGIN:VCALENDAR\r\nVERSION:2.0\r\n"
      "BEGIN:VEVENT\r\nSUMMARY:Uganda (5X7W)\r\nDTSTART;VALUE=DATE:20261108\r\nDTEND;VALUE=DATE:20261229\r\n"
      "DESCRIPTION:By SM0HPL\\; 80-10m\\, slow C\r\n W FT8\r\nEND:VEVENT\r\n"
      "BEGIN:VEVENT\r\nSUMMARY:Bouvet (3Y0K/3Y0Z)\r\nDTSTART;VALUE=DATE:20270110\r\nDTEND;VALUE=DATE:20270131\r\nEND:VEVENT\r\n"
      "BEGIN:VEVENT\r\nSUMMARY:Broken (X)\r\nDTSTART;VALUE=DATE:20270110\r\nDTEND;VALUE=DATE:20261231\r\nEND:VEVENT\r\n"
      "END:VCALENDAR\r\n");
    auto const ev = nbm::dxcal::parse (ics);
    QCOMPARE (ev.size (), 2);
    QCOMPARE (ev[0].entity, QStringLiteral ("Uganda"));
    QCOMPARE (ev[0].call, QStringLiteral ("5X7W"));
    QCOMPARE (ev[0].description, QStringLiteral ("By SM0HPL; 80-10m, slow CW FT8"));
    QCOMPARE (nbm::dxcal::calls (ev[1]), (QStringList {"3Y0K", "3Y0Z"}));
    QCOMPARE (nbm::dxcal::activeCalls (ev, QDate (2026, 12, 11)), QStringList {"5X7W"});
    QCOMPARE (nbm::dxcal::activeCalls (ev, QDate (2027, 1, 9)), (QStringList {"3Y0K", "3Y0Z"}));   // un giorno prima
    QVERIFY (nbm::dxcal::activeCalls (ev, QDate (2027, 2, 1)).isEmpty ());
    QVERIFY (nbm::dxcal::parse (QStringLiteral ("<html>not a calendar</html>")).isEmpty ());
  }

  // ---- 236 destinatari UDP in piu' ----
  void udpParses ()
  {
    QStringList bad;
    auto const d = nbm::udpx::parse (QStringLiteral ("127.0.0.1:2238, 192.168.001.20:2237; localhost:2239 [::1]:2240 "
                                                     "host.lan:2237 10.0.0.300:1 127.0.0.1:2238 1.2.3.4:0"), 3, &bad);
    QCOMPARE (d.size (), 3);
    QCOMPARE (d[0].host, QStringLiteral ("127.0.0.1"));
    QCOMPARE (int (d[0].port), 2238);
    QCOMPARE (d[1].host, QStringLiteral ("192.168.1.20"));
    QCOMPARE (d[2].port, quint16 (2239));
    QVERIFY (bad.contains (QStringLiteral ("host.lan:2237")));
    QVERIFY (bad.contains (QStringLiteral ("10.0.0.300:1")));
    QVERIFY (bad.contains (QStringLiteral ("1.2.3.4:0")));
    QVERIFY (bad.contains (QStringLiteral ("[::1]:2240")));   // oltre il massimo di 3
    QVERIFY (!bad.contains (QStringLiteral ("127.0.0.1:2238")));   // doppione: ignorato in silenzio
    auto const v6 = nbm::udpx::parse (QStringLiteral ("[::1]:2240"));
    QCOMPARE (v6.size (), 1);
    QCOMPARE (v6[0].host, QStringLiteral ("::1"));
  }

  // ---- 237 RR73 ripetuto al corrispondente debole ----
  void weakRr73Holds ()
  {
    nbm::weakrr73::Params p;
    p.enabled = true;
    p.extra = 2;
    nbm::weakrr73::Context c;
    c.mode = QStringLiteral ("FT8");
    c.autoTx = true;
    c.rr73 = true;
    c.hisCall = QStringLiteral ("K1ABC");
    c.reportSent = QStringLiteral ("-19");
    nbm::weakrr73::State s;
    QVERIFY (nbm::weakrr73::holdOnSignoff (s, p, c, true));    // 1o RR73: TX resta accesa
    QVERIFY (nbm::weakrr73::holdOnSignoff (s, p, c, false));   // 2o
    QVERIFY (!nbm::weakrr73::holdOnSignoff (s, p, c, false));  // 3o: si chiude
    QCOMPARE (s.left, 0);
  }

  void weakRr73NotForStrongOrOff ()
  {
    nbm::weakrr73::Params p;
    p.enabled = true;
    nbm::weakrr73::Context c;
    c.mode = QStringLiteral ("FT8");
    c.autoTx = true;
    c.rr73 = true;
    c.hisCall = QStringLiteral ("K1ABC");
    c.reportSent = QStringLiteral ("R-05");
    nbm::weakrr73::State s;
    QVERIFY (!nbm::weakrr73::holdOnSignoff (s, p, c, true));
    c.reportSent = QStringLiteral ("R-20");
    QVERIFY (nbm::weakrr73::weak (c.reportSent, p.snrDb));
    c.multiAnswer = true;
    QVERIFY (!nbm::weakrr73::holdOnSignoff (s, p, c, true));
    c.multiAnswer = false;
    c.mode = QStringLiteral ("Q65");
    QVERIFY (!nbm::weakrr73::holdOnSignoff (s, p, c, true));
    c.mode = QStringLiteral ("FT4");
    p.enabled = false;
    QVERIFY (!nbm::weakrr73::holdOnSignoff (s, p, c, true));
    p.enabled = true;
    QVERIFY (nbm::weakrr73::holdOnSignoff (s, p, c, true));
    c.hisCall = QStringLiteral ("W9XYZ");   // l'operatore ha cambiato QSO
    QVERIFY (!nbm::weakrr73::holdOnSignoff (s, p, c, false));
    QCOMPARE (s.left, 0);
  }

  void weakRr73StopsOnDecode ()
  {
    nbm::weakrr73::State s;
    s.call = QStringLiteral ("K1ABC");
    s.left = 1;
    auto w = [] (char const * t) {return QString::fromLatin1 (t).split (' ');};
    QVERIFY (nbm::weakrr73::stopOnDecode (s, "IC8TEM", w ("IC8TEM K1ABC 73")));
    QVERIFY (nbm::weakrr73::stopOnDecode (s, "IC8TEM", w ("<IC8TEM/P> K1ABC RR73")));
    QVERIFY (!nbm::weakrr73::stopOnDecode (s, "IC8TEM", w ("IC8TEM K1ABC R-19")));
    QVERIFY (nbm::weakrr73::stopOnDecode (s, "IC8TEM", w ("W9XYZ K1ABC -10")));
    QVERIFY (nbm::weakrr73::stopOnDecode (s, "IC8TEM", w ("CQ DX K1ABC FN42")));
    QVERIFY (!nbm::weakrr73::stopOnDecode (s, "IC8TEM", w ("CQ W9XYZ EN50")));
    QVERIFY (!nbm::weakrr73::stopOnDecode (s, "IC8TEM", w ("IC8TEM W9XYZ -10")));
    s.left = 0;
    QVERIFY (!nbm::weakrr73::stopOnDecode (s, "IC8TEM", w ("IC8TEM K1ABC 73")));
  }

  // IC8TEM-Claude (11/12, revisione 1.9.0): il 73 del debole arriva con l'RR73 in piu' gia' in aria (passata finale o
  // fase tardiva): si torna comunque al CQ (Tx6, CALLING), senza riavviare l'onda in aria
  void weakRr73BackToCqWhileTransmitting ()
  {
    nbm::weakrr73::State s;
    s.call = QStringLiteral ("K1ABC");
    s.left = 1;
    QVERIFY (nbm::weakrr73::stopOnDecode (s, "IC8TEM", QString::fromLatin1 ("IC8TEM K1ABC 73").split (' ')));
    auto const inAir = nbm::weakrr73::afterPartnerClosed (true, true, true);
    QVERIFY (inAir.backToCq);
    QVERIFY (!inAir.restartTx);
    auto const idle = nbm::weakrr73::afterPartnerClosed (true, true, false);
    QVERIFY (idle.backToCq);
    QVERIFY (!idle.restartTx);
    QVERIFY (!nbm::weakrr73::afterPartnerClosed (false, true, true).backToCq);   // Abilita TX gia' spento
    QVERIFY (!nbm::weakrr73::afterPartnerClosed (true, false, true).backToCq);   // senza auto-sequenza FT
  }

  // IC8TEM-Claude (11/12, revisione 1.9.0): con 2 core o meno i decoder non salgono sopra il normale
  void prioDecodersNormalOnTwoCores ()
  {
    using L = nbm::prio::Level;
    QCOMPARE (nbm::prio::decoders (true, 1), L::Normal);
    QCOMPARE (nbm::prio::decoders (true, 2), L::Normal);
    QCOMPARE (nbm::prio::decoders (true, 4), L::Above);
    QCOMPARE (nbm::prio::decoders (false, 8), L::Normal);
    QCOMPARE (nbm::prio::mainProcess (true), L::Above);   // NBMODES (finestra e audio) sale sempre
    QCOMPARE (nbm::prio::mainProcess (false), L::Normal);
    QCOMPARE (nbm::prio::latePhase (true), L::Below);
    QCOMPARE (nbm::prio::latePhase (false), L::Normal);
  }

  // IC8TEM-Claude (11/12, revisione 1.9.0): limite di dxcal.ics anche durante lo scaricamento
  void dxcalSizeLimit ()
  {
    QVERIFY (!nbm::dxcal::tooBig (0));
    QVERIFY (!nbm::dxcal::tooBig (2000000));
    QVERIFY (nbm::dxcal::tooBig (2000001));
    QVERIFY (nbm::dxcal::tooBig (500000000));
  }

  // IC8TEM-Claude (11/12, revisione 1.9.0): taratura ALC mai con --test-mode, e stessi controlli dopo il «Si'»
  void alcCanStart ()
  {
    using C = nbm::alccal::CanStart;
    QCOMPARE (nbm::alccal::canStart (false, true, false, false), C::Yes);
    QCOMPARE (nbm::alccal::canStart (true, true, false, false), C::TestMode);   // --test-mode vince su tutto
    QCOMPARE (nbm::alccal::canStart (true, false, true, true), C::TestMode);
    QCOMPARE (nbm::alccal::canStart (false, false, false, false), C::Offline);
    QCOMPARE (nbm::alccal::canStart (false, true, true, false), C::Busy);       // TX partita durante il popup
    QCOMPARE (nbm::alccal::canStart (false, true, false, true), C::WrongMode);
  }
};

QTEST_GUILESS_MAIN (TestNbmDecodium)
#include "test_nbm_decodium.moc"
