// NBMODES-IC8TEM - comportamenti anomali, quarto giro (GPLv3)
// IC8TEM-Claude (18/12, voce 499): decisioni di IC8TEM del 18/12 mattina (docs/REQUISITI-IC8TEM.md, «Comportamenti
// anomali, quarto giro»). Le decisioni stanno in funzioni pure (widgets/Nbm*.hpp), provate dai test_nbm_* della voce.
#include "Logger.hpp"
#include "mainwindow.h"
#include "ui_mainwindow.h"
#include "Configuration.hpp"
#include "models/Bands.hpp"

#include <functional>
#include <memory>

#include <QCoreApplication>
#include <QDateTime>
#include <QFileInfo>
#include <QPointer>
#include <QStandardPaths>
#include <QSerialPortInfo>
#include <QStringList>
#include <QTimer>

extern qint32 g_iptt;   // widgets/mainwindow.cpp: PTT acceso

#ifdef Q_OS_WIN
#include <QAbstractNativeEventFilter>
#include <QByteArray>
#include <windows.h>
#include <dbt.h>
#endif

namespace
{
#ifdef Q_OS_WIN
  // WM_DEVICECHANGE: Windows lo manda a ogni finestra di primo livello quando si attacca o si stacca un dispositivo
  // (DBT_DEVICEARRIVAL / DBT_DEVICEREMOVECOMPLETE per le porte COM, DBT_DEVNODES_CHANGED per tutto), da Windows 2000:
  // va bene per Windows 7. Il filtro guarda soltanto; la finestra principale fa un controllo dell'elenco delle porte
  // poco dopo (le copie dello stesso messaggio, una per finestra, diventano un controllo solo).
  class DeviceFilter final : public QAbstractNativeEventFilter
  {
  public:
    std::function<void ()> onChange;
    bool nativeEventFilter (QByteArray const& type, void * message, long *) override
    {
      if (type != "windows_generic_MSG" || !message || !onChange) return false;
      auto const * msg = static_cast<MSG const *> (message);
      if (msg->message != WM_DEVICECHANGE) return false;
      if (msg->wParam == DBT_DEVICEARRIVAL || msg->wParam == DBT_DEVICEREMOVECOMPLETE
          || msg->wParam == DBT_DEVNODES_CHANGED)
        onChange ();
      return false;
    }
  };
#endif
}

// IC8TEM-Claude (18/12, voce 499, IC8TEM: «Riconnette da solo»): porta COM del CAT che sparisce (cavo USB-seriale
// staccato) e ricompare. Vedi widgets/NbmCatPortWatch.hpp. In pratica:
//  - porta sparita col CAT aperto (messaggio di Windows, o guasto di Hamlib): CAT chiuso come per un guasto, TX ferma
//    e «Abilita TX» spento, Multi Answer e Caccia non la riaccendono; niente tentativi d'apertura a vuoto;
//  - finche' manca: un controllo dell'elenco delle porte ogni 5 s (e subito ai messaggi di Windows);
//  - ricompare: dopo 1,5 s (il driver USB si assesta) riparte la riconnessione della voce 31, che riapre il CAT e
//    toglie l'avviso quando la radio risponde. La TX la riaccende l'operatore.
// Costo: nessuno a porta presente (niente controlli a tempo); l'elenco delle porte si legge solo ai messaggi di
// Windows dei dispositivi e, a porta mancante, ogni 5 s.
void MainWindow::nbmCatPortSetup ()
{
  m_nbmCatPortPoll.setInterval (int (nbm::catport::kPollMs));
  connect (&m_nbmCatPortPoll, &QTimer::timeout, this, [this] {nbmCatPortCheck ("controllo ogni 5 s");});
  m_nbmCatPortSettle.setSingleShot (true);
  m_nbmCatPortSettle.setInterval (700);
  connect (&m_nbmCatPortSettle, &QTimer::timeout, this, [this] {nbmCatPortCheck ("dispositivi di Windows cambiati");});
#ifdef Q_OS_WIN
  static DeviceFilter filter;
  static bool installed = false;
  QPointer<MainWindow> self {this};
  // una sola finestra principale per volta (cambio di configurazione: quella nuova sostituisce la vecchia)
  filter.onChange = [self] {if (self && !self->m_nbmCatPortSettle.isActive ()) self->m_nbmCatPortSettle.start ();};
  if (!installed)
    if (auto * app = QCoreApplication::instance ())
      {
        app->installNativeEventFilter (&filter);
        installed = true;
      }
#endif
}

bool MainWindow::nbmCatPortPresent (QString const& port) const
{
  QString const want = nbm::catport::normalized (port);
  // Linux e macOS: il percorso (anche /dev/serial/by-id/...) c'e' o non c'e'
  if (want.startsWith (QLatin1Char ('/'))) return QFileInfo::exists (want);
  QStringList names;
  for (auto const& info : QSerialPortInfo::availablePorts ())
    names << info.portName () << info.systemLocation ();
  return nbm::catport::listed (names, port);
}

