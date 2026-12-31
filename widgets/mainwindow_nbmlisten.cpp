// IC8TEM-Claude (16/12, voce 410, IC8TEM: «riorganizza la filtrazione: mantieni le opzioni attuali ma riorganizzi per
// tutte le gui la visualizzazione delle questioni di normal deep, nb2, zap etc..»; bozzetto approvato
// docs/bozzetti/Filtri-410-approvato): collega il blocco di ascolto e il pannello «Altro…» alle opzioni di sempre.
// Nessuna opzione nuova, nessun valore o chiave cambiati: dove un'opzione aveva gia' una casella o una voce di menu si
// usa quella; dove stava solo in un pulsante (motore sensibile, doppio ascolto, ZAP, NB2 dei ping...) qui c'e' la sua
// azione unica, la stessa per blocco, pannello e menu
#include "mainwindow.h"
#include "NbmMenuTips.hpp"
#include "ui_mainwindow.h"

#include <QAction>
#include <QCheckBox>
#include <QComboBox>
#include <QMenu>
#include <QPushButton>
#include <QSpinBox>
#include <QTimer>
#include <QToolButton>

#include "Logger.hpp"
#include "NbmApBenchmark.hpp"
#include "NbmListenBlock.hpp"
#include "NbmMskDecoders.hpp"
#include "NbmPingDisplay.hpp"
#include "lib/nbm_mscleaner.hpp"


namespace
{
  // tendina del pannello che ripete le voci esclusive di un menu (stessa azione: trigger)
  QComboBox * comboOfActions (QList<QAction *> const& actions, std::function<void ()> * sync)
  {
    auto * c = new QComboBox;
    QList<QPointer<QAction>> list;
    for (auto * a : actions)
      {
        list << a;
        QString const full = a->text ().remove ('&');
        c->addItem (full.section (QStringLiteral (" ("), 0, 0));   // il pannello deve stare in 1024 px
        c->setItemData (c->count () - 1, full, Qt::ToolTipRole);
      }
    QObject::connect (c, QOverload<int>::of (&QComboBox::activated), c, [list] (int i) {
        if (i >= 0 && i < list.size () && list[i] && !list[i]->isChecked ()) list[i]->trigger ();
      });
    *sync = [c, list] {
        int at = -1;
        for (int i = 0; i < list.size (); ++i) if (list[i] && list[i]->isChecked ()) at = i;
        QSignalBlocker k {c};
        c->setCurrentIndex (at);
      };
    return c;
  }
}

