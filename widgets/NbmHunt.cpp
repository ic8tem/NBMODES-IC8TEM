// NBMODES-IC8TEM - Caccia W&P+ (GPLv3), vedi NbmHunt.hpp
#include "NbmHunt.hpp"

#include <QApplication>
#include <QCheckBox>
#include <QComboBox>
#include <QDateTime>
#include <QEvent>
#include <QHBoxLayout>
#include <QLabel>
#include <QSettings>
#include <QSpinBox>
#include <QToolButton>
#include <QVBoxLayout>

namespace nbm
{
  void HuntSettings::load (QSettings * s)
  {
    s->beginGroup ("NBM/Hunt");
    pounce = s->value ("Pounce", pounce).toBool ();
    queueOn = s->value ("QueueOn", queueOn).toBool ();
    queue = s->value ("Queue").toStringList ();
    newDxcc = s->value ("NewDxcc", newDxcc).toBool ();
    newGridBand = s->value ("NewGridBand", newGridBand).toBool ();
    lotwOnly = s->value ("LotwOnly", lotwOnly).toBool ();
    pskFirst = s->value ("PskFirst", pskFirst).toBool ();
    minSnr = s->value ("MinSnr", minSnr).toInt ();
    continents = s->value ("Continents", continents).toString ();
    autoCq = s->value ("AutoCq", autoCq).toBool ();
    autoCqTimes = s->value ("AutoCqTimes", autoCqTimes).toInt ();
    autoAnswer = s->value ("AutoAnswer", autoAnswer).toBool ();
    alternate = s->value ("Alternate", alternate).toBool ();
    qsoLimit = s->value ("QsoLimit", qsoLimit).toInt ();
    listenEvery = s->value ("ListenEvery", listenEvery).toInt ();
    listenCycles = s->value ("ListenCycles", listenCycles).toInt ();
    rr73 = s->value ("Rr73", rr73).toBool ();
    idleStop = s->value ("IdleStop", idleStop).toBool ();
    idleMinutes = s->value ("IdleMinutes", idleMinutes).toInt ();
    s->endGroup ();
  }

  void HuntSettings::save (QSettings * s) const
  {
    s->beginGroup ("NBM/Hunt");
    s->setValue ("Pounce", pounce);
    s->setValue ("QueueOn", queueOn);
    s->setValue ("Queue", queue);
    s->setValue ("NewDxcc", newDxcc);
    s->setValue ("NewGridBand", newGridBand);
    s->setValue ("LotwOnly", lotwOnly);
    s->setValue ("PskFirst", pskFirst);
    s->setValue ("MinSnr", minSnr);
    s->setValue ("Continents", continents);
    s->setValue ("AutoCq", autoCq);
    s->setValue ("AutoCqTimes", autoCqTimes);
    s->setValue ("AutoAnswer", autoAnswer);
    s->setValue ("Alternate", alternate);
    s->setValue ("QsoLimit", qsoLimit);
    s->setValue ("ListenEvery", listenEvery);
    s->setValue ("ListenCycles", listenCycles);
    s->setValue ("Rr73", rr73);
    s->setValue ("IdleStop", idleStop);
    s->setValue ("IdleMinutes", idleMinutes);
    s->endGroup ();
  }

  int huntScore (HuntSettings const& s, HuntCandidate const& c, QString * reason)
  {
    if (c.call.isEmpty () || c.workedCallBand) return -1;            // mai un doppio sulla banda
    if (s.queueOn)
      {
        int const q = s.queue.indexOf (c.call);
        if (q >= 0)
          {
            if (reason) *reason = QObject::tr ("priority queue %1").arg (q + 1);
            return 100000 - q;                                         // la coda viene prima di tutto
          }
      }
    if (c.snr < s.minSnr) return -1;
    if (s.lotwOnly && !c.lotw) return -1;
    if (s.continents != "*" && !s.continents.split (' ', Qt::SkipEmptyParts).contains (c.continent)) return -1;
    int score = 0;
    if (s.newDxcc && c.newDxcc) {score += 1000; if (reason) *reason = QObject::tr ("new DXCC");}
    else if (s.newGridBand && (c.newGridBand || c.newCallBand))
      {
        score += c.newGridBand ? 500 : 300;
        if (reason) *reason = c.newGridBand ? QObject::tr ("new grid on the band") : QObject::tr ("new on the band");
      }
    else return -1;                                                    // niente di nuovo: non si chiama
    if (s.pskFirst && c.heardMe) score += 200;
    score += qBound (-30, c.snr, 30);
    return score;
  }

