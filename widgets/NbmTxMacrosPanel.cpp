// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (16/12, voce 427): scheda Macro come MSHV. Vedi NbmTxMacrosPanel.hpp.
#include "NbmTxMacrosPanel.hpp"

#include <QComboBox>
#include <QEvent>
#include <QGridLayout>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QRadioButton>
#include <QRegularExpression>
#include <QSettings>
#include <QSignalBlocker>
#include <QSpinBox>
#include <QVBoxLayout>

#include "NbmFsk441Seq.hpp"
#include "NbmTxMacros.hpp"

namespace
{
  QString const kHis {QStringLiteral ("K1ABC")};   // il corrispondente dell'anteprima (come nel bozzetto)

  // rapporto dell'anteprima: come lo compone genStdMsgs per l'attivita'
  QString previewReport (int activity)
  {
    if (activity == nbm::txmacro::Rtty) return QStringLiteral ("559");
    if (activity == nbm::txmacro::EuVhf) return QStringLiteral ("55");
    return QStringLiteral ("-10");
  }
}

NbmTxMacrosPanel::NbmTxMacrosPanel (QWidget * parent)
  : QWidget {parent}
{
  auto * top = new QVBoxLayout {this};
  top->setContentsMargins (0, 0, 0, 0);

  // riga 1: unita' di distanza e regione
  auto * row1 = new QHBoxLayout;
  auto * gbUnit = new QGroupBox {tr ("Distance unit"), this};
  auto * hu = new QHBoxLayout {gbUnit};
  km_ = new QRadioButton {tr ("Kilometres"), gbUnit};
  mi_ = new QRadioButton {tr ("Miles"), gbUnit};
  hu->addWidget (km_);
  hu->addWidget (mi_);
  auto * same = new QLabel {tr ("(the same box as General)"), gbUnit};
  same->setEnabled (false);
  hu->addWidget (same);
  hu->addStretch ();
  row1->addWidget (gbUnit, 1);
  auto * gbRegion = new QGroupBox {tr ("Macros by region"), this};
  auto * hr = new QHBoxLayout {gbRegion};
  for (int i = 0; i < 3; ++i)
    {
      region_[i] = new QRadioButton {tr ("Region %1").arg (i + 1), gbRegion};
      hr->addWidget (region_[i]);
      connect (region_[i], &QRadioButton::clicked, this, [this, i] {
          fillA ();   // MSHV: la regione rifa' le macro di serie del gruppo vecchio
          Q_EMIT regionChosen (i);
        });
    }
  hr->addStretch ();
  row1->addWidget (gbRegion, 1);
  top->addLayout (row1);

  // opzione per i modi MS vecchi
  auto * gbKind = new QGroupBox {tr ("Macros option for JTMS, FSK441, ISCAT, JT6M"), this};
  auto * hk = new QHBoxLayout {gbKind};
  hk->addStretch ();
  kind_[0] = new QRadioButton {tr ("Report"), gbKind};
  kind_[1] = new QRadioButton {tr ("Grid"), gbKind};
  kind_[2] = new QRadioButton {tr ("RSQ and serial number"), gbKind};
  for (auto * k : kind_)
    {
      hk->addWidget (k);
      connect (k, &QRadioButton::clicked, this, [this] {fillA ();});
    }
  hk->addSpacing (12);
  hk->addWidget (new QLabel {tr ("TX RSQ"), gbKind});
  rsq_ = new QLineEdit {gbKind};
  rsq_->setMaxLength (3);
  rsq_->setMaximumWidth (50);
  rsq_->setToolTip (tr ("RSQ sent with «RSQ and serial number» (%R), as MSHV: R 1-5, S and Q 1-9"));
  hk->addWidget (rsq_);
  hk->addWidget (new QLabel {tr ("Number"), gbKind});
  serial_ = new QSpinBox {gbKind};
  serial_->setRange (1, 999);
  serial_->setToolTip (tr ("Serial number (%N); it goes up by one at every QSO logged with «RSQ and serial number»"));
  hk->addWidget (serial_);
  hk->addStretch ();
  top->addWidget (gbKind);

  // opzione per MSK144, FT8, FT4, Q65, JT65
  auto * gbAct = new QGroupBox {tr ("Macros option for MSK144, FT8, FT4, Q65, JT65"), this};
  auto * va = new QVBoxLayout {gbAct};
  auto * ha = new QHBoxLayout;
  ha->addStretch ();
  ha->addWidget (new QLabel {tr ("Activity type"), gbAct});
  activityBox_ = new QComboBox {gbAct};
  activityBox_->addItem (tr ("Standard"), int (nbm::txmacro::Standard));
  activityBox_->addItem (tr ("NA VHF Contest"), int (nbm::txmacro::NaVhf));
  activityBox_->addItem (tr ("EU VHF Contest"), int (nbm::txmacro::EuVhf));
  activityBox_->addItem (tr ("ARRL Field Day"), int (nbm::txmacro::FieldDay));
  activityBox_->addItem (tr ("ARRL RTTY Roundup"), int (nbm::txmacro::Rtty));
  activityBox_->addItem (tr ("WW Digi Contest"), int (nbm::txmacro::WwDigi));
  activityBox_->addItem (tr ("ARRL Digi Contest"), int (nbm::txmacro::ArrlDigi));
  activityBox_->addItem (tr ("Q65 Pileup"), int (nbm::txmacro::Q65Pileup));
  activityBox_->addItem (QStringLiteral ("Fox"), int (nbm::txmacro::Fox));      // Fox e Hound non si traducono
  activityBox_->addItem (QStringLiteral ("Hound"), int (nbm::txmacro::Hound));
  ha->addWidget (activityBox_);
  ha->addSpacing (12);
  ha->addWidget (new QLabel {tr ("Field Day exchange"), gbAct});
  fdEdit_ = new QLineEdit {gbAct};
  fdEdit_->setMaximumWidth (90);
  ha->addWidget (fdEdit_);
  ha->addWidget (new QLabel {tr ("Roundup exchange"), gbAct});
  ruEdit_ = new QLineEdit {gbAct};
  ruEdit_->setMaximumWidth (70);
  ha->addWidget (ruEdit_);
  ha->addStretch ();
  va->addLayout (ha);
  auto * sameAct = new QLabel {tr ("The same choice as Advanced › Special operating activity (one setting, two places). "
                                   "Fox and Hound stay with the program."), gbAct};
  sameAct->setEnabled (false);
  sameAct->setAlignment (Qt::AlignCenter);
  sameAct->setWordWrap (true);
  va->addWidget (sameAct);
  top->addWidget (gbAct);
  connect (activityBox_, QOverload<int>::of (&QComboBox::activated), this, [this] (int i) {
      int const a = activityBox_->itemData (i).toInt ();
      showB (a);
      Q_EMIT activityChosen (a);
    });
  connect (fdEdit_, &QLineEdit::textEdited, this, [this] {onExchanges (true);});
  connect (ruEdit_, &QLineEdit::textEdited, this, [this] {onExchanges (true);});

  // segnaposto
  auto * gbLeg = new QGroupBox {tr ("Placeholders"), this};
  auto * vl = new QVBoxLayout {gbLeg};
  auto * legend = new QLabel {tr ("My call = %M   His call = %T   Report (RST or RSQ) = %R   4 characters locator = %G4\n"
                                  "6 characters locator = %G6   Listening frequency (QRG) = %QRG   Serial number = %N\n"
                                  "My suffix = %O   His suffix = %H   Separating numeral + my suffix = %SO   "
                                  "Separating numeral + his suffix = %SH"), gbLeg};
  legend->setAlignment (Qt::AlignCenter);
  legend->setWordWrap (true);   // IC8TEM-Claude (24/12, giro 28): in greco, olandese e tailandese a 1024 px la scheda scorreva di lato
  vl->addWidget (legend);
  top->addWidget (gbLeg);

  auto * gen = new QPushButton {tr ("Generate the messages"), this};
  gen->setToolTip (tr ("Shows again the messages of the macros with K1ABC as the other station"));
  connect (gen, &QPushButton::clicked, this, [this] {refresh ();});
  top->addWidget (gen);

  // le due serie
  auto * cols = new QHBoxLayout;
  auto column = [this] (QString const& title, QLineEdit * (&edits)[7], QLabel * (&views)[7], QLabel ** warn)
    -> QGroupBox * {
      auto * gb = new QGroupBox {title, this};
      auto * v = new QVBoxLayout {gb};
      auto * g = new QGridLayout;
      for (int i = 0; i < 7; ++i)
        {
          g->addWidget (new QLabel {QStringLiteral ("Tx%1").arg (i + 1), gb}, i, 0);
          edits[i] = new QLineEdit {gb};
          edits[i]->setMinimumWidth (130);
          g->addWidget (edits[i], i, 1);
          views[i] = new QLabel {gb};
          views[i]->setTextFormat (Qt::RichText);
          g->addWidget (views[i], i, 2);
          connect (edits[i], &QLineEdit::textEdited, this, [this] {refresh ();});
        }
      g->setColumnStretch (1, 1);
      g->setColumnStretch (2, 1);
      v->addLayout (g);
      if (warn)
        {
          *warn = new QLabel {gb};
          (*warn)->setWordWrap (true);
          (*warn)->setStyleSheet (QStringLiteral ("QLabel{background:#FFF5DC;color:#5c4400;border:1px solid #e0b84d;border-radius:3px;padding:4px;}"));
          (*warn)->hide ();
          v->addWidget (*warn);
        }
      return gb;
    };
  auto * gbA = column (tr ("Macros for JTMS, FSK441, ISCAT, JT6M"), a_, aView_, nullptr);
  auto * defA = new QPushButton {tr ("Set default macros"), gbA};
  connect (defA, &QPushButton::clicked, this, [this] {fillA ();});
  gbA->layout ()->addWidget (defA);
  cols->addWidget (gbA, 1);
  boxB_ = column (tr ("Macros for MSK144, FT8, FT4, Q65, JT65"), bEdit_, bView_, &warnB_);
  noteB_ = new QLabel {tr ("With Fox or Hound the messages are composed by the program."), boxB_};
  noteB_->setWordWrap (true);
  noteB_->hide ();
  boxB_->layout ()->addWidget (noteB_);
  auto * defB = new QPushButton {tr ("Set default macros"), boxB_};
  connect (defB, &QPushButton::clicked, this, [this] {fillB ();});
  boxB_->layout ()->addWidget (defB);
  cols->addWidget (boxB_, 1);
  top->addLayout (cols);

  connect (km_, &QRadioButton::clicked, this, [this] {Q_EMIT milesChosen (false);});
  connect (mi_, &QRadioButton::clicked, this, [this] {Q_EMIT milesChosen (true);});
  connect (rsq_, &QLineEdit::textEdited, this, [this] {refresh ();});
  connect (serial_, QOverload<int>::of (&QSpinBox::valueChanged), this, [this] {refresh ();});
}