void MainWindow::nbmListenSetup ()
{
  // IC8TEM-Claude (30/12, voce 898, IC8TEM: «Sì, subito», per tutti): ogni OK delle Impostazioni scriveva «spento» anche a
  // chi non l'aveva mai toccato, quindi a chi aggiorna il secondo decoder FSK441 si accende una volta sola; poi vale la sua
  // scelta. All'avvio e non all'apertura del display MS: li' cancellava uno «spento» scelto prima nelle Impostazioni
  if (!m_settings->value ("NBM/Fsk441NOnce", false).toBool ())
    {
      m_settings->setValue ("NBM/Fsk441NOnce", true);
      m_settings->setValue ("NBM/Fsk441MotoreN", true);
    }
  if (m_nbmListen || !m_nbmMock) return;
  m_nbmListen = new nbm::listen::Hub {this};

  // azioni per le opzioni che stavano solo in un pulsante; si scrive l'impostazione solo su triggered (scelta
  // dell'operatore), cosi' nbmListenRefresh puo' riallineare la spunta senza riscrivere niente
  auto make = [this] (char const * name, QString const& text, QString const& tip, std::function<void (bool)> write) {
      auto * a = new QAction {text, this};
      a->setObjectName (QLatin1String {name});
      a->setCheckable (true);
      a->setToolTip (tip);
      connect (a, &QAction::triggered, this, [this, write] (bool on) {
          write (on);
          nbmListenRefresh ();
        });
      return a;
    };

  m_nbmSensAct = make ("nbmActSensitive", tr ("Sensitive engine (experimental)"),
                       tr ("FT4 · retries what the others missed, lines with «?»"), [this] (bool on) {
      m_settings->setValue ("NBM/SensitiveEngine", on);
      // IC8TEM-Claude (12/12, registro di IU1DOF): accendendolo si riparte da livello 0, se no con il livello gia' alto
      // (periodi lenti di prima) restava sospeso senza mai provare. Spegnendolo niente azzeramento (il carico puo' solo
      // calare) e niente cancelPendingFt8Decode: nbm_sens.cfg si rilegge quando la decodifica parte. Revisione (12/12):
      // solo dove il motore c'e'
      if (on && nbmSensWanted ())
        {
          m_nbmLoad.reset ();
          m_nbmLoadResetAtMs = QDateTime::currentMSecsSinceEpoch ();
        }
      nbmWriteDriftConfig ();
      LOG_INFO ("Ascolto: motore sensibile " << (on ? "acceso" : "spento"));
    });
  // IC8TEM-Claude (24/12, voce 746, IC8TEM: «Acceso sui PC veloci»): spunta sul motore = scelta a mano, vale sempre; questa voce
  // la toglie e torna a decidere il tempo misurato. Senza spunta resta il motore com'e' adesso
  m_nbmSensAutoAct = make ("nbmActSensitiveAuto", tr ("FT4 sensitive engine: automatic"),
                           tr ("On by itself when FT4 decodes finish quickly on this PC, off as soon as one arrives late. Ticking or unticking the sensitive engine yourself turns this off."),
                           [this] (bool on) {
      bool const now = m_nbmSensAct->isChecked ();
      if (on) m_settings->remove ("NBM/SensitiveEngine");
      else m_settings->setValue ("NBM/SensitiveEngine", now);
      LOG_INFO ("Ascolto: motore sensibile FT4 " << (on ? "automatico" : now ? "a mano, acceso" : "a mano, spento"));
    });
  // voce 439: le due aggiunte al multithread FT8, che stavano nella tendina «Decoder»
  m_nbmRc9Act = make ("nbmActRc9", tr ("JTDX rc9 front end (experimental)"),
                      tr ("FT8 multithread · JTDX 2.2.160-rc9 baseline and carrier removal"), [this] (bool on) {
      m_settings->setValue ("NBM/Rc9Engine", on);
      nbmWriteDriftConfig ();
      LOG_INFO ("Ascolto: parte rc9 di JTDX " << (on ? "accesa" : "spenta"));
    });
  m_nbmB8Act = make ("nbmActB8Extra", tr ("WSJT-X b8 in addition (experimental)"),
                     tr ("FT8 multithread · extra lines when decoding files; on air the late phase already runs b8"),
                     [this] (bool on) {
      m_settings->setValue ("NBM/B8Extra", on);
      nbmWriteDriftConfig ();
      LOG_INFO ("Ascolto: WSJT-X b8 in aggiunta " << (on ? "acceso (file da disco)" : "spento"));
    });
  m_nbmDualAct = make ("nbmActDualSdr", tr ("Dual listening SDR + radio"), tr ("doubles the load"), [this] (bool on) {
      auto const backend = m_settings->value ("NBM/Sdr/Backend", "file").toString ();
      if (on && backend == "file" && m_settings->value ("NBM/Sdr/Device").toString ().isEmpty ())
        {
          QTimer::singleShot (0, this, [this] {nbmSdrDialog ();});   // prima si sceglie l'SDR
          return;
        }
      m_settings->setValue ("NBM/Sdr/SameFreq", on);
      LOG_INFO ("Ascolto: doppio ascolto SDR + radio " << (on ? "acceso" : "spento"));
      nbmApplySdrConfig (true, on);
    });
  auto cleaning = [this] (char const * key, bool on) {
      m_settings->setValue (QLatin1String {key}, on);
      nbm_mscleaner_reset ();
      bool const zap = m_settings->value ("NBM/MsZap", false).toBool (), nb = m_settings->value ("NBM/MsNb", false).toBool ();
      if (m_nbmPing) m_nbmPing->setCleaning (zap, nb);
      LOG_INFO ("Ascolto: ZAP portanti " << (zap ? "acceso" : "spento") << ", NB2 dei ping " << (nb ? "acceso" : "spento"));
    };
  m_nbmZapAct = make ("nbmActMsZap", tr ("ZAP carriers (MSK144)"),
                      tr ("Fixed carriers (birdies, spurs) inside the audio band are found from the average spectrum "
                          "and removed with narrow notches before the decoder (MSK144)."),
                      [cleaning] (bool on) {cleaning ("NBM/MsZap", on);});
  m_nbmMsNbAct = make ("nbmActMsNb", tr ("NB2 that spares the pings (MSK144)"),
                       tr ("Only short impulses (up to about 8 ms) far above the noise are blanked; "
                           "a longer rise like a ping is left untouched (MSK144)."),
                       [cleaning] (bool on) {cleaning ("NBM/MsNb", on);});
  // IC8TEM-Claude (30/12, voce 907): spento di serie; da solo non fa niente, accende i due filtri qui sopra anche in FSK441
  m_nbmCleanFskAct = make ("nbmActMsCleanFsk", tr ("ZAP and NB2 also in FSK441"),
                           tr ("Off by default. When it is on, ZAP and NB2 (if they are on) also clean the audio of the FSK441 "
                               "decoders at the end of the period and on a click."), [this] (bool on) {
      m_settings->setValue ("NBM/MsCleanFsk441", on);
      LOG_INFO ("Ascolto: ZAP e NB2 anche in FSK441 " << (on ? "accesi" : "spenti"));
      nbmListenRefresh ();
    });
  m_nbmFskNAct = make ("nbmActFsk441N", tr ("FSK441: 2nd decoder (N)"),
                       tr ("Second FSK441 decoder (N), on by default"), [this] (bool on) {
      m_settings->setValue ("NBM/Fsk441MotoreN", on);
      if (m_nbmPing) m_nbmPing->applyFskEngineN (on);
      LOG_INFO ("Ascolto: secondo decoder FSK441 (N) " << (on ? "acceso" : "spento"));
    });
  m_nbmNoClicksAct = make ("nbmActFskNoClicks", tr ("No clicks (FSK441)"),
                           tr ("FSK441: pings shorter than about 25 ms with the same energy over the whole band and "
                               "without the 4 FSK441 tones (wideband clicks, e.g. a thermostat) are discarded before "
                               "decoding, in MSHV and in «N». A click with the mouse always decodes. Each one is "
                               "written in the verbose log as IMPULSO SCARTATO"), [this] (bool on) {
      m_settings->setValue ("NBM/Fsk441ScartoImpulsi", on);
      if (m_nbmPing) m_nbmPing->applyFskNoClicks (on);
    });
  m_nbmOnlyNewAct = make ("nbmActOnlyNew", tr ("Only new DXCC or grids on the band"),
                          tr ("With the filters on, only stations that are a new DXCC or a new grid on this band are shown: "
                              "with many countries worked it can hide almost everything"), [this] (bool on) {
      m_settings->setValue ("NBM/Filter/OnlyNew", on);
      m_nbmFilter.onlyNew = on;
      nbmClusterRefresh ();   // voce 600
      LOG_INFO ("Filtri: solo nuovi DXCC o quadrati sulla banda " << (on ? "acceso" : "spento"));
    });
  if (m_nbmApf)
    {
      m_nbmApfAct = make ("nbmActApFilter", tr ("Hold weak unconfirmed AP decodes"),
                          // voce 688: lo stesso fumetto della casella nella finestra Benchmark (prima un posto vecchio del menu)
                          QCoreApplication::translate ("nbm::ApBenchmark", "When on, an a-priori decode (a1…a9, q1…q3) is only written to ALL.TXT until its sender is "
                                                       "active on PSKReporter or the same message is decoded again; it is then shown with a mark "
                                                       "([PSK], [BIS]). Messages from the station you are in QSO with, addressed to you, are always shown at once."),
                          [this] (bool on) {m_nbmApf->setEnabled (on);});
      connect (m_nbmApf, &nbm::ApFilterService::settingsChanged, this, [this] {nbmListenRefresh ();});
      // IC8TEM-Claude (22/12, voce 567, IK0NHT): la casella della finestra Benchmark anche nel menu AP e in «Altro…»
      m_nbmApVhfAct = make ("nbmActApVhf", tr ("Also from 50 MHz up (6 m, 4 m, 2 m and above)"),
                            QCoreApplication::translate ("nbm::ApBenchmark", "Off by default: from 50 MHz up a-priori decodes are shown at once, as without the filter."),
                            [this] (bool on) {m_nbmApf->setVhf (on);});
    }
  auto * apParams = new QAction {tr ("AP parameters…"), this};
  apParams->setObjectName (QStringLiteral ("nbmActApParams"));
  connect (apParams, &QAction::triggered, this, [this] {nbmListenOpenPanel ();});

  // voci di menu che ripetono una casella della finestra (BP, CQ/73, SWL): stessa strada, nei due versi
  auto mirrorBox = [this] (char const * name, QString const& text, QAbstractButton * box) {
      auto * a = new QAction {text, this};
      a->setObjectName (QLatin1String {name});
      a->setCheckable (true);
      a->setChecked (box->isChecked ());
      a->setToolTip (box->toolTip ());
      connect (a, &QAction::toggled, box, [box] (bool on) {if (box->isChecked () != on) box->setChecked (on);});
      connect (box, &QAbstractButton::toggled, a, [a] (bool on) {if (a->isChecked () != on) a->setChecked (on);});
      return a;
    };
  mirrorBox ("nbmActBypass", tr ("Bypass"), ui->cbBypass);
  mirrorBox ("nbmActCqOnly", tr ("CQ/73"), ui->cbCQonly);   // voce 567: un nome solo
  mirrorBox ("nbmActSwl", tr ("MSK144: short messages of others (SWL)"), ui->cbSWL);
  // «gia' lavorati» e LoTW: voci nuove in «Righe da mostrare»; le azioni di WSJT-X restano dov'erano
  auto mirrorAction = [this] (char const * name, QString const& text, QAction * src) {
      auto * a = new QAction {text, this};
      a->setObjectName (QLatin1String {name});
      a->setCheckable (true);
      a->setChecked (src->isChecked ());
      a->setToolTip (src->toolTip ());
      connect (a, &QAction::triggered, src, [src] (bool on) {if (src->isChecked () != on) src->trigger ();});
      connect (src, &QAction::toggled, a, [a] (bool on) {a->setChecked (on);});
    };
  mirrorAction ("nbmActHideB4", tr ("Hide worked before"), ui->actionHideB4);
  if (m_nbmHideNonLotw) mirrorAction ("nbmActOnlyLotw", tr ("Only LoTW stations"), m_nbmHideNonLotw);
  // IC8TEM-Claude (29/12, voce 827, IC8TEM: «dove c'è la scheda filtri inseriamo anche il rimando opzioni [...] in tutte le
  // gui»): un comando solo per menu, clic destro su Filtri, pannello «Altro…», finestra Filtri e scheda
  auto * lotwOptions = new QAction {tr ("LoTW options…"), this};
  lotwOptions->setObjectName (QStringLiteral ("nbmActLotwOptions"));
  lotwOptions->setToolTip (QCoreApplication::translate ("NbmMenuTips", "Opens the Settings on who counts as a LoTW user: days, since, until."));
  connect (lotwOptions, &QAction::triggered, this, [this] {nbmOpenLotwSettings ();});
  if (auto * slot = findChild<QToolButton *> (QStringLiteral ("nbmCardLotwOptions")))   // testata della scheda «Opzioni ascolto»
    {
      slot->setToolTip (lotwOptions->toolTip ());
      connect (slot, &QToolButton::clicked, lotwOptions, &QAction::trigger);
    }

  // ---- lo stato di ogni opzione: casella o azione di sempre, col valore di serie (per «Altro (n)»)
  using namespace nbm::listen;
  auto * hub = m_nbmListen;
  auto box = [this] (char const * name) {return findChild<QCheckBox *> (QLatin1String {name});};
  auto act = [this] (char const * name) {return findChild<QAction *> (QLatin1String {name});};
  hub->bind (Sensitive, m_nbmSensAct, false);
  hub->bindChoice (Sensitive, [this] {return nbmSensManual ();});   // voce 746: di serie e' automatico
  hub->bind (Rc9Jtdx, m_nbmRc9Act, false);
  hub->bind (B8Extra, m_nbmB8Act, false);
  hub->bind (LatePhase, m_nbmLateAct, true);
  hub->bind (ApHistory, box ("nbmApHistoryBox"), true);
  hub->bind (ApFilter, m_nbmApfAct, true);
  if (m_nbmApf) hub->bindChoice (ApFilter, [this] {return !m_nbmApf->enabled () || m_nbmApf->holdBelow () != -22;});
  // IC8TEM-Claude (22/12, voce 646): dai 50 MHz in su il filtro di serie non vale; la frase e' quella della finestra Benchmark
  hub->bindReason (ApFilter, [this] {
      return m_operatingFrequency.rx () >= Radio::Frequency (nbm::kApFilterVhfHz) && !nbm::apFilterVhf ()
        ? QCoreApplication::translate ("nbm::ApBenchmark", "Off by default: from 50 MHz up a-priori decodes are shown at once, as without the filter.")
        : QString {};
    });
  // voce 567: «AP» comanda la voce di menu del modo; dove non si comanda dice com'e' davvero
  hub->bind (ApFt8, ui->actionEnable_AP_FT8, true);
  hub->bind (ApJt65, ui->actionEnable_AP_JT65, false);
  hub->bindAp ([this] {
      auto const special = SpecOp::HOUND == m_specOp ? ApSpecial::Hound : SpecOp::FOX == m_specOp ? ApSpecial::Fox : ApSpecial::None;
      return apUse (nbmListenMode (), special, ui->actionEnable_AP_FT8->isVisible (), ui->actionEnable_AP_JT65->isVisible (),
                    ui->actionUse_multithreaded_FT8_decoder->isChecked (),
                    // Veloce scelta dall'operatore, oppure da «Adatta il decoder» su un PC al limite
                    ui->actionQuickDecode->isChecked ()
                    || (m_nbmDepthMode == m_mode && nbmAdaptActive () && nbm::adapt_by_depth (m_mode, nbmUsesFt8Mtd ())
                        && nbm::depth_at (m_ndepth & 7, m_nbmLoad.level ()) == 1));
    });
  for (auto * a : {ui->actionQuickDecode, ui->actionMediumDecode, ui->actionDeepestDecode})
    connect (a, &QAction::toggled, hub, &Hub::refresh);   // anche il pannello «Altro…» aperto
  connect (ui->actionUse_multithreaded_FT8_decoder, &QAction::toggled, hub, &Hub::refresh);
  hub->bind (ApVhf, m_nbmApVhfAct, false);
  hub->bind (HideApInfo, ui->actionHide_AP_info, false);
  hub->bindReason (HideApInfo, [this] {
      return m_mode == "FT8" && !ui->actionHide_AP_info->isVisible () ? tr ("No effect in Fox and Hound.") : QString {};
    });
  hub->bind (ReduceFalse, ui->actionReduce_false_decodes, false);
  hub->bind (Drift, box ("nbmDriftBox"), false);
  hub->bindChoice (DriftMax, [this] {return nbmDriftMax () != 5;});
  hub->bind (AdaptLoad, m_nbmAdaptLoad, true);
  hub->bindChoice (CandThin, [this] {return m_settings->value ("NBM/CandThin", 0).toInt () != 0;});
  hub->bind (Fsk441SecondDecoder, m_nbmFskNAct, true);   // voce 898: acceso di serie
  hub->bindChoice (MskDecoders, [this] {return m_nbmMskChoice != int (nbm::MskDecoders::Auto);});
  hub->bind (Swl, ui->cbSWL, false);
  hub->bind (DualSdr, m_nbmDualAct, false);
  hub->bind (RigRxFilter, act ("nbmActRigRxBw"), false);
  hub->bind (Nb2, box ("nbmNb2Box"), false);
  hub->bind (Nb2Pings, m_nbmMsNbAct, false);
  hub->bind (Zap, m_nbmZapAct, false);
  hub->bind (Agcc, m_nbmAgcc, false);
  hub->bind (NoClicks, m_nbmNoClicksAct, true);
  hub->bind (CleanFsk441, m_nbmCleanFskAct, false);
  hub->bindChoice (Fst4Blanker, [this] {return ui->sbNB->value () != 0;});
  hub->bind (Filters, box ("nbmFiltersOnBox"), false);
  hub->bind (OnlyNew, m_nbmOnlyNewAct, false);
  hub->bind (Bypass, ui->cbBypass, false);
  hub->bind (CqOnly, ui->cbCQonly, false);
  hub->bind (HideWorked, ui->actionHideB4, false);
  hub->bind (LotwOnly, m_nbmHideNonLotw, false);
  hub->bind (WorkedByGroup, box ("nbmWorkedByGroupBox"), false);
  hub->bind (HideDupes, ui->actionHide_FT8_dupe_messages, true);

  nbmListenRefresh ();
  // prove: nel registro dove sono i blocchi, se si vedono e quante voci ha la tendina della profondita'
  if (qEnvironmentVariableIsSet ("NBM_TEST_GUI"))
    QTimer::singleShot (13000, this, [this] {
        for (auto * b : findChildren<nbm::listen::Block *> ())
          {
            auto * menu = b->findChild<QMenu *> (QStringLiteral ("nbmListenDepthMenu"));
            auto const where = b->mapTo (this, QPoint {});
            LOG_INFO ("Ascolto: blocco in " << (b->parentWidget () ? b->parentWidget ()->objectName ().toStdString () : std::string {})
                      << (b->isVisible () ? " visibile" : " nascosto") << " a " << where.x () << ',' << where.y () << ' '
                      << b->width () << 'x' << b->height () << (b->twoRows () ? ", due righe" : ", una riga")
                      << ", profondita' " << (menu ? menu->actions ().size () : 0) << " voci, finestra " << width () << 'x' << height ());
          }
      });
  // foto di prova del pannello «Altro» (NBM_LISTEN_PANEL = file png)
  if (qEnvironmentVariableIsSet ("NBM_TEST_GUI") && qEnvironmentVariableIsSet ("NBM_LISTEN_PANEL"))
    QTimer::singleShot (5000, this, [this] {
        nbmListenOpenPanel ();
        QTimer::singleShot (800, this, [this] {
            if (m_nbmListenPanel) m_nbmListenPanel->grab ().save (qEnvironmentVariable ("NBM_LISTEN_PANEL"));
          });
      });
}

