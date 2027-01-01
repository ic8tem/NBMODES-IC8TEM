// NBMODES-IC8TEM - Multi Answer (GPLv3), vedi NbmMultiAnswer.hpp
#include "NbmMultiAnswer.hpp"

#include <QCheckBox>
#include <QComboBox>
#include <QHBoxLayout>
#include <QLabel>
#include <QSettings>
#include <QSpinBox>
#include <QVBoxLayout>

namespace nbm
{
  void MultiAnswerSettings::load (QSettings * s)
  {
    s->beginGroup ("NBM/MultiAnswer");
    maxSlots = qBound (1, s->value ("MaxSlots", maxSlots).toInt (), 5);
    ft4Slots = s->value ("Ft4Slots", ft4Slots).toBool ();
    smsg = s->value ("Smsg", smsg).toBool ();
    standardProtocol = s->value ("Standard", standardProtocol).toBool ();
    order = qBound (0, s->value ("Order", order).toInt (), 2);
    tries = qBound (1, s->value ("Tries", tries).toInt (), 20);
    // IC8TEM-Claude (4/12, IC8TEM: «ascoltare almeno 4 periodi» e poi «questo puoi permettere di cambiarlo»):
    // le prove restano modificabili (1-20); i valori vecchi sotto 4 diventano 4 una volta sola
    if (!s->value ("Tries4Done", false).toBool ())
      {
        if (tries < 4) tries = 4;
        s->setValue ("Tries", tries);
        s->setValue ("Tries4Done", true);
      }
    skipWorked = s->value ("SkipWorked", skipWorked).toBool ();
    unlock = s->value ("Unlock", unlock).toBool ();
    followAnswer = s->value ("FollowAnswer", followAnswer).toBool ();
    cqFreeSlot = s->value ("CqFreeSlot", cqFreeSlot).toBool ();
    pathTieBreak = s->value ("PathTieBreak", pathTieBreak).toBool ();
    lotwUnconfirmed = s->value ("LotwUnconfirmed", lotwUnconfirmed).toBool ();
    snrTrend = s->value ("SnrTrend", snrTrend).toBool ();   // voce 182
    autoLog = s->value ("AutoLog", autoLog).toBool ();      // voce 553
    splitLog = s->value ("SplitLog", splitLog).toBool ();   // voce 553
    s->endGroup ();
  }

  void MultiAnswerSettings::save (QSettings * s) const
  {
    s->beginGroup ("NBM/MultiAnswer");
    s->setValue ("MaxSlots", maxSlots);
    s->setValue ("Ft4Slots", ft4Slots);
    s->setValue ("Smsg", smsg);
    s->setValue ("Standard", standardProtocol);
    s->setValue ("Order", order);
    s->setValue ("Tries", tries);
    s->setValue ("SkipWorked", skipWorked);
    s->setValue ("Unlock", unlock);
    s->setValue ("FollowAnswer", followAnswer);
    s->setValue ("CqFreeSlot", cqFreeSlot);
    s->setValue ("PathTieBreak", pathTieBreak);
    s->setValue ("LotwUnconfirmed", lotwUnconfirmed);
    s->setValue ("SnrTrend", snrTrend);   // voce 182
    s->setValue ("AutoLog", autoLog);     // voce 553
    s->setValue ("SplitLog", splitLog);   // voce 553
    s->endGroup ();
  }

