// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (16/12, voce 448, IC8TEM: «se non viene individuata la radio come CAT, quindi sia al primo avvio,
// sia per il futuro, ricorda sempre l'ultima qrg usata quando ti chiudi», IU1MJS): regola della QRG di partenza
// senza CAT (widgets/NbmQrgNoCat.hpp). Bande e frequenze standard finte ma come quelle di serie: 20 m con FT8
// 14,074 e FT4 14,080; 2 m con FT8 144,174 e niente FT4.
#include <QtTest>
#include "widgets/NbmQrgNoCat.hpp"

using namespace nbm::qrgnocat;

namespace
{
  Lookup lookup ()
  {
    Lookup l;
    l.inBand = [] (Hz f) {
      return (f >= 14000000 && f <= 14350000) || (f >= 144000000 && f <= 146000000)
        || (f >= 7000000 && f <= 7300000);
    };
    l.standard = [] (Hz f, QString const& mode) -> Hz {
      if (f >= 14000000 && f <= 14350000) return mode == "FT8" ? 14074000 : mode == "FT4" ? 14080000 : 0;
      if (f >= 144000000 && f <= 146000000) return mode == "FT8" ? 144174000 : 0;
      if (f >= 7000000 && f <= 7300000) return mode == "FT8" ? 7074000 : mode == "FT4" ? 7047500 : 0;
      return 0;
    };
    return l;
  }

  Input noCat (Hz freq, QString const& savedMode, QString const& mode)
  {
    Input in;
    in.saved = {freq, savedMode};
    in.mode = mode;
    return in;
  }
}

class NbmQrgNoCatTest : public QObject
{
  Q_OBJECT

private slots:
  // con il CAT decide la radio: anche con una QRG salvata valida non si tocca niente
  void catRigUntouched ()
  {
    auto in = noCat (14080000, "FT8", "FT8");
    in.catRig = true;
    in.legacy = {7074000, "FT8"};
    auto const c = decide (in, lookup ());
    QCOMPARE (c.target, Hz (0));
    QCOMPARE (c.cause, Cause::CatRig);
  }

  // il caso di IU1MJS: senza CAT, 14,080 in FT8 (non standard) resta 14,080, non 14,074 e non 144,174
  void noCatRestoresNonStandard ()
  {
    auto const c = decide (noCat (14080000, "FT8", "FT8"), lookup ());
    QCOMPARE (c.target, Hz (14080000));
    QCOMPARE (c.cause, Cause::Restored);
    QVERIFY (!c.oldKey);
  }

  // anche la frequenza standard si riprende uguale
  void noCatRestoresStandard ()
  {
    auto const c = decide (noCat (7074000, "FT8", "FT8"), lookup ());
    QCOMPARE (c.target, Hz (7074000));
    QCOMPARE (c.cause, Cause::Restored);
  }

  // primo avvio dopo l'aggiornamento: NBM/QrgNoCat non c'e', si usa Common/DialFreq con Common/Mode
  void firstStartAfterUpdateUsesOldKey ()
  {
    Input in;
    in.legacy = {14080000, "FT8"};
    in.mode = "FT8";
    auto const c = decide (in, lookup ());
    QCOMPARE (c.target, Hz (14080000));
    QCOMPARE (c.cause, Cause::RestoredOldKey);
    QVERIFY (c.oldKey);
  }

  // la chiave nuova vince sulla vecchia
  void newKeyWinsOverOldKey ()
  {
    auto in = noCat (7076000, "FT8", "FT8");
    in.legacy = {144174000, "FT8"};
    auto const c = decide (in, lookup ());
    QCOMPARE (c.target, Hz (7076000));
    QCOMPARE (c.cause, Cause::Restored);
  }

  // primo avvio in assoluto (nessuna chiave): non si tocca niente, come prima
  void nothingSaved ()
  {
    Input in;
    in.mode = "FT8";
    auto const c = decide (in, lookup ());
    QCOMPARE (c.target, Hz (0));
    QCOMPARE (c.cause, Cause::Missing);
  }

  // valori rovinati o fuori banda: non si tocca niente
  void invalidValues ()
  {
    auto c = decide (noCat (-5, "FT8", "FT8"), lookup ());
    QCOMPARE (c.target, Hz (0));
    c = decide (noCat (1500, "FT8", "FT8"), lookup ());   // un offset audio scambiato per QRG
    QCOMPARE (c.target, Hz (0));
    QCOMPARE (c.cause, Cause::Implausible);
    c = decide (noCat (Hz (400000000000LL), "FT8", "FT8"), lookup ());
    QCOMPARE (c.cause, Cause::Implausible);
    c = decide (noCat (10000000, "FT8", "FT8"), lookup ());   // 30 m non c'e' fra le bande finte
    QCOMPARE (c.target, Hz (0));
    QCOMPARE (c.cause, Cause::OutOfBand);
    QCOMPARE (c.from, Hz (10000000));
  }

