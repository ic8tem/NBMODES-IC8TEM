// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (16/12, voce 427): macro Tx1-Tx7 come MSHV. Le macro di serie devono dare esattamente i messaggi che
// genStdMsgs/genCQMsg compongono oggi (testi copiati dal codice di mainwindow.cpp, attivita' per attivita').
#include "widgets/NbmTxMacros.hpp"

#include <QSettings>
#include <QTemporaryDir>
#include <QtTest>

using namespace nbm::txmacro;

namespace
{
  Fields ex (QString const& report = QStringLiteral ("-10"))
  {
    Fields f;
    f.myCall = QStringLiteral ("IC8TEM");
    f.hisCall = QStringLiteral ("K1ABC");
    f.report = report;
    f.myGrid = QStringLiteral ("JN70CN");
    f.qrg = QStringLiteral ("370");
    f.serial = QStringLiteral ("0001");
    return f;
  }

  QStringList all (QStringList const& macros, Fields const& f)
  {
    QStringList out;
    for (auto const& m : macros) out << expand (m, f);
    return out;
  }
}

class TestNbmTxMacros : public QObject
{
  Q_OBJECT

private Q_SLOTS:
  void standardIsTodaysMessages ()
  {
    // genStdMsgs: t0 + locatore, t + rapporto, t + "R" + rapporto, RR73, 73; genCQMsg: CQ e «CQ su altra frequenza»
    QCOMPARE (all (defaults (Standard, {}, {}), ex ()),
              (QStringList {"K1ABC IC8TEM JN70", "K1ABC IC8TEM -10", "K1ABC IC8TEM R-10", "K1ABC IC8TEM RR73",
                            "K1ABC IC8TEM 73", "CQ IC8TEM JN70", "CQ 370 IC8TEM JN70"}));
    QCOMPARE (expand ("%T %M %R", ex ("+05")), QStringLiteral ("K1ABC IC8TEM +05"));
  }

  void contestsAreTodaysMessages ()
  {
    // NA VHF, ARRL Digi, WW Digi, Q65 Pileup: sent = locatore, Tx3 «R » + locatore; CQ col nome del contest
    auto na = all (defaults (NaVhf, {}, {}), ex ());
    QCOMPARE (na.mid (0, 6), (QStringList {"K1ABC IC8TEM JN70", "K1ABC IC8TEM JN70", "K1ABC IC8TEM R JN70",
                                            "K1ABC IC8TEM RR73", "K1ABC IC8TEM 73", "CQ TEST IC8TEM JN70"}));
    QCOMPARE (all (defaults (ArrlDigi, {}, {}), ex ()).value (5), QStringLiteral ("CQ TEST IC8TEM JN70"));
    QCOMPARE (all (defaults (WwDigi, {}, {}), ex ()).value (5), QStringLiteral ("CQ WW IC8TEM JN70"));
    QCOMPARE (all (defaults (Q65Pileup, {}, {}), ex ()).value (5), QStringLiteral ("CQ IC8TEM JN70"));
    // Field Day: sent = scambio, Tx3 «R » + scambio, «CQ FD»
    auto fd = all (defaults (FieldDay, "1d nb", {}), ex ());
    QCOMPARE (fd.value (1), QStringLiteral ("K1ABC IC8TEM 1D NB"));
    QCOMPARE (fd.value (2), QStringLiteral ("K1ABC IC8TEM R 1D NB"));
    QCOMPARE (fd.value (5), QStringLiteral ("CQ FD IC8TEM JN70"));
    // Roundup: sent = RST + scambio, o RST + numero di 4 cifre con «DX» o «#»; «CQ RU»
    auto ru = all (defaults (Rtty, {}, "MA"), ex ("559"));
    QCOMPARE (ru.value (1), QStringLiteral ("K1ABC IC8TEM 559 MA"));
    QCOMPARE (ru.value (2), QStringLiteral ("K1ABC IC8TEM R 559 MA"));
    QCOMPARE (ru.value (5), QStringLiteral ("CQ RU IC8TEM JN70"));
    auto dx = all (defaults (Rtty, {}, "DX"), ex ("579"));
    QCOMPARE (dx.value (1), QStringLiteral ("K1ABC IC8TEM 579 0001"));
    QCOMPARE (all (defaults (Rtty, {}, "#"), ex ("579")).value (2), QStringLiteral ("K1ABC IC8TEM R 579 0001"));
    // EU VHF: «<suo> <mio> » + RS + numero + locatore intero, solo in Tx2 e Tx3
    Fields eu = ex ("55");
    eu.bracketHis = eu.bracketMy = true;
    eu.grid6 = true;
    auto e = defaults (EuVhf, {}, {});
    QCOMPARE (expand (e[1], eu), QStringLiteral ("<K1ABC> <IC8TEM> 550001 JN70CN"));
    QCOMPARE (expand (e[2], eu), QStringLiteral ("<K1ABC> <IC8TEM> R 550001 JN70CN"));
    QCOMPARE (expand (e[0], ex ()), QStringLiteral ("K1ABC IC8TEM JN70"));
    QCOMPARE (expand (e[5], ex ()), QStringLiteral ("CQ TEST IC8TEM JN70"));
  }