// why = da dove arriva il controllo (registro); failing = chiamata dal guasto del CAT (rigFailure). Vero se la porta
// manca: allora rigFailure non avvia i tentativi d'apertura della voce 31
bool MainWindow::nbmCatPortCheck (char const * why, bool failing)
{
  if (m_closing) return false;
  QString const port = m_config.cat_serial_port ();   // vuota: CAT non seriale, TCI, solo ascolto (voce 485)
  if (!nbm::catport::watchable (port))
    {
      // (il riquadro rosso «porta sparita» resta finche' l'operatore non lo chiude: per toglierlo da qui serve una
      // funzione in mainwindow_nbmlayout.cpp, che questa voce non tocca)
      if (m_nbmCatPort.missing ()) LOG_INFO ("CAT: porta da guardare tolta (radio cambiata o solo ascolto), fine attesa");
      m_nbmCatPort.reset ();
      m_nbmCatPortPoll.stop ();
      return false;
    }
  // con le Impostazioni aperte decide l'operatore (le riapplica lei); al guasto si guarda comunque
  if (inSettings && !failing) return m_nbmCatPort.missing ();
  qint64 const now = QDateTime::currentMSecsSinceEpoch ();
  bool const present = nbmCatPortPresent (port);
  bool const inUse = failing || m_config.is_transceiver_online () || m_nbmCatReconnect.retrying ();
  switch (m_nbmCatPort.check (now, port, present, inUse))
    {
    case nbm::catport::Act::Lost:
      {
        bool const txOn = m_auto || m_transmitting || m_tune;
        LOG_WARN ("CAT: la porta " << port.toStdString () << " della radio non c'e' piu' fra quelle del sistema ("
                  << why << "; cavo USB staccato o radio spenta?): CAT chiuso, "
                  << (txOn ? "TX fermata e «Abilita TX» spento" : "TX gia' spenta")
                  << ", nessun tentativo d'apertura finche' manca, controllo ogni 5 s");
        m_nbmHuntTxBlocked = m_nbmMaHalt = true;   // Multi Answer e Caccia non riaccendono la TX da sole
        m_nbmCatReconnect.reset ();                // niente aperture a vuoto (voce 31): ci pensa questo controllo
        QString const text = tr ("The radio's port %1 has disappeared (USB cable unplugged, or radio switched off?). "
                                 "NBMODES checks every 5 s and reconnects by itself as soon as the port is back; "
                                 "transmission stays off until you enable it again.").arg (port);
        if (!failing && m_config.is_transceiver_online ())
          {
            // CAT ancora aperto (Hamlib non ha ancora visto niente, o e' fermo nel driver): si chiude come per un
            // guasto, cosi' TX, Multi Answer, Caccia e beacon si fermano per la strada di sempre
            // (handle_transceiver_failure -> rigFailure, che qui trova la porta gia' segnata come mancante)
            m_config.cat_port_lost (tr ("The radio's port %1 has disappeared.").arg (port));
          }
        nbmShowError (tr ("Rig Control Error"), text);
        m_nbmCatPortPoll.start ();
        return true;
      }
    case nbm::catport::Act::Back:
      LOG_INFO ("CAT: la porta " << port.toStdString () << " e' tornata dopo "
                << m_nbmCatPort.lastDownMs () / 1000 << " s (" << why << "): CAT riaperto fra "
                << nbm::catport::kSettleMs / 1000.0 << " s, la TX resta spenta finche' non la riaccende l'operatore");
      m_nbmCatPortPoll.stop ();
      if (m_config.is_transceiver_online ()) return false;   // CAT gia' riaperto (Impostazioni): niente da fare
      // la riconnessione della voce 31 (nbmReconnectTick) riapre la radio, riprova se il driver non e' ancora pronto
      // e toglie l'avviso quando risponde (nbmCatReconnectDone)
      m_nbmCatReconnect.reset ();
      m_nbmCatReconnect.setSlowAfter (60000);
      m_nbmCatReconnect.failed (now, nbm::catport::kSettleMs);
      m_first_error = false;   // i guasti dei tentativi restano nella serie (niente secondo tentativo immediato)
      // nel riquadro rosso al posto di «porta sparita»; lo toglie nbmCatReconnectDone quando la radio risponde
      nbmShowError (tr ("Rig Control Error"),
                    tr ("The radio's port %1 is back: reconnecting. Transmission stays off until you enable it again.")
                    .arg (port));
      return false;
    case nbm::catport::Act::Nothing:
      break;
    }
  if (!m_nbmCatPort.missing ()) m_nbmCatPortPoll.stop ();
  return m_nbmCatPort.missing ();
}
