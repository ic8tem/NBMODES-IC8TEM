// IC8TEM-Claude (17/12, voce 476, IC8TEM: «potresti anche fare direttamente l'applicazione della correzione ntp? con
// un popup che non compare nella righe di decodifica, ma un popup esterno puoi segnalare se il computer abbia un errore
// di orario. se non trovi ntp funzionante, puoi anche verificare con il DT medio dalle decodifiche ed applicare le
// correzioni»).
// Orologio del PC: misure (scarto NTP con i server di riserva, DT delle decodifiche FT8/FT4 affidabili), correzione
// automatica (accesa di serie: da NTP; dal DT solo quando nessun server NTP risponde), popup esterno.
// Prima (9/12, voce 2) l'avviso era una riga sotto la testata di Attivita' di banda: spostava le decodifiche.
// Regole in widgets/NbmClockFix.hpp (test_nbm_clockfix), finestra in widgets/NbmClockPopup.cpp.
// La correzione e' uno scarto interno del programma (periodi RX e TX, ora UTC delle decodifiche): l'orologio di
// Windows non si tocca e non servono diritti di amministratore. Ogni cambio va nel registro verboso («OROLOGIO:»).
#include "mainwindow.h"
#include "Logger.hpp"
#include "Decoder/decodedtext.h"
#include "NbmClockFix.hpp"
#include "NbmClockPopup.hpp"
#include "NbmNtp.hpp"
#include "NbmStatoSpie.hpp"
#include <QAction>
#include <QDateTime>
#include <QInputDialog>
#include <QLineEdit>
#include <QMenu>
#include <QRegularExpression>
#include <QSettings>
#include <QStatusBar>
#include <QTimer>
#include <cmath>

extern qint32 g_iptt;   // widgets/mainwindow.cpp: PTT acceso

namespace
{
  char const * const kAuto = "NBM/ClockFixAuto";   // correzione automatica: accesa di serie dalla voce 476
  QString sec (double s) {return (s >= 0 ? QStringLiteral ("+") : QString {}) + QString::number (s, 'f', 2);}
}

// una riga decodificata della radio (chiamata accanto a nbmDecodeStatsLine, anche per le righe filtrate o nascoste)
void MainWindow::nbmClockDtLine (DecodedText const& d)
{
  if (m_diskData || !(m_mode == "FT8" || m_mode == "FT4")) return;   // niente WAV riletti, niente EME/MS/altri modi
  // IC8TEM-Claude (22/12, voce 659): sul QO-100 i segnali di tutti arrivano 0,25 s dopo (salita e discesa, 76.000 km): il DT
  // delle righe sposterebbe di un quarto di secondo l'orologio di un PC a posto
  if (nbmSatBand () == nbm::satband::Band::Qo100) {m_nbmClockDt.clear (); return;}
  if (m_mode != m_nbmClockDtMode) {m_nbmClockDt.clear (); m_nbmClockDtMode = m_mode;}
  auto const full = d.string ();
  auto const text = full.left (full.indexOf (QChar::Nbsp) < 0 ? full.size () : full.indexOf (QChar::Nbsp)).trimmed ();
  static QRegularExpression const apRe {R"(\sa\d\s*$)"};
  bool const reliable = !d.isLowConfidence () && !apRe.match (text).hasMatch () && !text.contains (QStringLiteral ("(L)"));
  QString call, grid;
  d.deCallAndGrid (call, grid);
  m_nbmClockDt.addLine (full.left (6).trimmed (), call, d.dt (), d.snr (), reliable);
}

// fine di una passata del decoder (accanto a nbmDecodeStatsDone)
void MainWindow::nbmClockDtDone ()
{
  if (m_diskData || !(m_mode == "FT8" || m_mode == "FT4")) return;
  m_nbmClockDt.periodDone (nbm::spie::periodKey (m_nbmStatDecodedPeriod));
  nbmClockFixRefresh ();
}

