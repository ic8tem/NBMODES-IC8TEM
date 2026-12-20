// SPDX-License-Identifier: GPL-3.0-or-later
// NBMODES-IC8TEM, voce 531 (19/12, IT9SVJ): linguetta «CPU LOAD» delle Impostazioni. Vedi NbmCpuLoadPage.hpp e NbmCpuLoad.hpp.
#include "NbmCpuLoadPage.hpp"

#include <QCheckBox>
#include <QComboBox>
#include <QFrame>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QLocale>
#include <QPushButton>
#include <QTimer>
#include <QVBoxLayout>

#include "NbmCpuLoad.hpp"
#include "widgets/MessageBox.hpp"

namespace nbm
{
  namespace
  {
    using namespace cpuload;

    QString loadName (Load l)
    {
      switch (l)
        {
        case Load::Light: return CpuLoadPage::tr ("light");
        case Load::Medium: return CpuLoadPage::tr ("medium");
        case Load::Heavy: return CpuLoadPage::tr ("heavy");
        case Load::VeryHeavy: return CpuLoadPage::tr ("very heavy");
        }
      return {};
    }

    // colori leggibili sia col tema chiaro sia con quello scuro
    QString loadColor (Load l)
    {
      switch (l)
        {
        case Load::Light: return QStringLiteral ("#2e9d4f");
        case Load::Medium: return QStringLiteral ("#c98a00");
        case Load::Heavy: return QStringLiteral ("#e0661b");
        case Load::VeryHeavy: return QStringLiteral ("#d63b3b");
        }
      return {};
    }

    QString adviceName (Advice a)
    {
      switch (a)
        {
        case Advice::Fine: return CpuLoadPage::tr ("fine");
        case Advice::Careful: return CpuLoadPage::tr ("with care");
        case Advice::NotRecommended: return CpuLoadPage::tr ("not recommended");
        }
      return {};
    }

    QString adviceColor (Advice a)
    {
      return a == Advice::Fine ? loadColor (Load::Light) : a == Advice::Careful ? loadColor (Load::Medium) : loadColor (Load::VeryHeavy);
    }

    QString number (double v, int decimals = 0)
    {
      return QLocale {}.toString (v, 'f', decimals);
    }

    QString cpuText (double cpu) {return cpu <= 0 ? QStringLiteral ("0") : cpu < 1 ? QStringLiteral ("<1") : number (cpu);}
    QString ramText (double ram) {return ram <= 0 ? QStringLiteral ("0") : ram < 1 ? QStringLiteral ("<1") : number (ram);}
  }