// IC8TEM-Claude (31/12, foto della 1.18): «Macro di serie» era schiacciato a 4 px. Il foglio di stile da' ai pulsanti un'altezza
// minima di 2 px e la disposizione usa quella al posto dell'altezza del testo: qui il minimo e' l'altezza vera. Le righe che
// vanno a capo chiedono poi piu' altezza del minimo che vede la barra di scorrimento: il pannello la chiede a questa larghezza
bool NbmTxMacrosPanel::event (QEvent * e)
{
  bool const done = QWidget::event (e);
  if ((e->type () == QEvent::Resize || e->type () == QEvent::LayoutRequest) && layout () && layout ()->hasHeightForWidth ())
    {
      for (auto * b : findChildren<QPushButton *> ())
        if (b->minimumHeight () < b->minimumSizeHint ().height ()) b->setMinimumHeight (b->minimumSizeHint ().height ());
      int const h = layout ()->minimumHeightForWidth (width ());
      if (h > 0 && h != minimumHeight ()) setMinimumHeight (h);
    }
  return done;
}

int NbmTxMacrosPanel::region () const
{
  for (int i = 0; i < 3; ++i)
    if (region_[i]->isChecked ()) return i;
  return 0;
}

int NbmTxMacrosPanel::kind () const
{
  for (int i = 0; i < 3; ++i)
    if (kind_[i]->isChecked ()) return i;
  return nbm::fsk441::MacroReport;
}

