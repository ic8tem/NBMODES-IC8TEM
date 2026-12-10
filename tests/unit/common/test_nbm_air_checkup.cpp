// SPDX-License-Identifier: GPL-3.0-or-later
// NBMODES-IC8TEM, voce 135: collaudo in aria RX/TX (logica pura nbm::aircheck).
#include <QtTest>

#include "widgets/NbmAirCheckup.hpp"

using namespace nbm::aircheck;

namespace
{
  Step stepById (QVector<Step> const& steps, QString const& id)
  {
    for (auto const& s : steps) if (s.id == id) return s;
    return {};
  }

  QByteArray wav16 (QVector<qint16> const& samples)
  {
    QByteArray d;
    auto put16 = [&d] (quint16 v) {d.append (char (v & 0xff)); d.append (char (v >> 8));};
    auto put32 = [&put16] (quint32 v) {put16 (v & 0xffff); put16 (v >> 16);};
    d += "RIFF"; put32 (36 + samples.size () * 2); d += "WAVE";
    d += "fmt "; put32 (16); put16 (1); put16 (1); put32 (12000); put32 (24000); put16 (2); put16 (16);
    d += "data"; put32 (samples.size () * 2);
    for (auto s : samples) put16 (static_cast<quint16> (s));
    return d;
  }
}

class TestNbmAirCheckup : public QObject
{
  Q_OBJECT

private Q_SLOTS:
  void stepsFollowThePlan ()
  {
    auto const steps = defaultSteps ();
    QStringList ids;
    for (auto const& s : steps) ids << s.id;
    QCOMPARE (ids.mid (0, 3), (QStringList {"cat", "ptt", "audio"}));
    for (int band : {40, 30, 20, 15, 10})
      for (auto const& k : {"rx_ft8", "tx_low", "tx_high", "qso_ft8"})
        QVERIFY2 (ids.contains (QStringLiteral ("b%1_%2").arg (band).arg (k)), qPrintable (QString::number (band) + k));
    // FT4 solo su 40 e 20 m (IC8TEM: poco usato in 30/15/10)
    QVERIFY (ids.contains ("b40_rx_ft4"));
    QVERIFY (ids.contains ("b20_rx_ft4"));
    QVERIFY (!ids.contains ("b30_rx_ft4") && !ids.contains ("b15_rx_ft4") && !ids.contains ("b10_rx_ft4"));
    QCOMPARE (steps.size (), 3 + 5 * 4 + 2);
    // id unici
    QCOMPARE (QSet<QString> (ids.begin (), ids.end ()).size (), ids.size ());
  }

  void txOnlyByTheOperatorAndAfterPtt ()
  {
    auto const steps = defaultSteps ();
    int ptt = -1;
    for (int i = 0; i < steps.size (); ++i)
      {
        auto const& s = steps[i];
        if (s.id == "ptt") ptt = i;
        if (s.needsTx ())
          {
            QVERIFY2 (ptt >= 0 && i >= ptt, qPrintable (s.id));
            QVERIFY (s.txButton == "Prova PTT" || s.txButton == "Accorda" || s.txButton == "Abilita TX");
            QVERIFY2 (s.action.contains (QStringLiteral ("Premi tu")) || s.action.contains (QStringLiteral ("premendo tu"))
                      || s.action.contains (QStringLiteral ("premuto da te")), qPrintable (s.id));
          }
      }
    // l'alta potenza dipende dalla bassa della stessa banda
    QCOMPARE (stepById (steps, "b15_tx_high").dependsOn, (QStringList {"b15_tx_low"}));
  }

  void optionalSteps ()
  {
    auto const steps = defaultSteps ();
    for (auto const& s : steps)
      if (s.band == 30) QVERIFY2 (s.optional, qPrintable (s.id));
    QVERIFY (stepById (steps, "b10_rx_ft8").optional);      // 10 m spesso senza attivita'
    QVERIFY (!stepById (steps, "b10_tx_low").optional);     // la TX si prova lo stesso
    QVERIFY (!stepById (steps, "b40_rx_ft4").optional);
    QVERIFY (stepById (steps, "b20_qso_ft8").optional);
    QVERIFY (!stepById (steps, "cat").optional);
  }

