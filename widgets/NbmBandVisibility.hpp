#ifndef NBM_BAND_VISIBILITY_HPP__
#define NBM_BAND_VISIBILITY_HPP__

// IC8TEM-Claude (9/12, voce 18 «mostra/nascondi le bande come MSHV»): una sola scelta delle bande mostrate, salvata
// in NBM/HiddenBands come nomi dei pulsanti (pb160 …, come dalla 4/12). La scrivono le Impostazioni › Frequenze
// (caselle per banda, nomi ADIF) e la finestra «Pulsanti di modi e bande» (pillole); la leggono la fascia Banda, la
// tendina della fascia compatta e la disposizione MSHV (che prendono le pillole visibili).
// WSJT-X ha due pulsanti per 6 m, 2 m e 70 cm (uno nel gruppo HF, uno nel VHF/UHF): una banda nascosta li nasconde
// tutti e due; basta uno dei due spento per considerarla nascosta.

#include <QString>
#include <QStringList>

namespace nbm
{
  struct BandButton
  {
    char const * object;   // nome del pulsante in mainwindow.ui
    char const * adif;     // banda ADIF, come Bands::find
  };

  // in ordine di frequenza
  inline QList<BandButton> const& bandButtons ()
  {
    static QList<BandButton> const list {
      {"pb160", "160m"}, {"pb80", "80m"}, {"pb60", "60m"}, {"pb40", "40m"}, {"pb30", "30m"}, {"pb20", "20m"},
      {"pb17", "17m"}, {"pb15", "15m"}, {"pb12", "12m"}, {"pb10", "10m"}, {"pb8", "8m"}, {"pb6", "6m"},
      {"pb50", "6m"}, {"pb4", "4m"}, {"pb2", "2m"}, {"pb144", "2m"}, {"pb220", "1.25m"}, {"pb70", "70cm"},
      {"pb432", "70cm"}, {"pb902", "33cm"}, {"pb23", "23cm"}, {"pb13", "13cm"}, {"pb9", "9cm"}, {"pb5G", "6cm"},
      {"pbQO100", "QO-100"}, {"pb10G", "3cm"}, {"pb24G", "1.25cm"}};
    return list;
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
    QString key = band.trimmed ().toLower ();
    key.remove (QLatin1Char {' '});
    QStringList out;
    for (auto const& b : bandButtons ())
      if (key == QLatin1String {b.adif}) out << QString::fromLatin1 (b.object);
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
        if (buttonsOfBand (band).contains (QLatin1String {b.object}) && !out.contains (QLatin1String {b.object}))
          out << QString::fromLatin1 (b.object);
    return out;
  }

  // la banda e' nascosta? (vuota o fuori dai pulsanti: mai)
  inline bool isBandHidden (QStringList const& hiddenObjects, QString const& band)
  {
    for (auto const& o : buttonsOfBand (band))
      if (hiddenObjects.contains (o)) return true;
    return false;
  }
}

#endif
