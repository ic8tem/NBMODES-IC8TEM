// IC8TEM-Claude (10/12, voce 117): SuperFox riconosciuto anche in FT8 normale.
// In FT8 normale il decoder fa una prova SuperFox nei periodi pari (bit 25 di nexp_decode, lib/nbm_sfprobe.f90) e
// scrive le righe in nbm_superfox.txt. Qui: la casella nel menu Modo, la lettura del file a fine decodifica, le righe
// marcate «SuperFox» in Attivita' di banda (mai come messaggi FT8: un doppio clic chiamerebbe il Fox in FT8),
// l'Hound automatico della voce 7 (riconosce il SuperFox in due periodi e passa in Hound SuperFox) e il doppio
// clic sulla riga, che passa in Hound SuperFox a mano. Il TX non si accende mai da qui.
#include "mainwindow.h"
#include "ui_mainwindow.h"
#include "Logger.hpp"
#include "Configuration.hpp"
#include "NbmResources.hpp"
#include "NbmAddressedToMe.hpp"
#include "NbmJtdxHighlight.hpp"   // voce 441: evidenza anche sulle righe SuperFox
#include "Radio.hpp"
#include "logbook/AD1CCty.hpp"

#include <QAction>
#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QMenu>
#include <QMenuBar>
#include <QSettings>
#include <QTextStream>

namespace
{
  QString const superFoxMark {QStringLiteral ("SuperFox")};   // inizio delle righe in Attivita' di banda

  // numero del periodo FT8 (secondi UTC / 15) dell'ora HHMMSS della riga: l'ora piu' vicina ad adesso
  qint64 periodOfUtc (QString const& hhmmss, int trPeriod)
  {
    auto const now = QDateTime::currentDateTimeUtc ();
    auto const t = QTime::fromString (hhmmss, QStringLiteral ("hhmmss"));
    if (!t.isValid ()) return now.toSecsSinceEpoch () / trPeriod;
    QDateTime at {now.date (), t, Qt::UTC};
    if (at.secsTo (now) < -12 * 3600) at = at.addDays (-1);
    else if (at.secsTo (now) > 12 * 3600) at = at.addDays (1);
    return at.toSecsSinceEpoch () / trPeriod;
  }
}

void MainWindow::nbmSuperFoxSetup ()
{
  m_nbmSuperFoxAct = new QAction {tr ("Recognize SuperFox in normal FT8"), this};
  m_nbmSuperFoxAct->setObjectName (QStringLiteral ("nbmActSuperFoxProbe"));
  m_nbmSuperFoxAct->setCheckable (true);
  // costa una decodifica in piu' ogni 30 s: accesa di serie solo sui PC con almeno 4 nuclei (PC vecchi: spenta)
  m_nbmSuperFoxAct->setChecked (m_settings->value ("NBM/SuperFoxProbe", nbm::cpuCount () >= 4).toBool ());
  m_nbmSuperFoxAct->setToolTip (tr ("In normal FT8 also try the SuperFox decoder in the first (even) periods. "
                                    "SuperFox messages are shown in Band Activity marked «SuperFox» and are never "
                                    "answered in FT8: double-click one to switch to Hound (SuperFox), or let the "
                                    "automatic Hound do it. Uses some more CPU every 30 seconds."));
  connect (m_nbmSuperFoxAct, &QAction::toggled, this, [this] (bool on) {
      m_settings->setValue ("NBM/SuperFoxProbe", on);
    });
  QMenu * menu {nullptr};
  for (auto * m : menuBar ()->findChildren<QMenu *> ())
    if (m_nbmHoundAutoAct && m->actions ().contains (m_nbmHoundAutoAct)) {menu = m; break;}
  if (menu) menu->addAction (m_nbmSuperFoxAct);
  else menuBar ()->addAction (m_nbmSuperFoxAct);
  // un file di una sessione precedente non deve comparire alla prima decodifica
  QFile::remove (m_config.temp_dir ().absoluteFilePath (QStringLiteral ("nbm_superfox.txt")));
}

bool MainWindow::nbmSuperFoxProbeWanted () const
{
  return m_nbmSuperFoxAct && m_nbmSuperFoxAct->isChecked () && m_mode == "FT8" && m_specOp == SpecOp::NONE;
}

void MainWindow::nbmSuperFoxSetMode (bool superFox)
{
  if (m_config.superFox () != superFox) m_config.toggle_SF ();
}

