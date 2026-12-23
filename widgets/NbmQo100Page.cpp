// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (9/12, QO-100): linguetta «QO-100» delle Impostazioni (bozzetto QO100-proposta, parti 1-2)
#include "widgets/NbmQo100Page.hpp"

#include "Audio/NbmIqSources.hpp"
#include "NbmQo100.hpp"

#include <QAbstractItemView>
#include <QCheckBox>
#include <QComboBox>
#include <QDoubleSpinBox>
#include <QFileDialog>
#include <QDir>
#include <QFrame>
#include <QGridLayout>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QLocale>
#include <QPushButton>
#include <QSettings>
#include <QSpinBox>
#include <QVBoxLayout>
#include <cmath>

namespace
{
  // «10489,540 000»: MHz con sei decimali a gruppi di tre, virgola del sistema
  QString mhz (double hz, int decimals = 6)
  {
    QLocale const loc;
    QString s = QString::number (hz / 1e6, 'f', decimals);
    int const dot = s.indexOf ('.');
    if (dot < 0) return s;
    QString const intPart = s.left (dot);
    QString const frac = s.mid (dot + 1);
    QString groups;
    for (int i = 0; i < frac.size (); i += 3) groups += (i ? QStringLiteral (" ") : QString {}) + frac.mid (i, 3);
    return intPart + loc.decimalPoint () + groups;
  }

  QString hzSigned (double hz)
  {
    QLocale const loc;
    QString const n = loc.toString (qint64 (std::llround (std::abs (hz)))).replace (loc.groupSeparator (), QStringLiteral (" "));
    return (hz < 0 ? QStringLiteral ("−") : QStringLiteral ("+")) + n + QStringLiteral (" Hz");
  }

  QLabel * label (QString const& text, QString const& object, QWidget * parent)
  {
    auto * l = new QLabel {text, parent};
    l->setObjectName (object);
    l->setAlignment (Qt::AlignCenter);
    l->setWordWrap (true);
    return l;
  }

  // un riquadro della catena: titolo piccolo, valore grande, riga sotto
  QFrame * node (QString const& title, QLabel *& value, QLabel *& sub, QString const& valueStyle, QWidget * parent)
  {
    auto * f = new QFrame {parent};
    f->setObjectName ("nbmQoNode");
    f->setStyleSheet ("QFrame#nbmQoNode {border: 1px solid palette(mid); border-radius: 8px; background: palette(base);}");
    auto * v = new QVBoxLayout {f};
    v->setContentsMargins (8, 6, 8, 6);
    v->setSpacing (1);
    auto * t = label (title, "nbmQoNodeTitle", f);
    t->setStyleSheet ("color: palette(mid); font-size: 8pt;");
    value = label ({}, "nbmQoNodeValue", f);
    value->setStyleSheet ("font-size: 13pt; font-weight: 600;" + valueStyle);
    sub = label ({}, "nbmQoNodeSub", f);
    sub->setStyleSheet ("color: palette(mid); font-size: 8pt;");
    v->addWidget (t);
    v->addWidget (value);
    v->addWidget (sub);
    return f;
  }

  // «48 kS/s», «62,5 kS/s», «2,048 MS/s»
  QString rateText (int r)
  {
    QLocale const loc;
    return r >= 1000000 ? QStringLiteral ("%1 MS/s").arg (loc.toString (r / 1e6, 'f', 3))
      : QStringLiteral ("%1 kS/s").arg (r % 1000 ? loc.toString (r / 1e3) : QString::number (r / 1000));
  }

  // IC8TEM-Claude (22/12, voce 705): un valore salvato che la tendina non ha si aggiunge e si vede. Prima si mostrava il primo
  // dell'elenco, e l'OK lo salvava al posto di quello dell'operatore
  void choose (QComboBox * box, QVariant const& value, QString const& text)
  {
    if (box->findData (value) < 0) box->addItem (text, value);
    box->setCurrentIndex (box->findData (value));
  }
}