QStringList NbmTxMacrosPanel::texts (QLineEdit * const (&edits)[7]) const
{
  QStringList t;
  for (auto * e : edits) t << e->text ().simplified ().toUpper ();
  return t;
}

void NbmTxMacrosPanel::setTexts (QLineEdit * const (&edits)[7], QStringList const& t)
{
  for (int i = 0; i < 7; ++i) edits[i]->setText (t.value (i));
}

void NbmTxMacrosPanel::fillA ()
{
  setTexts (a_, nbm::fsk441::defaultMacrosA (region (), kind ()));
  refresh ();
}

void NbmTxMacrosPanel::fillB ()
{
  QStringList const d = nbm::txmacro::defaults (activity_, fd_, ru_);
  if (d.isEmpty ()) return;
  setTexts (bEdit_, d);
  storeB ();
  refresh ();
}

void NbmTxMacrosPanel::storeB ()
{
  if (nbm::txmacro::editable (activity_)) b_[activity_] = texts (bEdit_);
}

void NbmTxMacrosPanel::showB (int activity)
{
  storeB ();
  activity_ = activity;
  {
    QSignalBlocker block {activityBox_};
    int const i = activityBox_->findData (activity);
    activityBox_->setCurrentIndex (i >= 0 ? i : 0);
  }
  bool const ed = nbm::txmacro::editable (activity);
  if (ed && !b_.contains (activity))
    b_[activity] = nbm::txmacro::load (settings_, activity, fd_, ru_);
  setTexts (bEdit_, ed ? b_[activity] : QStringList {});
  for (auto * e : bEdit_) e->setEnabled (ed);
  noteB_->setVisible (!ed);
  refresh ();
}

