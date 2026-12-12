// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (9/12, voce 66): aggancio della finestra «Info nominativo» (widgets/NbmCallInfo.*) al menu
// Vista e al Nominativo DX. Tenuto in un file a parte per non toccare mainwindow.cpp e mainwindow_nbmlayout.cpp.
#include "mainwindow.h"
#include "ui_mainwindow.h"

#include <QAction>
#include <QApplication>
#include <QMenu>
#include <QPainter>
#include <QSettings>
#include <QTimer>
#include <QToolTip>

#include "models/Bands.hpp"
#include "widgets/NbmCallInfo.hpp"
#include "Logger.hpp"

void MainWindow::nbmCallInfoSetup ()
{
  auto * act = new QAction {tr ("Callsign info…"), this};
  act->setObjectName (QStringLiteral ("nbmActCallInfo"));
  act->setToolTip (tr ("DXCC, zones, distance and QSOs in the log of the DX call (new in bold), and QRZ.com or HamQTH data"));
  connect (act, &QAction::triggered, this, [this] {nbmCallInfoWindow ();});
  // in Vista subito dopo i comandi dello spettro (prima del sottomenu QSY), altrimenti in fondo
  auto const acts = ui->menuView->actions ();
  QAction * before = nullptr;
  for (int i = 0; i < acts.size (); ++i)
    if (acts.at (i)->objectName () == QLatin1String ("nbmActSpectrumControls")) {before = acts.value (i + 1); break;}
  ui->menuView->insertAction (before, act);

  // IC8TEM-Claude (12/12, voce 397 C10, IC8TEM: «Timer inutili»): prima il timer si svegliava 2 volte al secondo per
  // tutta la sessione solo per vedere se la finestra era aperta; ora parte quando si apre la finestra
  // (nbmCallInfoWindow) e si ferma da solo quando la trova chiusa
  auto * t = new QTimer {this};
  t->setObjectName (QStringLiteral ("nbmCallInfoSyncTimer"));
  t->setInterval (500);
  connect (t, &QTimer::timeout, this, [this, t] {
      if (m_nbmCallInfo && m_nbmCallInfo->isVisible ()) nbmCallInfoSync ();
      else t->stop ();
    });

  // IC8TEM-Claude (11/12, voce 171 = 136): fumetto con i dati dell'Info nominativo sul Nominativo DX, solo nella
  // vista compatta (il campo e' prestato alla colonna destra, nel riquadro «nbmG19Dx»: nbmApplyCompactSide). Nelle
  // viste normale, MSHV e JTDX il campo resta dov'era e il suo fumetto non cambia. Dati QRZ.com/HamQTH solo se la
  // finestra li ha gia' in memoria: nessuna richiesta di rete in piu'
  auto * tip = new nbm::CallInfoTip {m_logBook, ui->dxCallEntry,
    [this] {
      nbm::CallInfoTip::Station s;
      auto const * p = ui->dxCallEntry->parentWidget ();
      s.on = p && p->objectName () == QLatin1String ("nbmG19Dx");
      if (!s.on) return s;
      s.call = ui->dxCallEntry->text ();
      s.grid = ui->dxGridEntry->text ();
      s.myGrid = m_config.my_grid ();
      s.band = m_config.bands ()->find (m_operatingFrequency.rx ());
      s.mode = m_mode;
      return s;
    },
    [this] (QString const& call, nbm::callinfo::Qrz * out) {
      return m_nbmCallInfo && m_nbmCallInfo->cachedOnline (call, out);
    }, this,
    [this] () -> nbm::callinfo::LogCache * {return m_nbmCallInfo ? m_nbmCallInfo->openLogCache () : nullptr;}};

  // prova a vista del fumetto: nominativo finto, fumetto aperto sul campo, immagine della finestra col fumetto
  if (qEnvironmentVariableIsSet ("NBM_TEST_GUI") && qEnvironmentVariableIsSet ("NBM_CALLINFO_TIP_GRAB"))
    QTimer::singleShot (15000, this, [this, tip] {
        ui->dxCallEntry->setText ("KJ4KFJ");
        ui->dxGridEntry->setText ("EN74");
        auto const text = tip->text ();
        LOG_INFO ("Prova fumetto Info nominativo: " << (text.isEmpty () ? "nessun fumetto (non e' la compatta)"
                                                         : "fumetto di " + std::to_string (text.size ()) + " caratteri"));
        if (text.isEmpty ()) return;
        auto const at = ui->dxCallEntry->mapToGlobal (ui->dxCallEntry->rect ().center ());
        QToolTip::showText (at, text, ui->dxCallEntry, {}, 60000);
        QTimer::singleShot (1500, this, [this] {
            auto const file = qEnvironmentVariable ("NBM_CALLINFO_TIP_GRAB");
            QPixmap pm = window ()->grab ();
            for (auto * w : QApplication::topLevelWidgets ())
              if (w->isVisible () && w->inherits ("QTipLabel"))
                {
                  QPainter p {&pm};
                  p.drawPixmap (window ()->mapFromGlobal (w->mapToGlobal (QPoint {})), w->grab ());
                }
            auto const ok = pm.save (file);
            LOG_INFO ("Prova fumetto Info nominativo: immagine in " << file.toStdString () << (ok ? "" : " (errore)"));
          });
      });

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
  if (auto * t = findChild<QTimer *> (QStringLiteral ("nbmCallInfoSyncTimer"), Qt::FindDirectChildrenOnly)) t->start ();   // voce 397 C10
}