namespace nbm
{
  Qo100Page::Qo100Page (QSettings * settings, QWidget * parent)
    : QWidget {parent}
    , settings_ {settings}
  {
    auto * page = new QGridLayout {this};
    page->setContentsMargins (10, 10, 10, 10);
    page->setHorizontalSpacing (12);
    page->setVerticalSpacing (12);

    // ---- Frequenze in uso ----
    auto * freq = new QGroupBox {tr ("Frequencies in use (updated while you change the dial or the LO)"), this};
    auto * fg = new QGridLayout {freq};
    fg->setHorizontalSpacing (0);
    fg->setVerticalSpacing (8);
    QString const green = " color: #0b7a3b;";
    QString const red = " color: #c0262d;";
    fg->addWidget (node (tr ("Reception (downlink, dial)"), rx_, rxSub_, green, freq), 0, 0);
    arrowRx_ = label ({}, "nbmQoArrow", freq);
    arrowRx_->setStyleSheet ("color: palette(mid); font-size: 8pt;");
    arrowRx_->setMinimumWidth (120);
    fg->addWidget (arrowRx_, 0, 1);
    fg->addWidget (node (tr ("At the SDR (feed)"), sdr_, sdrSub_, green, freq), 0, 2);
    fg->addWidget (node (tr ("PSK beacon"), beacon_, beaconSub_, {}, freq), 0, 4);
    fg->addWidget (node (tr ("Transmission (uplink)"), tx_, txSub_, red, freq), 1, 0);
    arrowTx_ = label ({}, "nbmQoArrow", freq);
    arrowTx_->setStyleSheet ("color: palette(mid); font-size: 8pt;");
    fg->addWidget (arrowTx_, 1, 1);
    fg->addWidget (node (tr ("To the radio via CAT"), radio_, radioSub_, red, freq), 1, 2);
    fg->addWidget (node (tr ("TX audio"), audio_, audioSub_, {}, freq), 1, 4);
    fg->setColumnMinimumWidth (3, 40);
    for (int c : {0, 2, 4}) fg->setColumnStretch (c, 1);
    page->addWidget (freq, 0, 0, 1, 2);

    // ---- Satellite ----
    auto * sat = new QGroupBox {tr ("Satellite"), this};
    auto * sl = new QGridLayout {sat};
    enabled_ = new QCheckBox {tr ("Use QO-100 (narrowband transponder)"), sat};
    enabled_->setObjectName (QStringLiteral ("nbmQo100Use"));   // voce 656: Configuration ci aggancia la casella della banda
    sl->addWidget (enabled_, 0, 0, 1, 2);
    start_ = new QComboBox {sat};
    start_->addItem (tr ("FT8 and FT4 · %1").arg (mhz (nbm::qo100::kDigital, 3)), "FT8+FT4");
    start_->addItem (tr ("FT8 only · %1").arg (mhz (nbm::qo100::kDigital, 3)), "FT8");
    start_->addItem (tr ("FT4 only · %1").arg (mhz (nbm::qo100::kDigital, 3)), "FT4");
    sl->addWidget (new QLabel {tr ("Starting dial:"), sat}, 1, 0);
    sl->addWidget (start_, 1, 1);
    auto * conv = new QLineEdit {tr ("downlink − 8089,500 MHz (fixed)"), sat};
    conv->setReadOnly (true);
    sl->addWidget (new QLabel {tr ("TX conversion:"), sat}, 2, 0);
    sl->addWidget (conv, 2, 1);
    lnb_ = new QDoubleSpinBox {sat};
    lnb_->setDecimals (6);
    lnb_->setRange (-30000.0, 50000.0);   // voce 705: come la finestra «Sorgente SDR in ricezione»
    lnb_->setSuffix (" MHz");
    lnb_->setToolTip (tr ("Local oscillator of the LNB on the dish feed (usually 9750 MHz). Same value as the "
                          "transverter offset of the SDR receive source."));
    sl->addWidget (new QLabel {tr ("LNB LO:"), sat}, 3, 0);
    sl->addWidget (lnb_, 3, 1);
    auto * txWay = new QLineEdit {tr ("external radio, via CAT (split)"), sat};
    txWay->setReadOnly (true);
    sl->addWidget (new QLabel {tr ("Transmission:"), sat}, 4, 0);
    sl->addWidget (txWay, 4, 1);
    auto * hint = new QLabel {tr ("The 2.4 GHz transverter is set as today in Frequencies › Station (13cm band)."), sat};
    hint->setWordWrap (true);
    hint->setStyleSheet ("color: palette(mid);");
    sl->addWidget (hint, 5, 0, 1, 2);
    sl->setColumnStretch (1, 1);
    page->addWidget (sat, 1, 0);

    // ---- Allineamento col beacon ----
    auto * bea = new QGroupBox {tr ("Beacon alignment"), this};
    auto * bl = new QGridLayout {bea};
    track_ = new QCheckBox {tr ("Continuous automatic lock to the PSK beacon %1").arg (mhz (nbm::qo100::kBeaconPsk, 3)), bea};
    bl->addWidget (track_, 0, 0, 1, 2);
    search_ = new QComboBox {bea};
    for (int k : {10, 25, 50}) search_->addItem (QStringLiteral ("± %1 kHz").arg (k), k * 1000);
    bl->addWidget (new QLabel {tr ("Search within:"), bea}, 1, 0);
    bl->addWidget (search_, 1, 1);
    drift_ = new QLabel {bea};
    drift_->setObjectName ("nbmQoDrift");
    drift_->setFrameShape (QFrame::StyledPanel);
    bl->addWidget (new QLabel {tr ("Current correction:"), bea}, 2, 0);
    bl->addWidget (drift_, 2, 1);
    noBeacon_ = new QComboBox {bea};
    noBeacon_->addItem (tr ("keep the last correction"), "keep");
    noBeacon_->addItem (tr ("go back to zero"), "zero");
    bl->addWidget (new QLabel {tr ("Without beacon:"), bea}, 3, 0);
    bl->addWidget (noBeacon_, 3, 1);
    auto * bb = new QHBoxLayout;
    auto * openView = new QPushButton {tr ("Open the wide view…"), bea};
    auto * zero = new QPushButton {tr ("Reset the correction"), bea};
    bb->addWidget (openView);
    bb->addWidget (zero);
    bb->addStretch ();
    bl->addLayout (bb, 4, 0, 1, 2);
    bl->setColumnStretch (1, 1);
    bl->setRowStretch (5, 1);
    connect (openView, &QPushButton::clicked, this, &Qo100Page::openWideView);
    connect (zero, &QPushButton::clicked, this, [this] {
        status_["driftHz"] = 0.0;
        settings_->setValue ("NBM/Qo100/DriftHz", 0.0);
        Q_EMIT resetDrift ();
        refresh ();
      });
    page->addWidget (bea, 1, 1);

    // ---- Ricezione con l'SDR ----
    auto * sdr = new QGroupBox {tr ("Reception with the SDR (the same options as «SDR receive source…»)"), this};
    auto * sg = new QGridLayout {sdr};
    sg->setHorizontalSpacing (10);
    sdrOn_ = new QCheckBox {tr ("on"), sdr};
    sg->addWidget (new QLabel {tr ("Receive from the SDR:"), sdr}, 0, 0);
    sg->addWidget (sdrOn_, 0, 1);
    // voce 705: le stesse sorgenti della finestra, con gli stessi nomi. Sono lunghi: non allargano la pagina, si leggono
    // nell'elenco aperto e nel fumetto
    backend_ = new QComboBox {sdr};
    int widest = 0;
    for (auto const& n : nbm::iqsources::names ())
      {
        auto const text = nbm::iqsources::label (n);
        backend_->addItem (text, n);
        widest = qMax (widest, backend_->fontMetrics ().horizontalAdvance (text));
      }
    backend_->setSizeAdjustPolicy (QComboBox::AdjustToMinimumContentsLengthWithIcon);
    backend_->setMinimumContentsLength (18);
    backend_->setMaxVisibleItems (backend_->count () + 1);           // tutte in vista, anche quella che load () aggiunge
    backend_->view ()->setTextElideMode (Qt::ElideRight);
    backend_->view ()->setMinimumWidth (qMin (1000, widest + 24));   // l'elenco sta anche in uno schermo da 1024 punti
    sg->addWidget (new QLabel {tr ("Engine:"), sdr}, 1, 0);
    sg->addWidget (backend_, 1, 1);
    device_ = new QLineEdit {sdr};
    auto * browse = new QPushButton {tr ("…"), sdr};
    browse->setFixedWidth (28);
    auto * dr = new QHBoxLayout;
    dr->addWidget (device_, 1);
    dr->addWidget (browse);
    sg->addWidget (new QLabel {tr ("Device / file:"), sdr}, 2, 0);
    sg->addLayout (dr, 2, 1);
    connect (browse, &QPushButton::clicked, this, [this] {
        auto const f = QFileDialog::getOpenFileName (this, tr ("SDR source"), device_->text (),
                                                     backend_->currentData () == "file" ? tr ("WAV (*.wav)") : tr ("DLL (*.dll)"));
        if (!f.isEmpty ()) device_->setText (QDir::toNativeSeparators (f));
      });
    rate_ = new QComboBox {sdr};
    for (int r : {48000, 96000, 192000, 384000, 768000, 2000000, 2048000}) rate_->addItem (rateText (r), r);
    sg->addWidget (new QLabel {tr ("Sample rate:"), sdr}, 3, 0);
    sg->addWidget (rate_, 3, 1);
    gain_ = new QDoubleSpinBox {sdr};
    gain_->setRange (-40.0, 40.0);
    gain_->setSuffix (" dB");
    sg->addWidget (new QLabel {tr ("Audio gain:"), sdr}, 0, 2);
    sg->addWidget (gain_, 0, 3);
    lna_ = new QSpinBox {sdr};
    lna_->setRange (0, 27);
    gr_ = new QSpinBox {sdr};
    gr_->setRange (20, 59);
    gr_->setSuffix (" dB");
    agc_ = new QCheckBox {tr ("AGC"), sdr};
    auto * rsp = new QHBoxLayout;
    rsp->addWidget (lna_);
    rsp->addWidget (gr_);
    rsp->addWidget (agc_);
    rsp->addStretch ();
    sg->addWidget (new QLabel {tr ("SDRplay LNA / GR:"), sdr}, 1, 2);
    sg->addLayout (rsp, 1, 3);
    nbs_ = new QCheckBox {tr ("NB-smart (short pulses on the I/Q)"), sdr};
    nbs_->setObjectName (QStringLiteral ("nbmQo100NbSmart"));   // IC8TEM-Claude (19/12, voce 531, IT9SVJ): riga NB-smart di CPU LOAD
    sg->addWidget (new QLabel {tr ("Noise blanker:"), sdr}, 2, 2);
    sg->addWidget (nbs_, 2, 3);
    center_ = new QLabel {sdr};
    center_->setFrameShape (QFrame::StyledPanel);
    sg->addWidget (new QLabel {tr ("SDR center:"), sdr}, 3, 2);
    sg->addWidget (center_, 3, 3);
    sg->setColumnStretch (1, 1);
    sg->setColumnStretch (3, 1);
    page->addWidget (sdr, 2, 0, 1, 2);
    page->setColumnStretch (0, 1);
    page->setColumnStretch (1, 1);
    page->setRowStretch (3, 1);

    for (auto * b : {enabled_, track_}) connect (b, &QCheckBox::toggled, this, [this] {refresh ();});
    connect (lnb_, QOverload<double>::of (&QDoubleSpinBox::valueChanged), this, [this] {refresh ();});
    connect (rate_, QOverload<int>::of (&QComboBox::currentIndexChanged), this, [this] {refresh ();});
    connect (backend_, QOverload<int>::of (&QComboBox::currentIndexChanged), this, [this] {refresh ();});
    load ();
  }

