// NBMODES-IC8TEM - Bande programmate per FT8 (GPLv3), vedi NbmBandSchedule.hpp
#include "NbmBandSchedule.hpp"

#include <QCheckBox>
#include <QComboBox>
#include <QDateTime>
#include <QDialogButtonBox>
#include <QGridLayout>
#include <QLabel>
#include <QSettings>
#include <QVBoxLayout>

namespace nbm
{
  namespace
  {
    QString hourKey (int h) {return QString {"H%1"}.arg (h, 2, 10, QChar {'0'});}
  }

  void BandSchedule::load (QSettings * s)
  {
    s->beginGroup ("NBM/BandSchedule");
    on = s->value ("On", false).toBool ();
    for (int h = 0; h < 24; ++h) band[h] = s->value (hourKey (h)).toString ().trimmed ();
    s->endGroup ();
  }

  void BandSchedule::save (QSettings * s) const
  {
    s->beginGroup ("NBM/BandSchedule");
    s->setValue ("On", on);
    for (int h = 0; h < 24; ++h) s->setValue (hourKey (h), band[h]);
    s->endGroup ();
  }

  QString BandSchedule::bandForHour (int utcHour) const
  {
    if (utcHour < 0 || utcHour > 23) return {};
    return band[utcHour];
  }

  // IC8TEM-Claude (4/12, prove simulate): logica spostata qui da MainWindow::nbmBandScheduleTick
  // senza cambiarla (vedi NbmBandSchedule.hpp)
  void bandScheduleNoteActivity (qint64 & busyMs, QString & lastQso, qint64 nowMs,
                                 bool txActive, QsoProgress progress, QString const& dxCall)
  {
    if (txActive) busyMs = nowMs;
    auto const qsoSig = QString::number (static_cast<int> (progress)) + ' ' + dxCall;
    if (qsoSig != lastQso)
      {
        if (!lastQso.isNull () && progress != QsoProgress::Calling) busyMs = nowMs;
        lastQso = qsoSig;
      }
  }

  bool bandScheduleQsoOpen (QsoProgress progress, qint64 nowMs, qint64 busyMs)
  {
    return progress != QsoProgress::Calling && progress != QsoProgress::Signoff
      && nowMs - busyMs < 3 * 60 * 1000;
  }

  BandScheduleStep bandScheduleStep (BandSchedule const& sched, bool modeIsFt8, qint64 nowMs,
                                     int doneHour, QString const& currentBand)
  {
    BandScheduleStep r;
    if (!sched.on || !modeIsFt8) return r;
    // il minuteTimer gira libero e può scattare fino a ~1 s prima del minuto: se sono in
    // anticipo aspetto il confine, così leggo l'ora nuova e il cambio cade sul bordo del periodo
    auto const msInMinute = nowMs % (60 * 1000);
    if (msInMinute > 30 * 1000)
      {
        r.kind = BandScheduleStep::WaitBoundary;
        r.retryInMs = static_cast<int> (60 * 1000 - msInMinute) + 100;
        return r;
      }
    r.hour = QDateTime::fromMSecsSinceEpoch (nowMs, Qt::UTC).time ().hour ();
    if (r.hour == doneHour)
      {
        r.kind = BandScheduleStep::AlreadyDone;
        return r;
      }
    r.target = sched.bandForHour (r.hour);
    r.kind = (r.target.isEmpty () || currentBand == r.target) ? BandScheduleStep::Settled
                                                              : BandScheduleStep::Pending;
    return r;
  }

  char const * bandScheduleBlockReason (BandScheduleBlockers const& b)
  {
    // a Monitor spento o con la radio lasciata all'operatore la manopola non si tocca
    if (!b.monitoring) return "Monitor spento";
    if (b.radioModeYielded) return "modo della radio cambiato dall'operatore";
    if (b.transmitting) return "in trasmissione";
    if (b.tune) return "Tune attivo";
    if (b.txEnabled) return "Enable TX attivo";
    if (b.qsoOpen) return "QSO in corso";
    if (b.multiAnswerInQso) return "Multi Answer in QSO";
    if (b.huntActive) return "Hunt attivo";
    if (b.bandHopping) return "Band Hopping acceso";
    if (b.recoveryRequired) return "frequenza della radio da ripristinare";
    if (!b.changeAllowed) return "cambio frequenza non permesso ora";
    return nullptr;
  }

  BandScheduleDialog::BandScheduleDialog (BandSchedule * s, QStringList const& bands, QWidget * parent)
    : QDialog {parent}
    , s_ {s}
  {
    setWindowTitle (tr ("FT8 band schedule"));
    auto * v = new QVBoxLayout {this};
    v->setSpacing (6);
    on_ = new QCheckBox {tr ("Use band schedule (FT8)"), this};
    on_->setChecked (s_->on);
    v->addWidget (on_);
    auto * hint = new QLabel {tr ("At the start of each UTC hour the program moves to the chosen FT8 band, "
                                  "only when it is not transmitting and not in a QSO (otherwise it retries every minute)."), this};
    hint->setObjectName ("nbmMuted");
    hint->setWordWrap (true);
    v->addWidget (hint);

    // IC8TEM-Claude (4/12, JTDX-2): griglia 12 righe x 2 colonne (00-11 a sinistra, 12-23 a destra)
    auto * g = new QGridLayout;
    g->setHorizontalSpacing (10);
    g->setVerticalSpacing (3);
    for (int h = 0; h < 24; ++h)
      {
        auto * c = new QComboBox {this};
        c->addItem (tr ("No change"), QString {});
        for (auto const& b : bands) c->addItem (b, b);
        auto const cur = s_->band[h];
        if (!cur.isEmpty ())
          {
            auto i = c->findData (cur);
            if (i < 0)      // banda salvata che non c'è più nell'elenco FT8: la mostro comunque
              {
                c->addItem (cur, cur);
                i = c->count () - 1;
              }
            c->setCurrentIndex (i);
          }
        combo_[h] = c;
        int const row = h % 12;
        int const col = (h / 12) * 2;
        g->addWidget (new QLabel {tr ("%1-%2 UTC").arg (h, 2, 10, QChar {'0'}).arg ((h + 1) % 24, 2, 10, QChar {'0'}), this}, row, col);
        g->addWidget (c, row, col + 1);
      }
    v->addLayout (g);

    auto * bb = new QDialogButtonBox {QDialogButtonBox::Ok | QDialogButtonBox::Cancel, this};
    connect (bb, &QDialogButtonBox::accepted, this, [this] {apply (); accept ();});
    connect (bb, &QDialogButtonBox::rejected, this, &QDialog::reject);
    v->addWidget (bb);
  }

  void BandScheduleDialog::apply ()
  {
    s_->on = on_->isChecked ();
    for (int h = 0; h < 24; ++h) s_->band[h] = combo_[h]->currentData ().toString ();
    Q_EMIT changed ();
  }
}