  void foxAndHoundStayWithTheProgram ()
  {
    QVERIFY (!editable (Fox));
    QVERIFY (!editable (Hound));
    QVERIFY (defaults (Fox, {}, {}).isEmpty ());
    QVERIFY (defaults (Hound, {}, {}).isEmpty ());
    QVERIFY (editable (Standard) && editable (Q65Pileup));
    QVERIFY (!editable (42));
  }

  void allPlaceholders ()
  {
    Fields f = ex ();
    f.hisCall = QStringLiteral ("LZ2HV/P");
    f.grid6 = true;
    QCOMPARE (expand ("%M %T %R %G4 %G6 %QRG %N %O %H %SO %SH", f),
              QStringLiteral ("IC8TEM LZ2HV/P -10 JN70 JN70CN 370 0001 TEM HV/P 8TEM 2HV/P"));
    f.grid6 = false;   // MSHV: in MSK/FT/Q65/JT65 %G6 si taglia a 4
    QCOMPARE (expand ("%G6", f), QStringLiteral ("JN70"));
    f.hisCall = QStringLiteral ("OE/LZ2HV");
    QCOMPARE (expand ("%H %SH", f), QStringLiteral ("HV 2HV"));
    QCOMPARE (expand ("cq  %m   %g4 ", f), QStringLiteral ("CQ IC8TEM JN70"));
  }

  void nonStandardCalls ()
  {
    // genStdMsgs (77 bit, uno solo non standard): t0a «<suo> mio», t0b «suo <mio>»
    Fields f = ex ();
    f.hisCall = QStringLiteral ("PJ4/K1ABC");
    f.bracketHis = true;
    QCOMPARE (expand ("%T %M %R", f), QStringLiteral ("<PJ4/K1ABC> IC8TEM -10"));
    QCOMPARE (expand ("%T %M RR73", f), QStringLiteral ("<PJ4/K1ABC> IC8TEM RR73"));
    Fields g = ex ();
    g.myCall = QStringLiteral ("IC8TEM/QRP");
    g.bracketMy = true;
    QCOMPARE (expand ("%T %M R%R", g), QStringLiteral ("K1ABC <IC8TEM/QRP> R-10"));
    // un nominativo gia' fra < > non si raddoppia
    g.myCall = QStringLiteral ("<IC8TEM/QRP>");
    QCOMPARE (expand ("%M 73", g), QStringLiteral ("<IC8TEM/QRP> 73"));
    QCOMPARE (check (expand ("%T %M R%R", g), 3).verdict, Verdict::Ok);
  }

  void emptyFields ()
  {
    Fields f = ex ();
    f.hisCall.clear ();
    auto const m = all (defaults (Standard, {}, {}), f);
    for (int i = 0; i < 5; ++i) QVERIFY2 (m[i].isEmpty (), qPrintable (m[i]));   // come MSHV: senza suo nominativo
    QCOMPARE (m[5], QStringLiteral ("CQ IC8TEM JN70"));
    QVERIFY (expand ("%H 73", f).isEmpty ());
    Fields g = ex ();
    g.myGrid.clear ();
    g.qrg.clear ();
    g.report.clear ();
    QCOMPARE (expand ("%T %M %G4", g), QStringLiteral ("K1ABC IC8TEM"));
    QCOMPARE (expand ("CQ %QRG %M %G4", g), QStringLiteral ("CQ IC8TEM"));
    QCOMPARE (expand ("%T %M R%R", g), QStringLiteral ("K1ABC IC8TEM R"));
    QVERIFY (expand ({}, g).isEmpty ());
  }

  void rr73 ()
  {
    QCOMPARE (applyRr73 ("K1ABC IC8TEM RR73", false), QStringLiteral ("K1ABC IC8TEM RRR"));
    QCOMPARE (applyRr73 ("K1ABC IC8TEM RR73", true), QStringLiteral ("K1ABC IC8TEM RR73"));
    QCOMPARE (applyRr73 ("K1ABC IC8TEM 73", false), QStringLiteral ("K1ABC IC8TEM 73"));
  }

