// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (8/12, voce 23 = #12): riconoscitore MS a priori nella finestra principale. Ogni riga dei modi MS che
// passa da nbmFastDecodeLine (MSK144 di WSJT-X e di MSHV, display MS, secondo canale SDR) si confronta con i
// nominativi candidati, nell'ordine scelto da IC8TEM: DX del QSO in corso (e il mio nominativo, gli slot di Multi
// Answer), poi gli attivi su PSKReporter, poi CALL3.TXT locale. I pezzi di testo dei modi a caratteri si completano
// col candidato («?IC8TEM»); la riga sospetta si mostra in grigio con «?» e non comanda l'auto-sequenza ne' va a
// PSKReporter. Il gate impara in linea e tiene i pesi in MS-priori-appreso.txt nella cartella dati (cancellarlo
// li azzera). Ogni decisione nel registro dettagliato (righe "MS a priori").
#include "mainwindow.h"
#include "ui_mainwindow.h"
#include "Logger.hpp"
#include "Decoder/decodedtext.h"
#include "widgets/NbmMsPriori.hpp"
#include "widgets/NbmMshvEngine.hpp"
#include "widgets/NbmApBenchmark.hpp"
#include "widgets/NbmPskHeard.hpp"
#include "widgets/NbmPskValidate.hpp"

#include <QApplication>
#include <QDateTime>
#include <QFile>
#include <QFileInfo>
#include <QPointer>
#include <QSaveFile>
#include <QtConcurrent/QtConcurrentRun>

namespace
{
  QString learnedPath (QDir const& dir) {return dir.absoluteFilePath (QStringLiteral ("MS-priori-appreso.txt"));}
}

// voce 905: testo FSK441 senza niente di riconoscibile (riga sommata ★)
bool MainWindow::nbmMsNothingRecognised (QString const& text) const
{
  return nbm::msNothingRecognised (text, {m_config.my_callsign (), ui->dxCallEntry->text ().trimmed ()});
}