  CpuLoadPage::CpuLoadPage (QWidget * parent)
    : QWidget {parent}
  {
    setObjectName (QStringLiteral ("nbmCpuLoadPage"));
    auto * v = new QVBoxLayout {this};

    auto * intro = new QLabel {tr ("All the options that weigh on the CPU and on the memory (RAM), in one place. Each box is "
                                   "the same as the one in its usual place: what you change here goes there when you press "
                                   "OK. Load = average share of ONE core of an old PC (a core of an old PC is worth about a "
                                   "third of a core of a modern i7) and MB of RAM, added when the option is on."), this};
    intro->setWordWrap (true);
    v->addWidget (intro);

    // in alto: stima con le scelte attuali e misura vera di adesso (stessa fonte di Aiuto › Risorse)
    {
      auto * box = new QFrame {this};
      box->setObjectName (QStringLiteral ("nbmCpuLoadTotals"));
      box->setFrameShape (QFrame::StyledPanel);
      auto * bl = new QVBoxLayout {box};
      pcInfo_ = new QLabel {box};
      pcInfo_->setObjectName (QStringLiteral ("nbmCpuLoadPc"));
      pcInfo_->setWordWrap (true);
      bl->addWidget (pcInfo_);
      estimate_ = new QLabel {box};
      estimate_->setObjectName (QStringLiteral ("nbmCpuLoadEstimate"));
      estimate_->setWordWrap (true);
      bl->addWidget (estimate_);
      usage_ = new QLabel {box};
      usage_->setObjectName (QStringLiteral ("nbmCpuLoadUsage"));
      usage_->setWordWrap (true);
      usage_->setToolTip (tr ("<html><head/><body><p>Measured now, every 3 seconds while this tab is open: NBMODES and its "
                              "decoders together, the same numbers as Help › Resources (RAM and CPU).</p><p>RAM in use = "
                              "physical memory; committed = memory reserved by the program (also what Windows keeps on "
                              "disk).</p></body></html>"));
      bl->addWidget (usage_);
      auto * h = new QHBoxLayout;
      light_ = new QPushButton {tr ("Light profile for old PCs…"), box};
      light_->setObjectName (QStringLiteral ("nbmCpuLoadLight"));
      light_->setToolTip (tr ("<html><head/><body><p>Turns off the heavy options that are not needed to make QSOs (after "
                              "a confirmation that lists them). The choices go to their usual places when you press OK; "
                              "Cancel leaves everything as it was.</p></body></html>"));
      connect (light_, &QPushButton::clicked, this, &CpuLoadPage::askLightProfile);
      h->addWidget (light_);
      h->addStretch (1);
      bl->addLayout (h);
      v->addWidget (box);
    }

    // l'elenco: una griglia sola, cosi' le colonne restano allineate fra i gruppi
    auto * list = new QWidget {this};
    auto * g = new QGridLayout {list};
    g->setContentsMargins (0, 0, 0, 0);
    g->setHorizontalSpacing (12);
    int r = 0;
    auto head = [&] (int col, QString const& text, QString const& tip) {
        auto * l = new QLabel {QStringLiteral ("<b>%1</b>").arg (text.toHtmlEscaped ()), list};
        l->setToolTip (tip);
        g->addWidget (l, r, col, col == 0 ? Qt::AlignLeft : Qt::AlignCenter);
      };
    head (0, tr ("Option"), {});
    head (1, tr ("Load"), tr ("light: under 3% of an old core and under 20 MB; medium: 3-15% or 20-60 MB; heavy: 15-40% or "
                              "60-150 MB; very heavy: over 40%, over 150 MB, or one more decoder process at every period"));
    head (2, tr ("CPU %"), tr ("Average percentage of ONE core of an old PC, added when the option is on"));
    head (3, tr ("MB"), tr ("MB of RAM added when the option is on"));
    head (4, tr ("Old PC"), tr ("Judgement for an old PC: 2 cores, 4 GB of RAM, Windows 7"));
    head (5, tr ("This PC"), tr ("Judgement for the PC NBMODES is running on now"));
    ++r;

    auto const& opts = options ();
    auto const groups = groupNames ();
    for (int gi = 0; gi < groups.size (); ++gi)
      {
        bool any = false;
        for (auto const& o : opts) any = any || o.group == gi;
        if (!any) continue;
        auto * title = new QLabel {QStringLiteral ("<b>%1</b>").arg (tr (groups[gi]).toHtmlEscaped ()), list};
        title->setContentsMargins (0, r > 1 ? 8 : 2, 0, 0);
        g->addWidget (title, r++, 0, 1, 6);
        for (int i = 0; i < opts.size (); ++i)
          {
            auto const& o = opts[i];
            if (o.group != gi) continue;
            Row row;
            row.index = i;
            QString tip = QStringLiteral ("<html><head/><body><p><b>%1</b></p><p>%2</p><p>%3</p>")
                            .arg (tr (o.name).toHtmlEscaped (), tr ("Usual place: %1").arg (tr (o.where)).toHtmlEscaped (),
                                  tr ("When it weighs: %1").arg (tr (o.when)).toHtmlEscaped ());
            if (o.note) tip += QStringLiteral ("<p>%1</p>").arg (tr (o.note).toHtmlEscaped ());
            tip += QStringLiteral ("<p><i>%1</i></p></body></html>")
                     .arg ((o.measured ? tr ("Numbers measured (studies 390-490, on an i7, brought to an old core).")
                                       : tr ("Numbers estimated from the code.")).toHtmlEscaped ());
            QWidget * ctl;
            if (isChoice (o))
              {
                auto * w = new QWidget {list};
                auto * hl = new QHBoxLayout {w};
                hl->setContentsMargins (0, 0, 0, 0);
                auto * name = new QLabel {tr (o.name), w};
                hl->addWidget (name);
                row.combo = new QComboBox {w};
                for (auto const& c : o.choices) row.combo->addItem (tr (c.label));
                row.combo->setObjectName (QStringLiteral ("nbmCpuLoad_") + QLatin1String {o.id});
                name->setBuddy (row.combo);
                hl->addWidget (row.combo);
                hl->addStretch (1);
                ctl = w;
                connect (row.combo, QOverload<int>::of (&QComboBox::currentIndexChanged), this, [this, i] (int) {
                    auto& rr = rows_[rowOf_.value (QLatin1String {options ()[i].id})];
                    if (!loading_)
                      {
                        auto const it = bindings_.constFind (QLatin1String {options ()[i].id});
                        if (it != bindings_.cend () && it->live && it->set) it->set (rowValue (rr));
                      }
                    refreshRow (rr);
                    refreshTotals ();
                  });
              }
            else
              {
                row.check = new QCheckBox {tr (o.name), list};
                row.check->setObjectName (QStringLiteral ("nbmCpuLoad_") + QLatin1String {o.id});
                ctl = row.check;
                connect (row.check, &QCheckBox::toggled, this, [this, i] (bool) {
                    auto& rr = rows_[rowOf_.value (QLatin1String {options ()[i].id})];
                    if (!loading_)
                      {
                        auto const it = bindings_.constFind (QLatin1String {options ()[i].id});
                        if (it != bindings_.cend () && it->live && it->set) it->set (rowValue (rr));
                      }
                    refreshRow (rr);
                    refreshTotals ();
                  });
              }
            ctl->setToolTip (tip);
            ctl->setEnabled (false);   // finche' non c'e' l'aggancio (bind)
            g->addWidget (ctl, r, 0);
            row.load = new QLabel {list};
            row.cpu = new QLabel {list};
            row.ram = new QLabel {list};
            row.oldPc = new QLabel {list};
            row.thisPc = new QLabel {list};
            g->addWidget (row.load, r, 1, Qt::AlignCenter);
            g->addWidget (row.cpu, r, 2, Qt::AlignRight | Qt::AlignVCenter);
            g->addWidget (row.ram, r, 3, Qt::AlignRight | Qt::AlignVCenter);
            g->addWidget (row.oldPc, r, 4, Qt::AlignCenter);
            g->addWidget (row.thisPc, r, 5, Qt::AlignCenter);
            for (auto * l : {row.load, row.cpu, row.ram, row.oldPc, row.thisPc}) l->setToolTip (tip);
            rowOf_.insert (QLatin1String {o.id}, rows_.size ());
            rows_.append (row);
            ++r;
          }
      }
    g->setColumnStretch (0, 1);
    v->addWidget (list);
    v->addStretch (1);

    timer_ = new QTimer {this};
    timer_->setInterval (3000);
    connect (timer_, &QTimer::timeout, this, [this] {measure ();});

    for (auto& row : rows_) refreshRow (row);
    setPcInfo (0, 0);
  }

