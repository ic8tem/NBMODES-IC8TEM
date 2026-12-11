// IC8TEM-Claude (9/12, voce 34 / V8, parte senza rete): stato DXCC dal log locale (lavorato / confermato LoTW /
// mai lavorato = ATNO, per banda e in totale) e avviso del desktop per un paese ATNO o nuovo sulla banda.
// Log ADIF e cty.dat FINTI scritti dalla prova in una cartella temporanea (QStandardPaths in modo test),
// nominativi inventati: mai il log vero. Righe decodificate finte. Niente radio, niente rete, niente Club Log.
#include <QtTest>
#include <QFile>
#include <QNetworkAccessManager>
#include <QSettings>
#include <QSignalSpy>
#include <QStandardPaths>
#include <QTemporaryDir>

#include <memory>

#include "commons.h"
#include "Configuration.hpp"
#include "DecodeClassification.hpp"
#include "MetaDataRegistry.hpp"
#include "logbook/logbook.h"
#include "logbook/NbmClubLogDxcc.hpp"
#include "logbook/NbmDxccStatus.hpp"
#include "logbook/NbmNotify.hpp"
#include "logbook/WorkedBefore.hpp"
#include "widgets/NbmDxccAlert.hpp"
#include "widgets/itoneAndicw.h"

// simboli che il programma definisce in mainwindow.cpp
namespace
{
  dec_data_t test_dec_data {};
}

dec_data_t& dec_data = test_dec_data;
int volatile itone[MAX_NUM_SYMBOLS] {};
int volatile icw[NUM_CW_SYMBOLS] {};
float gran () {return 0;}

class TestNbmDxccAlert final : public QObject
{
  Q_OBJECT

  QTemporaryDir settings_dir_;
  QNetworkAccessManager network_;   // mai usato per connessioni: serve solo al costruttore di Configuration
  std::unique_ptr<QSettings> settings_;
  std::unique_ptr<Configuration> configuration_;
  std::unique_ptr<LogBook> logbook_;

  static constexpr qint64 kMinute = 60 * 1000;

  QString data_directory () const
  {
    return QStandardPaths::writableLocation (QStandardPaths::DataLocation);
  }

  bool write_data_file (QString const& name, QByteArray const& contents)
  {
    QFile file {QDir {data_directory ()}.filePath (name)};
    return file.open (QIODevice::WriteOnly | QIODevice::Text) && file.write (contents) == contents.size ();
  }

  // riga decodificata finta (FT8) come in Attivita' di banda
  DecodeClassification decode (QString const& message, QString const& band) const
  {
    return classifyDecode (DecodedText {"120000 -10  0.3 1500 ~  " + message}, "FT8", band, *logbook_);
  }

  QString alert (QString const& message, QString const& band, qint64 nowMs) const
  {
    return nbm::dxccAlertFor (decode (message, band), band, *logbook_, nowMs);
  }

  static void rules (bool atno, bool newBand)
  {
    nbm::notifyRules ().desktopAtno = atno;
    nbm::notifyRules ().desktopNewBand = newBand;
    nbm::dxccAlertReset ();
  }

private Q_SLOTS:
  void initTestCase ()
  {
    register_types ();
    QStandardPaths::setTestModeEnabled (true);
    QCoreApplication::setOrganizationName ("WSJT-X");
    QCoreApplication::setApplicationName ("test_nbm_dxcc_alert");
    QVERIFY (settings_dir_.isValid ());
    QVERIFY (QDir {}.mkpath (data_directory ()));
    QVERIFY (write_data_file ("cty.dat", QByteArray {
      "Test USA:5:8:NA:37:-96:-5:K\nK,W;\n"
      "Test Canada:5:9:NA:45:-75:-5:VE\nVE;\n"
      "Test Japan:25:45:AS:36:-138:-9:JA\nJA;\n"}));
    // log finto: Stati Uniti in 20 m confermato LoTW e in 40 m non confermato; Canada solo in 20 m, non confermato;
    // Giappone mai lavorato
    QVERIFY (write_data_file ("nbmodes_log.adi", QByteArray {
      "NBMODES prova voce 34<EOH>\n"
      "<CALL:5>K1AAA<GRIDSQUARE:4>FN31<BAND:3>20M<MODE:3>FT8<QSO_DATE:8>20261201<TIME_ON:6>120000"
      "<LOTW_QSL_RCVD:1>Y<EOR>\n"
      "<CALL:5>W1BBB<GRIDSQUARE:4>FN42<BAND:3>40M<MODE:3>FT8<QSO_DATE:8>20261202<TIME_ON:6>200000"
      "<LOTW_QSL_RCVD:1>N<EOR>\n"
      "<CALL:6>VE1AAA<GRIDSQUARE:4>FN74<BAND:3>20M<MODE:3>FT4<QSO_DATE:8>20261203<TIME_ON:6>090000<EOR>\n"}));
    settings_.reset (new QSettings {settings_dir_.filePath ("settings.ini"), QSettings::IniFormat});
    settings_->clear ();
    nbm::setWorkedFilter ({}, {});
    nbm::setWorkedCutoffUtc ({});
    configuration_.reset (new Configuration {&network_, QDir {settings_dir_.path ()}, settings_.get (), nullptr});
    logbook_.reset (new LogBook {configuration_.get ()});
    QSignalSpy finished {logbook_.get (), &LogBook::finished_loading};
    QVERIFY (finished.count () >= 1 || finished.wait (10000));
    QVERIFY (logbook_->worked_before ().call_worked ("K1AAA", {}, "20M"));
  }

