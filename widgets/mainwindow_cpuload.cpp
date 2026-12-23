// SPDX-License-Identifier: GPL-3.0-or-later
// NBMODES-IC8TEM, voce 531 (19/12, IT9SVJ: «inserisci nelle impostazioni generali una linguetta o pillola che si chiami
// CPU LOAD: li riporti tutte le impostazioni di ZAP NB2 decoder sensibile etc etc etc.»): ogni riga della linguetta
// «CPU LOAD» (nbm::CpuLoadPage, in Configuration) si aggancia qui al suo posto originale nella finestra principale.
//
// Regole dell'aggancio (scelte dall'inventario verificato della voce 531):
//  - azioni dei menu: si cambiano con trigger (), come un clic dell'operatore. Molte sono collegate solo a triggered
//    (motore sensibile, rc9, cicli, decoder MSK144, cascata): setChecked da solo non salverebbe niente;
//  - caselle del blocco di ascolto (NB2, AP storico, drift): click (), che emette clicked e toggled come il mouse;
//  - chiavi senza voce di menu (motori della fase tardiva, DM4X, canali SDR): si scrive la chiave e si chiama la stessa
//    funzione che le applica quando le cambia la loro finestra;
//  - un'azione si cerca per nome a ogni lettura (findChild): alcune nascono dopo (display MS), alcune solo su Windows.
//    Non trovata = stato non noto (-1): la riga resta a meta' e non conta nella stima;
//  - IC8TEM-Claude (19/12, revisione): azione o casella spenta (modo senza quella voce, motore dei caratteri imposto)
//    = riga in sola lettura (enabled), altrimenti il cambio fatto qui si perderebbe senza dirlo.
// Le righe agganciate alle caselle della finestra Impostazioni stessa stanno in Configuration (nbm_cpu_load_bind_own).
#include "mainwindow.h"

#include <QAbstractButton>
#include <QAction>
#include <QCheckBox>
#include <QMenu>
#include <QOperatingSystemVersion>
#include <QStringList>

#include "widgets/NbmCpuLoadPage.hpp"
#include "widgets/NbmHostDialogs.hpp"
#include "widgets/NbmPingDisplay.hpp"
#include "widgets/NbmResources.hpp"
#include "widgets/NbmWideWatch.hpp"
#include "widgets/displaytext.h"