  void CpuLoadPage::bind (QString const& id, Binding const& b)
  {
    if (!rowOf_.contains (id)) return;
    bindings_.insert (id, b);
    sourceChanged (id);
    updateEnabled (rows_[rowOf_.value (id)]);
  }

  // si cambia da qui solo con un set, col posto originale disponibile e con uno stato noto.
  // IC8TEM-Claude (19/12, voce 531, IT9SVJ, revisione): una casella a meta' (stato non noto) resta spenta: il primo clic non
  // darebbe toggled e i clic dopo tornerebbero a «non noto»; senza il posto originale il set non farebbe niente
  bool CpuLoadPage::canEdit (Row const& r) const
  {
    auto const it = bindings_.constFind (QLatin1String {options ()[r.index].id});
    if (it == bindings_.cend () || !it->set || (it->enabled && !it->enabled ())) return false;
    return r.loaded >= 0 || rowValue (r) >= 0;
  }

  void CpuLoadPage::updateEnabled (Row& r)
  {
    bool const editable = canEdit (r);
    if (r.check) r.check->setEnabled (editable);
    if (r.combo) r.combo->parentWidget ()->setEnabled (editable);
  }

  void CpuLoadPage::setProbe (std::function<Usage (bool restart)> probe)
  {
    probe_ = std::move (probe);
  }

  void CpuLoadPage::setPcInfo (int cores, double totalRamMB)
  {
    cores_ = cores;
    totalRamMB_ = totalRamMB;
    if (cores > 0)
      pcInfo_->setText (tr ("This PC: %1 cores, %2 GB of RAM: %3.")
                        .arg (cores).arg (number (totalRamMB / 1024., 1))
                        .arg (weakPc (cores, totalRamMB) ? tr ("an old or small PC, keep the heavy options off")
                                                         : tr ("strong enough for most options")));
    else
      pcInfo_->setText (tr ("This PC: not known."));
    for (auto& row : rows_) refreshRow (row);
    refreshTotals ();
  }