  void bands ()
  {
    QCOMPARE (bandOf (7074000.), 40);
    QCOMPARE (bandOf (10136000.), 30);
    QCOMPARE (bandOf (14074000.), 20);
    QCOMPARE (bandOf (21074000.), 15);
    QCOMPARE (bandOf (28074000.), 10);
    QCOMPARE (bandOf (3573000.), 0);
    QCOMPARE (mhzText (7.074), QStringLiteral ("7,074"));
    QCOMPARE (mhzText (7.0475), QStringLiteral ("7,0475"));
  }

  void catAndPtt ()
  {
    auto const steps = defaultSteps ();
    Evidence e;
    QCOMPARE (evaluate (stepById (steps, "cat"), e).outcome, Outcome::Pending);
    e.rig (true, 14074000., kModeDigU, false, 0, 0, 0);
    QCOMPARE (evaluate (stepById (steps, "cat"), e).outcome, Outcome::Passed);
    e.failure ("Hamlib error: timeout");
    QCOMPARE (evaluate (stepById (steps, "cat"), e).outcome, Outcome::Failed);

    Evidence p;
    p.rig (true, 14074000., kModeDigU, true, 0, 0, 0);
    QCOMPARE (evaluate (stepById (steps, "ptt"), p).outcome, Outcome::Pending);   // TX ancora in corso
    p.rig (true, 14074000., kModeDigU, true, 9800, 110, 0);
    p.rig (true, 14074000., kModeDigU, false, 0, 0, 0);
    auto r = evaluate (stepById (steps, "ptt"), p);
    QCOMPARE (r.outcome, Outcome::Passed);
    QVERIFY (r.text.contains ("10 W"));

    // RTS che non arriva alla radio: il programma e' in TX, la radio da' ROS letto ma 0 W
    Evidence q;
    for (int i = 0; i < 4; ++i) q.rig (true, 14074000., kModeDigU, true, 0, 100, 0);
    q.rig (true, 14074000., kModeDigU, false, 0, 0, 0);
    QCOMPARE (evaluate (stepById (steps, "ptt"), q).outcome, Outcome::Failed);
  }

  void audioMode ()
  {
    auto const st = stepById (defaultSteps (), "audio");
    Evidence e;
    e.rig (true, 7074000., kModeUsb, false, 0, 0, 0);
    auto r = evaluate (st, e);
    QCOMPARE (r.outcome, Outcome::Failed);
    QVERIFY (r.text.contains ("microfono"));
    e.rig (true, 7074000., kModeDigU, false, 0, 0, 0);
    QCOMPARE (evaluate (st, e).outcome, Outcome::Passed);
  }

  void allTxtLines ()
  {
    auto const a = parseAllLine ("251210_120015    14.074 Rx FT8    -12  0.2 1234 CQ IZ0TST JN61");
    QVERIFY (a.valid);
    QVERIFY (a.rx);
    QCOMPARE (a.mode, QStringLiteral ("FT8"));
    QCOMPARE (a.snr, -12);
    QCOMPARE (a.dt, 0.2);
    QCOMPARE (a.message, QStringLiteral ("CQ IZ0TST JN61"));
    QCOMPARE (a.utc, QDateTime (QDate (2025, 12, 10), QTime (12, 0, 15), Qt::UTC));
    auto const tx = parseAllLine ("251210_120030     7.048 Tx FT4      0  0.0 1500 CQ IZ0TST JN61");
    QVERIFY (tx.valid);
    QVERIFY (!tx.rx);
    QVERIFY (!parseAllLine ("rubbish").valid);
  }

