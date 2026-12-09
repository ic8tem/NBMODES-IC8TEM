// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (9/12, voce 66): aggancio della finestra «Info nominativo» (widgets/NbmCallInfo.*) al menu
// Vista e al Nominativo DX. Tenuto in un file a parte per non toccare mainwindow.cpp e mainwindow_nbmlayout.cpp.
#include "mainwindow.h"
#include "ui_mainwindow.h"

#include <QAction>
#include <QMenu>
#include <QSettings>
#include <QTimer>

#include "models/Bands.hpp"
#include "widgets/NbmCallInfo.hpp"
#include "Logger.hpp"

void MainWindow::nbmCallInfoSetup ()
{
  auto * act = new QAction {tr ("Callsign info…"), this};
  act->setObjectName (QStringLiteral ("nbmActCallInfo"));
  act->setToolTip (tr ("DXCC, zones, distance and QSOs in the log of the DX call (new in bold), and QRZ.com data"));
  connect (act, &QAction::triggered, this, [this] {nbmCallInfoWindow ();});
  // in Vista subito dopo i comandi dello spettro (prima del sottomenu QSY), altrimenti in fondo
  auto const acts = ui->menuView->actions ();
  QAction * before = nullptr;
  for (int i = 0; i < acts.size (); ++i)
    if (acts.at (i)->objectName () == QLatin1String ("nbmActSpectrumControls")) {before = acts.value (i + 1); break;}
  ui->menuView->insertAction (before, act);

  auto * t = new QTimer {this};
  t->setInterval (500);
  connect (t, &QTimer::timeout, this, [this] {
      if (m_nbmCallInfo && m_nbmCallInfo->isVisible ()) nbmCallInfoSync ();
    });
  t->start ();

  if (qEnvironmentVariableIsSet ("NBM_TEST_GUI") && qEnvironmentVariableIsSet ("NBM_CALLINFO_DEMO"))
    QTimer::singleShot (15000, this, [this] {
        ui->dxCallEntry->setText ("KJ4KFJ");
        ui->dxGridEntry->setText ("EN74");
        nbmCallInfoWindow ();
        // prova a vista: immagine della finestra in NBM_CALLINFO_GRAB e posto della voce nel menu Vista
        QStringList view;
        for (auto * a : ui->menuView->actions ()) view << (a->isSeparator () ? QStringLiteral ("—") : a->text ());
        LOG_INFO ("Prova Info nominativo: menu Vista = " << view.join (" | ").toStdString ());
        if (qEnvironmentVariableIsSet ("NBM_CALLINFO_GRAB"))
          QTimer::singleShot (3000, this, [this] {
              if (!m_nbmCallInfo) return;
              auto const file = qEnvironmentVariable ("NBM_CALLINFO_GRAB");
              auto const ok = m_nbmCallInfo->grab ().save (file);
              LOG_INFO ("Prova Info nominativo: finestra salvata in " << file.toStdString () << (ok ? "" : " (errore)"));
              // maschera «Accesso QRZ.com»: si apre, se ne salva l'immagine e si chiude con Annulla
              if (qEnvironmentVariableIsSet ("NBM_QRZFORM_GRAB")) m_nbmCallInfo->editQrzAccess ();
            });
      });
}

void MainWindow::nbmCallInfoSync ()
{
  if (!m_nbmCallInfo) return;
  m_nbmCallInfo->setStation (ui->dxCallEntry->text (), ui->dxGridEntry->text (), m_config.my_grid (),
                             m_config.bands ()->find (m_operatingFrequency.rx ()), m_mode);
}

void MainWindow::nbmCallInfoWindow ()
{
  if (!m_nbmCallInfo)
    {
      m_nbmCallInfo = new nbm::CallInfo {m_logBook, m_settings, this};
      auto const g = m_settings->value ("NBM/CallInfoGeometry").toByteArray ();
      if (!g.isEmpty ()) m_nbmCallInfo->restoreGeometry (g);
      connect (m_nbmCallInfo.data (), &QDialog::finished, this, [this] {
          m_settings->setValue ("NBM/CallInfoGeometry", m_nbmCallInfo->saveGeometry ());
        });
      LOG_INFO ("Finestra Info nominativo aperta");
    }
  nbmCallInfoSync ();
  m_nbmCallInfo->refresh ();
  m_nbmCallInfo->show ();
  m_nbmCallInfo->raise ();
}
