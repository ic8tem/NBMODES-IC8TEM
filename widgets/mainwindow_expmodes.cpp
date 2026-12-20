// IC8TEM-Claude (11/12, voce 270, IC8TEM: «dato che non è mai avvenuto un collaudo in q65 jt65, questi modi restano
// spenti, e si avvisa con fumetto e popup se l'operatore li vuole abilitare. nel popup chiedi pazienza all'utente ed
// invitalo a collaborare con una mail a ic8tem@gmail.com e ko-fi»): prima release ufficiale 1.9.0.
//
// Q65 e JT65 restano visibili (menu Modo, pulsanti della vista classica, pillole, tendina Modo delle viste compatta e
// MSHV) ma con un lucchetto, grigi e con un fumetto. Tutti i cambi di modo passano da requestModeChange: li' la
// guardia nbmExpModeAllowed decide (widgets/NbmExperimentalModes.hpp). Clic dell'operatore -> popup con «Abilita
// comunque (sperimentale)» / «Annulla»; richieste di programmi o automatismi (UDP, pillola EME all'avvio, Q65 Pile-up
// rimasto nelle impostazioni) -> niente popup, solo la barra di stato. Lo sblocco resta nel .ini
// (MultiSettings/NbmModoSperimentaleQ65 e JT65) e si toglie o rimette anche in Impostazioni › Generale.
// Voce 544 (20/12, IC8TEM per IZ5MMT e I2SVA: «Sì, riaccendilo»): JTTY e' il terzo modo sperimentale, stesse regole
// (MultiSettings/NbmModoSperimentaleJTTY, pulsante jttyButton, pillola e tendina).
#include "mainwindow.h"
#include "ui_mainwindow.h"
#include "Logger.hpp"
#include "widgets/NbmExperimentalModes.hpp"
#include "widgets/NbmStrips.hpp"
#include <QAction>
#include <QDateTime>
#include <QIcon>
#include <QMenu>
#include <QMessageBox>
#include <QPainter>
#include <QPen>
#include <QPixmap>
#include <QPushButton>
#include <QSettings>
#include <QStatusBar>

namespace
{
  // lucchetto disegnato qui (16x16, grigio): niente file nuovi nelle risorse e niente emoji, che su Windows 7 non
  // sempre si vedono
  QIcon nbmLockIcon ()
  {
    QPixmap pm {16, 16};
    pm.fill (Qt::transparent);
    QPainter p {&pm};
    p.setRenderHint (QPainter::Antialiasing);
    QColor const c {0x80, 0x80, 0x80};
    p.setPen (QPen {c, 1.6});
    p.setBrush (Qt::NoBrush);
    p.drawArc (QRectF {4.5, 1.5, 7.0, 9.0}, 0, 180 * 16);   // archetto
    p.drawLine (QPointF {4.5, 6.0}, QPointF {4.5, 8.0});
    p.drawLine (QPointF {11.5, 6.0}, QPointF {11.5, 8.0});
    p.setPen (Qt::NoPen);
    p.setBrush (c);
    p.drawRoundedRect (QRectF {2.5, 7.5, 11.0, 7.5}, 1.5, 1.5);   // corpo
    p.end ();
    return QIcon {pm};
  }
}

void MainWindow::nbmExpLoad ()
{
  m_nbmExpQ65 = m_settings->value (nbm::expmodes::settingsKey (QStringLiteral ("Q65")), false).toBool ();
  m_nbmExpJT65 = m_settings->value (nbm::expmodes::settingsKey (QStringLiteral ("JT65")), false).toBool ();
  m_nbmExpJTTY = m_settings->value (nbm::expmodes::settingsKey (QStringLiteral ("JTTY")), false).toBool ();   // voce 544
}

bool MainWindow::nbmExpLocked (QString const& mode) const
{
  nbm::expmodes::Unlocked u;
  u.q65 = m_nbmExpQ65;
  u.jt65 = m_nbmExpJT65;
  u.jtty = m_nbmExpJTTY;
  return nbm::expmodes::isLocked (mode, u);
}

QString MainWindow::nbmExpLockedTip (QString const& mode) const
{
  return tr ("%1: not yet tested on the air with NBMODES, so it is off for now. "
             "Click to read more and enable it anyway (experimental).").arg (mode);
}