  void rxEvaluation ()
  {
    auto const steps = defaultSteps ();
    auto const st = stepById (steps, "b20_rx_ft8");
    Evidence e;
    e.rig (true, 14074000., kModeDigU, false, 0, 0, 0);
    for (auto const& l : {"251210_120015    14.074 Rx FT8    -12  0.2 1234 CQ IZ0TST JN61",
                          "251210_120015    14.074 Rx FT8     -3  0.1  834 CQ IZ1AAA JN45",
                          "251210_120015    14.074 Rx FT8    -20  0.3 2034 IZ1AAA IZ0TST -10",
                          "251210_120015     7.074 Rx FT8    -20  0.3 2034 altra banda",
                          "251210_120015    14.080 Rx FT4    -20  0.3 2034 altro modo"})
      addAllLine (e, st, parseAllLine (QString::fromLatin1 (l)));
    QCOMPARE (e.dt.size (), 3);
    QCOMPARE (e.medianDt (), 0.2);
    e.wav (45., 0);
    e.wav (1., 0);   // periodo muto: non conta
    QCOMPARE (e.wavCount, 1);
    QCOMPARE (evaluate (st, e).outcome, Outcome::Passed);

    // orologio sbagliato
    Evidence c = e;
    c.dt = {1.1, 1.2, 1.3};
    auto r = evaluate (st, c);
    QCOMPARE (r.outcome, Outcome::Failed);
    QVERIFY (r.text.contains ("orologio"));

    // banda sbagliata
    Evidence b = e;
    b.rig (true, 7074000., kModeDigU, false, 0, 0, 0);
    QCOMPARE (evaluate (st, b).outcome, Outcome::Failed);

    // audio saturato
    Evidence s = e;
    s.wav (50., 5000);
    QCOMPARE (evaluate (st, s).outcome, Outcome::Failed);

    // 10 m senza attivita': si propone di saltare
    Evidence z;
    z.rig (true, 28074000., kModeDigU, false, 0, 0, 0);
    QCOMPARE (evaluate (stepById (steps, "b10_rx_ft8"), z).outcome, Outcome::Skipped);
    // 20 m senza decodifiche: resta da decidere (non si propone di saltare un passo obbligatorio)
    Evidence y;
    y.rig (true, 14074000., kModeDigU, false, 0, 0, 0);
    QCOMPARE (evaluate (st, y).outcome, Outcome::Pending);

    // FT4: ne basta una
    auto const ft4 = stepById (steps, "b40_rx_ft4");
    Evidence f;
    f.rig (true, 7047500., kModeDigU, false, 0, 0, 0);
    addAllLine (f, ft4, parseAllLine ("251210_120015     7.048 Rx FT4    -12  0.1 1234 CQ IZ0TST JN61"));
    QCOMPARE (evaluate (ft4, f).outcome, Outcome::Passed);
  }

