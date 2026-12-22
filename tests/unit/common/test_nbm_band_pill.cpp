// IC8TEM-Claude (16/12, voce 453, IC8TEM: «COMMIT IK3BNO - NON CHIAMA LA BANDA 1296»): scelta della frequenza per il
// clic su una pillola di banda (widgets/NbmBandPill.hpp) ed esito del cambio di banda.
#include <QtTest>
#include "widgets/NbmBandPill.hpp"

namespace
{
  // le bande VHF/UHF della tabella di models/Bands.cpp che servono qui
  QString bandOf (quint64 hz)
  {
    if (hz >= 144000000u && hz <= 148000000u) return QStringLiteral ("2m");
    if (hz >= 435610000u && hz <= 435670000u) return QStringLiteral ("RS-44");   // voce 660: Bands::findListed
    if (hz >= 420000000u && hz <= 450000000u) return QStringLiteral ("70cm");
    if (hz >= 1240000000u && hz <= 1300000000u) return QStringLiteral ("23cm");
    return {};
  }

  // righe di serie (models/FrequencyList.cpp) gia' filtrate per modo, come le vede la tendina Banda
  QList<nbm::bandpill::Entry> defaultRows (QString const& mode)
  {
    struct R {quint64 hz; char const * mode; bool preferred;};
    static R const all[] {
      {144174000u, "FT8", true}, {144170000u, "FT4", true}, {144360000u, "MSK144", false}, {144180000u, "Q65", true},
      {432065000u, "Q65", false}, {432174000u, "FT8", true}, {432360000u, "MSK144", false}, {435612000u, "", false},
      {1296065000u, "Echo", false}, {1296065000u, "JT65", false}, {1296065000u, "Q65", false},
      {1296174000u, "FT8", true}, {1296170000u, "FT4", true}, {1296500000u, "WSPR", false}};
    QList<nbm::bandpill::Entry> rows;
    for (auto const& r : all)
      if (!*r.mode || mode == QLatin1String (r.mode)) rows << nbm::bandpill::Entry {r.hz, r.preferred};   // "": tutti i modi
    return rows;
  }
}

class TestNbmBandPill : public QObject
{
  Q_OBJECT

private Q_SLOTS:
  // il caso di IK3BNO: FT8 su 70 cm, clic su «23 cm» (pulsante con 1296,065 come frequenza fissa)
  void ft8_23cm_from_list ()
  {
    using namespace nbm::bandpill;
    auto const t = choose (1296065000u, 1296065000u, "FT8", defaultRows ("FT8"), bandOf);
    QCOMPARE (t.hz, quint64 {1296174000u});
    QCOMPARE (t.source, Source::List);
    QCOMPARE (t.row, 3);   // quarta riga FT8: 144,174, 432,174, 435,612 (RS-44), 1296,174
  }

  // elenco salvato senza 1296,174 (o modo senza riga): frequenza di serie del modo, non piu' 1296,065 per tutti
  void ft8_23cm_missing_row_uses_mode_default ()
  {
    using namespace nbm::bandpill;
    QList<Entry> rows {{144174000u, true}, {432174000u, true}};
    auto const t = choose (1296065000u, 1296065000u, "FT8", rows, bandOf);
    QCOMPARE (t.hz, quint64 {1296174000u});
    QCOMPARE (t.source, Source::ModeDefault);
  }

  // elenco di serie nuovo: FT4 1296,170 e' una riga dell'elenco
  void ft4_23cm_from_new_default_list ()
  {
    using namespace nbm::bandpill;
    auto const t = choose (1296065000u, 1296065000u, "FT4", defaultRows ("FT4"), bandOf);
    QCOMPARE (t.hz, quint64 {1296170000u});
    QCOMPARE (t.source, Source::List);
  }

  // elenco salvato prima della voce 453 (senza FT4 su 23 cm): la frequenza di serie del modo
  void ft4_23cm_saved_list_uses_mode_default ()
  {
    using namespace nbm::bandpill;
    QList<Entry> rows {{144170000u, true}};
    auto const t = choose (1296065000u, 1296065000u, "FT4", rows, bandOf);
    QCOMPARE (t.hz, quint64 {1296170000u});
    QCOMPARE (t.source, Source::ModeDefault);
  }

  void q65_23cm_from_list ()
  {
    using namespace nbm::bandpill;
    auto const t = choose (1296065000u, 1296065000u, "Q65", defaultRows ("Q65"), bandOf);
    QCOMPARE (t.hz, quint64 {1296065000u});
    QCOMPARE (t.source, Source::List);
  }

