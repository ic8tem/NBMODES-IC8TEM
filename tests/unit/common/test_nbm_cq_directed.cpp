// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (19/12, voce 529, IZ8EDJ: «nella GUI JTDX le chiamate selettive CQ NA (esempio) in ft8 non si
// abilitano ed esce popup afferente ad errore per uso del superfox. l'utente segnala che non è in modalità superfox»;
// IC8TEM: «però le chiamate selettive ft8/ft4 dobbiamo portarle in tutte le gui»). Decisioni del CQ selettivo
// (widgets/NbmCqDirected.hpp, le stesse di genCQMsg e mainwindow_v529.cpp) e, sui sorgenti, il blocco SuperFox e il
// posto della tendina in tutte le viste.
#include <QtTest>
#include <QFile>
#include "widgets/NbmCqDirected.hpp"

using namespace nbm::cqdir;

namespace
{
  QString source (char const * rel)
  {
    QFile f {QStringLiteral (NBM_SOURCE_DIR "/") + QLatin1String (rel)};
    return f.open (QIODevice::ReadOnly) ? QString::fromUtf8 (f.readAll ()) : QString {};
  }

  // il corpo di una funzione (dalla firma alla prima «\n}»)
  QString body (QString const& src, QString const& signature)
  {
    int const a = src.indexOf (signature);
    if (a < 0) return {};
    int const b = src.indexOf (QStringLiteral ("\n}"), a);
    return b > a ? src.mid (a, b - a) : QString {};
  }
}

class TestNbmCqDirected : public QObject
{
  Q_OBJECT

private slots:
  // il caso di IZ8EDJ: casella SuperFox accesa nelle Impostazioni (di serie), nessun Fox, si sceglie «CQ NA» in FT8:
  // niente blocco SuperFox, il Tx6 diventa «CQ NA IC8TEM JN70». Prima la tendina tornava a «CQ» col popup
  void iz8edj_superfox_setting_without_fox ()
  {
    bool const fox = false, superFoxSetting = true;
    QVERIFY (!superFoxBlocks (fox, superFoxSetting));
    QVERIFY (shown (QStringLiteral ("FT8"), true));
    QString const t = cqType (QStringLiteral ("CQ NA"));
    QCOMPARE (t, QStringLiteral ("CQ NA"));
    QCOMPARE (message (t, QStringLiteral ("IC8TEM"), QStringLiteral ("JN70DT"), true), QStringLiteral ("CQ NA IC8TEM JN70"));
    // anche in FT4, e le voci nuove
    QVERIFY (shown (QStringLiteral ("FT4"), true));
    QCOMPARE (message (cqType (QStringLiteral ("CQ POTA")), QStringLiteral ("IC8TEM"), QStringLiteral ("JN70"), true),
              QStringLiteral ("CQ POTA IC8TEM JN70"));
  }

  // nel Fox con SuperFox resta il blocco di WSJT-X (popup e «CQ»); senza SuperFox o senza Fox no
  void superfox_block_only_in_fox ()
  {
    QVERIFY (superFoxBlocks (true, true));
    QVERIFY (!superFoxBlocks (false, true));
    QVERIFY (!superFoxBlocks (true, false));
    QVERIFY (!superFoxBlocks (false, false));
  }

  // le voci chieste: nessuno (CQ), DX, NA, EU, AS, AF, OC, SA, JA, POTA, SOTA, WW, TEST, piu' AN e le aree 0-9 del Fox
  void choices_list ()
  {
    QStringList c = choices ();
    QCOMPARE (c.first (), QStringLiteral ("CQ"));
    for (auto const s : {"DX", "NA", "EU", "AS", "AF", "OC", "SA", "JA", "POTA", "SOTA", "WW", "TEST", "AN", "0", "9"})
      QVERIFY2 (c.contains (QStringLiteral ("CQ ") + QLatin1String (s)), s);
    for (auto const& s : c) QCOMPARE (cqType (s), s);   // ogni voce e' un CQ valido per FT8/FT4
    QCOMPARE (c.removeDuplicates (), 0);
  }

  // dal Tx6 scritto a mano o da una voce strana: solo 1-4 lettere o 1-3 cifre, se no il CQ normale
  void cq_type_validation ()
  {
    QCOMPARE (cqType (QStringLiteral ("cq dx")), QStringLiteral ("CQ DX"));
    QCOMPARE (cqType (QStringLiteral ("CQ")), QStringLiteral ("CQ"));
    QCOMPARE (cqType (QStringLiteral ("CQ ABCDE")), QStringLiteral ("CQ"));
    QCOMPARE (cqType (QStringLiteral ("CQ 1234")), QStringLiteral ("CQ"));
    QCOMPARE (cqType (QStringLiteral ("CQ 145")), QStringLiteral ("CQ 145"));
    QCOMPARE (cqType (QStringLiteral ("CQ N4")), QStringLiteral ("CQ"));
    QCOMPARE (cqType (QString {}), QStringLiteral ("CQ"));
  }

  // il testo di prima di genCQMsg: «%1 %2 %3» con m_CQtype, nominativo, locatore a 4; nominativo composto senza locatore
  void message_as_before ()
  {
    QCOMPARE (message (QStringLiteral ("CQ"), QStringLiteral ("IC8TEM"), QStringLiteral ("JN70"), true),
              QStringLiteral ("CQ IC8TEM JN70"));
    QCOMPARE (message (QStringLiteral ("CQ DX"), QStringLiteral ("IC8TEM/P"), QStringLiteral ("JN70"), false),
              QStringLiteral ("CQ DX IC8TEM/P"));
  }