void MainWindow::nbmCpuLoadSetup ()
{
  auto * page = m_config.nbm_cpu_load_page ();
  if (!page) return;
  page->setPcInfo (nbm::cpuCount (), double (nbm::totalRamMB ()));
  page->setProbe ([this] (bool restart) {return nbmCpuLoadUsage (restart);});
  using Binding = nbm::CpuLoadPage::Binding;

  // casella di un menu (inverse: accesa = valore 0, per le scelte «Acceso / Spento» dove il leggero e' acceso)
  auto action = [this, page] (char const * id, QString const& name, bool inverse = false) {
      page->bind (QLatin1String {id}, Binding {
          [this, name, inverse] {
            auto const * a = findChild<QAction *> (name);
            if (!a || !a->isCheckable ()) return -1;
            return int (a->isChecked () != inverse);
          },
          [this, name, inverse] (int v) {
            auto * a = findChild<QAction *> (name);
            bool const want = (v != 0) != inverse;
            if (a && a->isEnabled () && a->isCheckable () && a->isChecked () != want) a->trigger ();
          },
          false,
          [this, name] {auto const * a = findChild<QAction *> (name); return a && a->isEnabled ();}});
    };
  // scelta fra le voci di un gruppo esclusivo, per nome
  auto group = [this, page] (char const * id, QStringList const& names) {
      page->bind (QLatin1String {id}, Binding {
          [this, names] {
            for (int i = 0; i < names.size (); ++i)
              if (auto const * a = findChild<QAction *> (names[i])) {if (a->isChecked ()) return i;}
            return -1;
          },
          [this, names] (int v) {
            auto * a = v >= 0 && v < names.size () ? findChild<QAction *> (names[v]) : nullptr;
            if (a && a->isEnabled () && !a->isChecked ()) a->trigger ();
          },
          false,
          [this, names] {
            for (auto const& n : names) if (auto const * a = findChild<QAction *> (n)) {if (!a->isEnabled ()) return false;}
            return true;
          }});
    };
  // scelta fra le voci spuntabili di un sottomenu senza nomi propri, nell'ordine in cui stanno
  auto submenu = [this, page] (char const * id, QString const& menu) {
      auto items = [this, menu] {
          QList<QAction *> out;
          if (auto * m = findChild<QMenu *> (menu))
            for (auto * a : m->actions ()) if (a->isCheckable ()) out << a;
          return out;
        };
      page->bind (QLatin1String {id}, Binding {
          [items] {
            auto const list = items ();
            for (int i = 0; i < list.size (); ++i) if (list[i]->isChecked ()) return i;
            return -1;
          },
          [items] (int v) {
            auto const list = items ();
            if (v >= 0 && v < list.size () && list[v]->isEnabled () && !list[v]->isChecked ()) list[v]->trigger ();
          },
          false,
          [items] {
            auto const list = items ();
            for (auto const * a : list) if (!a->isEnabled ()) return false;
            return !list.isEmpty ();
          }});
    };
  // casella della finestra (anche nascosta): click () come il mouse
  auto box = [this, page] (char const * id, QString const& name) {
      page->bind (QLatin1String {id}, Binding {
          [this, name] {
            auto const * b = findChild<QCheckBox *> (name);
            return b ? int (b->isChecked ()) : -1;
          },
          [this, name] (int v) {
            auto * b = findChild<QCheckBox *> (name);
            if (b && b->isEnabled () && b->isChecked () != (v != 0)) b->click ();
          },
          false,
          [this, name] {auto const * b = findChild<QCheckBox *> (name); return b && b->isEnabled ();}});
    };
  // chiave del file di impostazioni, poi la stessa funzione che la applica dalla sua finestra
  auto key = [this, page] (char const * id, QString const& k, bool def, std::function<void (bool)> apply) {
      page->bind (QLatin1String {id}, Binding {
          [this, k, def] {return int (m_settings->value (k, def).toBool ());},
          [this, k, def, apply] (int v) {
            if (m_settings->value (k, def).toBool () == (v != 0)) return;
            m_settings->setValue (k, v != 0);
            if (apply) apply (v != 0);
          }});
    };

  // pulizia del segnale
  box ("nb2", QStringLiteral ("nbmNb2Box"));
  action ("agcc", QStringLiteral ("nbmActAgcc"));
  action ("ms_zap", QStringLiteral ("nbmActMsZap"));
  action ("ms_nb", QStringLiteral ("nbmActMsNb"));
  action ("carrier_mask", QStringLiteral ("nbmActCarrierMask"));
  // NB-smart: agganciato alla casella della linguetta QO-100 (Configuration::impl::nbm_cpu_load_bind_own)

  // decoder
  action ("sens", QStringLiteral ("nbmActSensitive"));
  action ("rc9", QStringLiteral ("nbmActRc9"));
  group ("depth", {QStringLiteral ("actionQuickDecode"), QStringLiteral ("actionMediumDecode"), QStringLiteral ("actionDeepestDecode")});
  group ("ft8_cycles", {QStringLiteral ("actionDecFT8cycles1"), QStringLiteral ("actionDecFT8cycles2"), QStringLiteral ("actionDecFT8cycles3")});
  group ("ft8_sens", {QStringLiteral ("actionFT8SensMin"), QStringLiteral ("actionlowFT8thresholds"), QStringLiteral ("actionFT8subpass")});
  group ("ft8_start", {QStringLiteral ("actionStartTwoStage"), QStringLiteral ("actionStartThreeStage"), QStringLiteral ("actionStartEarly"),
                       QStringLiteral ("actionStartNormal"), QStringLiteral ("actionStartLate")});
  submenu ("cand_thin", QStringLiteral ("nbmMenuThinning"));
  action ("adapt", QStringLiteral ("nbmActAdaptLoad"), true);
  box ("ap_history", QStringLiteral ("nbmApHistoryBox"));
  action ("ap_filter", QStringLiteral ("nbmActApFilter"));
  action ("ft8_ap", QStringLiteral ("actionEnable_AP_FT8"));
  action ("wide_dx", QStringLiteral ("actionFT8WidebandDXCallSearch"));
  box ("drift", QStringLiteral ("nbmDriftBox"));
  action ("superfox", QStringLiteral ("nbmActSuperFoxProbe"));
  action ("q65_avg", QStringLiteral ("actionInclude_averaging"));
  action ("q65_multi", QStringLiteral ("nbmActQ65MultiFtol"));   // voce 564
  action ("q65_bessel", QStringLiteral ("nbmActQ65Bessel"));   // voce 716

  // decoder in piu' e fase tardiva
  action ("late", QStringLiteral ("nbmActLatePhase"));
  // motori della fase tardiva: letti a ogni periodo (mainwindow_late.cpp), niente da applicare
  key ("late_mshv", QStringLiteral ("NBM/Late/Mshv"), true, {});
  // IC8TEM-Claude (19/12, voce 531, IT9SVJ, revisione): Decodium non gira prima di Windows 10 ne' dopo gli errori di fila
  // (m_nbmLateDecOff, mainwindow_late.cpp): li' la riga dice spento e non conta nella stima
  page->bind (QStringLiteral ("late_decodium"), Binding {
      [this] {
        if (nbmLateDecodiumOff () || QOperatingSystemVersion::current () < QOperatingSystemVersion::Windows10) return 0;
        return int (m_settings->value (QStringLiteral ("NBM/Late/Decodium"), true).toBool ());
      },
      [this] (int v) {m_settings->setValue (QStringLiteral ("NBM/Late/Decodium"), v != 0);},
      false,
      [this] {return !nbmLateDecodiumOff () && QOperatingSystemVersion::current () >= QOperatingSystemVersion::Windows10;}});
  action ("jtdx_par", QStringLiteral ("nbmActJtdxParallel"));
  action ("mshv_par", QStringLiteral ("nbmActMshvParallel"));
  group ("msk_dec", {QStringLiteral ("nbmActMskDec0"), QStringLiteral ("nbmActMskDec1"), QStringLiteral ("nbmActMskDec2"),
                     QStringLiteral ("nbmActMskDec3")});
  action ("msk_sum", QStringLiteral ("nbmActMskFrameSum"));
  // display MS: setAuto blocca i segnali, quindi la chiave si scrive qui (come fa autoChanged)
  key ("ms_auto", QStringLiteral ("NBM/MsAutoNet"), false, [this] (bool on) {if (m_nbmPing) m_nbmPing->setAuto (on);});
  // pulsante «Tempo reale» e casella «Anche MSK144» del display MS: solo quando il display c'e'
  page->bind (QStringLiteral ("ms_live"), Binding {
      [this] {
        if (!m_nbmPing) return -1;
        for (auto const * b : m_nbmPing->findChildren<QAbstractButton *> ())
          if (b->property ("nbmCpuLoadId").toString () == QLatin1String {"ms_live"}) return int (b->isChecked ());
        return -1;
      },
      [this] (int v) {
        if (!m_nbmPing) return;
        for (auto * b : m_nbmPing->findChildren<QAbstractButton *> ())
          if (b->property ("nbmCpuLoadId").toString () == QLatin1String {"ms_live"} && b->isEnabled () && b->isChecked () != (v != 0))
            b->click ();
      },
      false,
      [this] {
        if (!m_nbmPing) return false;
        for (auto const * b : m_nbmPing->findChildren<QAbstractButton *> ())
          if (b->property ("nbmCpuLoadId").toString () == QLatin1String {"ms_live"}) return b->isEnabled ();
        return false;
      }});
  // «Anche MSK144» vale solo per FSK441, JTMS e ISCAT: negli altri modi la casella e' nascosta e non salva niente
  // (revisione della voce 531), quindi li' la riga dice spento e non si cambia
  page->bind (QStringLiteral ("ms_msk_also"), Binding {
      [this] {
        auto const * b = m_nbmPing ? m_nbmPing->findChild<QCheckBox *> (QStringLiteral ("nbmPingMsk144Also")) : nullptr;
        return b ? int (!b->isHidden () && b->isChecked ()) : -1;
      },
      [this] (int v) {
        auto * b = m_nbmPing ? m_nbmPing->findChild<QCheckBox *> (QStringLiteral ("nbmPingMsk144Also")) : nullptr;
        if (b && !b->isHidden () && b->isEnabled () && b->isChecked () != (v != 0)) b->click ();
      },
      false,
      [this] {
        auto const * b = m_nbmPing ? m_nbmPing->findChild<QCheckBox *> (QStringLiteral ("nbmPingMsk144Also")) : nullptr;
        return b && !b->isHidden () && b->isEnabled ();
      }});

  submenu ("swl_cycles", QStringLiteral ("nbmMenuSwlCycles"));   // revisione: cicli FT8 in solo ascolto

  // ricevitori e server
  action ("dual_sdr", QStringLiteral ("nbmActDualSdr"));
  key ("sdr_ch2", QStringLiteral ("NBM/Sdr/Ch2Enabled"), false, [this] (bool) {nbmApplySdrConfig (true);});
  // ascolto a banda larga: solo lo stato (si apre e si chiude dalla sua finestra: chiuderla non ferma sempre i canali)
  page->bind (QStringLiteral ("wide"), Binding {[this] {return int (m_nbmWide && m_nbmWide->isVisible ());}, {}});
  // voce 669: mai durante la TX, come ogni apertura e chiusura del ricevitore (voce 634)
  key ("iq_out", QStringLiteral ("NBM/Sdr/IqOut"), false, [this] (bool) {m_nbmIqApply = qMax (m_nbmIqApply, 1); nbmIqOutApply ();});
  action ("tci_server", QStringLiteral ("nbmActTci"));
  action ("rigctld", QStringLiteral ("nbmActRigctld"));

  // grafica
  submenu ("gpu", QStringLiteral ("nbmMenuWfDraw"));
  action ("freetype", QStringLiteral ("nbmActFreeType"), true);
  group ("view", {QStringLiteral ("nbmActViewNormal"), QStringLiteral ("nbmActViewCompact"), QStringLiteral ("nbmActViewMshv"),
                  QStringLiteral ("nbmActViewJtdx"), QStringLiteral ("nbmActView1024")});
  // IC8TEM-Claude (20/12, voce 531, IT9SVJ): la 1024 (voce 528) al posto della JTDX a due colonne tolta dalla 535. Nella
  // 1024 nbmSyncViewActions spunta solo lei e non la compatta, cosi' la tendina segue la vista vera
  action ("tx_calls_me", QStringLiteral ("nbmActTxCallsMe"));
  action ("aircraft", QStringLiteral ("nbmActAircraft"));

  // rete, log e file
  action ("call3_daily", QStringLiteral ("nbmActCall3Auto"));
  action ("g7vrd", QStringLiteral ("nbmActG7vrd"));
  action ("psk_underline", QStringLiteral ("NBM/PskUnderline"));
  key ("dm4x", QStringLiteral ("NBM/Dm4x/On"), true, [this] (bool) {nbmDm4xApply (nbm::workedStyle ().pskUnderline);});
  action ("wspr_heard", QStringLiteral ("nbmActWsprWho"));
  group ("wav", {QStringLiteral ("actionNone"), QStringLiteral ("actionSave_decoded"), QStringLiteral ("actionSave_all")});
  action ("log_copy", QStringLiteral ("nbmActLogDailyCopy"));
  action ("verbose_cat", QStringLiteral ("nbmActVerboseCat"));

  page->load ();
}