  // valore nuovo rovinato: si prende la chiave vecchia? No: la nuova c'e' ed e' rovinata, quindi niente
  // (una chiave scritta dalla 448 rovinata non deve far tornare a una QRG vecchia di giorni)
  void badNewKeyDoesNotFallBack ()
  {
    auto in = noCat (1500, "FT8", "FT8");
    in.legacy = {14074000, "FT8"};
    auto const c = decide (in, lookup ());
    QCOMPARE (c.target, Hz (0));
    QCOMPARE (c.cause, Cause::Implausible);
  }

  // modo cambiato: frequenza standard del modo nella stessa banda
  void modeChangedUsesStandard ()
  {
    auto const c = decide (noCat (14076000, "FT8", "FT4"), lookup ());
    QCOMPARE (c.target, Hz (14080000));
    QCOMPARE (c.cause, Cause::ModeChanged);
  }

  // modo cambiato senza frequenza standard in quella banda (FT4 in 2 m): resta la salvata
  void modeChangedWithoutStandardKeepsSaved ()
  {
    auto const c = decide (noCat (144180000, "FT8", "FT4"), lookup ());
    QCOMPARE (c.target, Hz (144180000));
    QCOMPARE (c.cause, Cause::ModeChangedKept);
  }

  // modo salvato vuoto (vecchio .ini senza Common/Mode): vale come lo stesso modo
  void emptySavedModeIsSameMode ()
  {
    auto const c = decide (noCat (14080000, QString (), "FT8"), lookup ());
    QCOMPARE (c.target, Hz (14080000));
    QCOMPARE (c.cause, Cause::Restored);
  }

  // FreqCal ha la sua sequenza
  void freqCalUntouched ()
  {
    auto const c = decide (noCat (14080000, "FT8", "FreqCal"), lookup ());
    QCOMPARE (c.target, Hz (0));
    QCOMPARE (c.cause, Cause::Calibration);
    // Echo: WSJT-X non riprende mai la QRG in Echo (enableMonitor con !echo), la 448 nemmeno
    auto const e = decide (noCat (14080000, "Echo", "Echo"), lookup ());
    QCOMPARE (e.target, Hz (0));
    QCOMPARE (e.cause, Cause::Calibration);
  }

  // senza tabelle non si inventa niente
  void noLookupMeansOutOfBand ()
  {
    auto const c = decide (noCat (14080000, "FT8", "FT8"), Lookup {});
    QCOMPARE (c.target, Hz (0));
    QCOMPARE (c.cause, Cause::OutOfBand);
  }

  // alla chiusura si salva solo una frequenza vera; 0 = radio mai collegata, si tiene la precedente
  void saveOnlyRealFrequency ()
  {
    QVERIFY (shouldSave (14080000, true));
    QVERIFY (shouldSave (Hz (10489550000LL), true));   // QO-100 in discesa
    QVERIFY (!shouldSave (0, true));
    QVERIFY (!shouldSave (1500, true));
    // revisione: radio mai online in questa sessione (Monitor acceso a radio spenta, il programma ha ripreso
    // Common/DialFreq senza mandarla): non si sovrascrive l'ultima QRG usata
    QVERIFY (!shouldSave (14080000, false));
  }

  // MSK144: dopo un QSY col Ctrl+clic si salva la frequenza di chiamata, non quella del corrispondente
  void msk144SavesCallingFrequency ()
  {
    QCOMPARE (frequencyToSave (144360000, "MSK144", 144150000), Hz (144150000));
    QCOMPARE (frequencyToSave (144360000, "MSK144", 0), Hz (144360000));
    QCOMPARE (frequencyToSave (14080000, "FT8", 144150000), Hz (14080000));
  }

  // ogni causa ha un testo per il registro verboso
  void causeTexts ()
  {
    for (auto cause : {Cause::CatRig, Cause::Calibration, Cause::Restored, Cause::RestoredOldKey, Cause::Missing,
                       Cause::Implausible, Cause::OutOfBand, Cause::ModeChanged, Cause::ModeChangedKept})
      QVERIFY (!causeText (cause).isEmpty ());
  }
};

QTEST_GUILESS_MAIN (NbmQrgNoCatTest)
#include "test_nbm_qrg_no_cat.moc"