  // revisione: il CQ messo dalla tendina si toglie dove la tendina sparisce (JT65 «CQ POTA» = testo libero tagliato);
  // quello scritto a mano nel Tx6 resta
  void drop_choice_where_hidden ()
  {
    QVERIFY (dropChoice (QStringLiteral ("CQ POTA"), QStringLiteral ("CQ POTA")));
    QVERIFY (!dropChoice (QStringLiteral ("CQ POTA"), QStringLiteral ("CQ DX")));   // poi corretto a mano
    QVERIFY (!dropChoice (QString {}, QStringLiteral ("CQ DX")));                   // solo a mano
    QVERIFY (!dropChoice (QStringLiteral ("CQ"), QStringLiteral ("CQ")));
  }

  // dove si vede: FT8 e FT4 senza Fox, gare, Hound; non negli altri modi
  void shown_where ()
  {
    QVERIFY (!shown (QStringLiteral ("FT8"), false));   // Fox (ha la sua tendina), gare, Hound
    QVERIFY (!shown (QStringLiteral ("FT4"), false));
    for (auto const m : {"MSK144", "Q65", "JT65", "WSPR", "FST4", "JT4", "Echo", "FreqCal", "FSK441", "JT9"})
      QVERIFY2 (!shown (QLatin1String (m), true), m);
  }

  // sui sorgenti: il blocco della tendina del Fox guarda il Fox, non solo la casella SuperFox
  void source_superfox_block_needs_fox ()
  {
    QString const src = source ("widgets/mainwindow.cpp");
    QVERIFY (!src.isEmpty ());
    QString const b = body (src, QStringLiteral ("void MainWindow::on_comboBoxCQ_activated()"));
    QVERIFY2 (b.contains (QStringLiteral ("nbm::cqdir::superFoxBlocks (m_specOp == SpecOp::FOX, m_config.superFox ())")),
              qPrintable (b));
    QVERIFY2 (!b.contains (QStringLiteral ("if(m_config.superFox())")), qPrintable (b));
    // genCQMsg usa lo stesso testo provato qui sopra
    QString const g = body (src, QStringLiteral ("void MainWindow::genCQMsg ()"));
    QVERIFY (g.contains (QStringLiteral ("nbm::cqdir::message (m_CQtype, my_callsign, grid, true)")));
    // la tendina segue il Tx6 scritto a mano e il cambio di modo/attivita'
    QVERIFY (body (src, QStringLiteral ("void MainWindow::on_tx6_editingFinished()")).contains (QStringLiteral ("nbmCqDirSync ();")));
    QVERIFY (body (src, QStringLiteral ("void MainWindow::applyModeUiState(ModeUiState state)")).contains (QStringLiteral ("nbmCqDirRefresh ();")));
    QVERIFY (body (src, QStringLiteral ("void MainWindow::statusChanged()")).contains (QStringLiteral ("nbmCqDirRefresh ();")));
  }

  // sui sorgenti: la tendina sta accanto a «Macro» nella riga dei comandi (normale, MSHV), la JTDX la prende con «Genera
  // messaggi» al posto della tendina del Fox, la compatta nel riquadro Comandi, la scheda stretta la sposta con «Macro»
  void source_combo_in_every_view ()
  {
    QString const src = source ("widgets/mainwindow_nbmlayout.cpp");
    QVERIFY (!src.isEmpty ());
    int const macro = src.indexOf (QStringLiteral ("mb->setObjectName (QStringLiteral (\"nbmMsMacrosButton\"));"));
    int const comboAt = src.indexOf (QStringLiteral ("row2->addWidget (nbmCqDirCreate (more));"));
    QVERIFY (macro > 0);
    QVERIFY2 (comboAt > macro && comboAt - macro < 2000, "normale/MSHV: subito dopo «Macro» nella riga dei comandi");
    QVERIFY2 (src.contains (QStringLiteral ("if (borrow (m_nbmCqDirCombo.data ())) gen->addWidget (m_nbmCqDirCombo);")), "JTDX");
    QVERIFY2 (!src.contains (QStringLiteral ("borrow (ui->comboBoxCQ)")), "JTDX: la tendina del Fox resta nella pagina Coda Fox");
    // compatta: nel riquadro Comandi accanto a Caccia (cella 2,1), non in una riga sotto Tx1-Tx6 (schiacciava i pulsanti)
    int const hunt = src.indexOf (QStringLiteral ("\"nbmG19CmdHunt\", 2, 0, false);"));
    int const g19 = src.indexOf (QStringLiteral ("g->addWidget (m_nbmCqDirCombo, 2, 1);"));
    QVERIFY2 (hunt > 0 && g19 > hunt && g19 - hunt < 1200, "compatta");
    QVERIFY2 (src.contains (QStringLiteral ("if (take (m_nbmCqDirCombo.data ()))")), "compatta");
    // voce 554: la lista dei pulsanti che vanno a capo sta in nbmCmdOrder, non più dentro nbmSetCardCompact
    QString const split = body (src, QStringLiteral ("QList<QWidget *> MainWindow::nbmCmdOrder () const"));
    int const sMacro = split.indexOf (QStringLiteral ("\"nbmMsMacrosButton\""));
    int const sCombo = split.indexOf (QStringLiteral ("m_nbmCqDirCombo.data ()"));
    int const sLog = split.indexOf (QStringLiteral ("ui->logQSOButton"), sMacro);
    QVERIFY2 (sMacro > 0 && sCombo > sMacro && sLog > sCombo, "scheda stretta: l'ordine Macro, CQ selettivo, Log QSO");
  }
};

QTEST_GUILESS_MAIN (TestNbmCqDirected)
#include "test_nbm_cq_directed.moc"