  // MSK144 su 23 cm: nessuna frequenza d'uso, resta quella del pulsante
  void msk144_23cm_button_default ()
  {
    using namespace nbm::bandpill;
    auto const t = choose (1296065000u, 1296065000u, "MSK144", defaultRows ("MSK144"), bandOf);
    QCOMPARE (t.hz, quint64 {1296065000u});
    QCOMPARE (t.source, Source::ButtonDefault);
  }

  // le altre bande come prima: la riga preferita, se no la piu' vicina alla frequenza del pulsante
  void other_bands_unchanged ()
  {
    using namespace nbm::bandpill;
    QCOMPARE (choose (432174000u, 432177000u, "FT8", defaultRows ("FT8"), bandOf).hz, quint64 {432174000u});
    QCOMPARE (choose (144074000u, 144077000u, "FT8", defaultRows ("FT8"), bandOf).hz, quint64 {144174000u});
    auto const msk = choose (432174000u, 432177000u, "MSK144", defaultRows ("MSK144"), bandOf);
    QCOMPARE (msk.hz, quint64 {432360000u});
    QCOMPARE (msk.source, Source::List);
    // FT4 su 70 cm: nessuna riga e nessuna frequenza di serie aggiunta qui, resta quella del pulsante
    QCOMPARE (choose (432174000u, 432177000u, "FT4", defaultRows ("FT4"), bandOf).source, Source::ButtonDefault);
    // fuori dalle bande note: la frequenza del pulsante
    QCOMPARE (choose (5357000u, 5357000u, "FT8", defaultRows ("FT8"), bandOf).hz, quint64 {5357000u});
    QCOMPARE (choose (5357000u, 0u, "FT8", defaultRows ("FT8"), bandOf).source, Source::None);
  }

  // IC8TEM-Claude (22/12, voce 660, IC8TEM: RS-44): la riga 435,612 vale per tutti i modi e sta dentro i 70 cm. La pillola «70 cm»
  // in FT4, dove i 70 cm non hanno righe, non deve finirci sopra; la pillola «RS-44» si'
  void rs44_row_is_not_70cm ()
  {
    using namespace nbm::bandpill;
    for (auto const& mode : {QStringLiteral ("FT4"), QStringLiteral ("FT8"), QStringLiteral ("Q65")})
      {
        QVERIFY2 (435612000u != choose (432174000u, 432177000u, mode, defaultRows (mode), bandOf).hz, qPrintable (mode));
        auto const t = choose (435612000u, 435612000u, mode, defaultRows (mode), bandOf);
        QCOMPARE (t.hz, quint64 {435612000u});
        QCOMPARE (t.source, Source::List);
      }
  }

  void mode_defaults ()
  {
    using namespace nbm::bandpill;
    QCOMPARE (modeDefault ("23cm", "FT8"), quint64 {1296174000u});
    QCOMPARE (modeDefault ("23cm", "FT4"), quint64 {1296170000u});
    QCOMPARE (modeDefault ("23cm", "Q65"), quint64 {1296065000u});
    QCOMPARE (modeDefault ("23cm", "MSK144"), quint64 {0});
    QCOMPARE (modeDefault ("70cm", "FT8"), quint64 {0});
  }

  void outcome_after_band_change ()
  {
    using namespace nbm::bandpill;
    QCOMPARE (outcome ("23cm", "70cm", "23cm"), Outcome::Reached);
    QCOMPARE (outcome ("23cm", "70cm", "70cm"), Outcome::StayedOnOldBand);
    QCOMPARE (outcome ("23cm", "70cm", "2m"), Outcome::ElsewhereBand);
  }

  void hints_for_icom_main_sub ()
  {
    using namespace nbm::bandpill;
    QCOMPARE (hint ("Icom IC-9700", "23cm"), Hint::SubReceiver);
    QCOMPARE (hint ("Icom IC-9700", "2m"), Hint::SubReceiver);
    QCOMPARE (hint ("Icom IC-9100", "23cm"), Hint::SubReceiverOrModule);
    QCOMPARE (hint ("Icom IC-910", "23cm"), Hint::SubReceiverOrModule);
    QCOMPARE (hint ("Icom IC-9100", "70cm"), Hint::SubReceiver);
    QCOMPARE (hint ("Icom IC-7300", "6m"), Hint::None);
    QCOMPARE (hint ("Icom IC-9700", "6m"), Hint::None);   // banda che l'IC-9700 non ha: niente MAIN/SUB
    QCOMPARE (hint ("Elecraft K4", "2m"), Hint::None);
    QCOMPARE (hint ("None", "23cm"), Hint::None);
  }
};

QTEST_GUILESS_MAIN (TestNbmBandPill)
#include "test_nbm_band_pill.moc"