void MainWindow::nbmSuperFoxProbeRead ()
{
  QFile f {m_config.temp_dir ().absoluteFilePath (QStringLiteral ("nbm_superfox.txt"))};
  if (!f.exists ()) return;
  QStringList lines;
  if (f.open (QIODevice::ReadOnly | QIODevice::Text))
    {
      QTextStream in {&f};
      while (!in.atEnd ()) lines << in.readLine ();
      f.close ();
    }
  f.remove ();   // ogni prova riscrive il file: una riga si legge una volta sola
  if (m_mode != "FT8" || m_specOp != SpecOp::NONE) return;

  bool const dark = ui->actionUse_Dark_Style->isChecked ();
  QColor const bg {dark ? QStringLiteral ("#4a3f00") : QStringLiteral ("#fff6c8")};
  QColor const fg {dark ? QStringLiteral ("#ffe680") : QStringLiteral ("#3a3000")};
  int const trPeriod = m_TRperiod > 0 ? int (m_TRperiod) : 15;
  QString heard;
  for (auto const& raw : lines)
    {
      auto const l = HoundAuto::Tracker::parseSuperFoxLine (raw);
      if (!l.valid) continue;
      auto const fox = HoundAuto::Tracker::superFoxCall (l.message);
      if (!fox.isEmpty () && heard.isEmpty ()) heard = fox;
      if (l.message.startsWith (QLatin1String ("$VERIFY$")))
        {
          LOG_INFO ("SuperFox in FT8 normale: firma " << l.message.toStdString ());
        }
      else
        {
          // «SuperFox 123000 -12  CQ KH1Z AJ10»: ora, SNR e messaggio, senza la colonna della frequenza FT8
          bool const toMe = nbm::addressedToMe (l.message, m_config.my_callsign ());   // voce 442: rosso se mi chiama
          if (toMe) ui->decodedTextBrowser->nbmMarkNextRowToMe ();
          // voce 441 (IC8TEM: «In tutte le viste»): le righe SuperFox non passano da displayDecodedText. Evidenziata se
          // un nominativo o un locatore del messaggio e' nelle liste, o se il paese della SuperFox lo e'
          else if (nbm::jtdxHighlight ().any ())
            {
              auto const& hl = nbm::jtdxHighlight ();
              bool hit = false;
              // revisione: un locatore si confronta solo come locatore, RR73/RRR/73 mai (con la voce R* o A* la riga
              // «HOUND KH1Z RR73» o «CQ KH1Z AJ10» si sarebbe evidenziata)
              static QRegularExpression const ack {"^(RR73|RRR|73)$"};
              for (auto const& w : l.message.split (QLatin1Char {' '}, Qt::SkipEmptyParts))
                {
                  bool const isGrid = w.contains (Radio::decoded_grid_pattern ());
                  if ((isGrid && hl.matchesGrid (w)) || (!isGrid && !w.contains (ack) && hl.matchesCall (w)))
                    {
                      hit = true;
                      break;
                    }
                }
              if (!hit && !fox.isEmpty () && m_logBook.countries ())
                {
                  auto const rec = m_logBook.countries ()->lookup (fox);
                  hit = hl.matchesCountry (rec.dxcc.name, rec.dxcc.primary_prefix, rec.dxcc.abbreviated_name)
                     || (!rec.wae.name.isEmpty ()
                         && hl.matchesCountry (rec.wae.name, rec.wae.primary_prefix, rec.wae.abbreviated_name));
                }
              if (hit) ui->decodedTextBrowser->nbmHighlightNextRow (hl.color);
            }
          ui->decodedTextBrowser->insertText (QStringLiteral ("%1 %2 %3  %4").arg (superFoxMark, l.utc)
                                              .arg (l.snr, 3).arg (l.message), toMe ? nbm::toMeBackground () : bg,
                                              toMe ? QColor {Qt::black} : fg);
          LOG_INFO ("SuperFox in FT8 normale: " << raw.toStdString ());
        }
      if (!m_diskData && m_nbmHoundAutoDemoPeriod < 0)
        {
          HoundAuto::Decode d {l.message, 750 + l.offset, periodOfUtc (l.utc, trPeriod)};
          d.superFox = true;
          auto const action = m_nbmHoundAuto.observe (d, nbmHoundAutoContext ());
          nbmHoundAutoApply (action, d.period);
          if (m_specOp != SpecOp::NONE) return;   // passati in Hound SuperFox: le altre righe le dara' il decoder
        }
    }
  if (heard.isEmpty ()) return;
  // l'Hound automatico non e' partito (spento, TX acceso, altro QSO, primo periodo): si propone il passaggio
  auto const base = HoundAuto::Tracker::baseCall (heard);
  if (base != m_nbmSuperFoxHinted)
    {
      m_nbmSuperFoxHinted = base;
      showStatusMessage (tr ("SuperFox %1 heard in normal FT8: double-click its «SuperFox» line to switch to "
                             "Hound (SuperFox). TX stays off.").arg (heard));
    }
}

bool MainWindow::nbmSuperFoxLineClicked (QString const& line)
{
  auto const t = line.trimmed ();
  if (!t.startsWith (superFoxMark + ' ')) return false;
  // «SuperFox HHMMSS snr  messaggio»
  auto const w = t.split (' ', Qt::SkipEmptyParts);
  QString const message = w.mid (3).join (' ');
  auto const fox = HoundAuto::Tracker::superFoxCall (message);
  if (m_mode != "FT8" || m_specOp != SpecOp::NONE) return true;   // gia' in Hound (o altro modo): niente da fare
  if (fox.isEmpty ())
    {
      showStatusRefusal (tr ("SuperFox free text: nothing to answer."));
      return true;
    }
  if (m_auto) auto_tx_mode (false);   // mai TX in FT8 verso un SuperFox
  m_nbmHoundAutoSaved.txFreq = ui->TxFreqSpinBox->value ();
  m_nbmHoundAutoSaved.rxFreq = ui->RxFreqSpinBox->value ();
  m_nbmHoundAutoSaved.hold = ui->cbHoldTxFreq->isChecked ();
  m_nbmHoundAutoSaved.superFox = m_config.superFox ();
  m_nbmHoundAutoSaved.saved = false;   // passaggio a mano: il ritorno lo decide l'operatore
  m_nbmHoundAutoBusy = true;
  nbmSuperFoxSetMode (true);
  ui->houndButton->setChecked (true);
  nbmHoundFreqFoxHere ();   // voce 817
  configureHound (true, ModeEntry::RetunePolicy::Preserve);
  ui->RxFreqSpinBox->setValue (750);
  ui->dxCallEntry->setText (fox);
  m_nbmHoundAutoBusy = false;
  showStatusMessage (tr ("Hound (SuperFox) for %1. TX stays off: enable it to call the Fox.").arg (fox));
  LOG_INFO ("SuperFox: passaggio a mano in Hound SuperFox per " << fox.toStdString ());
  return true;
}
