// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (16/12, voce 427, IC8TEM: «HO BISOGNO DI QUESTO TIPO DI MACRO, COME DA MSHV», bozzetto
// docs/bozzetti/voce-427-macro-mshv-approvato.html approvato alla lettera il 15/12): le macro Tx1-Tx7 della serie
// MSK144, FT8, FT4, Q65, JT65 (Impostazioni › Macro) nelle righe Tx della finestra principale.
//
// Regola: una riga cambia solo se il programma vi ha appena messo proprio il messaggio della macro di serie (stessi
// nominativi, rapporto, locatore). Cosi' con le macro di serie i messaggi restano quelli di oggi e i casi speciali
// (due nominativi non standard, nominativi composti in JT65, messaggi brevi MSK144, codici EME, «TU;» del Roundup, nome
// del contest scelto, Fox e Hound) restano al programma. Multi Answer compone i suoi messaggi: con la MA accesa le
// macro non toccano le righe. Una riga fuori formato resta bordata di rosso e prima di accendere la TX si chiede conferma.
#include "mainwindow.h"
#include "ui_mainwindow.h"

#include <QMessageBox>
#include <QPushButton>
#include <QSettings>

#include "Logger.hpp"
#include "Radio.hpp"
#include "NbmTxMacros.hpp"

extern bool keepTx5;

namespace
{
  bool macroMode (QString const& mode)
  {
    return mode == QLatin1String ("FT8") || mode == QLatin1String ("FT4") || mode == QLatin1String ("MSK144")
      || mode == QLatin1String ("Q65") || mode == QLatin1String ("JT65");
  }
}

int MainWindow::nbmTxMacroActivity () const
{
  return static_cast<int> (m_specOp);
}

QLineEdit * MainWindow::nbmTxLine (int line) const
{
  switch (line)
    {
    case 1: return ui->tx1;
    case 2: return ui->tx2;
    case 3: return ui->tx3;
    case 4: return ui->tx4;
    case 5: return ui->tx5->lineEdit ();
    case 6: return ui->tx6;
    default: return nullptr;
    }
}

void MainWindow::nbmApplyTxMacros (QString const& rpt)
{
  nbmRefreshTxMacroMarks ();   // righe cambiate dal programma: via i segni vecchi
  int const act = nbmTxMacroActivity ();
  if (!macroMode (m_mode) || m_nbmMaOn || !nbm::txmacro::editable (act)) return;
  QString const fd = m_config.Field_Day_Exchange ();
  QString const ru = m_config.RTTY_Exchange ();
  QStringList const def = nbm::txmacro::defaults (act, fd, ru);
  QStringList const cur = nbm::txmacro::load (m_settings, act, fd, ru);
  if (def.size () != 7 || cur.size () != 7) return;
  bool changed = false;
  for (int i = 0; i < 5; ++i) changed = changed || def[i].toUpper () != cur[i].toUpper ();
  if (!changed) return;   // macro di serie: i messaggi sono quelli del programma

  QString const his = ui->dxCallEntry->text ().trimmed ().toUpper ();
  QString const my = m_config.my_callsign ();
  if (his.isEmpty () || my.isEmpty ()) return;
  bool const bMy = stdCall (my);
  bool const bHis = stdCall (his);
  // stessi casi che genStdMsgs tratta a parte: restano al programma
  if (!bMy && !bHis) return;                                              // voce 261, due non standard
  if (m_mode == "MSK144" && m_bShMsgs) return;                            // messaggi brevi MSK144
  if (nbmJt65Vhf () && ui->cbShMsgs->isChecked () && m_mode == "JT65") return;   // codici EME (OOO, RO)
  if (!is77BitMode () && (!bMy || !bHis || my != m_baseCall)) return;      // nominativi composti in JT65

  // rapporto come lo compone genStdMsgs: «-10»; RST «559» nel Roundup; RS «55» nell'EU VHF
  int const n = rpt.toInt ();
  QString report = QString {}.asprintf ("%+2.2d", n);
  int nn = (n + 36) / 6;
  nn = qBound (2, nn, 9);
  if (act == nbm::txmacro::Rtty) report = QString {}.asprintf ("5%1d9", nn);
  if (act == nbm::txmacro::EuVhf) report = QString {}.asprintf ("5%1d", nn);
  bool const sendRr73 = send_rr73_for_tx4 ();

  for (int line = 1; line <= 5; ++line)
    {
      if (line == 5 && keepTx5) continue;   // Tx5 scritto dall'operatore e tenuto
      if (def[line - 1].toUpper () == cur[line - 1].toUpper ()) continue;
      nbm::txmacro::Fields f;
      f.myCall = my;
      f.hisCall = his;
      f.report = report;
      f.myGrid = m_config.my_grid ();
      f.serial = QString {}.asprintf ("%4.4d", ui->sbSerialNumber->value ());
      bool const eu = act == nbm::txmacro::EuVhf && (line == 2 || line == 3);
      if (is77BitMode ())
        {
          // genStdMsgs: t0a «<suo> mio», t0b «suo <mio>»; EU VHF Tx2 e Tx3 «<suo> <mio>»
          f.bracketHis = !bHis || eu;
          f.bracketMy = !bMy || eu;
        }
      f.grid6 = eu;
      QString d = nbm::txmacro::expand (def[line - 1], f);
      QString c = nbm::txmacro::expand (cur[line - 1], f);
      if (line == 4)
        {
          d = nbm::txmacro::applyRr73 (d, sendRr73);
          c = nbm::txmacro::applyRr73 (c, sendRr73);
        }
      auto * le = nbmTxLine (line);
      if (!le || d.isEmpty () || le->text () != d) continue;   // il programma ha messo altro: resta suo
      msgtype (c, le);
      auto const chk = nbm::txmacro::check (c, line);
      m_nbmMacroBad[line] = chk.ok () ? QString {} : c;
      m_nbmMacroStd[line] = d;
      m_nbmMacroWhy[line] = int (chk.verdict);
    }
  nbmRefreshTxMacroMarks ();
}

