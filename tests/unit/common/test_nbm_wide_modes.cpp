// IC8TEM-Claude (5/12, T3 multimodo): prove delle parti pure dell'ascolto a banda larga con piu' modi
// (widgets/NbmWideModes.hpp): modi e frequenze dal campo Frequenze, testo di ritorno, periodi per corsia.
#include <QtTest>
#include "widgets/NbmWideModes.hpp"
#include "lib/nbm_iqchan.hpp"
#include <QElapsedTimer>
#include <complex>
#include <memory>
#include <vector>

using namespace nbm::wide;

class TestNbmWideModes : public QObject
{
  Q_OBJECT

private:
  static constexpr double kPi = 3.14159265358979323846;
  // IC8TEM-Claude (13/12, voce 380, punto 1): canalizzatore a 12 kHz. Toni complessi a offHz dal centro dell'SDR,
  // potenza a una frequenza audio con finestra di Hann (dB relativi), stesso canale a 48 kHz preso 1 su 4 (come prima)
  static std::vector<short> run (double fs, double center, double dial, double outRate, std::vector<double> const& offs,
                                 double seconds, double amp = 0.3)
  {
    nbm::IqChannel ch {fs, center, dial, outRate};
    std::vector<short> out;
    int const block = int (fs / 50);
    std::vector<std::complex<float>> x (size_t (block), {0.f, 0.f});
    std::vector<double> ph (offs.size (), 0.0);
    for (qint64 done = 0; done < qint64 (fs * seconds); done += block)
      {
        for (int i = 0; i < block; ++i)
          {
            std::complex<double> v {0, 0};
            for (size_t k = 0; k < offs.size (); ++k)
              {
                v += std::polar (amp, ph[k]);
                ph[k] = std::fmod (ph[k] + 2 * kPi * offs[k] / fs, 2 * kPi);
              }
            x[size_t (i)] = std::complex<float> (v);
          }
        ch.process (x.data (), block, out);
      }
    return out;
  }
  static std::vector<short> quarter (std::vector<short> const& x)
  {
    std::vector<short> v;
    for (size_t i = 0; i < x.size (); i += 4) v.push_back (x[i]);
    return v;
  }
  static double dbAt (std::vector<short> const& x, double f, double rate, size_t skip)
  {
    size_t const n = x.size () - skip;
    double re = 0, im = 0, wsum = 0;
    for (size_t k = 0; k < n; ++k)
      {
        double const w = 0.5 - 0.5 * std::cos (2 * kPi * double (k) / double (n - 1));
        re += w * x[skip + k] * std::cos (2 * kPi * f * double (k) / rate);
        im -= w * x[skip + k] * std::sin (2 * kPi * f * double (k) / rate);
        wsum += w;
      }
    return 10 * std::log10 ((re * re + im * im) / (wsum * wsum) + 1e-30);
  }

private:
  // audio continuo a blocchi di 50 ms (600 campioni a 12 kHz) da t0 a t1, in una corsia del modo dato
  static QList<QPair<qint64, int>> feed (QString const& mode, qint64 t0, qint64 t1)
  {
    QList<QPair<qint64, int>> out;
    QVector<short> buf;
    qint64 period = -1;
    QVector<short> const block (600, 1);
    for (qint64 t = t0; t < t1; t += 50)
      laneAdd (buf, period, mode, block, t, [&out] (qint64 start, QVector<short> const& s) {out << qMakePair (start, s.size ());});
    return out;
  }

private Q_SLOTS:
  // IC8TEM-Claude (7/12, voce 22): canali vicini col passo di «Riempi» (2,8 kHz): la riga doppia sparisce
  // IC8TEM-Claude (20/12): frequenze FT2 dell'ascolto a banda larga, con 144,177 / 432,177 / 1296,177 di IC8TEM
  void ft2_frequencies ()
  {
    auto const& all = nbm::wide::ft2Frequencies ();
    QStringList mhz;
    for (auto const& q : all) mhz << nbm::wide::formatMHz (q.mhz * 1e6);
    for (auto const* f : {"14.084", "144.177", "432.177", "1296.177", "7.052", "7.062", "3.578", "28.184"})
      QVERIFY2 (mhz.contains (QLatin1String (f)), f);
    QCOMPARE (mhz.removeDuplicates (), 0);
    // in ordine di frequenza, ogni voce con banda e fonte
    for (int i = 1; i < all.size (); ++i) QVERIFY (all[i].mhz > all[i - 1].mhz);
    for (auto const& q : all) QVERIFY (*q.band && *q.source);
  }