void MainWindow::nbmClockFixRefresh ()
{
  if (!m_nbmClockStarted) return;   // primo controllo 4 s dopo l'avvio (finestra gia' disposta)
  namespace cf = nbm::clockfix;
  cf::Measures m;
  if (m_nbmNtp && m_nbmNtp->valid ())
    {
      m.ntpValid = true;
      m.ntpOffset = m_nbmNtp->offsetSeconds ();
      m.ntpDelay = m_nbmNtp->delaySeconds ();
    }
  bool const dtMode = m_mode == "FT8" || m_mode == "FT4";
  m.dtReady = dtMode && m_nbmClockDt.ready ();
  m.dtMedian = m_nbmClockDt.median ();
  // prove a vista senza toccare l'orologio di Windows (solo con NBM_TEST_GUI=1):
  //  NBM_TEST_CLOCK_NTP=0.72 finge lo scarto NTP, =none finge NTP assente; NBM_TEST_CLOCK_DT=-0.8 finge il DT
  if (qEnvironmentVariableIsSet ("NBM_TEST_GUI"))
    {
      if (qEnvironmentVariableIsSet ("NBM_TEST_CLOCK_NTP"))
        {
          auto const v = qEnvironmentVariable ("NBM_TEST_CLOCK_NTP");
          m.ntpValid = v != QLatin1String ("none");
          m.ntpOffset = m.ntpValid ? v.toDouble () : 0.;
          m.ntpDelay = 0.03;
        }
      if (qEnvironmentVariableIsSet ("NBM_TEST_CLOCK_DT"))
        {
          m.dtReady = true;
          // il DT finto e' quello senza correzione: con la correzione in uso resta il resto
          m.dtMedian = qEnvironmentVariable ("NBM_TEST_CLOCK_DT").toDouble () - cf::correctionSeconds ();
        }
    }
  m.correction = cf::correctionSeconds ();
  auto const a = cf::advise (m);
  m_nbmClockSuggest = a.suggested;
  m_nbmClockTotal = a.warn ? cf::totalOffset (m, a) : m.correction;   // scarto vero, anche oltre ±3 s
  if (a.warn)
    m_nbmClockSrcText = a.source == cf::Source::Ntp
      ? tr ("Measured with the NTP server %1.").arg (m_nbmNtp && !m_nbmNtp->usedServer ().isEmpty () ? m_nbmNtp->usedServer () : QStringLiteral ("NTP"))
      : m.ntpValid ? tr ("Measured with the average DT of the FT8/FT4 decodes (the NTP server says the PC clock is right).")
                   : tr ("No NTP server answers: measured with the average DT of the FT8/FT4 decodes.");
  bool const autoFix = m_settings->value (kAuto, true).toBool ();
  if (autoFix && cf::autoApplies (m, a))
    {
      QString const why = a.source == cf::Source::Ntp
        ? QStringLiteral ("automatica da NTP %1 (scarto %2 s)").arg (m_nbmNtp && !m_nbmNtp->usedServer ().isEmpty () ? m_nbmNtp->usedServer () : QStringLiteral ("(prova)"))
                                                                .arg (m.ntpOffset, 0, 'f', 3)
        : QStringLiteral ("automatica dal DT mediano %1 s di %2 periodi (NTP non risponde)").arg (m.dtMedian, 0, 'f', 2).arg (m_nbmClockDt.periods ());
      nbmClockQueue (cf::stepToward (m.correction, a.suggested), m_nbmClockTotal, why, true);
      return;
    }

  QString const src = a.source == cf::Source::Ntp ? QStringLiteral ("NTP") : tr ("avg DT");
  QString tip = tr ("PC clock offset from the NTP server: %1 · average DT of the last %2 FT8/FT4 periods: %3 · correction in use: %4 s")
    .arg (m.ntpValid ? sec (m.ntpOffset) + " s" : tr ("not measured"))
    .arg (m_nbmClockDt.periods ())
    .arg (m.dtReady ? sec (m.dtMedian) + " s" : tr ("not enough decodes"))
    .arg (sec (m.correction));
  tip += "\n" + tr ("The correction shifts only the periods of NBMODES (receive, transmit, UTC time of the decodes); "
                    "the Windows clock is not changed. Better still: keep Windows synchronized (e.g. Meinberg NTP).");

  auto const show = cf::popupFor (a, false, m_nbmClockHidden);
  if (show == cf::Popup::None)
    {
      // l'avviso non serve piu' (o e' stato chiuso): si toglie; la conferma di una correzione appena fatta resta
      if (m_nbmClockPopup && m_nbmClockPopup->isVisible () && m_nbmClockPopupWarn) m_nbmClockPopup->hide ();
      return;
    }
  bool const limit = cf::atLimit (m, a);
  QString title = a.error >= 0 ? tr ("⚠ Clock ahead %1 s (%2)").arg (QString::number (a.error, 'f', 2), src)
                               : tr ("⚠ Clock behind %1 s (%2)").arg (QString::number (-a.error, 'f', 2), src);
  // IC8TEM (17/12): «Avvisa e corregge fino a 3 s»: oltre, lo scarto vero e come sistemare l'ora di Windows
  if (limit)
    title = m_nbmClockTotal >= 0 ? tr ("⚠ PC clock ahead %1 s: NBMODES corrects 3 s, the most it can").arg (QString::number (m_nbmClockTotal, 'f', 2))
                                 : tr ("⚠ PC clock behind %1 s: NBMODES corrects 3 s, the most it can").arg (QString::number (-m_nbmClockTotal, 'f', 2));
  QString detail;
  if (limit)
    detail = nbmClockWindowsHowTo ();
  else if (a.source == cf::Source::Dt && m.ntpValid)
    detail = tr ("The NTP server says the PC clock is right: the delay is probably in the audio (sound card or radio). "
                 "Correcting from the decodes also moves your transmissions.");
  else if (!a.canFix)
    detail = tr ("NBMODES corrects at most ±3 s.") + ' ' + nbmClockWindowsHowTo ();
  else
    detail = tr ("FT8 and FT4 need the clock within ±0.5 s.");
  if (!m_nbmClockPopup) return;
  m_nbmClockPopup->setAutoFix (autoFix);
  m_nbmClockPopup->setUndoVisible (m.correction != 0.);
  m_nbmClockPopup->setDetailTip (tip);
  m_nbmClockPopup->showWarn (title, detail, tr ("Correct %1 s").arg (sec (a.suggested)), a.canFix);
  m_nbmClockPopupWarn = true;
}