  void Qo100Page::load ()
  {
    enabled_->setChecked (settings_->value ("NBM/Qo100/Enabled", false).toBool ());
    auto const decode = settings_->value ("NBM/Qo100/Decode", "FT8+FT4").toString ();
    choose (start_, decode, decode);
    lnb_->setValue (settings_->value ("NBM/Sdr/LoOffsetHz", nbm::qo100::kDefaultLnbLoHz).toDouble () / 1e6);
    if (!settings_->contains ("NBM/Sdr/LoOffsetHz") || settings_->value ("NBM/Sdr/LoOffsetHz").toDouble () == 0.0)
      lnb_->setValue (nbm::qo100::kDefaultLnbLoHz / 1e6);   // 9750 MHz di serie
    track_->setChecked (settings_->value ("NBM/Qo100/Track", true).toBool ());
    int const search = qRound (settings_->value ("NBM/Qo100/SearchHz", 25000).toDouble ());
    choose (search_, search, QStringLiteral ("± %1 kHz").arg (QLocale {}.toString (search / 1e3)));
    auto const noBeacon = settings_->value ("NBM/Qo100/NoBeacon", "keep").toString ();
    choose (noBeacon_, noBeacon, noBeacon);
    sdrOn_->setChecked (settings_->value ("NBM/Sdr/Enabled", false).toBool ());
    auto backend = settings_->value ("NBM/Sdr/Backend").toString ();
    if (backend.isEmpty ()) backend = QStringLiteral ("sdrplay");   // mai scelta: si propone questa
    choose (backend_, backend, nbm::iqsources::label (backend));
    device_->setText (settings_->value ("NBM/Sdr/Device").toString ());
    int const rate = qRound (settings_->value ("NBM/Sdr/Rate", 192000.0).toDouble ());   // non toInt (): «2e+06» darebbe 0
    choose (rate_, rate, rateText (rate));
    gain_->setValue (settings_->value ("NBM/Sdr/GainDb", 0.0).toDouble ());
    lna_->setValue (settings_->value ("NBM/Sdr/SdrplayLna", 2).toInt ());
    gr_->setValue (settings_->value ("NBM/Sdr/SdrplayGr", 40).toInt ());
    agc_->setChecked (settings_->value ("NBM/Sdr/SdrplayAgc", false).toBool ());
    nbs_->setChecked (settings_->value ("NBM/Sdr/NbSmart", false).toBool ());
    if (!status_.contains ("driftHz")) status_["driftHz"] = settings_->value ("NBM/Qo100/DriftHz", 0.0).toDouble ();
    sdrLoaded_ = sdrShown ();
    refresh ();
  }

