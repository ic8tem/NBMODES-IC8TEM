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
#include "logbook/NbmClubLogDxcc.hpp"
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

    DxccAlertSink& sink ()
    {
      static DxccAlertSink s;
      return s;
    }

    bool wants (NotifyRules const& r, DxccAlertKind k, bool telegram)
    {
      if (k == DxccAlertKind::Atno) return telegram ? r.telegramAtno : r.desktopAtno;
      if (k == DxccAlertKind::NewBand) return telegram ? r.telegramNewBand : r.desktopNewBand;
      return false;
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

  QString dxccAlertFor (DecodeClassification const& c, QString const& band, LogBook const& logbook, qint64 nowMs,
                        DxccAlertKind * kindOut)
  {
    if (kindOut) *kindOut = DxccAlertKind::None;
    auto const& rules = notifyRules ();
    // IC8TEM-Claude (11/12, voce 34 seguito): le regole di Telegram contano solo se c'e' chi le invia
    bool const tg = bool (sink ());
    bool const atnoOn = rules.desktopAtno || (tg && rules.telegramAtno);
    bool const newBandOn = rules.desktopNewBand || (tg && rules.telegramNewBand);
    if (!atnoOn && !newBandOn) return {};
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
    // IC8TEM-Claude (11/12, voce 34 seguito): unito allo stato di Club Log (QSL cartacee comprese, QSO fatti con
    // altri programmi): un paese lavorato secondo Club Log non e' un ATNO anche se manca nel log di NBMODES (al
    // piu' diventa «nuovo sulla banda», se lo e'). Il filtro rapido sopra resta giusto: l'unione non toglie mai
    // il «lavorato» del log locale. Revisione (CPU): se Club Log basta a escludere l'avviso, niente conteggio nel
    // log (altrimenti un paese lavorato solo secondo Club Log rifarebbe le due scansioni a ogni riga: il freno
    // registra solo gli avvisi dati)
    auto const& chart = clublog::current ();
    int const adif = chart.empty () ? 0
      : dxccAdifFromPrefix (c.entity->identity (AD1CCty::EntityView::DXCC).primary_prefix);
    if (adif > 0 && clublog::rulesOutAlert (chart, adif, band, newBandOn)) return {};
    auto status = dxccStatus (logbook.worked_before (), country, band);
    if (adif > 0) status = clublog::merge (status, chart, adif, band);
    auto const kind = dxccAlertKind (status, atnoOn, newBandOn);
    if (kind == DxccAlertKind::None) return {};
    if (!throttle ().allow (country, band, now)) return {};
    if (kindOut) *kindOut = kind;
    return QString {"%1 %2 — %3"}.arg (kind == DxccAlertKind::Atno ? "ATNO" : band.trimmed ().toLower (),
                                       c.sender, dxccStatusText (status, band));
  }

  void dxccDesktopAlert (DecodeClassification const& c, QString const& band, LogBook const& logbook, QWidget * window)
  {
    auto kind = DxccAlertKind::None;
    auto const text = dxccAlertFor (c, band, logbook, -1, &kind);
    if (text.isEmpty ()) return;
    auto const& rules = notifyRules ();
    // IC8TEM-Claude (11/12, voce 34 seguito): Telegram (se acceso per questo tipo di avviso), poi il desktop
    if (sink () && wants (rules, kind, true)) sink () (text, kind);
    if (!wants (rules, kind, false)) return;
    LOG_INFO ("Avviso DXCC (desktop, senza suono): " << text.toStdString ());
    if (auto * mw = qobject_cast<QMainWindow *> (window)) mw->statusBar ()->showMessage (text, 15000);
    auto const totals = dxccTotals (logbook.worked_before ());
    auto const& chart = clublog::current ();
    auto const tip = chart.empty ()
      ? QCoreApplication::translate ("nbm::DxccAlert", "NBMODES — DXCC worked %1, confirmed on LoTW %2")
          .arg (totals.first).arg (totals.second)
      : QCoreApplication::translate ("nbm::DxccAlert", "NBMODES — DXCC worked %1, confirmed %2 (Club Log)")
          .arg (qMax (totals.first, chart.workedCount ())).arg (qMax (totals.second, chart.confirmedCount ()));
    if (!showDesktop (window, QCoreApplication::translate ("nbm::DxccAlert", "NBMODES: new DXCC"), text, tip))
      LOG_INFO ("Avviso DXCC: notifica del desktop non disponibile");
  }

  void setDxccAlertSink (DxccAlertSink s)
  {
    sink () = std::move (s);
  }

  void dxccAlertReset ()
  {
    throttle ().clear ();
  }
}
