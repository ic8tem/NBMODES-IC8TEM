// NBMODES-IC8TEM - Caccia W&P+ (GPLv3), vedi NbmHunt.hpp
#include "NbmHunt.hpp"

#include <QApplication>
#include <QCheckBox>
#include <QComboBox>
#include <QDateTime>
#include <QEvent>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QRegularExpression>
#include <QScreen>
#include <QScrollArea>
#include <QScrollBar>
#include <QSettings>
#include <QSpinBox>
#include <QToolButton>
#include <QVBoxLayout>
#include <QWindow>

#include <cmath>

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
    // voce 804: chiavi nuove; chi aggiorna non le ha e resta tutto spento
    newState = s->value ("NewState", newState).toBool ();
    newStateBand = s->value ("NewStateBand", newStateBand).toBool ();
    newGrid = s->value ("NewGrid", newGrid).toBool ();
    newGridOnBand = s->value ("NewGridOnBand", newGridOnBand).toBool ();
    onlyStates = parseHuntStates (s->value ("OnlyStates").toStringList ().join (' '));
    onlyGrids = parseHuntGrids (s->value ("OnlyGrids").toStringList ().join (' '));
    lotwOnly = s->value ("LotwOnly", lotwOnly).toBool ();
    lotwUnconfirmed = s->value ("LotwUnconfirmed", lotwUnconfirmed).toBool ();
    pskFirst = s->value ("PskFirst", pskFirst).toBool ();
    minSnr = s->value ("MinSnr", minSnr).toInt ();
    continents = s->value ("Continents", continents).toString ();
    if (continents == "AF AS NA SA OC AN") continents = "!MY";   // «fuori Europa» diventa «fuori dal mio continente»
    farthest = s->value ("Farthest", farthest).toBool ();
    pathTieBreak = s->value ("PathTieBreak", pathTieBreak).toBool ();
    answerCallers = s->value ("AnswerCallers", answerCallers).toBool ();
    answerAllCallers = s->value ("AnswerAllCallers", answerAllCallers).toBool ();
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
    snrTrend = s->value ("SnrTrend", snrTrend).toBool ();   // voce 182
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
    s->setValue ("NewState", newState);   // voce 804
    s->setValue ("NewStateBand", newStateBand);
    s->setValue ("NewGrid", newGrid);
    s->setValue ("NewGridOnBand", newGridOnBand);
    s->setValue ("OnlyStates", onlyStates);
    s->setValue ("OnlyGrids", onlyGrids);
    s->setValue ("LotwOnly", lotwOnly);
    s->setValue ("LotwUnconfirmed", lotwUnconfirmed);
    s->setValue ("PskFirst", pskFirst);
    s->setValue ("MinSnr", minSnr);
    s->setValue ("Continents", continents);
    s->setValue ("Farthest", farthest);
    s->setValue ("PathTieBreak", pathTieBreak);
    s->setValue ("AnswerCallers", answerCallers);
    s->setValue ("AnswerAllCallers", answerAllCallers);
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
    s->setValue ("SnrTrend", snrTrend);   // voce 182
    s->endGroup ();
  }

  int gridDistanceKm (QString const& a, QString const& b)
  {
    auto toLatLon = [] (QString g, double& lat, double& lon) {
        g = g.trimmed ().toUpper ();
        if (g.size () < 4 || g[0] < 'A' || g[0] > 'R' || g[1] < 'A' || g[1] > 'R' || !g[2].isDigit () || !g[3].isDigit ()) return false;
        lon = (g[0].unicode () - 'A') * 20.0 - 180.0 + (g[2].unicode () - '0') * 2.0;
        lat = (g[1].unicode () - 'A') * 10.0 - 90.0 + (g[3].unicode () - '0') * 1.0;
        if (g.size () >= 6 && g[4] >= 'A' && g[4] <= 'X' && g[5] >= 'A' && g[5] <= 'X')
          {
            lon += (g[4].unicode () - 'A' + 0.5) * (2.0 / 24.0);
            lat += (g[5].unicode () - 'A' + 0.5) * (1.0 / 24.0);
          }
        else {lon += 1.0; lat += 0.5;}
        return true;
      };
    double la1, lo1, la2, lo2;
    if (!toLatLon (a, la1, lo1) || !toLatLon (b, la2, lo2)) return -1;
    double const r = M_PI / 180.0;
    double const c = std::sin (la1 * r) * std::sin (la2 * r) + std::cos (la1 * r) * std::cos (la2 * r) * std::cos ((lo2 - lo1) * r);
    return int (std::acos (qBound (-1.0, c, 1.0)) * 6371.0 + 0.5);
  }

  namespace
  {
    template <typename Accept>
    QStringList parseHuntList (QString const& text, QStringList * bad, Accept accept)
    {
      static QRegularExpression const separators {QStringLiteral ("[\\s,;]+")};
      QStringList out;
      for (auto const& word : text.toUpper ().split (separators, Qt::SkipEmptyParts))
        {
          QString const item = accept (word);
          if (item.isEmpty ()) {if (bad) *bad << word;}
          else if (!out.contains (item)) out << item;
        }
      return out;
    }
  }

  QStringList parseHuntStates (QString const& text, QStringList * bad)
  {
    // le sigle di due lettere di state_data.bin (JTDX): 50 stati e DC
    static QStringList const known = QStringLiteral (
      "AK AL AR AZ CA CO CT DC DE FL GA HI IA ID IL IN KS KY LA MA MD ME MI MN MO MS MT NC ND NE NH NJ NM NV NY OH OK OR "
      "PA RI SC SD TN TX UT VA VT WA WI WV WY").split (' ');
    return parseHuntList (text, bad, [] (QString const& w) {return known.contains (w) ? w : QString {};});
  }

  QStringList parseHuntGrids (QString const& text, QStringList * bad)
  {
    static QRegularExpression const locator {QStringLiteral ("^[A-R]{2}[0-9]{2}([A-X]{2})?$")};
    return parseHuntList (text, bad, [] (QString const& w) {return locator.match (w).hasMatch () ? w.left (4) : QString {};});
  }

  int huntScore (HuntSettings const& s, HuntCandidate const& c, QString * reason)
  {
    if (c.call.isEmpty ()) return -1;
    // mai un doppio sulla banda; voce 133: salvo chi risponde al mio CQ con la spunta «rispondi a tutti»
    if (c.workedCallBand && !(c.callsMe && s.answerAllCallers)) return -1;
    if (s.queueOn)
      {
        int const q = s.queue.indexOf (c.call);
        if (q >= 0)
          {
            if (reason) *reason = QObject::tr ("priority queue %1").arg (q + 1);
            return 100000 - q;                                         // la coda viene prima di tutto
          }
      }
    // ordine fra pari: il piu' lontano (se scelto) oppure il piu' forte
    // IC8TEM-Claude (10/12, voce 182, idea di VU3EXH dal firmware sBITX): piu' 3 dB a chi sale, meno 5 a chi cala
    // (x10 con i km: 1500 e 2500 km); solo fra pari, la coda di priorita' e chi mi chiama restano davanti
    int const trendAdj = !s.snrTrend ? 0 : c.trend > 0 ? (s.farthest ? 30 : 3) : c.trend < 0 ? (s.farthest ? -50 : -5) : 0;
    int const order = (s.farthest ? qBound (0, c.km, 20000) / 50 : qBound (-30, c.snr, 30)) + trendAdj;
    if (c.callsMe)
      {
        // chi mi chiama dopo il mio CQ: subito dopo la coda, senza i filtri di continente e novita'
        if (!s.answerCallers && !s.answerAllCallers) return -1;   // voce 133: «rispondi a tutti» li comprende
        if (reason) *reason = s.farthest && c.km >= 0 ? QObject::tr ("calls me, %1 km").arg (c.km) : QObject::tr ("calls me");
        return 50000 + order;
      }
    if (c.snr < s.minSnr) return -1;
    if (s.lotwOnly && !c.lotw) return -1;
    // IC8TEM-Claude (10/12, voce 201, idea di F4NJU/FT8-Autopilot, GPL-3, codice riscritto): «solo DXCC non
    // confermati su LoTW». Le conferme sono quelle del log (ADIF o rapporto LoTW): se il log non ne ha nessuna il
    // filtro non vale (non si sa niente). Chi mi chiama dopo il mio CQ e' gestito sopra e non e' filtrato.
    bool const unconfirmedOnly = s.lotwUnconfirmed && c.lotwKnown;
    if (unconfirmedOnly && !c.dxccUnconfirmed) return -1;
    if (s.continents == QLatin1String ("!MY"))
      {
        if (!s.myContinent.isEmpty () && c.continent == s.myContinent) return -1;
      }
    else if (s.continents != "*" && !s.continents.split (' ', Qt::SkipEmptyParts).contains (c.continent)) return -1;
    // IC8TEM-Claude (28/12, voce 804, IZ8ESX Davide: «se lo metto in attesa di nuovi stati o nuovi grid me li chiama
    // lui?»). Un elenco scritto restringe la Caccia: si chiama solo chi sta in uno di quegli stati o quadrati
    bool const inStates = !c.state.isEmpty () && s.onlyStates.contains (c.state);
    bool const inGrids = !c.grid.isEmpty () && s.onlyGrids.contains (c.grid);
    if (!(s.onlyStates.isEmpty () && s.onlyGrids.isEmpty ()) && !inStates && !inGrids) return -1;
    // con una casella accesa conta la novita'; senza caselle basta essere nell'elenco
    bool const stateEver = s.newState && c.newState && !c.state.isEmpty ();
    bool const stateBand = s.newStateBand && c.newStateBand && !c.state.isEmpty ();
    bool const gridEver = s.newGrid && c.newGrid && !c.grid.isEmpty ();
    bool const gridBand = s.newGridOnBand && c.newGridOnBand && !c.grid.isEmpty ();
    bool const wantedState = inStates && !s.newState && !s.newStateBand;
    bool const wantedGrid = inGrids && !s.newGrid && !s.newGridOnBand;
    // Ogni gradino dista almeno 1000: sopra ci stanno PSK Reporter (450) e l'ordine fra pari (al massimo 430, o -50).
    // Il DXCC nuovo valeva 3000 ed era gia' sopra tutto il resto: a 9000 l'ordine di prima non cambia
    int score = 0;
    if (s.newDxcc && c.newDxcc) {score += 9000; if (reason) *reason = QObject::tr ("new DXCC");}
    else if (stateEver) {score += 8000; if (reason) *reason = QObject::tr ("new US state %1").arg (c.state);}
    else if (gridEver) {score += 7000; if (reason) *reason = QObject::tr ("new grid %1").arg (c.grid);}
    else if (stateBand) {score += 6000; if (reason) *reason = QObject::tr ("new US state on the band: %1").arg (c.state);}
    else if (gridBand) {score += 5000; if (reason) *reason = QObject::tr ("new grid on the band");}
    else if (wantedState || wantedGrid)
      {
        score += 4000;
        if (reason) *reason = QObject::tr ("in my list: %1").arg (wantedState ? c.state : c.grid);
      }
    else if (s.newGridBand && (c.newGridBand || c.newCallBand))
      {
        score += c.newGridBand ? 2000 : 1500;
        if (reason) *reason = c.newGridBand ? QObject::tr ("new grid on the band") : QObject::tr ("new on the band");
      }
    else if (s.farthest && c.km >= 0)
      {
        if (reason) *reason = QObject::tr ("farthest, %1 km").arg (c.km);
      }
    else return -1;                                                    // niente di nuovo: non si chiama
    if (s.farthest && c.km >= 0 && reason && !reason->contains (QStringLiteral ("km"))) *reason += QStringLiteral (", %1 km").arg (c.km);
    if (s.pskFirst && c.heardMe) score += 450;
    score += order;
    // IC8TEM-Claude (11/12, voce 182, revisione): il malus di chi cala non deve portare sotto 0 (<0 = da scartare):
    // con «il piu' lontano» e niente di nuovo, 1200 km e SNR in calo davano -26 e la stazione spariva del tutto
    return qMax (0, score);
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
    // IC8TEM-Claude (28/12, voce 804): la finestra era gia' alta 799 punti, troppo per 1024x768. Righe piu' vicine, due
    // sezioni affiancate, e se non basta (testi grandi) scorre invece di uscire dallo schermo
    auto * outer = new QVBoxLayout {this};
    outer->setContentsMargins (0, 0, 0, 0);
    auto * scroll = new QScrollArea {this};
    scroll->setObjectName (QStringLiteral ("nbmHuntScroll"));
    scroll->setFrameShape (QFrame::NoFrame);
    scroll->setWidgetResizable (true);
    outer->addWidget (scroll);
    auto * body = new QWidget;
    auto * v = new QVBoxLayout {body};
    v->setSpacing (3);
    auto * title = new QLabel {tr ("Hunt W&P+"), this};
    QFont tf = title->font (); tf.setBold (true); tf.setPointSizeF (tf.pointSizeF () * 1.15); title->setFont (tf);
    auto * sub = new QLabel {tr ("opens with ⚙ next to the button"), this};
    sub->setObjectName ("nbmMuted");
    {
      auto * row = new QHBoxLayout;
      row->addWidget (title);
      row->addWidget (sub);
      row->addStretch (1);
      v->addLayout (row);
    }
    auto section = [&] (QString const& t) {
        auto * l = new QLabel {t.toUpper (), this};
        QFont f = l->font (); f.setBold (true); f.setPointSizeF (f.pointSizeF () * 0.92); l->setFont (f);
        l->setContentsMargins (0, 5, 0, 0);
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
    {
      auto * row = new QHBoxLayout;
      row->setSpacing (16);
      check (tr ("New DXCC"), &s_->newDxcc, row);
      check (tr ("New grid / new band"), &s_->newGridBand, row);
      row->addStretch (1);
      v->addLayout (row);
    }
    // IC8TEM-Claude (28/12, voce 804, IZ8ESX Davide): stati USA e quadrati, due righe sole per stare a 1024x768
    {
      auto * g = new QGridLayout;
      g->setHorizontalSpacing (8);
      g->setVerticalSpacing (4);
      auto line = [&] (int row, QString const& name, QString const& tip, bool * ever, bool * band, QStringList const& only,
                       QString const& objectName) {
          auto * l = new QLabel {name, this};
          l->setToolTip (tip);
          g->addWidget (l, row, 0);
          int col = 1;
          for (auto const& b : {std::make_pair (tr ("never worked"), ever), std::make_pair (tr ("new on the band"), band)})
            {
              auto * c = check (b.first, b.second, nullptr);
              v->removeWidget (c);
              c->setToolTip (tip);
              c->setObjectName (objectName + (col == 1 ? QStringLiteral ("Ever") : QStringLiteral ("Band")));
              g->addWidget (c, row, col++);
            }
          auto * e = new QLineEdit {only.join (QStringLiteral (", ")), this};
          e->setObjectName (objectName + QStringLiteral ("Only"));
          e->setPlaceholderText (tr ("only these (empty = all)"));
          e->setToolTip (tr ("Separate them with commas. When something is written here, only stations in these states or grids are called; the priority queue and who calls me do not change."));
          connect (e, &QLineEdit::editingFinished, this, &HuntDialog::applyLists);
          g->addWidget (e, row, col);
          return e;
        };
      states_ = line (0, tr ("US state"), tr ("The state comes from the locator, as in the log. If the grid lies in more than one state, the station is not called for this reason."),
                      &s_->newState, &s_->newStateBand, s_->onlyStates, QStringLiteral ("nbmHuntState"));
      grids_ = line (1, tr ("Grid"), {}, &s_->newGrid, &s_->newGridOnBand, s_->onlyGrids, QStringLiteral ("nbmHuntGrid"));
      g->setColumnStretch (3, 1);
      v->addLayout (g);
      listError_ = new QLabel {this};
      listError_->setObjectName (QStringLiteral ("nbmHuntListError"));
      listError_->setStyleSheet (QStringLiteral ("color: #c0392b;"));
      listError_->hide ();
      v->addWidget (listError_);
    }
    check (tr ("Farthest first (distance from my locator)"), &s_->farthest);
    // IC8TEM-Claude (10/12, voce 200, idea di F4NJU/FT8-Autopilot): solo spareggio fra due candidati con lo stesso punteggio
    check (tr ("Same score: first the path most open now (UTC time, band, distance, day/night at both ends)"), &s_->pathTieBreak);
    check (tr ("Answer who calls me (replies to my CQ come first)"), &s_->answerCallers);
    // voce 133: anche i gia' a log (stessa voce nel menu: Accessori › FT8/FT4 e ☰)
    check (tr ("When I call CQ, answer everyone (also already in the log, on this or other bands)"), &s_->answerAllCallers)
      ->setObjectName (QStringLiteral ("nbmHuntAnswerAll"));
    check (tr ("LoTW users only"), &s_->lotwOnly);
    // IC8TEM-Claude (10/12, voce 201, idea di F4NJU/FT8-Autopilot): conferme lette dal log, nessuna credenziale nuova
    check (tr ("Only DXCC not confirmed on LoTW (confirmations read from the log or the LoTW report)"), &s_->lotwUnconfirmed);
    check (tr ("Stations hearing me first (PSKReporter) 📶"), &s_->pskFirst);
    // IC8TEM-Claude (10/12, voce 182, idea di VU3EXH dal firmware sBITX)
    check (tr ("Small bonus to who is getting stronger, malus to who is fading (SNR trend)"), &s_->snrTrend);
    {
      auto * row = new QHBoxLayout;
      row->addWidget (new QLabel {tr ("Minimum SNR"), this});
      row->addWidget (spin (-30, 10, tr (" dB"), &s_->minSnr));
      row->addWidget (new QLabel {tr ("Continents"), this});
      auto * cont = new QComboBox {this};
      cont->addItem (tr ("all"), "*");
      for (auto const& c : {"EU", "AF", "AS", "NA", "SA", "OC", "AN"}) cont->addItem (c, c);
      cont->addItem (tr ("outside my continent"), "!MY");
      int const i = cont->findData (s_->continents);
      cont->setCurrentIndex (i < 0 ? 0 : i);
      connect (cont, QOverload<int>::of (&QComboBox::currentIndexChanged), this, [this, cont] (int) {
          s_->continents = cont->currentData ().toString (); Q_EMIT changed ();});
      row->addWidget (cont);
      row->addStretch (1);
      v->addLayout (row);
    }

    // voce 804: le ultime due sezioni affiancate; section e check scrivono nella colonna messa in v
    auto * const page = v;
    auto * columns = new QHBoxLayout;
    columns->setSpacing (20);
    auto * left = new QVBoxLayout;
    auto * right = new QVBoxLayout;
    for (auto * column : {left, right}) {column->setSpacing (3); columns->addLayout (column);}
    page->addLayout (columns);
    v = left;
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

    left->addStretch (1);

    v = right;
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
    right->addStretch (1);
    v = page;
    auto * foot = new QLabel {tr ("The TX watchdog and the inactivity stop stay always at hand; they can be switched off."), this};
    foot->setObjectName ("nbmMuted");
    foot->setWordWrap (true);
    v->addWidget (foot);
    scroll->setWidget (body);
    // lo sfondo resta quello della finestra, in ogni tema (setWidget accende il riempimento del contenuto)
    body->setAutoFillBackground (false);
    scroll->viewport ()->setAutoFillBackground (false);
    {
      auto * w = parent && parent->window () ? parent->window ()->windowHandle () : nullptr;
      auto * screen = w && w->screen () ? w->screen () : QGuiApplication::primaryScreen ();
      QSize const room = screen ? screen->availableGeometry ().size () - QSize {16, 40} : QSize {1000, 690};   // bordi e titolo
      QSize want = body->sizeHint ().expandedTo (QSize {380, 0});
      if (want.height () > room.height ()) want.rwidth () += scroll->verticalScrollBar ()->sizeHint ().width ();
      resize (want.boundedTo (room));
    }
  }

  // IC8TEM-Claude (28/12, voce 804): gli elenchi valgono a scrittura finita (Invio, altro campo, finestra chiusa), non a ogni
  // tasto: cancellando «WY» per scrivere «ND» l'elenco sarebbe vuoto per un attimo e la Caccia chiamerebbe chiunque.
  // Se non si riconosce niente resta l'elenco di prima; il campo mostra sempre quello che vale
  void HuntDialog::applyLists ()
  {
    // solo se l'operatore ha scritto: setText azzera isModified, e l'avviso resta fino alla scrittura dopo
    if (!states_ || !grids_ || !(states_->isModified () || grids_->isModified ())) return;
    QStringList bad;
    bool any = false;
    auto apply = [&] (QLineEdit * e, QStringList * value, QStringList (*parse) (QString const&, QStringList *)) {
        QStringList wrong;
        auto const list = parse (e->text (), &wrong);
        if (!list.isEmpty () || wrong.isEmpty ())
          {
            any = any || list != *value;
            *value = list;
          }
        bad << wrong;
        e->setText (value->join (QStringLiteral (", ")));
      };
    apply (states_, &s_->onlyStates, &parseHuntStates);
    apply (grids_, &s_->onlyGrids, &parseHuntGrids);
    if (!bad.isEmpty ()) listError_->setText (tr ("Not recognized: %1").arg (bad.join (QStringLiteral (", "))));
    listError_->setVisible (!bad.isEmpty ());
    if (any) Q_EMIT changed ();
  }

  bool HuntDialog::event (QEvent * e)
  {
    // passando alla finestra principale (es. per accendere la Caccia) QLineEdit non manda editingFinished
    if (e->type () == QEvent::WindowDeactivate || e->type () == QEvent::Hide) applyLists ();
    return QDialog::event (e);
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
        b->setStyleSheet (i == 0 ? "QToolButton {font-family: 'Courier New'; border: 1px solid #d6c500; border-radius: 10px; padding: 1px 8px; background: #ffef3a; color: #000;}"
                                 : "QToolButton {font-family: 'Courier New'; border: 1px solid #D5DCEA; border-radius: 10px; padding: 1px 8px; background: #fff; color: #000;}");
        connect (b, &QToolButton::clicked, this, [this, call] {s_->queue.removeAll (call); refreshQueue (); Q_EMIT changed ();});
        chips_->addWidget (b);
        ++i;
      }
    chips_->addStretch (1);
  }
}