  QVariantMap Qo100Page::sdrShown () const
  {
    return {{"NBM/Sdr/LoOffsetHz", lnb_->value () * 1e6}, {"NBM/Sdr/Enabled", sdrOn_->isChecked ()},
            {"NBM/Sdr/Backend", backend_->currentData ()}, {"NBM/Sdr/Device", device_->text ()},
            {"NBM/Sdr/Rate", rate_->currentData ()}, {"NBM/Sdr/GainDb", gain_->value ()},
            {"NBM/Sdr/SdrplayLna", lna_->value ()}, {"NBM/Sdr/SdrplayGr", gr_->value ()},
            {"NBM/Sdr/SdrplayAgc", agc_->isChecked ()}, {"NBM/Sdr/NbSmart", nbs_->isChecked ()}};
  }

  bool Qo100Page::save ()
  {
    QVariantMap const before {
      {"en", settings_->value ("NBM/Qo100/Enabled")}, {"dec", settings_->value ("NBM/Qo100/Decode")},
      {"lo", settings_->value ("NBM/Sdr/LoOffsetHz")}, {"tr", settings_->value ("NBM/Qo100/Track")},
      {"se", settings_->value ("NBM/Qo100/SearchHz")}, {"nb", settings_->value ("NBM/Qo100/NoBeacon")},
      {"sdr", settings_->value ("NBM/Sdr/Enabled")}, {"be", settings_->value ("NBM/Sdr/Backend")},
      {"dev", settings_->value ("NBM/Sdr/Device")}, {"ra", settings_->value ("NBM/Sdr/Rate")},
      {"ga", settings_->value ("NBM/Sdr/GainDb")}, {"lna", settings_->value ("NBM/Sdr/SdrplayLna")},
      {"gr", settings_->value ("NBM/Sdr/SdrplayGr")}, {"agc", settings_->value ("NBM/Sdr/SdrplayAgc")},
      {"nbs", settings_->value ("NBM/Sdr/NbSmart")}};
    settings_->setValue ("NBM/Qo100/Enabled", enabled_->isChecked ());
    settings_->setValue ("NBM/Qo100/Decode", start_->currentData ());
    settings_->setValue ("NBM/Qo100/Track", track_->isChecked ());
    settings_->setValue ("NBM/Qo100/SearchHz", search_->currentData ());
    settings_->setValue ("NBM/Qo100/NoBeacon", noBeacon_->currentData ());
    // IC8TEM-Claude (22/12, voce 705): le opzioni SDR sono quelle della finestra «Sorgente SDR in ricezione». Si scrive solo
    // quello che l'operatore ha cambiato qui, rispetto a quello che la pagina mostrava (prima, se una sola era diversa da
    // quelle salvate, si scrivevano tutte: SpyServer diventava SDRplay e l'oscillatore da 0 a 9750 MHz)
    auto const shown = sdrShown ();
    auto const write = [&] (QString const& key) {settings_->setValue (key, shown.value (key));};
    for (auto const& key : shown.keys ()) if (shown.value (key) != sdrLoaded_.value (key)) write (key);
    // con la QO-100 accesa si scrive sempre l'oscillatore dell'LNB, anche quando e' ancora quello proposto
    if (enabled_->isChecked ()) write ("NBM/Sdr/LoOffsetHz");
    // sorgente mai scelta: chi accende qui la ricezione usa quella che vede (senza la chiave si aprirebbe il file WAV)
    if (sdrOn_->isChecked () && !sdrLoaded_.value ("NBM/Sdr/Enabled").toBool ()
        && settings_->value ("NBM/Sdr/Backend").toString ().isEmpty ()) write ("NBM/Sdr/Backend");
    sdrLoaded_ = shown;
    QVariantMap const after {
      {"en", settings_->value ("NBM/Qo100/Enabled")}, {"dec", settings_->value ("NBM/Qo100/Decode")},
      {"lo", settings_->value ("NBM/Sdr/LoOffsetHz")}, {"tr", settings_->value ("NBM/Qo100/Track")},
      {"se", settings_->value ("NBM/Qo100/SearchHz")}, {"nb", settings_->value ("NBM/Qo100/NoBeacon")},
      {"sdr", settings_->value ("NBM/Sdr/Enabled")}, {"be", settings_->value ("NBM/Sdr/Backend")},
      {"dev", settings_->value ("NBM/Sdr/Device")}, {"ra", settings_->value ("NBM/Sdr/Rate")},
      {"ga", settings_->value ("NBM/Sdr/GainDb")}, {"lna", settings_->value ("NBM/Sdr/SdrplayLna")},
      {"gr", settings_->value ("NBM/Sdr/SdrplayGr")}, {"agc", settings_->value ("NBM/Sdr/SdrplayAgc")},
      {"nbs", settings_->value ("NBM/Sdr/NbSmart")}};
    return before != after;
  }