// La correzione cambia solo subito dopo il confine del periodo e mai in TX, Accorda o PTT (cf::safeMoment); se non e'
// il momento si aspetta. Un passo automatico che arriva al momento buono si ricalcola dalle misure di quell'istante
// (nbmClockFixRefresh) e fra due passi automatici passa almeno un periodo vero (revisione 17/12: senza, un passo
// all'indietro riportava l'ora nella finestra e il passo dopo arrivava un secondo dopo); quello a mano va tale e quale.
void MainWindow::nbmClockQueue (double seconds, double target, QString const& why, bool automatic)
{
  namespace cf = nbm::clockfix;
  qint64 const perMs = qint64 ((m_TRperiod > 0 ? m_TRperiod : 15.) * 1000);
  if (perMs < cf::kMinPeriodMs)
    {
      m_nbmClockQueued = false;
      if (!m_nbmClockShortLogged) LOG_INFO ("OROLOGIO: periodo di " << perMs << " ms, la correzione non cambia in questo modo");
      m_nbmClockShortLogged = true;
      return;
    }
  qint64 const pcNow = QDateTime::currentMSecsSinceEpoch ();
  qint64 const into = cf::nowMs () % perMs;
  bool const tx = m_transmitting || m_tune || g_iptt != 0;
  bool const tooSoon = automatic && m_nbmClockLastAutoMs > 0 && pcNow - m_nbmClockLastAutoMs < perMs - 1000;
  if (!tooSoon && cf::safeMoment (into, perMs, tx))
    {
      m_nbmClockQueued = false;
      if (automatic) m_nbmClockLastAutoMs = pcNow;
      nbmClockFixApply (seconds, why, true, target);
      return;
    }
  m_nbmClockQueued = true;
  m_nbmClockQueuedAuto = automatic;
  m_nbmClockQueuedValue = seconds;
  m_nbmClockQueuedTarget = target;
  m_nbmClockQueuedWhy = why;
  if (m_nbmClockTimerOn) return;
  m_nbmClockTimerOn = true;
  // al prossimo inizio di periodo (se e' troppo presto dopo un passo, quello dopo: lo ricalcola il giro seguente)
  QTimer::singleShot (int (qMax<qint64> (50, cf::msToSafe (into, perMs))), this, [this] {
      m_nbmClockTimerOn = false;
      if (!m_nbmClockQueued) return;
      if (m_nbmClockQueuedAuto) {m_nbmClockQueued = false; nbmClockFixRefresh (); return;}   // misure di adesso
      nbmClockQueue (m_nbmClockQueuedValue, m_nbmClockQueuedTarget, m_nbmClockQueuedWhy, false);
    });
}