void MainWindow::nbmApplyCqMacros ()
{
  nbmRefreshTxMacroMarks ();
  int const act = nbmTxMacroActivity ();
  if (!macroMode (m_mode) || m_nbmMaOn || !nbm::txmacro::editable (act)) return;
  QString const fd = m_config.Field_Day_Exchange ();
  QString const ru = m_config.RTTY_Exchange ();
  QStringList const def = nbm::txmacro::defaults (act, fd, ru);
  QStringList const cur = nbm::txmacro::load (m_settings, act, fd, ru);
  if (def.size () != 7 || cur.size () != 7) return;
  // Tx6 e' il CQ; con «CQ su altra frequenza» il programma ci mette quello con i kHz, cioe' la Tx7 di MSHV
  int const i = nbmCqTxActive () ? 6 : 5;
  if (def[i].toUpper () == cur[i].toUpper ()) return;
  nbm::txmacro::Fields f;
  f.myCall = m_config.my_callsign ();
  f.myGrid = m_config.my_grid ();
  qint64 const rx = m_operatingFrequency.rx ();
  f.qrg = QString {"%1"}.arg (rx / 1000 - rx / 1000000 * 1000, 3, 10, QChar {'0'});
  QString d = nbm::txmacro::expand (def[i], f);
  QString c = nbm::txmacro::expand (cur[i], f);
  // direzione del CQ (CQ DX, CQ NA...): come genCQMsg, al posto di «CQ»
  if (i == 5 && act == nbm::txmacro::Standard && m_CQtype.simplified () != QLatin1String ("CQ"))
    {
      QString const cq = m_CQtype.simplified ();
      if (d.startsWith (QLatin1String ("CQ "))) d = cq + d.mid (2);
      if (c.startsWith (QLatin1String ("CQ "))) c = cq + c.mid (2);
    }
  if (d.isEmpty () || ui->tx6->text () != d) return;   // nome del contest scelto, JT4/Q65 brevi...: resta suo
  msgtype (c, ui->tx6);
  auto const chk = nbm::txmacro::check (c, i + 1);
  m_nbmMacroBad[6] = chk.ok () ? QString {} : c;
  m_nbmMacroStd[6] = d;
  m_nbmMacroWhy[6] = int (chk.verdict);
  nbmRefreshTxMacroMarks ();
}