  void checks ()
  {
    for (int a : {int (Standard), int (NaVhf), int (FieldDay), int (WwDigi), int (ArrlDigi), int (Q65Pileup)})
      {
        auto const m = all (defaults (a, "1D NB", {}), ex ());
        for (int i = 0; i < 7; ++i)
          QVERIFY2 (check (m[i], i + 1).ok (), qPrintable (QString {"attivita' %1 Tx%2 %3"}.arg (a).arg (i + 1).arg (m[i])));
      }
    auto const ru = all (defaults (Rtty, {}, "DX"), ex ("559"));
    QVERIFY (check (ru[1], 2).ok () && check (ru[2], 3).ok ());
    Fields eu = ex ("55");
    eu.bracketHis = eu.bracketMy = eu.grid6 = true;
    QVERIFY (check (expand ("%T %M %R%N %G6", eu), 2).ok ());
    QVERIFY (check (expand ("%T %M R %R%N %G6", eu), 3).ok ());
    QVERIFY (check ("CQ DX IC8TEM JN70", 6).ok ());
    QVERIFY (check ("CQ IC8TEM", 6).ok ());
    QVERIFY (check ("K1ABC IC8TEM RR73", 5).ok ());   // RR73 chiude anche come Tx5
    // il caso del bozzetto: Tx5 «%T %M 73 GL» non si codifica, oltre 13 caratteri
    QCOMPARE (check ("K1ABC IC8TEM 73 GL", 5).verdict, Verdict::TooLong);
    QCOMPARE (check ("TNX 73 GL", 5).verdict, Verdict::FreeText);
    QCOMPARE (check ("K1ABC IC8TEM 73", 2).verdict, Verdict::WrongRole);
    QCOMPARE (check ("K1ABC IC8TEM -10", 3).verdict, Verdict::WrongRole);
    QCOMPARE (check ("CQ IC8TEM JN70", 1).verdict, Verdict::WrongRole);
    QCOMPARE (check ("K1ABC IC8TEM -99", 2).verdict, Verdict::TooLong);   // 16 caratteri
    QCOMPARE (check ("K1ABC -99", 2).verdict, Verdict::FreeText);
    // revisione: le macro di serie con lo scambio vuoto non hanno spazi in fondo (si salverebbero come cambiate)
    QCOMPARE (defaults (Rtty, {}, {}).value (1), QStringLiteral ("%T %M %R"));
    QCOMPARE (defaults (FieldDay, {}, {}).value (2), QStringLiteral ("%T %M R"));
    QCOMPARE (check ("  ", 1).verdict, Verdict::Empty);
    QVERIFY (checkFreeTextMs ("K1ABC IC8TEM R26 R26").ok ());
    QVERIFY (!checkFreeTextMs ("K1ABC, IC8TEM").ok ());
    QCOMPARE (checkFreeTextMs ({}).verdict, Verdict::Empty);
  }

  void loadSave ()
  {
    QTemporaryDir dir;
    QSettings s {dir.filePath ("t.ini"), QSettings::IniFormat};
    // niente chiavi: quelle di serie
    QCOMPARE (load (&s, Standard, {}, {}), defaults (Standard, {}, {}));
    // tutte di serie: nessuna chiave scritta
    save (&s, FieldDay, defaults (FieldDay, "1D NB", {}), "1D NB", {});
    QVERIFY (!s.contains ("NBM/MsMacros/B3"));
    // una riga cambiata: si salva solo lei; lo scambio nuovo arriva alle righe non toccate
    auto m = defaults (FieldDay, "1D NB", {});
    m[4] = "%t %m 73 tnx";
    save (&s, FieldDay, m, "1D NB", {});
    QVERIFY (s.contains ("NBM/MsMacros/B3"));
    auto const l = load (&s, FieldDay, "2A EMA", {});
    QCOMPARE (l[1], QStringLiteral ("%T %M 2A EMA"));
    QCOMPARE (l[4], QStringLiteral ("%T %M 73 TNX"));
    // Standard: la chiave della voce 148 (MSKMS); una lista vecchia scritta intera si legge uguale
    s.setValue ("NBM/MsMacros/B", defaults (Standard, {}, {}));
    QCOMPARE (load (&s, Standard, {}, {}), defaults (Standard, {}, {}));
    save (&s, Standard, defaults (Standard, {}, {}), {}, {});
    QVERIFY (!s.contains ("NBM/MsMacros/B"));
    // Fox: niente
    QVERIFY (load (&s, Fox, {}, {}).isEmpty ());
  }
};

QTEST_GUILESS_MAIN (TestNbmTxMacros)

#include "test_nbm_tx_macros.moc"