  void ft2_add_channel ()
  {
    using nbm::wide::addChannel;
    QCOMPARE (addChannel (QString {}, 14.084, "FT2"), QStringLiteral ("14.084 FT2"));
    QCOMPARE (addChannel ("14.074", 14.084, "FT2"), QStringLiteral ("14.074, 14.084 FT2"));
    QCOMPARE (addChannel ("144.174, 144.177 FT2", 144.177, "FT2"), QStringLiteral ("144.174, 144.177 FT2"));   // gia' c'e'
    QCOMPARE (addChannel ("14.084 FT8", 14.084, "FT2"), QStringLiteral ("14.084 FT8+FT2"));                  // solo il modo
    QCOMPARE (addChannel ("1296.174", 1296.177, "FT2"), QStringLiteral ("1296.174, 1296.177 FT2"));
    // il campo risultante si rilegge: canale e modo giusti
    QList<double> dials;
    QList<QStringList> modes;
    nbm::wide::parseDials (addChannel ("432.174 FT8", 432.177, "FT2"), dials, modes);
    QCOMPARE (dials.size (), 2);
    QCOMPARE (dials[1], 432177000.0);
    QCOMPARE (modes[1], QStringList {"FT2"});
  }

  void duplicate_rows_between_adjacent_channels ()
  {
    nbm::wide::DupFilter f;
    // stesso segnale a 14.081.500: canale 14.0784 (DF 3100, fuori dall'audio utile ma decodificato) e canale 14.0812 (DF 300)
    QVERIFY (!f.seen ("120000 FT8", "CQ K1ABC FN42", 14078400.0 + 3110.0));
    QVERIFY (f.seen ("120000 FT8", "CQ K1ABC FN42", 14081200.0 + 300.0));
    QVERIFY (!f.seen ("120000 FT8", "CQ K1ABC FN42", 14090000.0 + 300.0));   // stessa stazione molto lontana: vera
    QVERIFY (!f.seen ("120000 FT8", "CQ K2XYZ FN31", 14081200.0 + 305.0));   // altro messaggio
    QVERIFY (!f.seen ("120015 FT8", "CQ K1ABC FN42", 14081500.0));           // periodo nuovo: si ricomincia
  }

  // voce 923: 160 e 80 m nell'elenco dei segmenti, e le frequenze di chiamata stanno nell'audio di un canale
  void lowBandSegments ()
  {
    auto const& all = nbm::wide::segments ();
    QCOMPARE (all.size (), 9);
    auto const covered = [&all] (int row, double mhz) {
        for (auto const& d : nbm::wide::segmentDials (all[row]))
          // un segnale FT8/FT4 di centro banda (1500 Hz sopra il dial) cade fra 200 e 3000 Hz del canale
          if (mhz * 1e6 + 1500 >= d.toDouble () * 1e6 + 200 && mhz * 1e6 + 1500 <= d.toDouble () * 1e6 + 3000) return true;
        return false;
      };
    QVERIFY (QString {all[0].name}.startsWith ("160 m"));
    QVERIFY (QString {all[1].name}.startsWith ("80 m"));
    for (double f : {1.840, 1.843}) QVERIFY2 (covered (0, f), qPrintable (QString::number (f)));
    for (double f : {3.567, 3.568, 3.573, 3.575, 3.578}) QVERIFY2 (covered (1, f), qPrintable (QString::number (f)));
    QCOMPARE (nbm::wide::segmentDials (all[1]).first (), QStringLiteral ("3.5670"));
    QCOMPARE (nbm::wide::segmentDials (all[1]).size (), 5);
  }

  void modesFromText ()
  {
    QCOMPARE (parseModes ("FT8+FT4"), (QStringList {"FT8", "FT4"}));
    QCOMPARE (parseModes ("ft4 ft8"), (QStringList {"FT8", "FT4"}));     // ordine fisso FT8, FT4, FT2
    QCOMPARE (parseModes ("FT2"), QStringList {"FT2"});
    QCOMPARE (parseModes ("FT8+FT4+FT2"), (QStringList {"FT8", "FT4", "FT2"}));
    QCOMPARE (parseModes ("FT4+FT4"), QStringList {"FT4"});
    QVERIFY (parseModes ("FT8FT4").isEmpty ());                          // parole intere
    QVERIFY (parseModes ("JT65").isEmpty ());
    // voce 394 (F6 di JTSkimmer): MSK144 sui canali larghi, periodo da 15 s; JT65 e Q65 restano a QMAP/MAP65
    QCOMPARE (parseModes ("50.260 msk144"), QStringList {"MSK144"});
    QCOMPARE (parseModes ("FT8+MSK144"), (QStringList {"FT8", "MSK144"}));
    QVERIFY (parseModes ("MSK1444").isEmpty ());
    QCOMPARE (nbm::wide::periodMs ("MSK144"), qint64 (15000));
    QVERIFY (parseModes ("").isEmpty ());
  }

  void dialsOldFormat ()
  {
    // come prima: solo numeri, con virgole o solo spazi; niente modi propri
    QList<double> d;
    QList<QStringList> m;
    parseDials ("14.074, 14.090", d, m);
    QCOMPARE (d.size (), 2);
    QCOMPARE (d[0], 14.074e6);
    QCOMPARE (d[1], 14.090e6);
    QVERIFY (m[0].isEmpty () && m[1].isEmpty ());
    parseDials ("7.074 10.136;18.100", d, m);
    QCOMPARE (d.size (), 3);
    QCOMPARE (m.size (), 3);
    parseDials ("0.05, 14.074", d, m);                                  // sotto 0,1 MHz si scarta, come prima
    QCOMPARE (d.size (), 1);
  }