  void cleanupTestCase ()
  {
    rules (false, false);
    logbook_.reset ();
    configuration_.reset ();
    settings_.reset ();
    QDir {data_directory ()}.removeRecursively ();
  }

  // (a) stato DXCC per banda e in totale dal log locale
  void statusFromLog ()
  {
    auto const& wb = logbook_->worked_before ();
    auto const usa20 = nbm::dxccStatus (wb, "Test USA", "20m");
    QVERIFY (usa20.worked && usa20.confirmed && usa20.workedBand && usa20.confirmedBand);
    QVERIFY (!usa20.atno () && !usa20.newBand ());
    QCOMPARE (usa20.bandsWorked, (QStringList {"20M", "40M"}));
    QCOMPARE (usa20.bandsConfirmed, (QStringList {"20M"}));
    auto const usa40 = nbm::dxccStatus (wb, "Test USA", "40m");
    QVERIFY (usa40.workedBand && !usa40.confirmedBand && usa40.confirmed);
    auto const usa15 = nbm::dxccStatus (wb, "Test USA", "15m");
    QVERIFY (usa15.newBand () && !usa15.workedBand);
    auto const ve40 = nbm::dxccStatus (wb, "Test Canada", "40m");
    QVERIFY (ve40.newBand () && !ve40.confirmed);
    auto const ja = nbm::dxccStatus (wb, "Test Japan", "20m");
    QVERIFY (ja.atno ());
    QVERIFY (!nbm::dxccStatus (wb, {}, "20m").known ());
    // totali: 2 DXCC lavorati, 1 confermato; in 20 m 2 e 1, in 40 m 1 e 0
    QCOMPARE (nbm::dxccTotals (wb), qMakePair (2, 1));
    QCOMPARE (nbm::dxccTotals (wb, "20m"), qMakePair (2, 1));
    QCOMPARE (nbm::dxccTotals (wb, "40M"), qMakePair (1, 0));
    // testi
    QCOMPARE (nbm::dxccStatusText (ja, "20m"), QString {"Test Japan: never worked (ATNO)"});
    QCOMPARE (nbm::dxccStatusText (ve40, "40m"), QString {"Test Canada: new on 40m (worked on 20m, not confirmed)"});
    QCOMPARE (nbm::dxccStatusText (usa15, "15m"), QString {"Test USA: new on 15m (worked on 20m 40m, confirmed on LoTW)"});
    QCOMPARE (nbm::dxccStatusText (usa20, "20m"), QString {"Test USA: confirmed on LoTW on 20m"});
    QCOMPARE (nbm::dxccStatusText (usa40, "40m"), QString {"Test USA: worked on 40m, not confirmed"});
  }

