// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (9/12, voce 34 / V8): vedi NbmDxccAlert.hpp
#include "widgets/NbmDxccAlert.hpp"

#include <algorithm>

#include <QApplication>
#include <QDateTime>
#include <QIcon>
#include <QMainWindow>
#include <QPointer>
#include <QStatusBar>
#include <QSystemTrayIcon>

#include "DecodeClassification.hpp"
#include "Logger.hpp"
#include "logbook/NbmNotify.hpp"
#include "logbook/logbook.h"

#ifdef Q_OS_WIN
#include <windows.h>
#include <shellapi.h>
#endif

namespace nbm
{
  namespace
  {
    DxccAlertThrottle& throttle ()
    {
      static DxccAlertThrottle t;
      return t;
    }

#ifdef Q_OS_WIN
    // Windows: Shell_NotifyIcon con NIIF_NOSOUND. QSystemTrayIcon::showMessage di Qt 5 non lo mette e Windows 10
    // suonerebbe il suono delle notifiche (IC8TEM: «avvisi sonori mai»).
    bool showDesktop (QWidget * window, QString const& title, QString const& text, QString const& tip)
    {
      static bool added {false};
      static HWND owner {nullptr};
      if (!window) return false;
      auto * top = window->window ();
      NOTIFYICONDATAW nid {};
      nid.cbSize = sizeof nid;
      nid.hWnd = reinterpret_cast<HWND> (top->winId ());
      nid.uID = 0x4E34;   // «N4»: voce 34
      if (added && owner != nid.hWnd)
        {
          NOTIFYICONDATAW old = nid;
          old.hWnd = owner;
          Shell_NotifyIconW (NIM_DELETE, &old);
          added = false;
        }
      static HICON icon {nullptr};
      if (!icon)
        {
          wchar_t exe[MAX_PATH] {};
          GetModuleFileNameW (nullptr, exe, MAX_PATH);
          icon = ExtractIconW (GetModuleHandleW (nullptr), exe, 0);
          if (reinterpret_cast<quintptr> (icon) <= 1) icon = LoadIconW (nullptr, MAKEINTRESOURCEW (32516));   // IDI_INFORMATION;
        }
      nid.uFlags = NIF_ICON | NIF_TIP;
      nid.hIcon = icon;
      tip.left (127).toWCharArray (nid.szTip);
      if (!added)
        {
          if (!Shell_NotifyIconW (NIM_ADD, &nid)) return false;
          added = true;
          owner = nid.hWnd;
          QObject::connect (qApp, &QCoreApplication::aboutToQuit, [] {
              if (!added) return;
              NOTIFYICONDATAW d {};
              d.cbSize = sizeof d;
              d.hWnd = owner;
              d.uID = 0x4E34;
              Shell_NotifyIconW (NIM_DELETE, &d);
              added = false;
            });
        }
      nid.uFlags = NIF_ICON | NIF_TIP | NIF_INFO;
      title.left (63).toWCharArray (nid.szInfoTitle);
      text.left (255).toWCharArray (nid.szInfo);
      nid.dwInfoFlags = NIIF_INFO | NIIF_NOSOUND;
      return Shell_NotifyIconW (NIM_MODIFY, &nid);
    }
#else
    bool showDesktop (QWidget * window, QString const& title, QString const& text, QString const& tip)
    {
      static QPointer<QSystemTrayIcon> tray;
      if (!QSystemTrayIcon::isSystemTrayAvailable ()) return false;
      if (!tray)
        {
          tray = new QSystemTrayIcon {qApp};
          auto icon = window ? window->windowIcon () : QIcon {};
          if (icon.isNull ()) icon = QApplication::windowIcon ();
          tray->setIcon (icon);
          if (window)
            {
              QPointer<QWidget> w {window};
              QObject::connect (tray.data (), &QSystemTrayIcon::messageClicked, [w] {
                  if (!w) return;
                  w->showNormal ();
                  w->raise ();
                  w->activateWindow ();
                });
            }
        }
      tray->setToolTip (tip);
      if (!tray->isVisible ()) tray->show ();
      tray->showMessage (title, text, QSystemTrayIcon::Information, 10000);
      return true;
    }
#endif
  }

  QString dxccAlertFor (DecodeClassification const& c, QString const& band, LogBook const& logbook, qint64 nowMs)
  {
    auto const& rules = notifyRules ();
    if (!rules.desktopAtno && !rules.desktopNewBand) return {};
    if (c.sender.isEmpty () || !c.entity || band.trimmed ().isEmpty ()) return {};
    // filtro rapido: classifyDecode marca gia' i DXCC non lavorati (in totale o sulla banda); senza quei segni
    // il paese e' gia' lavorato sulla banda e non serve contare nel log
    using H = DecodeHighlightingModel::Highlight;
    auto const& h = c.highlights;
    if (std::find (h.begin (), h.end (), H::DXCC) == h.end ()
        && std::find (h.begin (), h.end (), H::DXCCBand) == h.end ()) return {};
    auto const country = c.entity->identity (AD1CCty::EntityView::DXCC).name;
    qint64 const now = nowMs < 0 ? QDateTime::currentMSecsSinceEpoch () : nowMs;
    // IC8TEM-Claude (9/12, voce 89): freno prima di contare nel log (due scansioni di tutto il log per riga);
    // da frenato il risultato era gia' vuoto, e allow () sotto registra come prima
    if (throttle ().blocked (country, band, now)) return {};
    auto const status = dxccStatus (logbook.worked_before (), country, band);
    auto const kind = dxccAlertKind (status, rules.desktopAtno, rules.desktopNewBand);
    if (kind == DxccAlertKind::None) return {};
    if (!throttle ().allow (country, band, now)) return {};
    return QString {"%1 %2 — %3"}.arg (kind == DxccAlertKind::Atno ? "ATNO" : band.trimmed ().toLower (),
                                       c.sender, dxccStatusText (status, band));
  }

  void dxccDesktopAlert (DecodeClassification const& c, QString const& band, LogBook const& logbook, QWidget * window)
  {
    auto const text = dxccAlertFor (c, band, logbook);
    if (text.isEmpty ()) return;
    LOG_INFO ("Avviso DXCC (desktop, senza suono): " << text.toStdString ());
    if (auto * mw = qobject_cast<QMainWindow *> (window)) mw->statusBar ()->showMessage (text, 15000);
    auto const totals = dxccTotals (logbook.worked_before ());
    auto const tip = QCoreApplication::translate ("nbm::DxccAlert", "NBMODES — DXCC worked %1, confirmed on LoTW %2")
      .arg (totals.first).arg (totals.second);
    if (!showDesktop (window, QCoreApplication::translate ("nbm::DxccAlert", "NBMODES: new DXCC"), text, tip))
      LOG_INFO ("Avviso DXCC: notifica del desktop non disponibile");
  }

  void dxccAlertReset ()
  {
    throttle ().clear ();
  }
}