// il modo in ricezione: nei modi meteor scatter di MSHV m_mode resta MSK144 e il modo vero e' quello del display
QString MainWindow::nbmListenMode () const
{
  if (m_mode == "MSK144" && m_nbmPing && m_nbmPing->msMode () != "MSK144") return m_nbmPing->msMode ();
  return m_mode;
}

// impostazioni cambiate altrove (Impostazioni, finestra SDR, finestra Filtri, display MS): spunte e blocco le seguono
void MainWindow::nbmListenRefresh ()
{
  if (!m_nbmListen) return;
  auto tick = [this] (QAction * a, char const * key, bool def) {
      if (a) a->setChecked (m_settings->value (QLatin1String {key}, def).toBool ());
    };
  tick (m_nbmSensAct, "NBM/SensitiveEngine", m_nbmSensAuto.on ());   // voce 746: senza scelta a mano, com'e' adesso
  if (m_nbmSensAutoAct) m_nbmSensAutoAct->setChecked (!nbmSensManual ());
  tick (m_nbmRc9Act, "NBM/Rc9Engine", false);
  tick (m_nbmB8Act, "NBM/B8Extra", false);
  tick (m_nbmDualAct, "NBM/Sdr/SameFreq", false);
  tick (m_nbmZapAct, "NBM/MsZap", false);
  tick (m_nbmMsNbAct, "NBM/MsNb", false);
  tick (m_nbmFskNAct, "NBM/Fsk441MotoreN", true);
  tick (m_nbmNoClicksAct, "NBM/Fsk441ScartoImpulsi", true);
  tick (m_nbmCleanFskAct, "NBM/MsCleanFsk441", false);
  nbm::listen::cleanFsk441 () = m_settings->value ("NBM/MsCleanFsk441", false).toBool ();   // voce 907
  if (m_nbmOnlyNewAct) m_nbmOnlyNewAct->setChecked (m_nbmFilter.onlyNew);
  if (m_nbmApfAct && m_nbmApf) m_nbmApfAct->setChecked (m_nbmApf->enabled ());
  if (m_nbmApVhfAct && m_nbmApf) m_nbmApVhfAct->setChecked (m_nbmApf->vhf ());   // voce 567
  m_nbmListen->setMode (nbmListenMode ());
  // CQ/73 e SWL nei menu: fuori dal loro modo si possono solo spegnere
  for (auto const& it : {std::make_pair (nbm::listen::CqOnly, "nbmActCqOnly"), std::make_pair (nbm::listen::Swl, "nbmActSwl")})
    if (auto * a = findChild<QAction *> (QLatin1String {it.second}))
      a->setEnabled (a->isChecked () || nbm::listen::applies (it.first, nbmListenMode ()));
  m_nbmListen->refresh ();
  nbmListenPlace ();   // vista cambiata o colonna staccata: la riga sopra Abilita TX e il display MS seguono
}

