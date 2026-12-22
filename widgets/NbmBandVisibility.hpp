#ifndef NBM_BAND_VISIBILITY_HPP__
#define NBM_BAND_VISIBILITY_HPP__

// IC8TEM-Claude (9/12, voce 18 «mostra/nascondi le bande come MSHV»): una sola scelta delle bande mostrate, salvata
// in NBM/HiddenBands come nomi dei pulsanti (pb160 …, come dalla 4/12). La scrivono le Impostazioni › Frequenze
// (caselle per banda, nomi ADIF) e la finestra «Pulsanti di modi e bande» (pillole); la leggono la fascia Banda, la
// tendina della fascia compatta e la disposizione MSHV (che prendono le pillole visibili).
// WSJT-X ha due pulsanti per 6 m, 2 m e 70 cm (uno nel gruppo HF, uno nel VHF/UHF): una banda nascosta li nasconde
// tutti e due; basta uno dei due spento per considerarla nascosta.
//
// IC8TEM-Claude (22/12, voce 656, CE3SX: «Unchecked QO-100 but still appears on screen»; IC8TEM: «se io clicco su una
// pillola delle bande, essa non si spegne del tutto, e rimane visibile. qo-100 deve essere trattato come una banda»):
//  - questa tabella e' l'elenco di TUTTI i pulsanti di banda: aggiungere una banda e' una riga qui (piu' il pulsante in
//    mainwindow.ui e il suo clic). Da qui vengono fascia, scritte, fumetti, caselle delle Impostazioni e pillole della
//    finestra delle scelte;
//  - bandButtonShown e' il punto unico che decide se un pulsante si vede. Prima la regola stava in piu' posti, che si
//    annullavano a vicenda;
//  - QO-100 e' una banda come le altre, solo che di serie non c'e': la mette «Usa QO-100» o la sua casella, e la toglie
//    ognuna delle due. Messa a mano senza «Usa QO-100» si salva in NBM/ShownBands.

#include <QSettings>
#include <QString>
#include <QStringList>
#include <QVector>

namespace nbm
{
  // con quali pulsanti si vede una banda (Vista › Pulsanti VHF / UHF)
  enum BandSet {HfButtons = 1, VhfButtons = 2, BothButtons = HfButtons | VhfButtons};

  struct BandButton
  {
    char const * object;   // nome del pulsante in mainwindow.ui
    char const * adif;     // banda ADIF, come Bands::find
    char const * label;    // scritta sul pulsante
    int sets;              // BandSet
    char const * tip {nullptr};      // nome nel fumetto, se diverso dalla scritta
    bool optional {false};           // di serie non c'e': la mette l'operatore ...
    char const * useKey {nullptr};   // ... o la sua casella nelle Impostazioni («Usa QO-100»); nullptr: nessuna casella
  };

  // in ordine di frequenza, che e' anche l'ordine sullo schermo
  inline QVector<BandButton> const& bandButtons ()
  {
    static QVector<BandButton> const list {
      {"pb160", "160m", "160 m", HfButtons},
      {"pb80", "80m", "80 m", HfButtons},
      {"pb60", "60m", "60 m", HfButtons},
      {"pb40", "40m", "40 m", HfButtons},
      {"pb30", "30m", "30 m", HfButtons},
      {"pb20", "20m", "20 m", HfButtons},
      {"pb17", "17m", "17 m", HfButtons},
      {"pb15", "15m", "15 m", HfButtons},
      {"pb12", "12m", "12 m", HfButtons},
      {"pb10", "10m", "10 m", HfButtons},   // fin qui il primo gruppo (bandButtonGroups)
      {"pb8", "8m", "8 m", BothButtons, "8 m (40 MHz)"},
      {"pb6", "6m", "6 m", HfButtons},
      {"pb50", "6m", "6 m", VhfButtons},
      {"pb4", "4m", "4 m", BothButtons, "4 m (70 MHz)"},
      {"pb2", "2m", "2 m", HfButtons},
      {"pb144", "2m", "2 m", VhfButtons},
      {"pb220", "1.25m", "1,25 m", VhfButtons},
      {"pb70", "70cm", "70 cm", HfButtons},
      {"pb432", "70cm", "70 cm", VhfButtons},
      {"pbRS44", "RS-44", "RS-44", BothButtons},   // voce 660, IC8TEM: discesa del satellite, 435,610-435,670 MHz
      {"pb902", "33cm", "33 cm", VhfButtons},
      {"pb23", "23cm", "23 cm", VhfButtons},
      {"pb13", "13cm", "13 cm", VhfButtons},
      {"pb9", "9cm", "9 cm", VhfButtons},
      {"pb5G", "6cm", "6 cm", VhfButtons},
      {"pbQO100", "QO-100", "QO-100", BothButtons, nullptr, true, "NBM/Qo100/Enabled"},
      {"pb10G", "3cm", "3 cm", VhfButtons},
      {"pb24G", "1.25cm", "1,25 cm", VhfButtons}};
    return list;
  }