  void txLowAndHigh ()
  {
    auto const steps = defaultSteps ();
    auto const low = stepById (steps, "b15_tx_low");
    auto const high = stepById (steps, "b15_tx_high");
    Evidence l;
    for (int i = 0; i < 5; ++i) l.rig (true, 21074000., kModeDigU, true, 10000, 130, 50);
    l.rig (true, 21074000., kModeDigU, false, 0, 0, 0);
    QCOMPARE (evaluate (low, l).outcome, Outcome::Passed);

    Evidence h;
    for (int i = 0; i < 5; ++i) h.rig (true, 21074000., kModeDigU, true, 55000, 140, 60);
    h.rig (true, 21074000., kModeDigU, false, 0, 0, 0);
    QCOMPARE (evaluate (high, h, &l).outcome, Outcome::Passed);

    // ROS che cambia con la potenza
    Evidence hs;
    for (int i = 0; i < 5; ++i) hs.rig (true, 21074000., kModeDigU, true, 55000, 190, 60);
    hs.rig (true, 21074000., kModeDigU, false, 0, 0, 0);
    auto r = evaluate (high, hs, &l);
    QCOMPARE (r.outcome, Outcome::Failed);
    QVERIFY (r.text.contains ("ROS cambiato"));

    // ALC che sale: RF che rientra
    Evidence ha;
    for (int i = 0; i < 5; ++i) ha.rig (true, 21074000., kModeDigU, true, 55000, 140, 290);
    ha.rig (true, 21074000., kModeDigU, false, 0, 0, 0);
    QVERIFY (evaluate (high, ha, &l).text.contains ("ALC salito"));

    // ROS alto gia' in bassa potenza
    Evidence ls;
    for (int i = 0; i < 5; ++i) ls.rig (true, 21074000., kModeDigU, true, 10000, 250, 0);
    ls.rig (true, 21074000., kModeDigU, false, 0, 0, 0);
    QCOMPARE (evaluate (low, ls).outcome, Outcome::Failed);

    // troppa potenza nella prova bassa
    Evidence lp;
    lp.rig (true, 21074000., kModeDigU, true, 60000, 120, 0);
    lp.rig (true, 21074000., kModeDigU, false, 0, 0, 0);
    QCOMPARE (evaluate (low, lp).outcome, Outcome::Failed);

    // TX sulla banda sbagliata
    Evidence wb;
    wb.rig (true, 14074000., kModeDigU, true, 10000, 120, 0);
    wb.rig (true, 14074000., kModeDigU, false, 0, 0, 0);
    QCOMPARE (evaluate (low, wb).outcome, Outcome::Failed);

    // nessuna lettura: decide l'operatore
    Evidence n;
    n.rig (true, 21074000., kModeDigU, true, 0, 0, 0);
    n.rig (true, 21074000., kModeDigU, false, 0, 0, 0);
    QCOMPARE (evaluate (low, n).outcome, Outcome::Pending);
  }

  void verdictAndReport ()
  {
    auto steps = defaultSteps ();
    QCOMPARE (verdict (steps).verdict, Verdict::Incomplete);
    for (auto& s : steps) s.outcome = s.optional ? Outcome::Skipped : Outcome::Passed;
    QCOMPARE (verdict (steps).verdict, Verdict::Passed);   // 30 m, 10 m RX e QSO saltati: va bene
    for (auto& s : steps) if (s.id == "b20_tx_high") {s.outcome = Outcome::Skipped;}
    auto v = verdict (steps);
    QCOMPARE (v.verdict, Verdict::Incomplete);
    QCOMPARE (v.missing, (QStringList {"20 m: Accorda ad alta potenza"}));
    for (auto& s : steps) if (s.id == "b20_tx_high") {s.outcome = Outcome::Failed;}
    QCOMPARE (verdict (steps).verdict, Verdict::Failed);
    for (auto& s : steps) if (s.id == "b20_tx_high") {s.outcome = Outcome::Passed; s.autoOutcome = Outcome::Failed; s.autoText = "ROS alto";}
    v = verdict (steps);
    QCOMPARE (v.verdict, Verdict::Passed);
    QCOMPARE (v.disagree, (QStringList {"20 m: Accorda ad alta potenza"}));

    auto const t0 = QDateTime (QDate (2026, 12, 11), QTime (9, 0), Qt::UTC);
    auto const rep = report (steps, "Versione 1.7.2-v135", t0, t0.addSecs (1800));
    QVERIFY (rep.contains ("COLLAUDO RIUSCITO"));
    QVERIFY (rep.contains ("Da verificare"));
    QVERIFY (rep.contains ("Programma: [NON RIUSCITO] ROS alto"));
    QVERIFY (rep.contains ("non trasmette"));
    QVERIFY (!rep.contains ('\r'));
  }

  void outcomeKeys ()
  {
    for (auto o : {Outcome::Pending, Outcome::Passed, Outcome::Failed, Outcome::Skipped})
      QCOMPARE (outcomeFromKey (outcomeKey (o)), o);
  }