  void dialsWithModes ()
  {
    QList<double> d;
    QList<QStringList> m;
    parseDials ("14.074, 14.080 FT4, 14.090 FT8+FT4, 14.095 ft2 ft4", d, m);
    QCOMPARE (d.size (), 4);
    QVERIFY (m[0].isEmpty ());
    QCOMPARE (m[1], QStringList {"FT4"});
    QCOMPARE (m[2], (QStringList {"FT8", "FT4"}));
    QCOMPARE (m[3], (QStringList {"FT4", "FT2"}));
    parseDials ("FT4 14.074, 14.080 JT65", d, m);                       // modo prima di ogni frequenza o sconosciuto: ignorato
    QCOMPARE (d.size (), 2);
    QVERIFY (m[0].isEmpty () && m[1].isEmpty ());
    parseDials ("14.074, 0 FT4, 14.080", d, m);                         // modo dopo una frequenza scartata: non va alla precedente
    QCOMPARE (d.size (), 2);
    QVERIFY (m[0].isEmpty () && m[1].isEmpty ());
    parseDials ("14.04283", d, m);                                      // a passi di 100 Hz
    QCOMPARE (d[0], 14042800.0);
  }

  // voce 22 (8/12): frequenze scritte in altri modi non si perdono piu' in silenzio
  void dialsOtherSpellings ()
  {
    QList<double> d;
    QList<QStringList> m;
    QStringList ign;
    parseDials ("7.074.000, 14074 kHz, 18.100MHz, 21074000, 24,915 FT4, 28.074FT4", d, m, &ign);
    QCOMPARE (d.size (), 6);
    QCOMPARE (d[0], 7.074e6);
    QCOMPARE (d[1], 14.074e6);
    QCOMPARE (d[2], 18.100e6);
    QCOMPARE (d[3], 21.074e6);
    QCOMPARE (d[4], 24.915e6);
    QCOMPARE (m[4], QStringList {"FT4"});
    QCOMPARE (d[5], 28.074e6);
    QCOMPARE (m[5], QStringList {"FT4"});
    QVERIFY (ign.isEmpty ());
    parseDials ("14.074,14.090", d, m, &ign);                          // senza spazio dopo la virgola: due frequenze
    QCOMPARE (d.size (), 2);
    QCOMPARE (d[1], 14.090e6);
    parseDials ("14.074, abc, 14.090", d, m, &ign);                    // quello che non si capisce si dice
    QCOMPARE (d.size (), 2);
    QCOMPARE (ign, QStringList {"abc"});
  }

  // IC8TEM-Claude (10/12, voce 115): «Applica» 4 su 5. Un numero in kHz senza unita' diventava un canale a 14 GHz,
  // fuori dalla banda dell'SDR e saltato senza dirlo
  void kHzWithoutUnit ()
  {
    QList<double> d;
    QList<QStringList> m;
    QStringList ign;
    parseDials ("14074, 7074 FT4, 50313, 1840.5, 28074", d, m, &ign);
    QCOMPARE (d.size (), 5);
    QCOMPARE (d[0], 14.074e6);
    QCOMPARE (d[1], 7.074e6);
    QCOMPARE (m[1], QStringList {"FT4"});
    QCOMPARE (d[2], 50.313e6);
    QCOMPARE (d[3], 1.8405e6);
    QCOMPARE (d[4], 28.074e6);
    QVERIFY (ign.isEmpty ());
    // le frequenze in MHz sopra 1 GHz restano MHz (transverter, QO-100)
    parseDials ("1296.2, 2400, 3400.1, 5760.1, 10368.2, 10489.5", d, m, &ign);
    QCOMPARE (d.size (), 6);
    QCOMPARE (d[0], 1296.2e6);
    QCOMPARE (d[1], 2400e6);
    QCOMPARE (d[2], 3400.1e6);
    QCOMPARE (d[3], 5760.1e6);
    QCOMPARE (d[4], 10368.2e6);
    QCOMPARE (d[5], 10489.5e6);
    // fuori dalle bande HF: resta MHz come prima (non si indovina)
    parseDials ("14500", d, m, &ign);
    QCOMPARE (d[0], 14500e6);
    // 4 m, 2 m e 70 cm in kHz senza unita'; con l'unita' o in Hz come prima
    parseDials ("70154, 144174, 432174, 144.174, 14074 kHz, 14074000", d, m, &ign);
    QCOMPARE (d.size (), 6);
    QCOMPARE (d[0], 70.154e6);
    QCOMPARE (d[1], 144.174e6);
    QCOMPARE (d[2], 432.174e6);
    QCOMPARE (d[3], 144.174e6);
    QCOMPARE (d[4], 14.074e6);
    QCOMPARE (d[5], 14.074e6);
    // 30 m in kHz vince sui 3 cm (unico caso ambiguo); i 3 cm veri si scrivono fuori da 10100-10150
    parseDials ("10136", d, m, &ign);
    QCOMPARE (d[0], 10.136e6);
  }