  // stesso nome di banda, senza badare a maiuscole e spazi («6 M»; «QO-100» prima non era mai uguale a se' stessa, perche'
  // solo uno dei due nomi passava in minuscolo: la casella QO-100 delle Impostazioni non faceva niente)
  inline bool sameBand (BandButton const& b, QString const& band)
  {
    QString key = band;
    key.remove (QLatin1Char {' '});
    return !key.isEmpty () && !key.compare (QLatin1String {b.adif}, Qt::CaseInsensitive);
  }

  // la fascia Banda in due gruppi divisi da un segno: 160-10 m e tutte le altre
  inline QVector<QVector<int>> bandButtonGroups ()
  {
    QVector<QVector<int>> out (2);
    bool high = false;
    auto const& all = bandButtons ();
    for (int i = 0; i < all.size (); ++i)
      {
        out[high ? 1 : 0] << i;
        if (qstrcmp (all[i].adif, "10m") == 0) high = true;
      }
    return out;
  }

  // le bande dei pulsanti, senza doppioni, in ordine di frequenza
  inline QStringList bandButtonBands ()
  {
    QStringList out;
    for (auto const& b : bandButtons ())
      if (!out.contains (QLatin1String {b.adif})) out << QString::fromLatin1 (b.adif);
    return out;
  }

  // banda ADIF di un pulsante («pb50» -> «6m»); vuota se il nome non e' di un pulsante di banda
  inline QString bandOfButton (QString const& object)
  {
    for (auto const& b : bandButtons ())
      if (object == QLatin1String {b.object}) return QString::fromLatin1 (b.adif);
    return {};
  }

  // i pulsanti di una banda («6m» -> pb6, pb50); la banda si confronta senza maiuscole e spazi («6 M»)
  inline QStringList buttonsOfBand (QString const& band)
  {
    QStringList out;
    for (auto const& b : bandButtons ())
      if (sameBand (b, band)) out << QString::fromLatin1 (b.object);
    return out;
  }

  // dai pulsanti salvati in NBM/HiddenBands alle bande nascoste (ordine di frequenza)
  inline QStringList hiddenBandsFromButtons (QStringList const& objects)
  {
    QStringList out;
    for (auto const& band : bandButtonBands ())
      for (auto const& o : buttonsOfBand (band))
        if (objects.contains (o)) {out << band; break;}
    return out;
  }

  // dalle bande nascoste ai pulsanti da salvare in NBM/HiddenBands (tutti i pulsanti della banda; bande
  // sconosciute ignorate)
  inline QStringList buttonsFromHiddenBands (QStringList const& bands)
  {
    QStringList out;
    for (auto const& b : bandButtons ())
      for (auto const& band : bands)
        if (sameBand (b, band) && !out.contains (QLatin1String {b.object}))
          out << QString::fromLatin1 (b.object);
    return out;
  }

  // la scelta dell'operatore, com'e' nelle impostazioni
  struct BandChoice
  {
    bool made {false};    // NBM/HiddenBands salvata almeno una volta
    QStringList hidden;   // NBM/HiddenBands: pulsanti delle bande tolte
    QStringList shown;    // NBM/ShownBands: pulsanti messi a mano, fra quelli che di serie non ci sono
    QStringList inUse;    // pulsanti con la loro casella accesa («Usa QO-100»)

    bool operator== (BandChoice const& o) const
    {
      return made == o.made && hidden == o.hidden && shown == o.shown && inUse == o.inUse;
    }
  };

  inline BandChoice bandChoice (QSettings const& settings)
  {
    BandChoice c;
    auto const hidden = settings.value (QStringLiteral ("NBM/HiddenBands"));
    c.made = hidden.isValid ();
    c.hidden = hidden.toStringList ();
    c.shown = settings.value (QStringLiteral ("NBM/ShownBands")).toStringList ();
    for (auto const& b : bandButtons ())
      if (b.useKey && settings.value (QLatin1String {b.useKey}, false).toBool ()) c.inUse << QString::fromLatin1 (b.object);
    return c;
  }