QWidget * MainWindow::nbmListenNewBlock (QWidget * parent, bool captions)
{
  if (!m_nbmListen) return nullptr;
  auto * b = new nbm::listen::Block {m_nbmListen, {ui->actionQuickDecode, ui->actionMediumDecode, ui->actionDeepestDecode},
                                     captions, parent};
  connect (b, &nbm::listen::Block::moreRequested, this, [this] {nbmListenOpenPanel ();});
  // voce 567: clic destro su AP, il menu di ☰ › Decodifica (lo stesso, non una copia)
  connect (b, &nbm::listen::Block::apMenuRequested, this, [this] (QPoint const& pos) {
      if (auto * m = findChild<QMenu *> (QStringLiteral ("nbmMenuAp"))) m->popup (pos);
    });
  // clic destro su Filtri: lo stesso menu del «Filtri» della fascia di prima
  connect (b, &nbm::listen::Block::filtersMenuRequested, this, [this] (QPoint const& pos) {
      QMenu menu {this};
      menu.setToolTipsVisible (true);
      nbm::named (menu.addAction (tr ("Filters window…"), this, [this] {nbmFilterDialog ();}), "nbmActFiltersWindow");
      if (auto * a = findChild<QAction *> (QStringLiteral ("nbmActLotwOptions"))) menu.addAction (a);   // voce 827
      menu.addSeparator ();
      nbmAddGeneralFilterActions (&menu);
      menu.exec (pos);
      nbmListenRefresh ();
    });
  return b;
}