// il gruppo esclusivo del menu Modo ha gia' spuntato la voce cliccata prima di chiamarci: si rimette la spunta sul
// modo in uso (le pillole e la tendina seguono con QAction::toggled)
void MainWindow::nbmExpRecheckCurrentMode ()
{
  QList<QPair<QString, QAction *>> const actions {
    {"FT8", ui->actionFT8}, {"FT4", ui->actionFT4}, {"JT4", ui->actionJT4}, {"JT9", ui->actionJT9},
    {"JT65", ui->actionJT65}, {"Q65", ui->actionQ65}, {"JTTY", ui->actionJTTY}, {"MSK144", ui->actionMSK144},
    {"WSPR", ui->actionWSPR}, {"Echo", ui->actionEcho}, {"FreqCal", ui->actionFreqCal},
    {"FST4", ui->actionFST4}, {"FST4W", ui->actionFST4W}};
  for (auto const& a : actions)
    if (a.first == m_mode && a.second && !a.second->isChecked ()) a.second->setChecked (true);
  if (m_mode != "Q65" && ui->actionQ65->isChecked ()) ui->actionQ65->setChecked (false);   // m_mode senza voce
  if (m_mode != "JT65" && ui->actionJT65->isChecked ()) ui->actionJT65->setChecked (false);
  if (m_mode != "JTTY" && ui->actionJTTY->isChecked ()) ui->actionJTTY->setChecked (false);   // voce 544
}

bool MainWindow::nbmExpModeAllowed (QString const& mode)
{
  using nbm::expmodes::Change;
  if (!nbm::expmodes::isExperimental (mode)) return true;    // via veloce per tutti gli altri modi
  nbm::expmodes::Unlocked u;
  u.q65 = m_nbmExpQ65;
  u.jt65 = m_nbmExpJT65;
  u.jtty = m_nbmExpJTTY;   // voce 544
  // prove automatiche (NBM autotest, che fotografa anche la finestra in Q65, e le prove dei WAV --q65-wav-test e
  // --jt65-wav-test di ctest, m_automated_test): nessun blocco e niente popup che le fermerebbe.
  // Revisione 11/12: per il collaudo automatico (menu Aiuto, dura minuti) il bypass vale solo attorno al suo
  // a->trigger () (m_nbmExpBypass), non per tutta la durata: prima passavano senza blocco anche i clic
  // dell'operatore, le richieste UDP Configure (JTAlert, GridTracker) e la pillola EME, e se un passo si fermava
  // (m_nbmAuto mai azzerato) il bypass durava fino alla chiusura del programma.
  bool const bypass = m_nbmExpBypass > 0 || m_automated_test;
  auto const verdict = nbm::expmodes::change (mode, m_mode, u, m_nbmExpQuiet == 0, bypass);
  if (verdict == Change::Allow) return true;
  nbmExpRecheckCurrentMode ();
  if (verdict == Change::Ask) return nbmExpAskUnlock (mode);
  // al massimo una riga al minuto: con Q65 Pile-up rimasto nelle Impostazioni statusChanged richiede Q65 spesso
  static qint64 lastLogMs = 0;
  auto const nowMs = QDateTime::currentMSecsSinceEpoch ();
  if (nowMs - lastLogMs > 60000)
    {
      lastLogMs = nowMs;
      LOG_INFO ("Modo " << mode.toStdString () << " non ancora collaudato e bloccato: cambio chiesto da un programma "
                "o da un automatismo, si resta in " << m_mode.toStdString ());
    }
  statusBar ()->showMessage (tr ("%1 is not yet tested on the air and is off: you can enable it from the Mode menu "
                                 "or in Settings > General").arg (mode), 10000);
  return false;
}

bool MainWindow::nbmExpEnsureUnlocked (QString const& mode)
{
  if (!nbmExpLocked (mode) || m_nbmExpBypass > 0 || m_automated_test || mode == m_mode) return true;
  return nbmExpAskUnlock (mode);
}