  // il caso del log: 5 frequenze scritte, una in kHz; con l'SDR a 192 kS/s centrato in 20 m ora le riceve tutte
  void fiveOfFiveInBand ()
  {
    QList<double> d;
    QList<QStringList> m;
    parseDials ("14.074, 14.080 FT4, 14090, 14.095, 14.100", d, m);
    QCOMPARE (d.size (), 5);
    QVERIFY (outOfBand (d, 14.05e6, 192000).isEmpty ());
    // un canale davvero fuori (21.074 con l'SDR in 20 m): e' l'unico nell'elenco
    d[2] = 21.074e6;
    QCOMPARE (outOfBand (d, 14.05e6, 192000), QList<int> {2});
  }

  // il criterio della finestra e' lo stesso del canalizzatore che poi salta i canali
  void bandCheckSameAsIqChannel ()
  {
    for (double fs : {96000.0, 192000.0, 2048000.0})
      for (double off = -fs; off <= fs; off += fs / 97.0)
        {
          double const center = 14.0e6, dial = center + off;
          nbm::IqChannel ch {fs, center, dial};
          QCOMPARE (channelInBand (dial, center, fs), ch.inBand ());
        }
  }

  void wideCenterFitsAll ()
  {
    double c = 0;
    QList<double> const seg {14.074e6, 14.080e6, 14.090e6, 14.095e6, 14.100e6};
    QVERIFY (wideCenter (seg, 192000, c));
    QVERIFY (outOfBand (seg, c, 192000).isEmpty ());
    for (double f : seg) QVERIFY (!(c > f + 50 && c < f + 4950));   // la riga dello zero non cade nell'audio di un canale
    // larghi quasi quanto la banda: solo a meta'
    QList<double> const wide {14.000e6, 14.180e6};
    QVERIFY (wideCenter (wide, 192000, c));
    QVERIFY (outOfBand (wide, c, 192000).isEmpty ());
    // due bande con 192 kS/s: impossibile, il centro non si tocca
    QVERIFY (!wideCenter ({7.074e6, 14.074e6}, 192000, c));
    QVERIFY (!wideCenter ({}, 192000, c));
  }

  void outOfBandWarningText ()
  {
    QList<double> const d {14.074e6, 14.080e6, 14.090e6, 14.095e6, 24.915e6};
    QVERIFY (outOfBandWarning (d, {}, 13.954e6, 14.146e6).isEmpty ());
    QString const w = outOfBandWarning (d, {4}, 13.954e6, 14.146e6);
    QVERIFY2 (w.contains ("channel 5 (24.915 MHz)"), qPrintable (w));
    QVERIFY2 (w.contains ("13.954-14.146 MHz"), qPrintable (w));
    QVERIFY2 (w.contains ("not decoded"), qPrintable (w));
    QList<double> many;
    QList<int> idx;
    for (int i = 0; i < 9; ++i) {many << (7.0 + i) * 1e6; idx << i;}
    QString const w2 = outOfBandWarning (many, idx, 13.954e6, 14.146e6);
    QVERIFY2 (w2.contains ("channel 6 (12.000 MHz)") && !w2.contains ("channel 7") && w2.contains ("and 3 more"), qPrintable (w2));
    // IC8TEM-Claude (13/12, voce 380, punto 6): col TCI il consiglio dice di spostare il DDS della radio
    QString const w3 = outOfBandWarning (d, {4}, 14.012e6, 14.108e6, true);
    QVERIFY2 (w3.contains ("DDS") && w3.contains ("channel 5 (24.915 MHz)") && !w3.contains ("Move the SDR centre"), qPrintable (w3));
    QVERIFY (!w.contains ("DDS"));
    // a 384000 S/s (il massimo del TCI) non si consiglia di alzare il campionamento
    // voce 557: con l'IC-7610 niente consigli impossibili (centro = Main, campionamento fisso)
    QString const w5 = outOfBandWarning (d, {4}, 13.114e6, 15.034e6, centreBy ("ic7610"));
    QVERIFY2 (w5.contains ("Main band") && !w5.contains ("Move the SDR centre") && !w5.contains ("raise"), qPrintable (w5));
    QCOMPARE (centreBy ("tci"), int (CentreByTci));
    QCOMPARE (centreBy ("extio"), int (CentreByProgram));
    // voce 829 (IK0NHT): la DLL ExtIO dell'IC-7610 ha lo stesso centro e lo stesso campionamento della radio diretta
    QCOMPARE (centreBy ("extio", "C:/HDSDR/ExtIO_IC7610.dll"), int (CentreByIc7610));
    QCOMPARE (centreBy ("extio", "C:/HDSDR/ExtIO_RTL2832U.dll"), int (CentreByProgram));
    QCOMPARE (centreBy ("sdrplay", {}, true, true), int (CentreByMap65));
    QCOMPARE (centreBy ("sdrplay", {}, false, true), int (CentreByReception));
    QString const w6 = outOfBandWarning (d, {4}, 13.954e6, 14.146e6, CentreByMap65), w7 = outOfBandWarning (d, {4}, 13.954e6, 14.146e6, CentreByReception);
    QVERIFY2 (w6.contains ("MAP65") && !w6.contains ("Move the SDR centre"), qPrintable (w6));
    QVERIFY2 (w7.contains ("reception") && !w7.contains ("Move the SDR centre"), qPrintable (w7));
    QString const w4 = outOfBandWarning (d, {4}, 13.882e6, 14.266e6, true);
    QVERIFY2 (w4.contains ("DDS") && !w4.contains ("raise"), qPrintable (w4));
    QVERIFY (w3.contains ("raise the TCI I/Q sample rate"));
  }

