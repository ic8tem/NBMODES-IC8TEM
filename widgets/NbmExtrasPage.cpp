// SPDX-License-Identifier: GPL-3.0-or-later
// NBMODES-IC8TEM, voci 230-237: scheda «Varie» delle Impostazioni. Vedi NbmExtrasPage.hpp.
#include "NbmExtrasPage.hpp"
#include "NbmSmallMore.hpp"
#include "NbmTheme.hpp"

#include <algorithm>

#include <QCheckBox>
#include <QComboBox>
#include <QFormLayout>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QSettings>
#include <QSpinBox>
#include <QVBoxLayout>

#include "NbmDecodiumIdeas.hpp"
#include "NbmHeaderFit.hpp"   // voce 478

namespace nbm
{
  ExtrasPage::ExtrasPage (QSettings * settings, QWidget * parent)
    : QWidget {parent}
    , settings_ {settings}
  {
    setObjectName (QStringLiteral ("nbmExtrasPage"));
    auto * v = new QVBoxLayout {this};

    // voce 478 (IC8TEM 17/12): le righe Modo e Banda sotto la barra blu: di serie nascoste sotto 1100 px; si puo' fissare la scelta
    {
      auto * g = new QGroupBox {tr ("Main window"), this};
      auto * f = new QFormLayout {g};
      modeBandRows_ = new QComboBox {g};
      modeBandRows_->setObjectName (QStringLiteral ("nbmModeBandRowsChoice"));
      modeBandRows_->addItem (nbm::isSmallScreen () && settings_->value (nbm::smallmore::settingsKey (), true).toBool ()
                              ? tr ("Automatic (hidden on this small screen)") : tr ("Automatic (hidden below 1100 px of window width)"), QStringLiteral ("auto"));
      modeBandRows_->addItem (tr ("Always shown"), QStringLiteral ("show"));
      modeBandRows_->addItem (tr ("Always hidden"), QStringLiteral ("hide"));
      modeBandRows_->setToolTip (tr ("<html><head/><body><p>The Mode and Band rows under the blue bar at the top (normal view).</p>"
                                     "<p>Hidden: the two rows go away, the decodes get the height, and the blue bar has the Mode and Band "
                                     "lists instead. Which modes and bands are offered is still chosen in View › Mode and band buttons.</p>"
                                     "<p>Automatic: hidden when the window is narrower than 1100 px, shown when it is wider. A choice "
                                     "made here, or by hand in the View menu, holds at every width.</p></body></html>"));
      f->addRow (tr ("Mode and Band rows:"), modeBandRows_);
      menuRow_ = new QCheckBox {tr ("Menu entries in a row (if there is room)"), g};
      menuRow_->setObjectName (QStringLiteral ("nbmMenuRowChoice"));
      menuRow_->setToolTip (tr ("Off by default. File, View, Decode and the others also next to ☰ Menu in the blue bar, in the normal and "
                                "JTDX views. If they do not all fit, only ☰ Menu stays."));
      f->addRow (menuRow_);
      v->addWidget (g);
    }
    // 232: priorita' dei processi
    {
      auto * g = new QGroupBox {tr ("Slow PC"), this};
      auto * l = new QVBoxLayout {g};
      priority_ = new QCheckBox {tr ("Higher priority for NBMODES and its decoders"), g};
      priority_->setObjectName (QStringLiteral ("nbmProcPriority"));
      priority_->setToolTip (tr ("<html><head/><body><p>NBMODES and the decoder run at «above normal» priority, the late "
                                 "decoding phase at «below normal». On an old PC an antivirus scan or a browser no "
                                 "longer makes the decodes arrive late.</p><p>Off: everything at normal priority, as "
                                 "before.</p><p>On a PC with 2 cores or fewer only NBMODES goes up: the decoders stay at normal priority, so the CAT programs do not starve.</p></body></html>"));
      l->addWidget (priority_);
      v->addWidget (g);
    }

    // 231: livello RX
    {
      auto * g = new QGroupBox {tr ("Receive level"), this};
      g->setObjectName (QStringLiteral ("nbmExtrasRxLevelBox"));   // voce 526: va in Impostazioni › Audio
      auto * l = new QVBoxLayout {g};
      rxAuto_ = new QCheckBox {tr ("Adjust Vol RX automatically (level meter near 30 dB)"), g};
      rxAuto_->setObjectName (QStringLiteral ("nbmRxAutoLevel"));
      rxAuto_->setToolTip (tr ("<html><head/><body><p>Only while receiving: at most one 3 dB step of the Vol RX slider "
                               "every two periods, when the average level stays outside 24-36 dB. Periods with "
                               "transmission are ignored. Not with the TCI AGC option.</p></body></html>"));
      l->addWidget (rxAuto_);
      rxClip_ = new QCheckBox {tr ("Warn when the sound card input is saturated"), g};
      rxClip_->setObjectName (QStringLiteral ("nbmRxClipWarn"));
      rxClip_->setToolTip (tr ("<html><head/><body><p>A message in the status bar (at most every 5 minutes) when many "
                               "samples reach full scale before Vol RX. Vol RX cannot repair it: lower the USB/AF "
                               "output of the radio or the Windows recording level.</p></body></html>"));
      l->addWidget (rxClip_);
      v->addWidget (g);
    }

    // 230: taratura dell'ALC
    {
      auto * g = new QGroupBox {tr ("ALC calibration with Tune"), this};
      g->setObjectName (QStringLiteral ("nbmExtrasAlcBox"));   // voce 526: va in Impostazioni › Radio › Dati del RIG
      auto * f = new QFormLayout {g};
      alcTarget_ = new QSpinBox {g};
      alcTarget_->setObjectName (QStringLiteral ("nbmAlcTarget"));
      alcTarget_->setRange (5, 25);
      alcTarget_->setSuffix (QStringLiteral (" %"));
      alcTarget_->setToolTip (tr ("ALC reading wanted at the end of the calibration (Tools › Calibrate ALC with Tune). "
                                  "Stay below 30 %: above that NBMODES lowers Vol TX by itself during transmission."));
      f->addRow (tr ("ALC target:"), alcTarget_);
      auto * note = new QLabel {tr ("Start it from Tools › Calibrate ALC with Tune: it transmits a carrier (Tune) for "
                                    "at most 25 s and moves Vol TX. It needs a radio that reports the ALC via CAT."), g};
      note->setWordWrap (true);
      f->addRow (note);
      v->addWidget (g);
    }

    // 236: destinatari UDP in piu'
    {
      auto * g = new QGroupBox {tr ("Extra UDP destinations"), this};
      g->setObjectName (QStringLiteral ("nbmExtrasUdpBox"));   // voce 526: va in Impostazioni › Segnalazione
      auto * l = new QVBoxLayout {g};
      udpExtra_ = new QLineEdit {g};
      udpExtra_->setObjectName (QStringLiteral ("nbmUdpExtra"));
      udpExtra_->setPlaceholderText (QStringLiteral ("127.0.0.1:2238, 192.168.1.20:2237"));
      udpExtra_->setToolTip (tr ("<html><head/><body><p>Up to 3 more programs that receive the same UDP messages as the "
                                 "UDP server of the Reporting tab (e.g. JTAlert, GridTracker and a logger together, "
                                 "without multicast). Numeric address or localhost, a colon and the port.</p>"
                                 "<p>They are used only when the main UDP server is set.</p></body></html>"));
      l->addWidget (udpExtra_);
      udpStatus_ = new QLabel {g};
      udpStatus_->setWordWrap (true);
      l->addWidget (udpStatus_);
      connect (udpExtra_, &QLineEdit::textChanged, this, &ExtrasPage::checkUdp);
      // voce 789 (IC8TEM, 25/12): QSO di altri programmi via UDP, qui perche' il riquadro va gia' in Segnalazione
      auto * row = new QHBoxLayout;
      udpLogIn_ = new QCheckBox {tr ("Log the QSOs that other programs send here, port"), g};
      udpLogIn_->setObjectName (QStringLiteral ("nbmUdpLogIn"));
      udpLogIn_->setToolTip (tr ("<html><head/><body><p>Another program sends its QSOs to this port, as plain ADIF or as the "
                                 "WSJT-X «logged ADIF» message: they go into the log and count as worked before. A QSO "
                                 "already in the log is not written twice.</p><p>Do not use the port of the ADIF output "
                                 "(usually 2333).</p></body></html>"));
      row->addWidget (udpLogIn_);
      udpLogPort_ = new QSpinBox {g};
      udpLogPort_->setObjectName (QStringLiteral ("nbmUdpLogPort"));
      udpLogPort_->setRange (1024, 65535);
      udpLogPort_->setGroupSeparatorShown (false);
      row->addWidget (udpLogPort_);
      row->addStretch (1);
      l->addLayout (row);
      udpLogLan_ = new QCheckBox {tr ("Also from the other PCs on the network"), g};
      udpLogLan_->setObjectName (QStringLiteral ("nbmUdpLogLan"));
      l->addWidget (udpLogLan_);
      udpLogForward_ = new QCheckBox {tr ("Send them to the ADIF output (UDP) too, together with my QSOs"), g};
      udpLogForward_->setObjectName (QStringLiteral ("nbmUdpLogForward"));
      l->addWidget (udpLogForward_);
      // IC8TEM (25/12): «Casella, spenta di serie»
      udpLogUpload_ = new QCheckBox {tr ("Upload them to QRZ, Club Log, Cloudlog and eQSL too"), g};
      udpLogUpload_->setObjectName (QStringLiteral ("nbmUdpLogUpload"));
      udpLogUpload_->setToolTip (tr ("<html><head/><body><p>Only to the services you have switched on for your own QSOs. Leave it off if the "
                                     "program that made the QSOs already uploads them, or they arrive twice.</p></body></html>"));
      l->addWidget (udpLogUpload_);
      for (QWidget * w : {static_cast<QWidget *> (udpLogPort_), static_cast<QWidget *> (udpLogLan_), static_cast<QWidget *> (udpLogForward_),
                          static_cast<QWidget *> (udpLogUpload_)})
        connect (udpLogIn_, &QCheckBox::toggled, w, &QWidget::setEnabled);
      v->addWidget (g);
    }

    // 237: RR73 ripetuto al corrispondente debole
    {
      auto * g = new QGroupBox {tr ("Weak stations (FT8, FT4, FT2)"), this};
      g->setObjectName (QStringLiteral ("nbmExtrasWeakBox"));   // voce 526: va in Impostazioni › Generale, sotto Comportamento
      auto * l = new QVBoxLayout {g};
      weakRr73_ = new QCheckBox {tr ("Repeat my RR73 when the other station is weak"), g};
      weakRr73_->setObjectName (QStringLiteral ("nbmWeakRr73"));
      weakRr73_->setToolTip (tr ("<html><head/><body><p>After my first RR73 (or RRR) to a station I sent a report at or "
                                 "below the threshold, Enable Tx stays on and RR73 is sent again, so that a lost "
                                 "RR73 does not leave the QSO half done. It stops at once if the station sends 73 or "
                                 "RR73, calls someone else or calls CQ. Not with Multi Answer, Fox and Hound.</p>"
                                 "<p>The QSO is logged only once, at the first RR73.</p></body></html>"));
      l->addWidget (weakRr73_);
      auto * row = new QHBoxLayout;
      row->addWidget (new QLabel {tr ("Report sent at or below"), g});
      weakSnr_ = new QSpinBox {g};
      weakSnr_->setObjectName (QStringLiteral ("nbmWeakRr73Snr"));
      weakSnr_->setRange (-24, -10);
      weakSnr_->setSuffix (QStringLiteral (" dB"));
      row->addWidget (weakSnr_);
      row->addSpacing (12);
      row->addWidget (new QLabel {tr ("extra RR73:"), g});
      weakExtra_ = new QSpinBox {g};
      weakExtra_->setObjectName (QStringLiteral ("nbmWeakRr73Extra"));
      weakExtra_->setRange (1, 3);
      row->addWidget (weakExtra_);
      row->addStretch (1);
      l->addLayout (row);
      connect (weakRr73_, &QCheckBox::toggled, weakSnr_, &QWidget::setEnabled);
      connect (weakRr73_, &QCheckBox::toggled, weakExtra_, &QWidget::setEnabled);
      v->addWidget (g);
    }

    auto * src = new QLabel {tr ("Ideas from Decodium 4.0 Core Shannon by IU8LMC (GPLv3)."), this};
    src->setEnabled (false);
    v->addWidget (src);
    v->addStretch (1);
    load ();
  }

