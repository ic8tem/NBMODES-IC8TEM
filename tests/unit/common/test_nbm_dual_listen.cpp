// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (12/12, voce 396): regole del doppio ascolto e filtro delle righe «TX playout evidence», sui casi veri
// dei registri di IW2DNI (SunSDR via TCI, 12/12 07:00-07:17 UTC).
#include <QtTest>
#include "widgets/nbm_dual_listen.hpp"
#include "Audio/NbmTxDumpFilter.hpp"

class TestNbmDualListen : public QObject
{
  Q_OBJECT
private slots:
  void keyMatchesHashedCalls ()
  {
    using nbm::dual::key;
    // testo identico, prima 0 S+R con le parentesi
    QCOMPARE (key ("<...> US2YW KN28"), key (" <...> US2YW  KN28 "));
    // hash risolto dalla radio, non dall'SDR
    QCOMPARE (key ("<R110IAS> MM0JTV IO75"), key ("<...> MM0JTV IO75"));
    QCOMPARE (key ("DA1MO <OH80AG> R+01"), key ("DA1MO <...> R+01"));
    QCOMPARE (key ("CQ EA5OL IM99"), QStringLiteral ("CQ EA5OL IM99"));
    QVERIFY (key ("CQ EA5OL IM99") != key ("CQ EA5OL IM98"));
    QVERIFY (key ("<...> US2YW KN28") != key ("<...> US2YW KN29"));
    // messaggi brevi MSK144: due nominativi nelle parentesi, QSO diversi non si confondono
    QVERIFY (key ("<K1ABC W9XYZ> R+03") != key ("<IK0ABC IW2DNI> R+03"));
    QCOMPARE (key ("<K1ABC W9XYZ> R+03"), QStringLiteral ("<K1ABC W9XYZ> R+03"));
  }

  void fromMeFindsOwnTransmission ()
  {
    using nbm::dual::fromMe;
    QVERIFY (fromMe ("F6DZU IW2DNI JN45", "IW2DNI"));
    QVERIFY (fromMe ("ZL1OGX IW2DNI JN45", "iw2dni"));
    QVERIFY (fromMe ("F6DZU IW2DNI/P R+00", "IW2DNI"));
    QVERIFY (fromMe ("F6DZU <IW2DNI> 73", "IW2DNI"));
    QVERIFY (fromMe ("CQ IW2DNI JN45", "IW2DNI"));
    QVERIFY (fromMe ("CQ DX IW2DNI JN45", "IW2DNI"));
    QVERIFY (fromMe ("CQ POTA EA8/IW2DNI", "IW2DNI"));
    // chi chiama me o altri non e' la mia TX
    QVERIFY (!fromMe ("IW2DNI F6DZU -06", "IW2DNI"));
    QVERIFY (!fromMe ("IW2DNI IS0LAY JM49", "IW2DNI"));
    QVERIFY (!fromMe ("CQ EA5OL IM99", "IW2DNI"));
    QVERIFY (!fromMe ("CQ JN45", "IW2DNI"));
    QVERIFY (!fromMe ("F6DZU IW2DNI JN45", ""));
    QVERIFY (!fromMe ("TNX", "IW2DNI"));
  }

  void skipsTransmittedPeriodsOnlyWithSameFrequency ()
  {
    using nbm::dual::skipPeriod;
    using nbm::dual::Skip;
    qint64 const per = 15 * 12000;
    QVERIFY (skipPeriod (true, 13 * 12000, per) == Skip::Transmitted);   // TX FT8 di 13 s
    QVERIFY (skipPeriod (true, per, per) == Skip::Transmitted);          // TX MSK144 per tutto il periodo
    QVERIFY (skipPeriod (true, 0, per) == Skip::No);
    QVERIFY (skipPeriod (true, 2400, per) == Skip::No);                  // m_transmitting spento 200 ms dopo il confine
    QVERIFY (skipPeriod (true, 3 * 12000, per) == Skip::No);             // TX sconfinata di 3 s per l'orologio corretto
    QVERIFY (skipPeriod (false, per, per) == Skip::No);                  // altra frequenza e niente pausa: si decodifica
    QVERIFY (skipPeriod (true, 100, 0) == Skip::No);
    // voce 392, «Pausa in TX»: zeri al posto del canale
    QVERIFY (skipPeriod (false, 0, per, 0.9) == Skip::Paused);           // stessa banda, altra frequenza
    QVERIFY (skipPeriod (true, 13 * 12000, per, 0.9) == Skip::Transmitted);   // la stessa TX conta una volta sola
    QVERIFY (skipPeriod (true, 3 * 12000, per, 0.25) == Skip::No);       // TX sconfinata + coda di mezzo secondo
    QVERIFY (skipPeriod (true, 0, per, 0.5) == Skip::No);
  }