  // voce 380, punti 2 e 6: nota della finestra Sorgente SDR per il TCI I/Q
  void tciRateNoteText ()
  {
    QString const n96 = tciRateNote (96000, 96000);
    QVERIFY2 (n96.contains ("from 48.0 kHz below to 43.0 kHz above the DDS") && !n96.contains ("will be requested"), qPrintable (n96));
    QVERIFY2 (tciRateNote (192000, 192000).contains ("from 96.0 kHz below to 91.0 kHz above"), qPrintable (tciRateNote (192000, 192000)));
    QString const n768 = tciRateNote (768000, 384000);
    QVERIFY2 (n768.contains ("384000 S/s will be requested") && n768.contains ("from 192.0 kHz below to 187.0 kHz above"), qPrintable (n768));
    // stesso criterio del canalizzatore: a 96000 S/s i dial da DDS - 48,0 a DDS + 43,0 kHz entrano, i bordi esatti no
    double const c = 14.074e6;
    QVERIFY (channelInBand (c - 48000.0, c, 96000) && channelInBand (c + 43000.0, c, 96000));
    QVERIFY (!channelInBand (c - 48050.0, c, 96000) && !channelInBand (c + 43050.0, c, 96000));
  }

  void textRoundTrip ()
  {
    // il testo rimesso nel campo dopo Applica rilegge gli stessi canali (anche i 4 decimali del segmento)
    QList<double> const d {14.074e6, 14.0428e6, 14.070e6, 21.091e6};
    QList<QStringList> const m {{}, {"FT4"}, {"FT8", "FT4"}, {}};
    QString const t = formatDials (d, m);
    QCOMPARE (t, QString {"14.074, 14.0428 FT4, 14.070 FT8+FT4, 21.091"});
    QList<double> d2;
    QList<QStringList> m2;
    parseDials (t, d2, m2);
    QCOMPARE (d2.size (), d.size ());
    for (int i = 0; i < d.size (); ++i) QVERIFY (qAbs (d2[i] - d[i]) < 0.5);
    QCOMPARE (m2, m);
  }

  void lanePeriodsPerMode ()
  {
    // stesso audio da 5 s dentro un periodo FT8 fino a 65 s: ogni modo taglia i suoi periodi interi
    struct C {char const * mode; qint64 per;};
    for (auto const& c : {C {"FT8", 15000}, C {"FT4", 7500}, C {"FT2", 3750}})
      {
        auto const got = feed (c.mode, 5000, 65000);
        // primo periodo preso a meta' (meno dell'80%): scartato; poi tutti quelli finiti prima di 65 s
        qint64 const first = (5000 / c.per + 1) * c.per;
        int expected = 0;
        for (qint64 s = first; s + c.per < 65000; s += c.per) ++expected;   // l'ultimo esce al primo blocco dopo la fine
        QCOMPARE (got.size (), expected);
        for (int i = 0; i < got.size (); ++i)
          {
            QCOMPARE (got[i].first, first + i * c.per);
            QCOMPARE (got[i].second, int (c.per * 12));
          }
      }
  }

  void partialFirstPeriodKeptAbove80 ()
  {
    // partenza a 2 s dentro un periodo FT8: 13 s su 15 (87%) bastano, il primo periodo si decodifica
    auto const got = feed ("FT8", 2000, 31000);
    QCOMPARE (got.size (), 2);
    QCOMPARE (got[0].first, qint64 (0));
    QCOMPARE (got[0].second, 13 * 12000);
    QCOMPARE (got[1].first, qint64 (15000));
  }
  // IC8TEM-Claude (13/12, voce 380, punto 1): uscita diretta a 12 kHz per secondo canale e canali larghi
  void channel12kTone ()
  {
    double const fs = 96000, c = 14.060e6, dial = 14.074e6;   // TCI a 96 kHz: fs1 = 24 kHz, decimazione per 2
    auto const ref = run (fs, c, dial, nbm::IqChannel::OutRate12, {dial + 1500 - c}, 2.0);
    QVERIFY2 (ref.size () >= 23800 && ref.size () <= 24001, qPrintable (QString::number (ref.size ())));
    auto const old = quarter (run (fs, c, dial, nbm::IqChannel::OutRate, {dial + 1500 - c}, 2.0));
    double const p12 = dbAt (ref, 1500, 12000, 1200), pOld = dbAt (old, 1500, 12000, 1200);
    // stesso livello di prima nella banda passante (i decoder e le soglie non cambiano)
    QVERIFY2 (std::abs (p12 - pOld) < 0.5, qPrintable (QString {"%1 %2"}.arg (p12).arg (pOld)));
    QVERIFY2 (dbAt (ref, 1000, 12000, 1200) < p12 - 60, "tono pulito");
    // banda 100-4900 Hz piatta: 4500 Hz a meno di 0,5 dB (prima -1,5 dB)
    auto const hi = run (fs, c, dial, nbm::IqChannel::OutRate12, {dial + 4500 - c}, 1.0);
    QVERIFY2 (dbAt (hi, 4500, 12000, 1200) > p12 - 0.5, qPrintable (QString::number (dbAt (hi, 4500, 12000, 1200) - p12)));
  }