  void ExtrasPage::load ()
  {
    modeBandRows_->setCurrentIndex (std::max (0, modeBandRows_->findData (nbm::headerfit::rows::textOf (nbm::headerfit::rows::choiceFrom (settings_->value ("NBM/Layout/ModeBandRows").toString ())))));   // voce 478
    menuRow_->setChecked (settings_->value ("NBM/Layout/MenuRow", false).toBool ());   // voce 568
    priority_->setChecked (settings_->value ("NBM/ProcPriority", false).toBool ());
    rxAuto_->setChecked (settings_->value ("NBM/RxAutoLevel", false).toBool ());
    rxClip_->setChecked (settings_->value ("NBM/RxClipWarn", true).toBool ());
    alcTarget_->setValue (qBound (5, settings_->value ("NBM/AlcTarget", 20).toInt (), 25));
    udpExtra_->setText (settings_->value ("NBM/UdpExtra").toString ());
    udpLogIn_->setChecked (settings_->value ("NBM/UdpLogIn", false).toBool ());   // voce 789
    udpLogPort_->setValue (settings_->value ("NBM/UdpLogPort", 2334).toInt ());
    udpLogLan_->setChecked (settings_->value ("NBM/UdpLogLan", false).toBool ());
    udpLogForward_->setChecked (settings_->value ("NBM/UdpLogForward", true).toBool ());
    udpLogUpload_->setChecked (settings_->value ("NBM/UdpLogUpload", false).toBool ());
    udpLogUpload_->setEnabled (udpLogIn_->isChecked ());
    udpLogPort_->setEnabled (udpLogIn_->isChecked ());
    udpLogLan_->setEnabled (udpLogIn_->isChecked ());
    udpLogForward_->setEnabled (udpLogIn_->isChecked ());
    weakRr73_->setChecked (settings_->value ("NBM/WeakRr73", false).toBool ());
    weakSnr_->setValue (qBound (-24, settings_->value ("NBM/WeakRr73Snr", -17).toInt (), -10));
    weakExtra_->setValue (qBound (1, settings_->value ("NBM/WeakRr73Extra", 1).toInt (), 3));
    weakSnr_->setEnabled (weakRr73_->isChecked ());
    weakExtra_->setEnabled (weakRr73_->isChecked ());
    checkUdp ();
  }