  void iniWithoutCredentials ()
  {
    QString const ini = "[Configuration]\nMyCall=IZ0TST\nEQSLUser=IZ0TST\nEQSLPasswd=segreto\nCloudLogApiKey=abc123\n"
                        "Rig=Icom IC-7300\nIcomLanUser=io\nPass1=true\nTwoPass=true\nUserPalette=x\n"
                        "[NBM]\nQrzXml\\User=io\nDm4x\\Login=io\nSdr\\AngelApi=k\nUpload\\Qrz=true\n"
                        "Cluster\\Password=s\nOAuth\\access_token=t\nSomething\\Key=k\nBandKeys=20m\n";
    int n = 0;
    auto const out = sanitizeIni (ini, &n);
    for (auto const& gone : {"segreto", "abc123", "IcomLanUser=io", "QrzXml\\User=io", "Login=io", "AngelApi=k",
                             "Password=s", "access_token=t", "Something\\Key=k", "EQSLUser=IZ0TST"})
      QVERIFY2 (!out.contains (QString::fromLatin1 (gone)), gone);
    for (auto const& kept : {"MyCall=IZ0TST", "Rig=Icom IC-7300", "Pass1=true", "TwoPass=true", "UserPalette=x",
                             "Upload\\Qrz=true", "BandKeys=20m", "[NBM]"})
      QVERIFY2 (out.contains (QString::fromLatin1 (kept)), kept);
    QCOMPARE (n, 10);
  }

  void adifAndAllOfTheSession ()
  {
    QString const adif = "ADIF export\n<adif_ver:5>3.1.0\n<EOH>\n"
                         "<call:5>IZ1AA <qso_date:8>20261210 <time_on:6>235900 <band:3>20m <mode:3>FT8 <eor>\n"
                         "<call:5>IZ1BB <qso_date:8>20261211 <time_on:6>090500 <band:3>15m <mode:3>FT8 <eor>\n"
                         "<call:5>IZ1CC <qso_date:8>20261211 <time_on:4>0910 <band:3>40m <mode:3>FT4 <eor>\n";
    auto const from = QDateTime (QDate (2026, 12, 11), QTime (9, 0), Qt::UTC);
    int n = 0;
    auto const out = adifSince (adif, from, &n);
    QCOMPARE (n, 2);
    QVERIFY (out.startsWith ("ADIF export"));
    QVERIFY (!out.contains ("IZ1AA"));
    QVERIFY (out.contains ("IZ1BB") && out.contains ("IZ1CC"));
    QCOMPARE (adifField ("<call:5>IZ1BB <band:3>15m", "BAND"), QStringLiteral ("15m"));

    QString const all = "261210_235945    14.074 Rx FT8    -12  0.2 1234 vecchia\n"
                        "261211_090015    14.074 Rx FT8    -12  0.2 1234 nuova\n";
    int m = 0;
    auto const a = allSince (all, from, &m);
    QCOMPARE (m, 1);
    QVERIFY (a.contains ("nuova") && !a.contains ("vecchia"));
  }

  void wavLevels ()
  {
    QVector<qint16> quiet (12000, 0);
    QVector<qint16> tone;
    for (int i = 0; i < 12000; ++i) tone << static_cast<qint16> (i % 2 ? 100 : -100);   // RMS 100 = 40 dB
    auto w = wavLevel (wav16 (tone));
    QVERIFY (w.valid);
    QCOMPARE (qRound (w.db), 40);
    QCOMPARE (w.clipped, 0);
    QCOMPARE (wavLevel (wav16 (quiet)).db, 0.);
    QVector<qint16> loud (1000, 32767);
    QCOMPARE (wavLevel (wav16 (loud)).clipped, 1000);
    QVERIFY (!wavLevel ("not a wav").valid);
  }
};

QTEST_GUILESS_MAIN (TestNbmAirCheckup)
#include "test_nbm_air_checkup.moc"