  // il ripiegamento: un segnale a 6150 Hz di audio (sopra i 6 kHz di Nyquist) prima arrivava a 5850 Hz a -60 dB,
  // un segnale 500 Hz sotto il dial (l'altra banda laterale) a 500 Hz a circa -19 dB; ora molto meno
  void channel12kAliasAndImage ()
  {
    double const fs = 96000, c = 14.060e6, dial = 14.074e6;
    auto const ref = run (fs, c, dial, nbm::IqChannel::OutRate12, {dial + 1500 - c}, 2.0);
    double const p0 = dbAt (ref, 1500, 12000, 1200);
    auto const fold = run (fs, c, dial, nbm::IqChannel::OutRate12, {dial + 6150 - c}, 2.0);
    auto const foldOld = quarter (run (fs, c, dial, nbm::IqChannel::OutRate, {dial + 6150 - c}, 2.0));
    double const a = dbAt (fold, 5850, 12000, 1200) - p0, aOld = dbAt (foldOld, 5850, 12000, 1200) - p0;
    qInfo ("ripiegamento 6150 -> 5850 Hz: prima %.1f dB, ora %.1f dB", aOld, a);
    QVERIFY2 (a < -70, qPrintable (QString::number (a)));
    auto const img = run (fs, c, dial, nbm::IqChannel::OutRate12, {dial - 500 - c}, 2.0);
    auto const imgOld = quarter (run (fs, c, dial, nbm::IqChannel::OutRate, {dial - 500 - c}, 2.0));
    double const b = dbAt (img, 500, 12000, 1200) - p0, bOld = dbAt (imgOld, 500, 12000, 1200) - p0;
    qInfo ("immagine dell'altra banda laterale (-500 -> 500 Hz): prima %.1f dB, ora %.1f dB", bOld, b);
    QVERIFY2 (b < -40 && b < bOld - 20, qPrintable (QString {"%1 %2"}.arg (b).arg (bOld)));
  }

  // rtl_tcp e SDRplay: fs1 non e' 24 kHz esatti (2,048 MS/s -> 24094 Hz), ricampionamento frazionario a 12 kHz
  void channel12kFractional ()
  {
    double const fs = 2048000, c = 28.000e6, dial = 28.074e6;
    auto const ref = run (fs, c, dial, nbm::IqChannel::OutRate12, {dial + 1500 - c}, 2.0);
    QVERIFY2 (ref.size () >= 23800 && ref.size () <= 24001, qPrintable (QString::number (ref.size ())));
    auto const old = quarter (run (fs, c, dial, nbm::IqChannel::OutRate, {dial + 1500 - c}, 2.0));
    double const p12 = dbAt (ref, 1500, 12000, 1200), pOld = dbAt (old, 1500, 12000, 1200);
    QVERIFY2 (std::abs (p12 - pOld) < 0.5, qPrintable (QString {"%1 %2"}.arg (p12).arg (pOld)));
    QVERIFY2 (dbAt (ref, 1300, 12000, 1200) < p12 - 50, "tono pulito anche con le fasi frazionarie");
    QCOMPARE (nbm::IqChannel (fs, c, dial, nbm::IqChannel::OutRate12).outRate (), 12000.0);
    QCOMPARE (nbm::IqChannel (fs, c, dial).outRate (), 48000.0);
  }