  namespace
  {
    qint64 g_lastInput = 0;
    class ActivityWatch : public QObject
    {
    public:
      bool eventFilter (QObject * o, QEvent * e) override
      {
        switch (e->type ())
          {
          case QEvent::KeyPress:
          case QEvent::MouseButtonPress:
          case QEvent::Wheel:
            g_lastInput = QDateTime::currentMSecsSinceEpoch ();
            break;
          default:
            break;
          }
        return QObject::eventFilter (o, e);
      }
    };
  }

  qint64 lastUserInputMs () {return g_lastInput ? g_lastInput : QDateTime::currentMSecsSinceEpoch ();}

  void installUserActivityWatch ()
  {
    static ActivityWatch watch;
    if (!g_lastInput) g_lastInput = QDateTime::currentMSecsSinceEpoch ();
    if (qApp) qApp->installEventFilter (&watch);
  }

  HuntDialog::HuntDialog (HuntSettings * s, QWidget * parent)
    : QDialog {parent, Qt::Tool}
    , s_ {s}
  {
    setWindowTitle (tr ("Hunt W&P+"));
    setMinimumWidth (380);
    auto * v = new QVBoxLayout {this};
    v->setSpacing (6);
    auto * title = new QLabel {tr ("Hunt W&P+"), this};
    QFont tf = title->font (); tf.setBold (true); tf.setPointSizeF (tf.pointSizeF () * 1.15); title->setFont (tf);
    v->addWidget (title);
    auto * sub = new QLabel {tr ("opens with ⚙ next to the button"), this};
    sub->setObjectName ("nbmMuted");
    v->addWidget (sub);
    auto section = [&] (QString const& t) {
        auto * l = new QLabel {t.toUpper (), this};
        QFont f = l->font (); f.setBold (true); f.setPointSizeF (f.pointSizeF () * 0.92); l->setFont (f);
        l->setContentsMargins (0, 8, 0, 0);
        v->addWidget (l);
      };
    auto check = [&] (QString const& t, bool * value, QHBoxLayout * row = nullptr) {
        auto * c = new QCheckBox {t, this};
        c->setChecked (*value);
        connect (c, &QCheckBox::toggled, this, [this, value] (bool on) {*value = on; Q_EMIT changed ();});
        if (row) row->addWidget (c); else v->addWidget (c);
        return c;
      };
    auto spin = [&] (int lo, int hi, QString const& suffix, int * value) {
        auto * sp = new QSpinBox {this};
        sp->setRange (lo, hi);
        sp->setSuffix (suffix);
        sp->setValue (*value);
        connect (sp, QOverload<int>::of (&QSpinBox::valueChanged), this, [this, value] (int x) {*value = x; Q_EMIT changed ();});
        return sp;
      };

    section (tr ("Target"));
    check (tr ("Lock on a callsign until the QSO ends (Pounce)"), &s_->pounce);
    {
      auto * row = new QHBoxLayout;
      check (tr ("Priority queue"), &s_->queueOn, row);
      row->addStretch (1);
      auto * h = new QLabel {tr ("Ctrl + double click = add"), this};
      h->setObjectName ("nbmMuted");
      row->addWidget (h);
      v->addLayout (row);
    }
    chips_ = new QHBoxLayout;
    chips_->setSpacing (4);
    v->addLayout (chips_);
    refreshQueue ();

    section (tr ("Who to call next (Auto Call Next)"));
    check (tr ("New DXCC"), &s_->newDxcc);
    check (tr ("New grid / new band"), &s_->newGridBand);
    check (tr ("LoTW users only"), &s_->lotwOnly);
    check (tr ("Stations hearing me first (PSKReporter) 📶"), &s_->pskFirst);
    {
      auto * row = new QHBoxLayout;
      row->addWidget (new QLabel {tr ("Minimum SNR"), this});
      row->addWidget (spin (-30, 10, tr (" dB"), &s_->minSnr));
      row->addWidget (new QLabel {tr ("Continents"), this});
      auto * cont = new QComboBox {this};
      cont->addItem (tr ("all"), "*");
      for (auto const& c : {"EU", "AF", "AS", "NA", "SA", "OC", "AN"}) cont->addItem (c, c);
      cont->addItem (tr ("outside Europe"), "AF AS NA SA OC AN");
      int const i = cont->findData (s_->continents);
      cont->setCurrentIndex (i < 0 ? 0 : i);
      connect (cont, QOverload<int>::of (&QComboBox::currentIndexChanged), this, [this, cont] (int) {
          s_->continents = cont->currentData ().toString (); Q_EMIT changed ();});
      row->addWidget (cont);
      row->addStretch (1);
      v->addLayout (row);
    }

    section (tr ("Automatic (Auto CQ / Auto Answer)"));
    {
      auto * row = new QHBoxLayout;
      check (tr ("Auto CQ: calls CQ by itself"), &s_->autoCq, row);
      row->addWidget (spin (1, 99, tr (" times"), &s_->autoCqTimes));
      row->addStretch (1);
      v->addLayout (row);
    }
    check (tr ("Auto Answer: answers the filtered stations by itself"), &s_->autoAnswer);
    check (tr ("Alternate CQ and answers"), &s_->alternate);

    section (tr ("Limits and safety"));
    {
      auto * row = new QHBoxLayout;
      row->addWidget (new QLabel {tr ("QSOs per session"), this});
      row->addWidget (spin (1, 999, {}, &s_->qsoLimit));
      row->addStretch (1);
      v->addLayout (row);
    }
    {
      auto * row = new QHBoxLayout;
      row->addWidget (new QLabel {tr ("Listen without TX every"), this});
      row->addWidget (spin (1, 99, tr (" QSOs"), &s_->listenEvery));
      row->addWidget (new QLabel {tr ("for"), this});
      row->addWidget (spin (0, 20, tr (" cycles"), &s_->listenCycles));
      row->addStretch (1);
      v->addLayout (row);
    }
    check (tr ("Quick RR73 (double click on Tx2)"), &s_->rr73);
    {
      auto * row = new QHBoxLayout;
      check (tr ("Stop if the operator touches nothing for"), &s_->idleStop, row);
      row->addWidget (spin (1, 120, tr (" min"), &s_->idleMinutes));
      row->addStretch (1);
      v->addLayout (row);
    }
    auto * foot = new QLabel {tr ("The TX watchdog and the inactivity stop stay always at hand; they can be switched off."), this};
    foot->setObjectName ("nbmMuted");
    foot->setWordWrap (true);
    v->addWidget (foot);
  }

  void HuntDialog::refreshQueue ()
  {
    if (!chips_) return;
    while (auto * it = chips_->takeAt (0))
      {
        if (auto * w = it->widget ()) w->deleteLater ();
        delete it;
      }
    int i = 0;
    for (auto const& call : s_->queue)
      {
        auto * b = new QToolButton {this};
        b->setText (call);
        b->setToolTip (tr ("Click to remove %1 from the queue").arg (call));
        b->setStyleSheet (i == 0 ? "QToolButton {font-family: 'Courier New'; border: 1px solid #d6c500; border-radius: 10px; padding: 1px 8px; background: #ffef3a;}"
                                 : "QToolButton {font-family: 'Courier New'; border: 1px solid #D5DCEA; border-radius: 10px; padding: 1px 8px; background: #fff;}");
        connect (b, &QToolButton::clicked, this, [this, call] {s_->queue.removeAll (call); refreshQueue (); Q_EMIT changed ();});
        chips_->addWidget (b);
        ++i;
      }
    chips_->addStretch (1);
  }
}
