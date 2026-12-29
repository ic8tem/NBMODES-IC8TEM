// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (29/12, voce 824, IC8TEM: «Tutte e due»): apertura della finestra «LiveCQ» e doppio clic su una riga. La lettura del
// sito sta in Network/NbmLiveCqRead, la finestra in NbmLiveCqWindow; qui solo cio' che tocca MainWindow.
#include "mainwindow.h"
#include "ui_mainwindow.h"

#include "Logger.hpp"
#include "Network/NbmLiveCqRead.hpp"
#include "revision_utils.hpp"
#include "widgets/NbmLiveCqWindow.hpp"

void MainWindow::nbmLiveCqWindow ()
{
  if (auto * w = nbm::LiveCqWindow::find (this))
    {
      w->show ();
      w->raise ();
      w->activateWindow ();
      return;
    }
  // il lettore resta anche a finestra chiusa (fermo): cosi' chiudere e riaprire non fa domande piu' fitte di una al minuto
  if (!m_nbmLiveCqReader)
    {
      m_nbmLiveCqReader = new nbm::livecq::Reader {http_user_agent ().toUtf8 (),
          [this] (QNetworkRequest const& request) {return m_network_manager.get (request);},
          [this] {return quint64 (m_operatingFrequency.rx ());},
          [this] {return decoderBusy () || m_transmitting;},
          nbm::livecq::Reader::Limits {}, this};
      connect (m_nbmLiveCqReader, &nbm::livecq::Reader::failed, this, [] (QString const& reason) {
          LOG_INFO ("LiveCQ: lettura non riuscita (" << reason.toStdString () << "), riprovo sempre piu' di rado");
        });
      connect (m_nbmLiveCqReader, &nbm::livecq::Reader::recovered, this, [] {LOG_INFO ("LiveCQ: lettura di nuovo a posto");});
    }
  auto * w = new nbm::LiveCqWindow {m_nbmLiveCqReader, m_settings, this};
  // doppio clic: come la finestra Telnet cluster (voce 459), mai la TX. Il modo e il periodo restano quelli dell'operatore
  connect (w, &nbm::LiveCqWindow::activated, this, [this] (nbm::livecq::Report const& r) {
      auto const what = r.call + QStringLiteral (" %1 MHz").arg (r.dialHz / 1.e6, 0, 'f', 3);
      LOG_INFO ("LiveCQ: doppio clic su " << what.toStdString ());
      nbmSpotQsy (QStringLiteral ("LiveCQ"), what, [this, r] {
          if (!requestNominalFrequencyChange (Frequency (r.dialHz), FrequencyRequestOrigin::User))
            {
              LOG_INFO ("LiveCQ: QSY verso " << r.call.toStdString () << " rifiutato, nominativo non cambiato");
              return;
            }
          ui->dxCallEntry->setText (r.call);
          if (!r.grid.isEmpty ()) ui->dxGridEntry->setText (r.grid);
          genStdMsgs (m_rpt);
        });
    });
  LOG_INFO ("LiveCQ: finestra aperta");
  w->show ();
}