  // revisione: canale principale a 48 kHz e canale largo a 12 kHz vivi insieme sullo stesso SDR frazionario (come in
  // esercizio): ognuno con la sua tabella dello stadio 2 (la cache la sceglie per parametri), uscite identiche ai
  // canali presi da soli
  void channelsShareTableSafely ()
  {
    double const fs = 2048000, c = 28.000e6, dial = 28.074e6;
    std::vector<short> alone48 = run (fs, c, dial, nbm::IqChannel::OutRate, {dial + 1500 - c}, 0.5);
    std::vector<short> alone12 = run (fs, c, dial, nbm::IqChannel::OutRate12, {dial + 1500 - c}, 0.5);
    nbm::IqChannel a {fs, c, dial}, b {fs, c, dial, nbm::IqChannel::OutRate12}, b2 {fs, c, dial, nbm::IqChannel::OutRate12};
    std::vector<short> oa, ob, ob2;
    int const block = int (fs / 50);
    std::vector<std::complex<float>> x (static_cast<size_t> (block));
    double ph = 0;
    for (int k = 0; k < 25; ++k)
      {
        for (int i = 0; i < block; ++i)
          {
            x[size_t (i)] = std::complex<float> (std::polar (0.3, ph));
            ph = std::fmod (ph + 2 * kPi * (dial + 1500 - c) / fs, 2 * kPi);
          }
        a.process (x.data (), block, oa);
        b.process (x.data (), block, ob);
        b2.process (x.data (), block, ob2);
      }
    QVERIFY (oa == alone48);
    QVERIFY (ob == alone12);
    QVERIFY (ob2 == alone12);
  }

  // revisione del punto 5: blocco con l'ora dell'ultimo campione a cavallo del confine di periodo: la parte prima va
  // al periodo vecchio, il periodo nuovo comincia esattamente col campione del suo inizio
  void laneSplitsAtPeriodBoundary ()
  {
    QVector<short> buf;
    qint64 period = -1;
    QList<QPair<qint64, QVector<short>>> got;
    qint64 g = 0;                                        // campione n. g ha l'ora g/12 + 30 ms
    for (int k = 0; k < 500; ++k)                        // blocchi da 100 ms (1200 campioni), 50 s
      {
        QVector<short> block (1200);
        for (int i = 0; i < 1200; ++i, ++g) block[i] = short (g % 20000);
        qint64 const endMs = g / 12 + 30;
        laneAddTimed (buf, period, "FT8", block, endMs, [&got] (qint64 start, QVector<short> const& s) {got << qMakePair (start, s);});
      }
    QVERIFY (got.size () >= 2);
    for (auto const& p : got)
      {
        if (p.first == 0) continue;                      // il primo, preso a meta'
        QCOMPARE (p.second.size (), 180000);
        qint64 const first = (p.first - 30) * 12;          // campione dell'inizio del periodo
        QCOMPARE (int (p.second.first ()), int (first % 20000));
      }
  }

  // IC8TEM-Claude (16/12, voce 380, IC8TEM: «decimazione comune prima dei canali larghi»): toni complessi a fs, poi
  // canali a 12 kHz letti a piena frequenza (prima) o dopo IqDecimator (ora), come fa sideLoop con i canali larghi
  static std::vector<std::vector<short>> wideRun (double fs, double center, QList<double> const& dials, std::vector<double> const& offs,
                                                  int stages, double seconds, qint64 * ns = nullptr)
  {
    std::vector<std::unique_ptr<nbm::IqChannel>> ch;
    for (double d : dials) ch.emplace_back (new nbm::IqChannel {fs / double (1 << stages), center, d, nbm::IqChannel::OutRate12});
    std::unique_ptr<nbm::IqDecimator> dec {stages > 0 ? new nbm::IqDecimator {stages} : nullptr};
    std::vector<std::vector<short>> out (static_cast<size_t> (dials.size ()));
    int const block = int (fs / 50);
    std::vector<std::complex<float>> x (static_cast<size_t> (block)), y;
    std::vector<double> ph (offs.size (), 0.0);
    qint64 spent = 0;
    for (qint64 done = 0; done < qint64 (fs * seconds); done += block)
      {
        for (int i = 0; i < block; ++i)
          {
            std::complex<double> v {0, 0};
            for (size_t k = 0; k < offs.size (); ++k)
              {
                v += std::polar (0.3, ph[k]);
                ph[k] = std::fmod (ph[k] + 2 * kPi * offs[k] / fs, 2 * kPi);
              }
            x[size_t (i)] = std::complex<float> (v);
          }
        QElapsedTimer t;
        t.start ();
        std::complex<float> const * p = x.data ();
        int n = block;
        if (dec)
          {
            dec->process (x.data (), block, y);
            p = y.data ();
            n = int (y.size ());
          }
        for (size_t c = 0; c < ch.size (); ++c) ch[c]->process (p, n, out[c]);
        spent += t.nsecsElapsed ();
      }
    if (ns) *ns = spent;
    return out;
  }