  // decisione pura
  void alertKind ()
  {
    nbm::DxccStatus atno;
    atno.country = "X";
    QCOMPARE (nbm::dxccAlertKind (atno, true, false), nbm::DxccAlertKind::Atno);
    QCOMPARE (nbm::dxccAlertKind (atno, false, true), nbm::DxccAlertKind::None);   // un ATNO non e' «nuova banda»
    nbm::DxccStatus nb = atno;
    nb.worked = true;
    QCOMPARE (nbm::dxccAlertKind (nb, true, false), nbm::DxccAlertKind::None);
    QCOMPARE (nbm::dxccAlertKind (nb, false, true), nbm::DxccAlertKind::NewBand);
    nb.workedBand = true;
    QCOMPARE (nbm::dxccAlertKind (nb, true, true), nbm::DxccAlertKind::None);
    QCOMPARE (nbm::dxccAlertKind (nbm::DxccStatus {}, true, true), nbm::DxccAlertKind::None);   // paese sconosciuto
  }

  // (b) spento di serie: nessun avviso finche' non si accende in Impostazioni › Notifiche
  void offByDefault ()
  {
    QSettings fresh {settings_dir_.filePath ("vuoto.ini"), QSettings::IniFormat};
    fresh.clear ();
    nbm::notifyRules ().desktopAtno = true;
    nbm::notifyRules ().desktopNewBand = true;
    QVERIFY (!fresh.value ("NBM/Notify/DesktopAtno", false).toBool ());
    rules (false, false);
    QVERIFY (alert ("CQ JA1ABC PM95", "20m", 0).isEmpty ());
    QVERIFY (alert ("CQ VE2XYZ FN46", "40m", 0).isEmpty ());
  }

  // (b) righe decodificate finte: ATNO, nuovo sulla banda, gia' lavorato
  void alertsOnDecodes ()
  {
    rules (true, true);
    auto const ja = decode ("CQ JA1ABC PM95", "20m");
    // la riga ha il colore «DXCC nuovo» (riga evidenziata come gia' oggi)
    QVERIFY (std::find (ja.highlights.begin (), ja.highlights.end (), DecodeHighlightingModel::Highlight::DXCC)
             != ja.highlights.end ());
    QCOMPARE (alert ("CQ JA1ABC PM95", "20m", 0), QString {"ATNO JA1ABC — Test Japan: never worked (ATNO)"});
    QCOMPARE (alert ("CQ VE2XYZ FN46", "40m", 0),
              QString {"40m VE2XYZ — Test Canada: new on 40m (worked on 20m, not confirmed)"});
    QCOMPARE (alert ("CQ W1XYZ FN31", "15m", 0),
              QString {"15m W1XYZ — Test USA: new on 15m (worked on 20m 40m, confirmed on LoTW)"});
    QVERIFY (alert ("CQ W1XYZ FN31", "20m", 0).isEmpty ());     // gia' lavorato e confermato in 20 m
    QVERIFY (alert ("CQ K9ZZZ EN52", "40m", 0).isEmpty ());     // gia' lavorato in 40 m
    QVERIFY (!alert ("VE3ABC JA2XYZ -12", "20m", 20 * kMinute).isEmpty ());   // anche una risposta, non solo il CQ
  }

  // solo ATNO: il «nuovo sulla banda» tace
  void onlyAtno ()
  {
    rules (true, false);
    QVERIFY (alert ("CQ VE2XYZ FN46", "40m", 0).isEmpty ());
    QVERIFY (!alert ("CQ JA1ABC PM95", "20m", 0).isEmpty ());
  }

  // freno: lo stesso paese sulla stessa banda una volta ogni 10 minuti (anche con un altro nominativo)
  void throttle ()
  {
    rules (true, true);
    QVERIFY (!alert ("CQ JA1ABC PM95", "20m", 0).isEmpty ());
    QVERIFY (alert ("CQ JA1ABC PM95", "20m", 15 * 1000).isEmpty ());
    QVERIFY (alert ("CQ JA3QRP PM74", "20m", 9 * kMinute).isEmpty ());
    QVERIFY (!alert ("CQ JA1ABC PM95", "17m", 9 * kMinute).isEmpty ());   // altra banda: nuovo avviso
    QVERIFY (!alert ("CQ JA1ABC PM95", "20m", 10 * kMinute).isEmpty ());
    nbm::DxccAlertThrottle t {1000};
    QVERIFY (t.allow ("Test Japan", "20m", 0));
    QVERIFY (!t.allow ("TEST JAPAN", "20M", 999));
    QVERIFY (t.allow ("Test Japan", "20m", 1000));
  }