// periodi (hhmmss UTC del loro inizio, come le righe FT8/FT4) appena finito e appena cominciato sull'ora corretta di adesso
QStringList MainWindow::nbmClockPeriodsNow () const
{
  qint64 const perMs = qint64 ((m_TRperiod > 0 ? m_TRperiod : 15.) * 1000);
  qint64 const start = nbm::clockfix::nowMs () / perMs * perMs;
  auto key = [] (qint64 ms) {return QDateTime::fromMSecsSinceEpoch (ms, Qt::UTC).toString (QStringLiteral ("hhmmss"));};
  return {key (start - perMs), key (start)};
}

void MainWindow::nbmClockFixApply (double seconds, QString const& why, bool showPopup, double target)
{
  namespace cf = nbm::clockfix;
  QStringList const skip = nbmClockPeriodsNow ();   // con l'ora di prima del cambio
  double const before = cf::correctionSeconds ();
  cf::setCorrectionSeconds (seconds);
  double const after = cf::correctionSeconds ();
  if (after != before)
    {
      // le decodifiche gia' viste erano misurate con l'ora di prima: DT da rifare (e niente righe dei due periodi a
      // cavallo del cambio, che le passate ancora in corso misurano con l'ora di prima), DT center spostato
      m_nbmClockDt.restart (skip);
      m_nbmDtCenter -= after - before;
      double const total = std::isnan (target) ? after : target;   // scarto vero dell'orologio, anche oltre ±3 s
      double const goal = cf::clampCorrection (total);
      LOG_INFO ("OROLOGIO: correzione " << before << " -> " << after << " s (" << why.toStdString () << ")"
                << (std::fabs (goal - after) >= 0.01 ? QStringLiteral (", a passi verso %1 s").arg (goal, 0, 'f', 2).toStdString () : std::string {})
                << (std::fabs (total) > cf::kMaxCorrection + 0.005 ? QStringLiteral (", scarto vero %1 s oltre il limite").arg (total, 0, 'f', 2).toStdString () : std::string {})
                << (m_nbmNtp && m_nbmNtp->valid () ? QStringLiteral (", NTP %1 s").arg (m_nbmNtp->offsetSeconds (), 0, 'f', 3).toStdString () : std::string {}));
      statusBar ()->showMessage (after != 0. ? tr ("Clock correction %1 s: NBMODES now uses PC time %2 s").arg (after, 0, 'f', 2).arg (-after, 0, 'f', 2)
                                             : tr ("Clock correction removed: NBMODES uses the PC time as it is"), 5000);
      if (showPopup && after != 0. && m_nbmClockPopup)
        {
          QString const title = total > 0 ? tr ("PC clock ahead %1 s: corrected %2 s").arg (QString::number (total, 'f', 2), sec (after))
                                          : tr ("PC clock behind %1 s: corrected %2 s").arg (QString::number (-total, 'f', 2), sec (after));
          QString detail = m_nbmClockSrcText + ' ' + tr ("From now on NBMODES uses PC time %1 s to receive, transmit and timestamp the decodes; the Windows clock is not changed.").arg (sec (-after));
          if (std::fabs (goal - after) >= 0.01)
            detail += ' ' + tr ("The correction goes on in small steps, one per period, up to %1 s.").arg (sec (goal));
          if (std::fabs (total) > cf::kMaxCorrection + 0.005)
            detail += ' ' + tr ("NBMODES corrects at most ±3 s.") + ' ' + nbmClockWindowsHowTo ();
          m_nbmClockPopup->setAutoFix (m_settings->value (kAuto, true).toBool ());
          m_nbmClockPopup->setUndoVisible (true);
          m_nbmClockPopup->setDetailTip (QString {});
          m_nbmClockPopup->showApplied (title, detail);
          m_nbmClockPopupWarn = false;
        }
    }
  m_nbmClockHidden = 1e9;
  if (m_nbmClockUndoing)
    {
      // «Togli» appena applicato: l'avviso per la misura di adesso non torna subito, e il popup dice cosa e' successo
      m_nbmClockUndoing = false;
      nbmClockFixRefresh ();
      m_nbmClockHidden = m_nbmClockSuggest;
      if (m_nbmClockPopup)
        {
          m_nbmClockPopup->setUndoVisible (false);
          m_nbmClockPopup->setDetailTip (QString {});
          m_nbmClockPopup->showApplied (tr ("Clock correction removed"),
                                        m_nbmClockUndoTurnedOffAuto
                                        ? tr ("NBMODES uses the PC time as it is. Automatic correction is off: turn it on again below or with a right click on the NTP offset.")
                                        : tr ("NBMODES uses the PC time as it is."));
          m_nbmClockPopupWarn = false;
        }
      return;
    }
  if (after == 0. && m_nbmClockPopup && !m_nbmClockPopupWarn) m_nbmClockPopup->hide ();
  nbmClockFixRefresh ();
}