  void CpuLoadPage::load ()
  {
    loading_ = true;
    for (auto& row : rows_)
      {
        auto const id = QLatin1String {options ()[row.index].id};
        auto const it = bindings_.constFind (id);
        int const v = it != bindings_.cend () && it->get ? it->get () : -1;
        setRowValue (row, v);
        row.loaded = v;
      }
    loading_ = false;
    for (auto& row : rows_)
      {
        updateEnabled (row);
        refreshRow (row);
      }
    refreshTotals ();
  }

  bool CpuLoadPage::save ()
  {
    bool changed = false;
    for (auto& row : rows_)
      {
        int const v = rowValue (row);
        if (v < 0 || v == row.loaded) continue;
        auto const it = bindings_.constFind (QLatin1String {options ()[row.index].id});
        if (it == bindings_.cend () || !it->set || (it->enabled && !it->enabled ())) continue;
        if (!it->live) it->set (v);   // le caselle delle Impostazioni (live) sono gia' cambiate e le salva l'OK
        row.loaded = v;
        changed = true;
      }
    return changed;
  }

  void CpuLoadPage::sourceChanged (QString const& id)
  {
    auto const r = rowOf_.constFind (id);
    auto const b = bindings_.constFind (id);
    if (r == rowOf_.cend () || b == bindings_.cend () || !b->get) return;
    auto& row = rows_[*r];
    loading_ = true;
    setRowValue (row, b->get ());
    loading_ = false;
    updateEnabled (row);
    refreshRow (row);
    refreshTotals ();
  }

  int CpuLoadPage::value (QString const& id) const
  {
    auto const r = rowOf_.constFind (id);
    return r == rowOf_.cend () ? -1 : rowValue (rows_[*r]);
  }

  void CpuLoadPage::setValue (QString const& id, int v)
  {
    auto const r = rowOf_.constFind (id);
    if (r == rowOf_.cend ()) return;
    auto& row = rows_[*r];
    if (row.check && row.check->isEnabled ()) row.check->setChecked (v != 0);
    if (row.combo && row.combo->isEnabled () && row.combo->parentWidget ()->isEnabled () && v >= 0 && v < row.combo->count ())
      row.combo->setCurrentIndex (v);
  }

  int CpuLoadPage::rowValue (Row const& r) const
  {
    // una riga senza aggancio non ha uno stato noto: non conta nella stima e il profilo leggero non la tocca
    if (!bindings_.contains (QLatin1String {options ()[r.index].id})) return -1;
    if (r.check) return r.check->isTristate () && r.check->checkState () == Qt::PartiallyChecked ? -1 : r.check->isChecked () ? 1 : 0;
    if (r.combo) return r.combo->currentIndex ();
    return -1;
  }

  void CpuLoadPage::setRowValue (Row& r, int v)
  {
    if (r.check)
      {
        // stato non noto: casella a meta'
        r.check->setTristate (v < 0);
        r.check->setCheckState (v < 0 ? Qt::PartiallyChecked : v ? Qt::Checked : Qt::Unchecked);
        if (v >= 0) r.check->setTristate (false);
      }
    if (r.combo) r.combo->setCurrentIndex (v >= 0 && v < r.combo->count () ? v : -1);
  }

  void CpuLoadPage::refreshRow (Row& r)
  {
    auto const& o = options ()[r.index];
    int v = rowValue (r);
    // casella: classe e costi di quando e' accesa; scelta: del valore scelto (o del piu' pesante se non noto)
    if (!isChoice (o)) v = 1;
    else if (v < 0)
      {
        v = 0;
        for (int k = 1; k < o.choices.size (); ++k)
          if (loadOf (o, k) > loadOf (o, v)) v = k;
      }
    auto const load = loadOf (o, v);
    auto const c = cost (o, v);
    r.load->setText (QStringLiteral ("<span style=\"color:%1\"><b>%2</b></span>").arg (loadColor (load), loadName (load).toHtmlEscaped ()));
    r.cpu->setText (cpuText (c.first));
    r.ram->setText (ramText (c.second));
    auto const oldPc = advise (load, 2, 4096);
    r.oldPc->setText (QStringLiteral ("<span style=\"color:%1\">%2</span>").arg (adviceColor (oldPc), adviceName (oldPc).toHtmlEscaped ()));
    if (cores_ > 0)
      {
        auto const here = advise (load, cores_, totalRamMB_);
        r.thisPc->setText (QStringLiteral ("<span style=\"color:%1\">%2</span>").arg (adviceColor (here), adviceName (here).toHtmlEscaped ()));
      }
    else r.thisPc->setText (QStringLiteral ("?"));
  }