// voce 827: pulsante che preme la voce «Opzioni LoTW…», lo stesso nella finestra Filtri e nel pannello «Altro…»
QPushButton * MainWindow::nbmLotwOptionsButton (QWidget * parent, char const * name)
{
  auto * act = findChild<QAction *> (QStringLiteral ("nbmActLotwOptions"));
  auto * b = new QPushButton {tr ("LoTW options…"), parent};
  b->setObjectName (QLatin1String {name});
  b->setAutoDefault (false);
  if (act)
    {
      b->setToolTip (act->toolTip ());
      connect (b, &QPushButton::clicked, act, &QAction::trigger);
    }
  return b;
}

void MainWindow::nbmListenOpenPanel ()
{
  using namespace nbm::listen;
  if (!m_nbmListen) return;
  if (!m_nbmListenPanel)
    {
      QList<Row> rows;
      auto * hub = m_nbmListen;
      auto row = [&rows, hub] (Group g, Id id, QString const& text, QString const& note, bool check, QString tip = {}) -> Row& {
          if (tip.isEmpty ()) tip = hub->toolTip (id);
          rows.append (Row {g, id, text, note, tip, check, nullptr, {}});
          return rows.last ();
        };
      auto actionsOf = [] (QMenu * m, int most) {
          QList<QAction *> out;
          if (m)
            for (auto * a : m->actions ())
              if (a->isCheckable () && a->actionGroup () && out.size () < most) out << a;
          return out;
        };
      auto note = [] (Id id) {return modes (id).join (", ");};

      // ---- Decodifica
      {
        auto& r = row (Group::Decoding, Depth, tr ("Depth"), {}, false, tr ("Decoding depth"));
        r.extra = comboOfActions ({ui->actionQuickDecode, ui->actionMediumDecode, ui->actionDeepestDecode}, &r.syncExtra);
      }
      row (Group::Decoding, Sensitive, tr ("Sensitive engine (experimental)"), note (Sensitive), true);
      row (Group::Decoding, Rc9Jtdx, tr ("JTDX rc9 front end (experimental)"), note (Rc9Jtdx), true);
      row (Group::Decoding, B8Extra, tr ("WSJT-X b8 in addition (experimental)"), note (B8Extra), true);
      row (Group::Decoding, LatePhase, tr ("FT8/FT4 late phase"), note (LatePhase), true);
      // voce 567, bozzetto approvato docs/bozzetti/V567-568-proposta.html: i comandi dell'AP tutti insieme
      row (Group::Decoding, ApDecode, tr ("Enable AP"), QStringLiteral ("FT8, JT65"), true);
      if (m_nbmApf)
        {
          auto& r = row (Group::Decoding, ApFilter, tr ("Hold weak unconfirmed AP decodes"), tr ("AP lines"), true);
          auto * spin = new QSpinBox;
          spin->setRange (nbm::kApHoldMinDb, nbm::kApHoldMaxDb);   // voce 646: come nella finestra Benchmark
          spin->setSuffix (QStringLiteral (" dB"));
          spin->setToolTip (tr ("Hold only AP decodes weaker than this"));
          connect (spin, QOverload<int>::of (&QSpinBox::valueChanged), this, [this] (int db) {
              m_nbmApf->setHoldBelow (db);
              nbmListenRefresh ();
            });
          r.extra = spin;
          r.syncExtra = [this, spin] {QSignalBlocker k {spin}; spin->setValue (m_nbmApf->holdBelow ());};
          row (Group::Decoding, ApVhf, tr ("Also from 50 MHz up"), tr ("6 m, 4 m, 2 m and above"), true);
        }
      row (Group::Decoding, HideApInfo, tr ("Hide AP information"), note (HideApInfo), true);
      row (Group::Decoding, ApHistory, tr ("AP history"), note (ApHistory), true);
      row (Group::Decoding, ReduceFalse, tr ("Reduce false decodes"), note (ReduceFalse), true);
      {
        auto& r = row (Group::Decoding, Drift, tr ("Drift recovery (from 144 MHz)"), note (Drift), true);
        if (auto * src = findChild<QComboBox *> (QStringLiteral ("nbmDriftMax")))
          {
            auto * c = new QComboBox;
            for (int i = 0; i < src->count (); ++i) c->addItem (src->itemText (i));
            c->setToolTip (src->toolTip ());
            connect (c, QOverload<int>::of (&QComboBox::activated), src, [this, src] (int i) {
                src->setCurrentIndex (i);
                nbmListenRefresh ();
              });
            r.extra = c;
            r.syncExtra = [c, s = QPointer<QComboBox> {src}] {if (s) {QSignalBlocker k {c}; c->setCurrentIndex (s->currentIndex ());}};
          }
      }
      row (Group::Decoding, AdaptLoad, tr ("Adapt the decoder to the PC's power"), tr ("live"), true);
      if (auto * m = findChild<QMenu *> (QStringLiteral ("nbmMenuThinning")))
        {
          auto& r = row (Group::Decoding, CandThin, tr ("FT8 candidate thinning (CL)"), {}, false, m->toolTip ());
          auto * c = comboOfActions (actionsOf (m, 8), &r.syncExtra);
          connect (c, QOverload<int>::of (&QComboBox::activated), this, [this] {nbmListenRefresh ();});
          r.extra = c;
        }
      row (Group::Decoding, Fsk441SecondDecoder, tr ("FSK441: 2nd decoder (N)"), {}, true);
      if (auto * a = findChild<QAction *> (QStringLiteral ("nbmActMskDouble")))
        if (a->menu ())
          {
            auto& r = row (Group::Decoding, MskDecoders, tr ("MSK144 decoders"), {}, false, tr ("Which MSK144 decoders run"));
            auto * c = comboOfActions (actionsOf (a->menu (), 4), &r.syncExtra);
            connect (c, QOverload<int>::of (&QComboBox::activated), this, [this] {nbmListenRefresh ();});
            r.extra = c;
          }
      row (Group::Decoding, Swl, tr ("MSK144: short messages of others (SWL)"), {}, true);
      row (Group::Decoding, DualSdr, tr ("Dual listening SDR + radio"), tr ("with SDR"), true);
      row (Group::Decoding, RigRxFilter, tr ("Only inside the radio RX filter"), tr ("FT8, FT4, TCI"), true);

      // ---- Pulizia del segnale
      row (Group::Cleaning, Nb2, tr ("NB2 with and without (FT8, FT4, Q65)"), {}, true);
      row (Group::Cleaning, Agcc, tr ("AGCc, AGC compensation (FT8)"), {}, true);
      row (Group::Cleaning, Nb2Pings, tr ("NB2 that spares the pings (MSK144)"), {}, true);
      row (Group::Cleaning, Zap, tr ("ZAP carriers (MSK144)"), {}, true);
      row (Group::Cleaning, CleanFsk441, tr ("ZAP and NB2 also in FSK441"), {}, true);
      row (Group::Cleaning, NoClicks, tr ("No clicks (FSK441)"), {}, true);
      {
        auto& r = row (Group::Cleaning, Fst4Blanker, tr ("Noise blanker"), note (Fst4Blanker), false,
                       tr ("Noise blanker: percentage of the impulses to remove (0 = off)"));
        auto * spin = new QSpinBox;
        spin->setRange (ui->sbNB->minimum (), ui->sbNB->maximum ());
        spin->setSingleStep (ui->sbNB->singleStep ());
        spin->setSuffix (QStringLiteral (" %"));
        spin->setSpecialValueText (ui->sbNB->specialValueText ());
        connect (spin, QOverload<int>::of (&QSpinBox::valueChanged), this, [this] (int v) {
            ui->sbNB->setValue (v);
            nbmListenRefresh ();
          });
        r.extra = spin;
        r.syncExtra = [this, spin] {QSignalBlocker k {spin}; spin->setValue (ui->sbNB->value ());};
      }

      // ---- Righe da mostrare
      row (Group::Rows, Filters, tr ("Filters on"), tr ("DXCC, grids, continents"), true);
      row (Group::Rows, OnlyNew, tr ("Only new DXCC or grids on the band"), {}, true);
      row (Group::Rows, Bypass, tr ("Bypass"), tr ("switches Filters off"), true);
      row (Group::Rows, CqOnly, tr ("CQ/73"), note (CqOnly), true);
      row (Group::Rows, HideWorked, tr ("Hide worked before"), tr ("on this band"), true);
      if (m_nbmHideNonLotw)
        {
          auto * lotw = nbmLotwOptionsButton (nullptr, "nbmListenLotwOptions");   // voce 827
          lotw->setText (QStringLiteral ("LoTW…"));   // corta come nella scheda: per intero allargava il pannello di 10 px in italiano
          row (Group::Rows, LotwOnly, tr ("Only LoTW stations"), {}, true).extra = lotw;
        }
      row (Group::Rows, WorkedByGroup, tr ("Worked = whole band group (HF / VHF-up)"), {}, true);
      row (Group::Rows, HideDupes, tr ("Hide FT8 dupe messages"), note (HideDupes), true);

      auto * filters = new QPushButton {tr ("Filters window…")};
      filters->setObjectName (QStringLiteral ("nbmListenFiltersWindow"));
      connect (filters, &QPushButton::clicked, this, [this] {nbmFilterDialog (); nbmListenRefresh ();});
      auto * grid = new QPushButton {tr ("Locators and DXCC…")};
      grid->setObjectName (QStringLiteral ("nbmListenGridWindow"));
      connect (grid, &QPushButton::clicked, this, [this] {nbmGridWindow ();});
      for (auto * b : {filters, grid}) b->setAutoDefault (false);

      m_nbmListenPanel = new Panel {m_nbmListen, rows, {filters, grid}, this};
      connect (ui->sbNB, QOverload<int>::of (&QSpinBox::valueChanged), m_nbmListenPanel.data (), [this] {nbmListenRefresh ();});
      LOG_INFO ("Ascolto: pannello «Altro» creato (primo uso)");
    }
  nbmListenRefresh ();
  m_nbmListenPanel->show ();
  m_nbmListenPanel->sync ();
  m_nbmListenPanel->raise ();
  m_nbmListenPanel->activateWindow ();
}