  // voce 89 (v4, «CQ: DXCC+Dist»): updateRespondTarget riusa la classificazione di readFromStdout, fatta con la
  // LotW; senza LotW (come la rifaceva prima) DXCC, DXCCBand, CallBand e locatore sono gli stessi
  void respondReusesClassification ()
  {
    using H = DecodeHighlightingModel::Highlight;
    for (auto const& band : {QStringLiteral ("20m"), QStringLiteral ("40m"), QStringLiteral ("17m")})
      for (auto const& msg : {QStringLiteral ("CQ JA1ABC PM95"), QStringLiteral ("CQ K1AAA FN31"),
                              QStringLiteral ("CQ W1ZZZ FN42"), QStringLiteral ("CQ VE2XYZ FN46"),
                              QStringLiteral ("CQ DX VE1AAA FN74"), QStringLiteral ("IC8TEM JA1ABC PM95")})
        {
          DecodedText const d {"120000 -10  0.3 1500 ~  " + msg};
          auto const withLotw = classifyDecode (d, "FT8", band, *logbook_, &configuration_->lotw_users ());
          auto const plain = classifyDecode (d, "FT8", band, *logbook_);
          for (auto h : {H::DXCC, H::DXCCBand, H::CallBand})
            QCOMPARE (std::count (withLotw.highlights.begin (), withLotw.highlights.end (), h),
                      std::count (plain.highlights.begin (), plain.highlights.end (), h));
          QCOMPARE (withLotw.grid, plain.grid);
          QCOMPARE (withLotw.sender, plain.sender);
        }
  }

  // voce 89: blocked () dice quello che direbbe allow (), senza registrare nulla
  void throttleBlockedReadOnly ()
  {
    nbm::DxccAlertThrottle t {1000};
    QVERIFY (!t.blocked ("Test Japan", "20m", 0));
    QVERIFY (!t.blocked ("Test Japan", "20m", 0));   // ancora libero: blocked () non ha registrato
    QVERIFY (t.allow ("Test Japan", "20m", 0));
    for (qint64 ms : {1, 500, 999})
      {
        QVERIFY (t.blocked ("TEST JAPAN ", "20M", ms));
        QVERIFY (!nbm::DxccAlertThrottle {t}.allow ("TEST JAPAN ", "20M", ms));   // stesso esito di allow ()
      }
    QVERIFY (!t.blocked ("Test Japan", "20m", 1000));
    QVERIFY (!t.blocked ("Test Japan", "17m", 1));
    QVERIFY (t.allow ("Test Japan", "17m", 1));
  }

  // voce 89: con il freno controllato prima, la sequenza degli avvisi resta quella di throttle ()
  void sameAlertsWithEarlyThrottle ()
  {
    rules (true, true);
    QList<QPair<QString, qint64>> const steps {{"20m", 0}, {"20m", 15000}, {"40m", 20000}, {"20m", 9 * kMinute},
                                                {"17m", 9 * kMinute}, {"20m", 10 * kMinute}, {"40m", 10 * kMinute}};
    QList<bool> const expected {true, false, true, false, true, true, false};
    for (int i = 0; i < steps.size (); ++i)
      {
        auto const got = alert ("CQ JA1ABC PM95", steps[i].first, steps[i].second);
        QCOMPARE (!got.isEmpty (), expected[i]);
        if (!got.isEmpty ()) QVERIFY (got.startsWith (QStringLiteral ("ATNO JA1ABC — Test Japan")));
      }
  }

  // voce 89: WorkedBefore::counts confronta i paesi senza distinzione di maiuscole come prima (toUpper ==), per
  // tutti i nomi di cty.dat (tutti ASCII) a confronto fra loro e con varianti di maiuscole
  void countryCompareAsBefore ()
  {
    auto const path = QFINDTESTDATA ("../../../cty.dat");
    QVERIFY (!path.isEmpty ());
    QFile f {path};
    QVERIFY (f.open (QIODevice::ReadOnly | QIODevice::Text));
    QStringList names;
    while (!f.atEnd ())
      {
        auto const line = QString::fromLatin1 (f.readLine ());
        if (!line.isEmpty () && !line.at (0).isSpace () && line.contains (':')) names << line.section (':', 0, 0);
      }
    QVERIFY (names.size () > 300);
    QStringList probes;
    for (auto const& n : names)
      {
        for (QChar c : n) QVERIFY2 (c.unicode () < 128, qPrintable (n));
        probes << n << n.toLower () << n.toUpper ();
      }
    int same = 0;
    for (auto const& e : names)
      for (auto const& p : probes)
        {
          auto const wanted = p.trimmed ().toUpper ();
          bool const before = !wanted.isEmpty () && e.toUpper () == wanted;
          bool const after = !wanted.isEmpty () && QString::compare (e, wanted, Qt::CaseInsensitive) == 0;
          QVERIFY2 (before == after, qPrintable (e + " / " + p));
          same += before;
        }
    QVERIFY (same >= names.size () * 3);
  }