void NbmTxMacrosPanel::load (QSettings * settings, int region, int activity, QString const& fdExchange,
                             QString const& ruExchange, bool miles)
{
  settings_ = settings;
  b_.clear ();
  auto const m = nbm::fsk441::loadMacros (settings);
  qrg_ = m.qrg;
  for (int i = 0; i < 3; ++i) region_[i]->setChecked (i == (region >= 0 && region <= 2 ? region : m.region));
  for (int i = 0; i < 3; ++i) kind_[i]->setChecked (i == m.kind);
  rsq_->setText (m.rsq);
  {
    QSignalBlocker block {serial_};
    serial_->setValue (m.serial);
  }
  serialLoaded_ = m.serial;
  setTexts (a_, m.a);
  fd_ = fdExchange.trimmed ().toUpper ();
  ru_ = ruExchange.trimmed ().toUpper ();
  fdEdit_->setText (fd_);
  ruEdit_->setText (ru_);
  setMiles (miles);
  activity_ = -1;   // niente da conservare della volta prima
  showB (activity);
}

void NbmTxMacrosPanel::save (QSettings * settings)
{
  if (!settings) return;
  storeB ();
  auto m = nbm::fsk441::loadMacros (settings);
  m.region = region ();
  m.kind = kind ();
  m.a = texts (a_);
  static QRegularExpression const rsqOk {QStringLiteral ("^[1-5][1-9][1-9]$")};
  if (rsqOk.match (rsq_->text ().trimmed ()).hasMatch ()) m.rsq = rsq_->text ().trimmed ();
  // revisione: il numero si scrive solo se l'operatore l'ha cambiato (intanto un QSO registrato puo' averlo fatto salire)
  if (serial_->value () != serialLoaded_) m.serial = serial_->value ();
  nbm::fsk441::saveMacros (settings, m);
  // dopo saveMacros, che scrive la lista intera in NBM/MsMacros/B: lo Standard lo riscrive txmacro::save
  for (auto it = b_.cbegin (); it != b_.cend (); ++it)
    nbm::txmacro::save (settings, it.key (), it.value (), fd_, ru_);
  if (!b_.contains (nbm::txmacro::Standard))
    nbm::txmacro::save (settings, nbm::txmacro::Standard,
                        nbm::txmacro::load (settings, nbm::txmacro::Standard, fd_, ru_), fd_, ru_);
}