// IC8TEM (17/12): istruzioni brevi per rimettere a posto l'ora di Windows (oltre ±3 s NBMODES non arriva)
QString MainWindow::nbmClockWindowsHowTo () const
{
  return tr ("Fix the Windows time: Settings › Date & time › Sync now (on Windows 7: Date and Time › Internet Time › Update now).");
}

// Avvio (dalla disposizione della finestra, 4 s dopo): popup e collegamenti con NTP
void MainWindow::nbmClockStart ()
{
  if (m_nbmClockStarted) return;
  auto * p = new nbm::ClockPopup {this};
  m_nbmClockPopup = p;
  connect (p, &nbm::ClockPopup::fixClicked, this, [this] {
      m_nbmClockUndoing = false;   // un «Togli» ancora in attesa lo sostituisce questa correzione
      nbmClockQueue (m_nbmClockSuggest, m_nbmClockTotal, QStringLiteral ("a mano"), false);
      if (m_nbmClockQueued && m_nbmClockPopup)
        {
          m_nbmClockPopup->showApplied (tr ("Clock correction %1 s").arg (sec (m_nbmClockQueuedValue)),
                                        tr ("It starts at the beginning of the next period (never while transmitting)."));
          m_nbmClockPopupWarn = false;
        }
    });
  connect (p, &nbm::ClockPopup::undoClicked, this, [this] {nbmClockUndo ();});
  connect (p, &nbm::ClockPopup::closedByUser, this, [this] {
      if (m_nbmClockPopupWarn) m_nbmClockHidden = m_nbmClockSuggest;   // riappare solo se la misura cambia
    });
  connect (p, &nbm::ClockPopup::autoFixChanged, this, [this] (bool on) {
      m_settings->setValue (kAuto, on);
      LOG_INFO ("OROLOGIO: correzione automatica " << (on ? "accesa" : "spenta") << " (popup)");
      if (!on && m_nbmClockQueuedAuto) m_nbmClockQueued = false;
      nbmClockFixRefresh ();
    });
  if (m_nbmNtp)
    {
      connect (m_nbmNtp, &nbm::NtpCheck::measured, this, [this] {nbmClockFixRefresh ();});
      connect (m_nbmNtp, &nbm::NtpCheck::failed, this, [this] {nbmClockFixRefresh ();});
    }
  m_nbmClockStarted = true;
  LOG_INFO ("OROLOGIO: avvio, correzione automatica " << (m_settings->value (kAuto, true).toBool () ? "accesa" : "spenta"));
  nbmClockFixRefresh ();
}