  // IC8TEM-Claude (11/12, voce 34 seguito): stato di Club Log (tabella finta in memoria, nessuna rete) unito al
  // log locale: il Giappone, mai lavorato nel log di NBMODES ma lavorato in 40 m secondo Club Log, non e' un ATNO
  void clubLogJoin ()
  {
    rules (true, true);
    nbm::clublog::Chart chart;
    QVERIFY (nbm::clublog::parse (R"({"339": {"40": 2}})", chart));
    nbm::clublog::current () = chart;
    QCOMPARE (alert ("CQ JA1ABC PM95", "20m", 0),
              QString {"20m JA1ABC — Test Japan: new on 20m (worked on 40m, not confirmed)"});
    QVERIFY (alert ("CQ JA2ABC PM95", "40m", 0).isEmpty ());   // lavorato in 40 m secondo Club Log
    nbm::clublog::current ().clear ();
    nbm::dxccAlertReset ();
    QCOMPARE (alert ("CQ JA1ABC PM95", "20m", 0), QString {"ATNO JA1ABC — Test Japan: never worked (ATNO)"});
    rules (false, false);
  }

  // IC8TEM-Claude (11/12, voce 34 seguito): avviso per Telegram (destinatario finto), desktop spento
  void telegramSink ()
  {
    rules (false, false);
    nbm::notifyRules ().telegramAtno = true;
    QVERIFY (alert ("CQ JA1ABC PM95", "20m", 0).isEmpty ());   // senza chi invia, le regole di Telegram non contano
    QStringList sent;
    QList<nbm::DxccAlertKind> kinds;
    nbm::setDxccAlertSink ([&] (QString const& t, nbm::DxccAlertKind k) {sent << t; kinds << k;});
    nbm::dxccDesktopAlert (decode ("CQ JA1ABC PM95", "20m"), "20m", *logbook_, nullptr);
    QCOMPARE (sent, (QStringList {"ATNO JA1ABC — Test Japan: never worked (ATNO)"}));
    QCOMPARE (kinds.value (0), nbm::DxccAlertKind::Atno);
    // «nuovo sulla banda» spento per Telegram: niente invio
    nbm::dxccDesktopAlert (decode ("CQ VE2XYZ FN46", "40m"), "40m", *logbook_, nullptr);
    QCOMPARE (sent.size (), 1);
    nbm::setDxccAlertSink ({});
    nbm::notifyRules ().telegramAtno = false;
    rules (false, false);
  }

  // dopo il QSO il paese non e' piu' nuovo sulla banda: niente avviso
  void afterQso ()
  {
    rules (true, true);
    QVERIFY (logbook_->add ("JA1ABC", "PM95", "20m", "FT8",
                            "<CALL:6>JA1ABC<GRIDSQUARE:4>PM95<BAND:3>20M<MODE:3>FT8<QSO_DATE:8>20261209<TIME_ON:6>100000<EOR>"));
    QTRY_VERIFY_WITH_TIMEOUT (nbm::dxccStatus (logbook_->worked_before (), "Test Japan", "20m").workedBand, 10000);
    nbm::dxccAlertReset ();
    QVERIFY (alert ("CQ JA1ABC PM95", "20m", 0).isEmpty ());
    QCOMPARE (alert ("CQ JA1ABC PM95", "40m", 0),
              QString {"40m JA1ABC — Test Japan: new on 40m (worked on 20m, not confirmed)"});
  }
};

QTEST_MAIN (TestNbmDxccAlert);

#include "test_nbm_dxcc_alert.moc"