bool MainWindow::nbmExpAskUnlock (QString const& mode)
{
  QMessageBox box {this};
  box.setIcon (QMessageBox::Information);
  box.setWindowTitle (tr ("%1 not yet tested on the air").arg (mode));
  box.setTextFormat (Qt::RichText);
  box.setTextInteractionFlags (Qt::TextBrowserInteraction);   // collegamenti cliccabili (posta e Ko-fi)
  box.setText (tr ("<p><b>%1</b> has not been tested on the air with NBMODES yet, so for now it stays off.</p>"
                   "<p>Please be patient: it will be enabled as soon as it has been tested on the air. "
                   "If you would like to help, try it and send your reports (what works, what does not, the verbose "
                   "log) to <a href=\"mailto:ic8tem@gmail.com\">ic8tem@gmail.com</a>, and support the project on "
                   "<a href=\"https://ko-fi.com/ic8tem\">Ko-fi</a>. Thank you!</p>"
                   "<p>You can enable it anyway as an experimental mode. It stays enabled; you can switch it off "
                   "again in Settings &gt; General.</p>").arg (mode));
  auto * enable = box.addButton (tr ("Enable anyway (experimental)"), QMessageBox::AcceptRole);
  auto * cancel = box.addButton (tr ("Cancel"), QMessageBox::RejectRole);
  box.setDefaultButton (cancel);
  box.setEscapeButton (cancel);
  box.exec ();
  if (box.clickedButton () != enable)
    {
      LOG_INFO ("Modo " << mode.toStdString () << " non ancora collaudato: l'operatore ha annullato, resta bloccato");
      return false;
    }
  m_settings->setValue (nbm::expmodes::settingsKey (mode), true);
  LOG_INFO ("Modo sperimentale " << mode.toStdString () << " sbloccato dall'operatore (MultiSettings/NbmModoSperimentale"
            << mode.toStdString () << " = vero)");
  nbmExpRefresh (false);
  return true;
}

// lucchetti, fumetti e colori dalle chiavi del .ini; leaveLocked (dopo l'OK delle Impostazioni): se l'operatore ha
// rimesso il blocco sul modo in uso si torna a FT8
void MainWindow::nbmExpRefresh (bool leaveLocked)
{
  nbmExpLoad ();
  QIcon const lock {nbmLockIcon ()};
  auto * bars = qobject_cast<nbm::TopBars *> (m_nbmBars.data ());
  struct Item {QString mode; QAction * action; QPushButton * button;};
  for (auto const& it : {Item {QStringLiteral ("Q65"), ui->actionQ65, ui->q65Button},
                         Item {QStringLiteral ("JT65"), ui->actionJT65, ui->jt65Button},
                         Item {QStringLiteral ("JTTY"), ui->actionJTTY, ui->jttyButton}})   // voce 544
    {
      bool const locked = nbmExpLocked (it.mode);
      auto const tip = nbmExpLockedTip (it.mode);
      // fumetti originali, salvati la prima volta
      if (!it.action->property ("nbmExpTip").isValid ()) it.action->setProperty ("nbmExpTip", it.action->toolTip ());
      if (!it.button->property ("nbmExpTip").isValid ()) it.button->setProperty ("nbmExpTip", it.button->toolTip ());
      auto const actionTip = it.action->property ("nbmExpTip").toString ();
      it.action->setIcon (locked ? lock : QIcon {});
      // revisione 11/12: su macOS Qt 5 nasconde di serie le icone nei menu (Qt::AA_DontShowIconsInMenus) e la barra
      // dei menu nativa non mostra i fumetti; iconVisibleInMenu esplicito vince sull'attributo, cosi' il lucchetto si vede
      it.action->setIconVisibleInMenu (true);
      it.action->setToolTip (locked ? tip : actionTip);
      it.button->setToolTip (locked ? tip : it.button->property ("nbmExpTip").toString ());
      // nei menu i fumetti delle voci non si vedono se non si accendono
      for (auto * w : it.action->associatedWidgets ())
        if (auto * menu = qobject_cast<QMenu *> (w)) menu->setToolTipsVisible (true);
      if (bars) bars->setModeLocked (it.mode, locked, locked ? tip : actionTip);
    }
  check_button_color ();
  nbmFillCompactCombos (true);   // tendina Modo delle viste compatta e MSHV (esce subito se non c'e')
  if (leaveLocked && nbm::expmodes::isExperimental (m_mode) && nbmExpLocked (m_mode))
    {
      LOG_INFO ("Modo " << m_mode.toStdString () << " di nuovo bloccato nelle Impostazioni: si passa a FT8");
      statusBar ()->showMessage (tr ("%1 is off again (Settings > General): switched to FT8").arg (m_mode), 10000);
      set_mode (nbm::expmodes::fallbackMode ());
    }
}