  // scrive solo quello che cambia: NBM/HiddenBands salvata per la prima volta fa comparire fra le HF anche le bande VHF/UHF
  inline bool saveBandChoice (QSettings& settings, BandChoice const& before, BandChoice const& now)
  {
    bool changed = false;
    if (now.hidden != before.hidden || (now.made && !before.made))
      {
        settings.setValue (QStringLiteral ("NBM/HiddenBands"), now.hidden);
        changed = true;
      }
    if (now.shown != before.shown)
      {
        settings.setValue (QStringLiteral ("NBM/ShownBands"), now.shown);
        changed = true;
      }
    return changed;
  }

  // l'operatore vuole questa banda? (vero = pillola accesa nella finestra delle scelte e casella spuntata)
  inline bool bandWanted (BandButton const& b, BandChoice const& c)
  {
    for (auto const& other : bandButtons ())   // basta uno dei due pulsanti di 6 m, 2 m e 70 cm fra quelli tolti
      if (qstrcmp (other.adif, b.adif) == 0 && c.hidden.contains (QLatin1String {other.object})) return false;
    return !b.optional || c.inUse.contains (QLatin1String {b.object}) || c.shown.contains (QLatin1String {b.object});
  }

  inline bool bandWanted (QString const& band, BandChoice const& c)
  {
    for (auto const& b : bandButtons ())
      if (sameBand (b, band)) return bandWanted (b, c);
    return true;   // vuota o fuori dai pulsanti: mai nascosta
  }

  // la banda e' nascosta? (vuota o fuori dai pulsanti: mai)
  inline bool isBandHidden (BandChoice const& c, QString const& band) {return !bandWanted (band, c);}

  // la scelta con questa banda messa o tolta. Una banda che di serie non c'e' e non e' in uso, tolta non lascia niente di
  // salvato: torna com'era; una in uso («Usa QO-100» acceso) tolta va fra quelle nascoste come le altre
  inline BandChoice withBand (BandChoice c, QString const& band, bool on)
  {
    for (auto const& b : bandButtons ())
      {
        if (!sameBand (b, band)) continue;
        auto const object = QString::fromLatin1 (b.object);
        bool const already = !b.optional || c.inUse.contains (object);
        c.hidden.removeAll (object);
        c.shown.removeAll (object);
        if (on && !already) c.shown << object;
        if (!on && already) c.hidden << object;
      }
    return c;
  }

  // IL PUNTO UNICO: questo pulsante si vede? buttonsOn: Vista › Pulsanti delle bande; vhfSet: Vista › Pulsanti VHF / UHF.
  // Coi pulsanti HF, da quando l'operatore ha scelto le sue bande (9/12), si vedono anche quelle solo VHF/UHF; non il
  // secondo pulsante di 6 m, 2 m e 70 cm, che c'e' gia'
  inline bool bandButtonShown (BandButton const& b, BandChoice const& c, bool buttonsOn, bool vhfSet)
  {
    if (!buttonsOn || !bandWanted (b, c)) return false;
    if (b.sets & (vhfSet ? VhfButtons : HfButtons)) return true;
    if (vhfSet || !c.made) return false;
    for (auto const& other : bandButtons ())
      if (qstrcmp (other.adif, b.adif) == 0 && (other.sets & HfButtons)) return false;
    return true;
  }

  // tutti i pulsanti della tabella, nello stesso ordine
  inline QVector<bool> shownBandButtons (BandChoice const& c, bool buttonsOn, bool vhfSet)
  {
    QVector<bool> out;
    out.reserve (bandButtons ().size ());
    for (auto const& b : bandButtons ()) out << bandButtonShown (b, c, buttonsOn, vhfSet);
    return out;
  }

  // i pulsanti che la fascia non deve mai mostrare (TopBars::setHiddenBands)
  inline QStringList unwantedBandButtons (BandChoice const& c)
  {
    QStringList out;
    for (auto const& b : bandButtons ())
      if (!bandWanted (b, c)) out << QString::fromLatin1 (b.object);
    return out;
  }

  // WSJT-X: se la banda in uso non ha il suo pulsante sullo schermo si accende in giallo quello piu' vicino. nullptr: nessuno
  inline char const * nearestBandButton (QString const& band)
  {
    if (band == QLatin1String {"4m"} || band == QLatin1String {"1.25m"}) return "pb2";
    if (band == QLatin1String {"23cm"}) return "pb70";
    return nullptr;
  }
}

#endif