void NbmTxMacrosPanel::setMyStation (QString const& call, QString const& grid)
{
  myCall_ = call.trimmed ().toUpper ();
  myGrid_ = grid.trimmed ().toUpper ();
  refresh ();
}

void NbmTxMacrosPanel::setRegion (int region)
{
  if (region < 0 || region > 2) return;   // «tutte»: resta quella delle macro
  for (int i = 0; i < 3; ++i) region_[i]->setChecked (i == region);
}

void NbmTxMacrosPanel::setActivity (int activity)
{
  if (activity != activity_) showB (activity);
}

void NbmTxMacrosPanel::setExchanges (QString const& fdExchange, QString const& ruExchange)
{
  if (fdExchange.trimmed ().toUpper () == fd_ && ruExchange.trimmed ().toUpper () == ru_) return;
  fdEdit_->setText (fdExchange);
  ruEdit_->setText (ruExchange);
  onExchanges (false);   // stesso percorso del testo scritto qui (le righe di serie seguono lo scambio)
}

void NbmTxMacrosPanel::onExchanges (bool fromUser)
{
  // le righe ancora di serie seguono lo scambio nuovo
  storeB ();
  QString const oldFd = fd_;
  QString const oldRu = ru_;
  fd_ = fdEdit_->text ().trimmed ().toUpper ();
  ru_ = ruEdit_->text ().trimmed ().toUpper ();
  // revisione: tutte le attivita' gia' aperte, non solo quella mostrata
  for (auto it = b_.begin (); it != b_.end (); ++it)
    {
      QStringList const oldDef = nbm::txmacro::defaults (it.key (), oldFd, oldRu);
      QStringList const newDef = nbm::txmacro::defaults (it.key (), fd_, ru_);
      if (oldDef.size () != 7 || newDef.size () != 7) continue;
      for (int i = 0; i < 7; ++i)
        if (it.value ().value (i).simplified ().toUpper () == oldDef[i].toUpper ()) it.value ()[i] = newDef[i];
    }
  if (b_.contains (activity_)) setTexts (bEdit_, b_[activity_]);
  refresh ();
  if (fromUser) Q_EMIT exchangesEdited (fd_, ru_);
}

void NbmTxMacrosPanel::setMiles (bool miles)
{
  km_->setChecked (!miles);
  mi_->setChecked (miles);
}