  QString CpuLoadPage::estimateText () const
  {
    QVector<int> values (options ().size (), -1);
    int unknown = 0;
    for (auto const& row : rows_)
      {
        values[row.index] = rowValue (row);
        if (values[row.index] < 0) ++unknown;
      }
    auto const e = estimate (options (), values, 2);
    QString t = tr ("Estimate with these choices on an old PC with 2 cores: about %1% of the whole PC (%2% of one core) "
                    "and %3 MB of RAM, in FT8 while decoding.")
                  .arg (number (e.cpuOfPc)).arg (number (e.cpuOneCore)).arg (number (e.ramMB));
    if (e.cpuOfPc >= 90) t += QLatin1Char {' '} + tr ("Too much: the decodes will arrive late. Use the light profile.");
    else if (e.cpuOfPc >= 70) t += QLatin1Char {' '} + tr ("High: turn off some heavy option.");
    if (unknown) t += QLatin1Char {' '} + tr ("Options not counted (state not known): %1.").arg (unknown);
    return t;
  }

  QString CpuLoadPage::usageText () const
  {
    if (last_.ramMB < 0) return tr ("Measured now (as in Help › Resources): not available yet.");
    return tr ("Measured now (as in Help › Resources): RAM in use %1 MB (%2% of the PC), committed %3 MB, CPU %4.")
             .arg (number (last_.ramMB)).arg (last_.ramPct < 0 ? QStringLiteral ("?") : number (last_.ramPct, 1))
             .arg (last_.commitMB < 0 ? QStringLiteral ("?") : number (last_.commitMB))
             .arg (last_.cpuPct < 0 ? QStringLiteral ("…") : tr ("%1% of the PC").arg (number (last_.cpuPct, 1)));
  }

  // valori per il profilo leggero: le righe che non si possono cambiare da qui restano fuori
  QVector<int> CpuLoadPage::editableValues () const
  {
    QVector<int> values (options ().size (), -1);
    for (auto const& row : rows_)
      if (canEdit (row)) values[row.index] = rowValue (row);
    return values;
  }

  void CpuLoadPage::refreshTotals ()
  {
    estimate_->setText (estimateText ());
    usage_->setText (usageText ());
  }

  void CpuLoadPage::measure (bool restart)
  {
    if (!probe_) return;
    last_ = probe_ (restart);
    usage_->setText (usageText ());
  }

  void CpuLoadPage::showEvent (QShowEvent * e)
  {
    QWidget::showEvent (e);
    if (probe_)
      {
        measure (true);
        timer_->start ();
      }
  }

  void CpuLoadPage::hideEvent (QHideEvent * e)
  {
    timer_->stop ();   // nessuna misura a linguetta chiusa
    QWidget::hideEvent (e);
  }

  int CpuLoadPage::applyLightProfile ()
  {
    auto const changes = lightProfile (options (), editableValues ());
    for (auto const& c : changes) setValue (QLatin1String {options ()[c.first].id}, c.second);
    return changes.size ();
  }

  void CpuLoadPage::askLightProfile ()
  {
    auto const changes = lightProfile (options (), editableValues ());
    if (changes.isEmpty ())
      {
        MessageBox::information_message (this, tr ("The light profile is already in use: no heavy option to turn off."));
        return;
      }
    QStringList names;
    for (auto const& c : changes)
      {
        auto const& o = options ()[c.first];
        names << (isChoice (o) ? tr ("%1: %2").arg (tr (o.name), tr (o.choices[c.second].label)) : tr (o.name));
      }
    if (MessageBox::query_message (this, tr ("Light profile for old PCs"),
                                   tr ("These options will change:\n\n• %1\n\nThe change is saved when you press OK in the "
                                       "Settings; Cancel leaves everything as it was.").arg (names.join (QStringLiteral ("\n• "))))
        != MessageBox::Yes)
      return;
    applyLightProfile ();
  }
}