  MultiAnswerDialog::MultiAnswerDialog (MultiAnswerSettings * s, QWidget * parent)
    : QDialog {parent, Qt::Tool}
    , s_ {s}
  {
    setWindowTitle (tr ("Multi Answer"));
    setMinimumWidth (400);
    auto * v = new QVBoxLayout {this};
    v->setSpacing (6);
    auto * title = new QLabel {tr ("Multi Answer"), this};
    QFont tf = title->font (); tf.setBold (true); tf.setPointSizeF (tf.pointSizeF () * 1.15); title->setFont (tf);
    v->addWidget (title);
    auto * sub = new QLabel {tr ("Multi Answer Auto Seq protocol of MSHV (LZ2HV) with the slot unlock of MSHV-IC8TEM"), this};
    sub->setObjectName ("nbmMuted");
    sub->setWordWrap (true);
    v->addWidget (sub);
    auto check = [&] (QString const& t, bool * value) {
        auto * c = new QCheckBox {t, this};
        c->setChecked (*value);
        connect (c, &QCheckBox::toggled, this, [this, value] (bool on) {*value = on; Q_EMIT changed ();});
        v->addWidget (c);
        return c;
      };
    auto row = [&] (QString const& t, QWidget * w, QString const& hint = {}) {
        auto * h = new QHBoxLayout;
        h->addWidget (new QLabel {t, this});
        h->addWidget (w);
        if (!hint.isEmpty ())
          {
            auto * l = new QLabel {hint, this};
            l->setObjectName ("nbmMuted");
            h->addWidget (l);
          }
        h->addStretch (1);
        v->addLayout (h);
      };
    auto * slotSpin = new QSpinBox {this};
    slotSpin->setRange (1, 5);
    slotSpin->setValue (s_->maxSlots);
    connect (slotSpin, QOverload<int>::of (&QSpinBox::valueChanged), this, [this] (int x) {s_->maxSlots = x; Q_EMIT changed ();});
    row (tr ("TX slots at most"), slotSpin, tr ("(1-5)"));
    check (tr ("Several TX slots in FT4 too (same limits as FT8, 100 Hz apart, no SMSG)"), &s_->ft4Slots)->setObjectName (QStringLiteral ("nbmMaFt4Slots"));   // voce 860
    check (tr ("Compound message SMSG (RR73 + report, like the Fox)"), &s_->smsg);
    // IC8TEM-Claude (5/12): come MSHV, con piu' slot che QSO uno slot libero chiama CQ
    check (tr ("CQ in a free slot (like MSHV): with fewer QSOs than slots, one free slot calls CQ"), &s_->cqFreeSlot);
    auto * proto = new QComboBox {this};
    proto->addItem (tr ("standard"));
    proto->addItem (tr ("non-standard"));
    proto->setCurrentIndex (s_->standardProtocol ? 0 : 1);
    connect (proto, QOverload<int>::of (&QComboBox::currentIndexChanged), this, [this] (int i) {s_->standardProtocol = i == 0; Q_EMIT changed ();});
    row (tr ("Protocol"), proto);
    auto * order = new QComboBox {this};
    order->addItem (tr ("new ones, then the farthest"));
    order->addItem (tr ("the strongest"));
    order->addItem (tr ("order of arrival"));
    order->setCurrentIndex (s_->order);
    connect (order, QOverload<int>::of (&QComboBox::currentIndexChanged), this, [this] (int i) {s_->order = i; Q_EMIT changed ();});
    row (tr ("Queue order"), order);
    // IC8TEM-Claude (10/12, voce 200, idea di F4NJU/FT8-Autopilot): solo spareggio, le precedenze restano sopra
    check (tr ("Same score: first the path most open now (UTC time, band, distance, day/night at both ends)"), &s_->pathTieBreak);
    // IC8TEM-Claude (10/12, voce 182, idea di VU3EXH dal firmware sBITX)
    check (tr ("In the queue, a small bonus to who is getting stronger and a malus to who is fading (SNR trend)"), &s_->snrTrend)
      ->setToolTip (tr ("Last 4 passes of each station: +3 dB or more is rising, -3 dB or less is fading. "
                        "Only inside the same group: «answer now» and QSOs half done still come first. Not with «order of arrival»."));
    auto * tries = new QSpinBox {this};
    tries->setRange (1, 20);
    tries->setValue (s_->tries);
    connect (tries, QOverload<int>::of (&QSpinBox::valueChanged), this, [this] (int x) {s_->tries = x; Q_EMIT changed ();});
    row (tr ("Tries per slot before leaving it"), tries);
    check (tr ("Skip who is already worked on the band"), &s_->skipWorked);
    // IC8TEM-Claude (10/12, voce 201, idea di F4NJU/FT8-Autopilot): solo priorita' e scritta nella coda, mai una TX in piu'
    check (tr ("DXCC not confirmed on LoTW first (confirmations read from the log or the LoTW report)"), &s_->lotwUnconfirmed);
    check (tr ("Unlock the TX slots (MSHV-IC8TEM)"), &s_->unlock);
    check (tr ("Auto-sequence follows who answers after I changed call (like JTDX)"), &s_->followAnswer);
    // IC8TEM-Claude (22/12, voce 553, DK5EW e IC8TEM): log automatico e log unito o diviso della Multi Answer
    check (tr ("Log Multi Answer QSOs automatically, without the Log QSO window"), &s_->autoLog)
      ->setToolTip (tr ("Each QSO goes into the log when it ends (RR73/73), even with «Prompt me to log QSO» on. "
                        "A QSO already logged in the last 10 minutes (same call, band and mode) is not logged twice."));
    auto * logTo = new QComboBox {this};
    logTo->addItem (tr ("together with the main log"));
    logTo->addItem (tr ("separate ADIF file"));
    logTo->setCurrentIndex (s_->splitLog ? 1 : 0);
    logTo->setToolTip (tr ("Together: Multi Answer QSOs go into the main log, UDP and the online logs as usual.\n"
                           "Separate: they go only into an ADIF file of their own, one per Multi Answer session (folder MultiAnswer "
                           "next to the log); not into the main log, UDP, N1MM, Club Log, QRZ, Cloudlog or eQSL. They still count "
                           "as worked. When you switch Multi Answer off the program shows where the file is."));
    connect (logTo, QOverload<int>::of (&QComboBox::currentIndexChanged), this, [this] (int i) {s_->splitLog = i == 1; Q_EMIT changed ();});
    row (tr ("Multi Answer log"), logTo);
    auto * warn = new QLabel {tr ("Without unlock the limits of LZ2HV apply: 1 slot only in the HF sub-bands, in Q65 and in VHF Europe, "
                                  "and standard protocol only. With «FT8 Activity» on: 1 slot and no SMSG. "
                                  "With more slots (FT8) the power is shared among them, like the Fox."), this};
    warn->setWordWrap (true);
    warn->setStyleSheet ("QLabel {color: #8a5a00; background: #fff6e0; border: 1px solid #f0d28a; border-radius: 6px; padding: 6px 9px;}");
    v->addWidget (warn);
  }
}