  bool ExtrasPage::save ()
  {
    bool changed = false;
    auto put = [&] (char const * key, QVariant const& v, QVariant const& def) {
        if (settings_->value (key, def) != v) {settings_->setValue (key, v); changed = true;}
      };
    put ("NBM/Layout/ModeBandRows", modeBandRows_->currentData ().toString (), QStringLiteral ("auto"));   // voce 478
    put ("NBM/Layout/MenuRow", menuRow_->isChecked (), false);   // voce 568
    put ("NBM/ProcPriority", priority_->isChecked (), false);
    put ("NBM/RxAutoLevel", rxAuto_->isChecked (), false);
    put ("NBM/RxClipWarn", rxClip_->isChecked (), true);
    put ("NBM/AlcTarget", alcTarget_->value (), 20);
    put ("NBM/UdpExtra", udpExtra_->text ().simplified (), QString {});
    put ("NBM/UdpLogIn", udpLogIn_->isChecked (), false);   // voce 789
    put ("NBM/UdpLogPort", udpLogPort_->value (), 2334);
    put ("NBM/UdpLogLan", udpLogLan_->isChecked (), false);
    put ("NBM/UdpLogForward", udpLogForward_->isChecked (), true);
    put ("NBM/UdpLogUpload", udpLogUpload_->isChecked (), false);
    put ("NBM/WeakRr73", weakRr73_->isChecked (), false);
    put ("NBM/WeakRr73Snr", weakSnr_->value (), -17);
    put ("NBM/WeakRr73Extra", weakExtra_->value (), 1);
    return changed;
  }

  void ExtrasPage::checkUdp ()
  {
    QStringList bad;
    auto const ok = udpx::parse (udpExtra_->text (), 3, &bad);
    QStringList shown;
    for (auto const& d : ok) shown << (d.host.contains (QLatin1Char (':')) ? QStringLiteral ("[%1]:%2") : QStringLiteral ("%1:%2"))
                                       .arg (d.host).arg (d.port);
    if (udpExtra_->text ().trimmed ().isEmpty ()) udpStatus_->setText (tr ("None."));
    else if (bad.isEmpty ()) udpStatus_->setText (tr ("Will be used: %1").arg (shown.join (QStringLiteral (", "))));
    else udpStatus_->setText (tr ("Will be used: %1 — ignored (not a numeric address:port, or more than 3): %2")
                                .arg (shown.isEmpty () ? tr ("none") : shown.join (QStringLiteral (", ")), bad.join (QStringLiteral (", "))));
  }
}