void NbmTxMacrosPanel::refresh ()
{
  QString const my = myCall_.isEmpty () ? QStringLiteral ("IC8TEM") : myCall_;
  auto view = [] (QLabel * l, QString const& text, bool ok, QString const& why) {
      l->setText (QStringLiteral ("<span style='color:%1;font-weight:bold'>%2</span> <code>%3</code>")
                  .arg (ok ? QStringLiteral ("#139650") : QStringLiteral ("#C62828"))
                  .arg (ok ? QStringLiteral ("✓") : QStringLiteral ("⚠"))
                  .arg (text.toHtmlEscaped ()));
      l->setToolTip (why);
    };

  // colonna A: come nbmFsk441GenMsgs (rapporto 26, o l'RSQ col tipo «RSQ e numero progressivo»)
  nbm::fsk441::MacroFields fa;
  fa.myCall = my;
  fa.hisCall = kHis;
  fa.myGrid = myGrid_;
  fa.report = kind () == nbm::fsk441::MacroContest ? rsq_->text ().trimmed () : QStringLiteral ("26");
  fa.qrg = qrg_.isEmpty () ? QStringLiteral ("370") : qrg_;
  fa.serial = QStringLiteral ("%1").arg (serial_->value (), 3, 10, QLatin1Char {'0'});
  fa.grid6 = true;
  for (int i = 0; i < 7; ++i)
    {
      QString const t = nbm::fsk441::expandMacro (a_[i]->text (), fa);
      bool const ok = nbm::txmacro::checkFreeTextMs (t).ok ();
      view (aView_[i], t, ok, ok ? QString {}
            : t.isEmpty () ? tr ("The line stays empty.")
            : tr ("Some characters are not sent in FSK441, JT6M, JTMS or ISCAT."));
    }

  // colonna B: come genStdMsgs per l'attivita' (EU VHF: Tx2 e Tx3 con i nominativi fra < > e il locatore intero)
  bool const ed = nbm::txmacro::editable (activity_);
  QStringList warn;
  for (int i = 0; i < 7; ++i)
    {
      if (!ed) {bView_[i]->clear (); continue;}
      nbm::txmacro::Fields f;
      f.myCall = my;
      f.hisCall = kHis;
      f.myGrid = myGrid_;
      f.report = previewReport (activity_);
      f.qrg = QStringLiteral ("370");
      f.serial = QStringLiteral ("0001");
      bool const eu = activity_ == nbm::txmacro::EuVhf && (i == 1 || i == 2);
      f.bracketHis = f.bracketMy = f.grid6 = eu;
      QString const t = nbm::txmacro::expand (bEdit_[i]->text (), f);
      auto const c = nbm::txmacro::check (t, i + 1);
      QString why;
      switch (c.verdict)
        {
        case nbm::txmacro::Verdict::Ok: break;
        case nbm::txmacro::Verdict::Empty:
          why = tr ("Tx%1 is empty: the line stays empty.").arg (i + 1);
          break;
        case nbm::txmacro::Verdict::FreeText:
          why = tr ("Tx%1 is out of format in FT8: it becomes free text and Auto Seq does not recognize it.").arg (i + 1);
          break;
        case nbm::txmacro::Verdict::TooLong:
          why = tr ("Tx%1 is out of format in FT8: it becomes free text of 13 characters («%2») and Auto Seq does not "
                    "recognize it.").arg (i + 1).arg (t.left (13));
          break;
        case nbm::txmacro::Verdict::WrongRole:
          why = tr ("Tx%1 is a standard message but not of the kind this line needs (Tx2 a report, Tx3 R + report, "
                    "Tx4 RRR or RR73, Tx5 73, Tx6 and Tx7 CQ): Auto Seq does not recognize it here.").arg (i + 1);
          break;
        }
      view (bView_[i], t, c.ok (), why);
      bEdit_[i]->setStyleSheet (c.ok () ? QString {} : QStringLiteral ("QLineEdit{border:2px solid #C62828;}"));
      if (!c.ok ()) warn << why;
    }
  if (!warn.isEmpty ())
    warn << tr ("You can save it, but in the main window the Tx line stays outlined in red and a warning appears before "
                "transmitting it.");
  warnB_->setText (warn.join ('\n'));
  warnB_->setVisible (!warn.isEmpty ());
}