  void Qo100Page::setStatus (QVariantMap const& status)
  {
    for (auto it = status.cbegin (); it != status.cend (); ++it) status_[it.key ()] = it.value ();
    if (isVisible ()) refresh ();
  }

  void Qo100Page::refresh ()
  {
    qint64 dial = status_.value ("dialHz").toLongLong ();
    if (!nbm::qo100::inDownlink (dial)) dial = nbm::qo100::kDigital;   // fuori banda: si mostra il dial di partenza
    double const lnb = lnb_->value () * 1e6;
    double const driftHz = status_.value ("driftHz").toDouble ();
    qint64 const up = nbm::qo100::uplinkOf (dial);
    qint64 const off = txOffsetFor ? txOffsetFor (up) : 0;
    int const audio = status_.value ("txAudioHz", 1500).toInt ();
    auto const c = nbm::qo100::chain (dial, lnb, driftHz, off, audio);

    rx_->setText (mhz (double (c.rx)));
    rxSub_->setText (tr ("QO-100 band · %1 list").arg (settings_->value ("NBM/Qo100/Decode", "FT8+FT4").toString ()
                                                            .replace ("+", tr (" and "))));
    arrowRx_->setText (tr ("− LNB LO\n%1\n− drift %2\n→").arg (mhz (lnb)).arg (hzSigned (driftHz)));
    sdr_->setText (mhz (c.sdr));
    QString const sdrLabel = status_.value ("sdrLabel").toString ();
    int const rate = rate_->currentData ().toInt ();
    auto const source = nbm::iqsources::shortLabel (sdrLabel.isEmpty () ? backend_->currentData ().toString () : sdrLabel);
    sdrSub_->setText (QStringLiteral ("%1 · %2").arg (source, rate_->currentText ()));
    backend_->setToolTip (QStringLiteral ("<p>%1</p>").arg (backend_->currentText ().toHtmlEscaped ()));   // <p>: va a capo
    bool const found = status_.value ("found").toBool (), locked = status_.value ("locked").toBool ();
    bool const inBand = status_.value ("inBand", true).toBool ();
    QString state;
    if (!enabled_->isChecked () || !sdrOn_->isChecked ()) state = tr ("off");
    else if (!status_.contains ("found")) state = tr ("waiting for the SDR");
    else if (!inBand) state = tr ("outside the SDR band");
    else if (locked) state = QStringLiteral ("● ") + tr ("locked");
    else state = tr ("searching");
    beacon_->setText (state);
    beacon_->setStyleSheet (QStringLiteral ("font-size: 11pt; font-weight: 600;") + (locked ? " color: #16a34a;" : " color: #b7791f;"));
    beaconSub_->setText (tr ("%1 · offset %2 · S/N %3 dB")
                         .arg (mhz (nbm::qo100::kBeaconPsk, 3), hzSigned (found ? status_.value ("offsetHz").toDouble () : driftHz))
                         .arg (qRound (status_.value ("snrDb").toDouble ())));
    tx_->setText (mhz (double (c.tx)));
    txSub_->setText (tr ("= reception − 8089,500 MHz"));
    arrowTx_->setText (tr ("13cm offset\n(Frequencies › Station)\n%1\n→").arg (off ? mhz (double (off)) : tr ("none")));
    radio_->setText (mhz (double (c.radio)));
    {
      QStringList parts;
      for (auto const& k : {"rigName", "splitText"})
        if (!status_.value (k).toString ().isEmpty ()) parts << status_.value (k).toString ();
      radioSub_->setText (parts.join (QStringLiteral (" · ")));
    }
    audio_->setText (QStringLiteral ("%1 Hz").arg (QLocale {}.toString (audio).replace (QLocale {}.groupSeparator (), QStringLiteral (" "))));
    audioSub_->setText (tr ("real TX %1").arg (mhz (double (c.txReal))));
    drift_->setText (tr ("%1 (on the SDR)").arg (hzSigned (driftHz)));
    center_->setText (tr ("follows the dial (%1 MHz)").arg (QLocale {}.toString ((nbm::qo100::kBeaconPsk - lnb) / 1e6, 'f', 2)));
    Q_UNUSED (rate);
  }
}