void MainWindow::nbmRefreshTxMacroMarks ()
{
  for (int line = 1; line <= 6; ++line)
    {
      auto * le = nbmTxLine (line);
      if (!le) continue;
      // il segno vale finche' la riga ha il messaggio fuori formato messo dalla macro
      if (!m_nbmMacroBad[line].isEmpty () && le->text () != m_nbmMacroBad[line]) m_nbmMacroBad[line].clear ();
      bool const bad = !m_nbmMacroBad[line].isEmpty ();
      if (bad == le->property ("nbmMacroBad").toBool ()) continue;
      le->setProperty ("nbmMacroBad", bad);
      le->setStyleSheet (bad ? QStringLiteral ("QLineEdit{border:2px solid #C62828;}") : QString {});
      le->setToolTip (bad ? nbmTxMacroWhy (line) : QString {});
    }
}

QString MainWindow::nbmTxMacroWhy (int line) const
{
  QString const t = m_nbmMacroBad[line];
  switch (static_cast<nbm::txmacro::Verdict> (m_nbmMacroWhy[line]))
    {
    case nbm::txmacro::Verdict::Empty:
      return tr ("Tx%1 is empty.").arg (line);
    case nbm::txmacro::Verdict::FreeText:
      return tr ("Tx%1 «%2» comes from your macros and is out of format: it is sent as free text and Auto Seq does not "
                 "recognize it.").arg (line).arg (t);
    case nbm::txmacro::Verdict::TooLong:
      return tr ("Tx%1 «%2» comes from your macros and is out of format: as free text only «%3» is sent and Auto Seq "
                 "does not recognize it.").arg (line).arg (t, t.left (13));
    case nbm::txmacro::Verdict::WrongRole:
      return tr ("Tx%1 «%2» comes from your macros and is not the kind of message this line needs: Auto Seq does not "
                 "recognize it here.").arg (line).arg (t);
    default:
      return {};
    }
}

// revisione: TX accesa da un percorso automatico (risposta automatica, Wait and Pounce, Caccia...) con una riga fuori formato
// che l'operatore non ha confermato: parte il messaggio di serie, mai quello fuori formato
QString MainWindow::nbmTxMacroGuard (int line, QString const& text)
{
  if (line < 1 || line > 6) return text;
  nbmRefreshTxMacroMarks ();
  QString const bad = m_nbmMacroBad[line];
  if (bad.isEmpty () || text != bad || m_nbmMacroConfirmed.contains (bad) || m_nbmMacroStd[line].isEmpty ()) return text;
  LOG_INFO ("Macro Tx: Tx" << line << " fuori formato non confermato «" << bad.toStdString () << "», trasmetto quello di serie «"
            << m_nbmMacroStd[line].toStdString () << "»");
  showStatusMessage (tr ("Tx%1 from your macros is out of format: the standard message «%2» was sent (press Enable Tx to "
                         "confirm yours)").arg (line).arg (m_nbmMacroStd[line]));
  return m_nbmMacroStd[line];
}

bool MainWindow::nbmTxMacrosConfirm ()
{
  nbmRefreshTxMacroMarks ();
  QStringList why;
  QStringList texts;
  for (int line = 1; line <= 6; ++line)
    if (!m_nbmMacroBad[line].isEmpty () && !m_nbmMacroConfirmed.contains (m_nbmMacroBad[line]))
      {
        why << nbmTxMacroWhy (line);
        texts << m_nbmMacroBad[line];
      }
  if (why.isEmpty ()) return true;
  QMessageBox box {QMessageBox::Warning, tr ("Message out of format"),
                   why.join ("\n\n") + "\n\n" + tr ("Settings › Macro shows how to fix the macro."), QMessageBox::NoButton, this};
  auto * anyway = box.addButton (tr ("Transmit anyway"), QMessageBox::AcceptRole);
  box.addButton (QMessageBox::Cancel);
  box.setDefaultButton (QMessageBox::Cancel);
  box.exec ();
  if (box.clickedButton () != anyway)
    {
      LOG_INFO ("Macro Tx: TX non accesa, messaggio fuori formato " << texts.join (" | ").toStdString ());
      return false;
    }
  for (auto const& t : texts) m_nbmMacroConfirmed.insert (t);
  LOG_INFO ("Macro Tx: trasmetto comunque " << texts.join (" | ").toStdString ());
  return true;
}