// «Togli»: si torna all'ora del PC, come ogni cambio solo all'inizio del periodo e mai in TX. Con la correzione
// automatica accesa la si spegne subito, altrimenti ripartirebbe al periodo dopo.
void MainWindow::nbmClockUndo ()
{
  bool const wasAuto = m_settings->value (kAuto, true).toBool ();
  if (wasAuto) m_settings->setValue (kAuto, false);
  m_nbmClockQueued = false;
  m_nbmClockUndoTurnedOffAuto = wasAuto;
  LOG_INFO ("OROLOGIO: correzione da togliere a mano" << (wasAuto ? ", correzione automatica spenta" : ""));
  if (nbm::clockfix::correctionSeconds () == 0.)
    {
      if (m_nbmClockPopup) m_nbmClockPopup->hide ();
      return;
    }
  m_nbmClockUndoing = true;
  nbmClockQueue (0., 0., QStringLiteral ("tolta a mano"), false);
  if (m_nbmClockQueued && m_nbmClockPopup)
    {
      m_nbmClockPopup->setUndoVisible (false);
      m_nbmClockPopup->showApplied (tr ("Clock correction removed at the beginning of the next period"),
                                    wasAuto ? tr ("Automatic correction is off: turn it on again below or with a right click on the NTP offset.")
                                            : QString {});
      m_nbmClockPopupWarn = false;
    }
}

// tasto destro sullo scarto NTP della barra di stato
void MainWindow::nbmClockMenu (QWidget * at, QPoint const& pos)
{
  namespace cf = nbm::clockfix;
  QMenu menu {at};
  auto * autoFix = menu.addAction (tr ("Correct automatically"));
  autoFix->setObjectName ("nbmActClockAuto");
  autoFix->setCheckable (true);
  autoFix->setChecked (m_settings->value (kAuto, true).toBool ());
  QAction * undo = nullptr;
  if (cf::correctionSeconds () != 0.)
    {
      undo = menu.addAction (tr ("Remove correction (%1 s)").arg (sec (cf::correctionSeconds ())));
      undo->setObjectName ("nbmActClockUndo");
    }
  menu.addSeparator ();
  auto * server = menu.addAction (tr ("NTP server..."));
  server->setObjectName ("nbmActClockServer");
  auto * chosen = menu.exec (at->mapToGlobal (pos));
  if (!chosen) return;
  if (chosen == autoFix)
    {
      m_settings->setValue (kAuto, autoFix->isChecked ());
      LOG_INFO ("OROLOGIO: correzione automatica " << (autoFix->isChecked () ? "accesa" : "spenta") << " (menu)");
      if (autoFix->isChecked ()) m_nbmClockHidden = 1e9;
      else if (m_nbmClockQueuedAuto) m_nbmClockQueued = false;
      if (m_nbmClockPopup) m_nbmClockPopup->setAutoFix (autoFix->isChecked ());
      nbmClockFixRefresh ();
    }
  else if (chosen == undo)
    nbmClockUndo ();
  else if (chosen == server && m_nbmNtp)
    {
      bool ok {false};
      auto const srv = QInputDialog::getText (this, tr ("NTP server"), tr ("NTP server to compare the PC clock with:"),
                                              QLineEdit::Normal, m_nbmNtp->server (), &ok).trimmed ();
      if (!ok || srv.isEmpty ()) return;
      m_settings->setValue ("NBM/NtpServer", srv);
      LOG_INFO ("OROLOGIO: server NTP " << srv.toStdString ());
      m_nbmNtp->setServer (srv);
      m_nbmNtp->query ();
    }
}