  void commonDecimationSameAudio ()
  {
    double const c = 14.050e6;
    QCOMPARE (qRound (nbm::IqDecimator::usableHalf (192000, 1)), 36766);
    QCOMPARE (qRound (nbm::IqDecimator::usableHalf (384000, 2)), 36766);
    QCOMPARE (qRound (nbm::IqDecimator::usableHalf (192000, 0)), 96000);
    // canale a +27,5 kHz con un tono a 1500 Hz di audio: stesso livello con e senza decimazione (anche a due passi)
    QList<double> const d {c + 27500.0, c - 32500.0};
    auto const full = wideRun (192000, c, d, {29000.0}, 0, 2.0);
    auto const dec1 = wideRun (192000, c, d, {29000.0}, 1, 2.0);
    auto const dec2 = wideRun (384000, c, d, {29000.0}, 2, 2.0);
    double const p0 = dbAt (full[0], 1500, 12000, 1200);
    double const e1 = dbAt (dec1[0], 1500, 12000, 1200) - p0, e2 = dbAt (dec2[0], 1500, 12000, 1200) - p0;
    QVERIFY2 (std::abs (e1) < 0.2 && std::abs (e2) < 0.2, qPrintable (QString {"%1 %2"}.arg (e1).arg (e2)));
    QVERIFY2 (dbAt (dec1[0], 1000, 12000, 1200) < p0 - 60, "tono pulito dopo la decimazione");
    QVERIFY2 (std::abs (int (dec1[0].size ()) - int (full[0].size ())) < 100,
              qPrintable (QString {"%1 %2"}.arg (dec1[0].size ()).arg (full[0].size ())));
    // un segnale forte a +65 kHz si ripiegherebbe a -31 kHz, cioe' a 1500 Hz di audio sul secondo canale
    auto const alias = wideRun (192000, c, d, {65000.0, 29000.0}, 1, 2.0);
    double const leak = dbAt (alias[1], 1500, 12000, 1200) - p0;
    qInfo ("decimazione comune: segnale a +65 kHz ripiegato sul canale a -31 kHz: %.1f dB", leak);
    QVERIFY2 (leak < -70, qPrintable (QString::number (leak)));
  }

  // CPU dei canali larghi a 192 kHz: 12 canali entro +-30 kHz, senza e con la decimazione comune
  void commonDecimationCpu ()
  {
    double const c = 14.050e6;
    QList<double> d;
    for (int i = 0; i < 12; ++i) d << c - 30000.0 + i * 5000.0;
    qint64 best0 = -1, best1 = -1, best4a = -1, best4b = -1;
    for (int round = 0; round < 3; ++round)
      {
        qint64 a = 0, b = 0, e = 0, f = 0;
        wideRun (192000, c, d, {1234.0}, 0, 10.0, &a);
        wideRun (192000, c, d, {1234.0}, 1, 10.0, &b);
        wideRun (192000, c, d.mid (0, 4), {1234.0}, 0, 10.0, &e);
        wideRun (192000, c, d.mid (0, 4), {1234.0}, 1, 10.0, &f);
        if (best0 < 0 || a < best0) best0 = a;
        if (best1 < 0 || b < best1) best1 = b;
        if (best4a < 0 || e < best4a) best4a = e;
        if (best4b < 0 || f < best4b) best4b = f;
      }
    qInfo ("canali larghi a 192000 S/s, 10 s di I/Q: 12 canali %.1f -> %.1f ms (%.0f%%), 4 canali %.1f -> %.1f ms (%.0f%%)",
           best0 / 1e6, best1 / 1e6, 100.0 * double (best1) / double (best0),
           best4a / 1e6, best4b / 1e6, 100.0 * double (best4b) / double (best4a));
    QVERIFY2 (best1 < best0, "con 12 canali la decimazione comune costa meno dei primi stadi ripetuti");
  }

  // CPU per canale, prima (48 kHz e 1 su 4) e dopo (12 kHz diretti): meglio di tre giri, 20 s di I/Q
  void channel12kCpu ()
  {
    for (double fs : {96000.0, 192000.0})
      {
        double const c = 14.060e6, dial = 14.074e6;
        int const block = int (fs / 50);
        std::vector<std::complex<float>> x (static_cast<size_t> (block));
        for (int i = 0; i < block; ++i) x[size_t (i)] = std::polar (0.3f, float (2 * kPi * 15500.0 * i / fs));
        auto const best = [&] (double outRate) {
            qint64 bestNs = -1;
            for (int round = 0; round < 3; ++round)
              {
                nbm::IqChannel ch {fs, c, dial, outRate};
                std::vector<short> out;
                QElapsedTimer t;
                t.start ();
                for (int b = 0; b < 50 * 20; ++b)
                  {
                    ch.process (x.data (), block, out);
                    if (outRate == nbm::IqChannel::OutRate)   // come pump prima: 1 su 4
                      {
                        std::vector<short> q;
                        for (size_t i = 0; i < out.size (); i += 4) q.push_back (out[i]);
                      }
                    out.clear ();
                  }
                qint64 const ns = t.nsecsElapsed ();
                if (bestNs < 0 || ns < bestNs) bestNs = ns;
              }
            return bestNs;
          };
        qint64 const before = best (nbm::IqChannel::OutRate), after = best (nbm::IqChannel::OutRate12);
        qInfo ("CPU per canale a %.0f S/s, 20 s di I/Q: prima %.1f ms, ora %.1f ms (%.0f%%)", fs, before / 1e6, after / 1e6,
               100.0 * double (after) / double (before));
        QVERIFY2 (after < before, "a 12 kHz il canale costa meno");
      }
  }
};

QTEST_GUILESS_MAIN (TestNbmWideModes)
#include "test_nbm_wide_modes.moc"