nbm::MsVerdict MainWindow::nbmMsPrioriJudge (DecodedText const& dt, QString const& mode, char source)
{
  if (nbm::msFamilyOf (mode) == nbm::MsFamily::None) return {};
  auto const dataDir = m_config.writeable_data_dir ();
  if (!m_nbmMsPriori)
    {
      m_nbmMsPriori = std::make_shared<nbm::MsPrioriCore> ();
      QFile f {learnedPath (dataDir)};
      if (f.open (QIODevice::ReadOnly | QIODevice::Text))
        {
          bool const ok = m_nbmMsPriori->gate ().load (QString::fromUtf8 (f.readAll ()));
          LOG_INFO ("MS a priori: pesi appresi " << (ok ? "letti da " : "non validi, si riparte da quelli di serie: ")
                    << QDir::toNativeSeparators (f.fileName ()).toStdString ());
        }
      m_nbmMsPrioriSaved = m_nbmMsPriori->gate ().updates (nbm::MsFamily::Msk) + m_nbmMsPriori->gate ().updates (nbm::MsFamily::Text);
    }
  auto& core = *m_nbmMsPriori;
  // IC8TEM-Claude (12/12, voce 390 D1, IC8TEM: «C1 C2 C3 C4 D1 D3»): l'indice di CALL3.TXT (1,27 milioni di
  // nominativi, circa 20 MB) restava in memoria per tutta la sessione anche dopo il ritorno a FT8. Ora si libera
  // dopo 10 minuti fuori dai modi MS e senza righe MS (anche quelle del secondo canale SDR contano come uso); i pesi appresi
  // restano in memoria, quindi non serve salvarli. Alla prima riga MS dopo si reindicizza nel thread a parte
  // (qualche secondo, intanto valgono DX del QSO e PSKReporter come al primo avvio).
  m_nbmMsPrioriUsed.start ();
  if (!m_nbmMsPrioriFree)
    {
      m_nbmMsPrioriFree = new QTimer {this};
      m_nbmMsPrioriFree->setInterval (60 * 1000);
      connect (m_nbmMsPrioriFree, &QTimer::timeout, this, [this] {
          // revisione: in un modo MS l'indice resta anche se i ping mancano da piu' di 10 minuti (il primo ping
          // dopo il silenzio deve trovare CALL3); si conta solo il tempo passato fuori dai modi MS
          if (nbm::msFamilyOf (m_nbmFastModeLabel.isEmpty () ? m_mode : m_nbmFastModeLabel) != nbm::MsFamily::None)
            m_nbmMsPrioriUsed.start ();
          // revisione 12/12 sera: doppio ascolto (radio in FT8, secondo canale SDR in MSK144/FSK441) = in uso anche
          // fra un ping e l'altro, se no di notte l'indice si liberava e si rifaceva a ogni ping raro del secondo canale
          if (m_nbmMshv2 && nbm::msFamilyOf (m_nbmMshv2->mode ()) != nbm::MsFamily::None) m_nbmMsPrioriUsed.start ();
          if (!m_nbmMsPriori || m_nbmMsPrioriUsed.elapsed () < 10 * 60 * 1000) return;
          m_nbmMsPrioriFree->stop ();
          int const count = m_nbmMsPriori->call3Count ();
          m_nbmMsPriori->setCall3 (nullptr);
          m_nbmMsPrioriCall3Time = QDateTime {};   // alla prossima riga MS si rifa' l'indice
          if (count) LOG_INFO ("MS a priori: indice di CALL3.TXT liberato (" << count << " nominativi), 10 minuti senza righe MS");
        });
    }
  if (!m_nbmMsPrioriFree->isActive ()) m_nbmMsPrioriFree->start ();

  // CALL3.TXT (1,3 milioni di nominativi): si indicizza in un thread a parte, la prima volta e quando il file cambia
  // (aggiornamento dalle fonti in rete). Finche' non e' pronto vale l'indice precedente (o nessuno)
  QFileInfo const call3 {dataDir.absoluteFilePath (QStringLiteral ("CALL3.TXT"))};
  if (call3.exists () && call3.lastModified () != m_nbmMsPrioriCall3Time)
    {
      m_nbmMsPrioriCall3Time = call3.lastModified ();
      QString const path = call3.absoluteFilePath ();
      std::weak_ptr<nbm::MsPrioriCore> weak = m_nbmMsPriori;
      QPointer<MainWindow> self {this};
      (void) QtConcurrent::run ([path, weak, self] {
          qint64 const t0 = QDateTime::currentMSecsSinceEpoch ();
          QFile f {path};
          if (!f.open (QIODevice::ReadOnly)) return;
          auto index = std::make_shared<nbm::MsCall3Index const> (nbm::MsCall3Index::fromText (f.readAll ()));
          qint64 const ms = QDateTime::currentMSecsSinceEpoch () - t0;
          QMetaObject::invokeMethod (qApp, [index, weak, self, ms] {
              auto core = weak.lock ();
              if (!self || !core) return;
              core->setCall3 (index);
              LOG_INFO ("MS a priori: CALL3.TXT indicizzato, " << index->size () << " nominativi in " << ms << " ms");
            }, Qt::QueuedConnection);
        });
    }

  core.setMyCall (m_config.my_callsign ());
  QStringList qso {m_hisCall, ui->dxCallEntry->text ().trimmed ()};
  if (!m_nbmMaTarget.isEmpty ()) qso << m_nbmMaTarget;
  for (auto const& sl : m_nbmMaSlots)
    if (!sl.call.isEmpty ()) qso << sl.call;
  core.setQsoCalls (qso);
  QSet<QString> psk = nbm::pskValidated ();
  psk.unite (nbm::pskHeardMe ());
  if (m_nbmApf) psk.unite (m_nbmApf->core ().activeCalls ());
  core.setPskActive (psk);

  nbm::MsPrioriInput in;
  in.mode = mode;
  in.utc = dt.string ().left (6).trimmed ();
  in.message = dt.message ();
  in.snr = dt.snr ();
  in.source = source;
  auto const v = core.judge (in, QDateTime::currentMSecsSinceEpoch ());
  if (v.doubtful || !v.guesses.isEmpty ())
    LOG_INFO ("MS a priori, " << mode << ": " << (v.doubtful ? "DUBBIA (grigia, niente auto-sequenza ne' PSKReporter) " : "")
              << v.reason << " | " << dt.string ().trimmed ());

  // pesi appresi: si salvano ogni 20 aggiornamenti (niente da fare all'uscita del programma)
  int const n = core.gate ().updates (nbm::MsFamily::Msk) + core.gate ().updates (nbm::MsFamily::Text);
  if (n - m_nbmMsPrioriSaved >= 20)
    {
      QSaveFile f {learnedPath (dataDir)};
      if (f.open (QIODevice::WriteOnly | QIODevice::Text))
        {
          f.write (core.gate ().save ().toUtf8 ());
          if (f.commit ())
            {
              m_nbmMsPrioriSaved = n;
              LOG_INFO ("MS a priori: pesi appresi salvati (" << n << " aggiornamenti, " << core.learnedTrue ()
                        << " righe confermate e " << core.learnedFalse () << " non confermate in questa sessione)");
            }
        }
    }
  return v;
}