  void periodsOfRadioAndSdr ()
  {
    using nbm::dual::secondsOfDay;
    using nbm::dual::samePeriod;
    QCOMPARE (secondsOfDay ("070015"), 7 * 3600 + 15);
    QCOMPARE (secondsOfDay ("235945"), 86385);
    QCOMPARE (secondsOfDay ("0700"), -1);
    QCOMPARE (secondsOfDay ("ab0015"), -1);
    QCOMPARE (secondsOfDay ("076015"), -1);
    int const n = secondsOfDay ("070015");
    QVERIFY (samePeriod (n, n, 15));
    QVERIFY (samePeriod (n, n + 15, 15));                // orologi diversi: periodo accanto
    QVERIFY (!samePeriod (n, n + 30, 15));               // CQ ripetuto al periodo N+2: copia dell'SDR vera
    QVERIFY (!samePeriod (n, n + 120, 15));
    QVERIFY (samePeriod (secondsOfDay ("235945"), secondsOfDay ("000000"), 15));   // mezzanotte
    QVERIFY (!samePeriod (-1, n, 15));
    // FT4, 7,5 s: orari 120000, 120007, 120015; i periodi accanto distano 7 o 8 s, il N+2 15 s
    QVERIFY (samePeriod (secondsOfDay ("120015"), secondsOfDay ("120007"), 7.5));
    QVERIFY (samePeriod (secondsOfDay ("120000"), secondsOfDay ("120007"), 7.5));
    QVERIFY (!samePeriod (secondsOfDay ("120000"), secondsOfDay ("120015"), 7.5));
    QVERIFY (!samePeriod (n, n, 0.0));
  }

  void holdsSdrLinesWhileRadioDecodes ()
  {
    using nbm::dual::srVerdict;
    using nbm::dual::Sr;
    QVERIFY (srVerdict (true, true) == Sr::Both);
    QVERIFY (srVerdict (true, false) == Sr::Both);
    QVERIFY (srVerdict (false, true) == Sr::Hold);      // passata finale della radio ancora in corso: si aspetta
    QVERIFY (srVerdict (false, false) == Sr::SdrOnly);  // radio ferma (anche al ricontrollo): riga «S»
  }

  // voce 771: il segno «[S]» resta in casa, agli altri programmi va la riga di prima
  void sdrMarkStaysHome ()
  {
    using nbm::dual::withoutSdrMark;
    auto const msg = QStringLiteral ("K1ABC W9XYZ -10").leftJustified (37);
    QCOMPARE (withoutSdrMark (msg + ' ' + nbm::dual::sdrMark ()), QStringLiteral ("K1ABC W9XYZ -10"));   // come una riga normale
    QCOMPARE (withoutSdrMark (msg), msg);
    QCOMPARE (withoutSdrMark ("K1ABC W9XYZ S"), QStringLiteral ("K1ABC W9XYZ S"));
    QCOMPARE (withoutSdrMark ({}), QString {});
    using nbm::dual::shownRows;
    QCOMPARE (shownRows ("K1ABC RR73; W9XYZ <KH1DX> -10"), (QStringList {"K1ABC <KH1DX> RR73", "W9XYZ <KH1DX> -10"}));
    QCOMPARE (shownRows ("K1ABC W9XYZ RR73"), QStringList {"K1ABC W9XYZ RR73"});
  }

  void txDumpKeepsOnlyTheSession ()
  {
    QString const dump = QStringLiteral (
      "active session=5 generation=5 mode=FT8 tier=unavailable target_known=true\n"
      "terminal session=1 generation=1 mode=FT8 tier=dead-reckoning reason=normal-end\n"
      "terminal session=15 generation=15 mode=FT8 tier=dead-reckoning reason=normal-end\n"
      "terminal session=5 generation=5 mode=FT8 tier=dead-reckoning reason=user-halt\n");
    QCOMPARE (nbm::txDumpForSession (dump, 5),
              QStringLiteral ("active session=5 generation=5 mode=FT8 tier=unavailable target_known=true\n"
                              "terminal session=5 generation=5 mode=FT8 tier=dead-reckoning reason=user-halt"));
    QCOMPARE (nbm::txDumpForSession (dump, 1),
              QStringLiteral ("terminal session=1 generation=1 mode=FT8 tier=dead-reckoning reason=normal-end"));
    QVERIFY (nbm::txDumpForSession (dump, 7).isEmpty ());
    QVERIFY (nbm::txDumpForSession (QString {}, 1).isEmpty ());
    // «session=5 » dentro il testo di un'altra voce non conta; la riga di continuazione segue la sua voce
    QString const tricky = QStringLiteral (
      "terminal session=2 generation=2 mode=FT8 diagnostic=\"vedi session=5 prima\"\n"
      "terminal session=5 generation=5 mode=FT8 diagnostic=\"riga uno\n"
      "riga due\"\n"
      "active session=6 generation=6 mode=FT8\n");
    QCOMPARE (nbm::txDumpForSession (tricky, 5),
              QStringLiteral ("terminal session=5 generation=5 mode=FT8 diagnostic=\"riga uno\nriga due\""));
  }
};

QTEST_GUILESS_MAIN (TestNbmDualListen)
#include "test_nbm_dual_listen.moc"
