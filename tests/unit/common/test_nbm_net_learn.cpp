// IC8TEM-Claude (11/12, voce 11): tetto comune di CPU delle reti (orologio finto), apprendimento locale entro i limiti,
// file appreso rovinato, N2 che impara dagli esiti veri, N6 che puo' solo saltare meno canali.
#include <QtTest>
#include <cmath>

#include "widgets/NbmNetLearn.hpp"
#include "widgets/NbmFalseDecode.hpp"
#include "lib/nbm_pingfeatures.hpp"
#include <QElapsedTimer>
#include <QVector>

using nbm::Net;
using nbm::NetBudget;

class TestNbmNetLearn : public QObject
{
  Q_OBJECT

  static constexpr qint64 kS = 1000000000;   // un secondo in ns

private Q_SLOTS:
  // 2 nuclei: il 5% di un minuto e' 6 s di calcolo delle reti
  void budgetSottoIlTetto ()
  {
    qint64 now = 0;
    QStringList log;
    NetBudget b {2, [&] {return now;}};
    b.setLogSink ([&] (QString const& l) {log << l;});
    for (int i = 0; i < 60; ++i)
      {
        now = i * kS;
        b.add (Net::N2, kS / 20);      // 50 ms al secondo = 2,5% del PC con 2 nuclei
      }
    QVERIFY (b.allowed (Net::N2));
    QVERIFY (log.isEmpty ());
    QVERIFY (std::abs (b.totalPct () - 2.5) < 0.1);
  }

  void budgetSpegneLaPiuPesante ()
  {
    qint64 now = 0;
    QStringList log;
    NetBudget b {2, [&] {return now;}};
    b.setLogSink ([&] (QString const& l) {log << l;});
    b.add (Net::N2, kS);               // 1 s
    now = 2 * kS;
    b.add (Net::N1, 4 * kS);           // 4 s
    QVERIFY (b.allowed (Net::N1) && b.allowed (Net::N2));
    now = 3 * kS;
    b.add (Net::N1, 2 * kS);           // N1 6 s + N2 1 s = 7 s su 120 s di CPU = 5,8% > 5%
    QVERIFY (!b.allowed (Net::N1));
    QVERIFY (b.allowed (Net::N2));     // spenta solo quella che pesa di piu'
    QCOMPARE (log.size (), 1);
    QVERIFY2 (log[0].startsWith ("RETI CPU: N1 spenta per 10 minuti"), qPrintable (log[0]));
    QCOMPARE (b.offs (Net::N1), 1);
    // spenta: lo Scope non lavora e non conta
    {
      NetBudget::Scope s {Net::N1, &b};
      QVERIFY (!s.on ());
      now += 5 * kS;
    }
    QCOMPARE (b.sharePct (Net::N1), 0.);
    // dopo 10 minuti si riaccende da sola, con una riga nel registro
    now = 3 * kS + NetBudget::kOffMs * 1000000 - 1;
    QVERIFY (!b.allowed (Net::N1));
    now += 2;
    QVERIFY (b.allowed (Net::N1));
    QVERIFY2 (log.last ().contains ("N1 riaccesa"), qPrintable (log.last ()));
  }

  void budgetTerzaVoltaFinoAlRiavvio ()
  {
    qint64 now = 0;
    QStringList log;
    NetBudget b {1, [&] {return now;}};
    b.setLogSink ([&] (QString const& l) {log << l;});
    for (int k = 0; k < NetBudget::kMaxOffs; ++k)
      {
        QVERIFY (b.allowed (Net::N1));
        b.add (Net::N1, 4 * kS);       // 4 s su 60 s di un nucleo = 6,7%
        QVERIFY (!b.allowed (Net::N1));
        now += NetBudget::kOffMs * 1000000 + kS;
      }
    QVERIFY (!b.allowed (Net::N1));    // terza volta: resta spenta
    now += 100 * NetBudget::kOffMs * 1000000;
    QVERIFY (!b.allowed (Net::N1));
    QVERIFY2 (log.last ().contains ("fino al riavvio"), qPrintable (log.last ()));
  }

  // la N6 si misura ma non si spegne mai: spenta, il decoder MSHV dovrebbe decodificare tutti i canali (costa di piu')
  void budgetN6MaiSpenta ()
  {
    qint64 now = 0;
    NetBudget b {1, [&] {return now;}};
    b.add (Net::N6, 10 * kS);          // 16,7% da sola
    QVERIFY (b.allowed (Net::N6));
    QVERIFY (b.sharePct (Net::N6) > 16.);
    QCOMPARE (b.totalPct (), 0.);      // fuori dal tetto
    b.add (Net::N2, kS);               // N2 1,7%: sotto il 5%, non si spegne per colpa della N6
    QVERIFY (b.allowed (Net::N2));
  }

  void budgetFinestraDiUnMinuto ()
  {
    qint64 now = 0;
    NetBudget b {1, [&] {return now;}};
    b.add (Net::N2, 2 * kS);           // 3,3%
    now = 61 * kS;                     // un minuto dopo non conta piu'
    QCOMPARE (b.totalPct (), 0.);
    b.add (Net::N2, 2 * kS);
    QVERIFY (b.allowed (Net::N2));
  }

  void budgetScopeMisura ()
  {
    qint64 now = 0;
    NetBudget b {1, [&] {return now;}};
    {
      NetBudget::Scope s {Net::C15, &b};
      QVERIFY (s.on ());
      now += kS;                       // il blocco «dura» un secondo
    }
    QVERIFY (std::abs (b.sharePct (Net::C15) - 100. / 60.) < 1e-9);
  }

  void calibStaNeiLimiti ()
  {
    nbm::LearnedCalib c {nbm::LearnedCalib::Limits {0.5, 2.0, -2.0, 2.0, 50, 0.05, 0.0}};
    QVERIFY (!c.inUse ());
    QCOMPARE (c.pInUse (1.0), nbm::sigmoid (1.0));   // prima del minimo: la rete di serie
    // esiti tutti veri anche per righe date per false: b sale ma non oltre il limite
    for (int i = 0; i < 5000; ++i) c.learn (-3.0, 1);
    QVERIFY (c.inUse ());
    QVERIFY (c.b () <= 2.0 && c.b () >= -2.0);
    QVERIFY (c.a () <= 2.0 && c.a () >= 0.5);
    // con a>=0,5 e b<=2 una riga con z=-12 resta comunque sotto il 2%: l'apprendimento non ribalta la rete
    QVERIFY (c.pInUse (-12.0) < 0.02);
    QCOMPARE (c.positives (), 5000);
  }

  void calibImpara ()
  {
    nbm::LearnedCalib c {nbm::LearnedCalib::Limits {0.5, 2.0, -2.0, 2.0, 10, 0.05, 0.0}};
    // la rete di serie e' troppo pessimista: le righe con z=-1 sono quasi sempre vere
    for (int i = 0; i < 2000; ++i) c.learn (-1.0, i % 10 != 0);
    QVERIFY (c.pInUse (-1.0) > 0.75);
  }

  void calibFileRovinato ()
  {
    nbm::LearnedCalib c;
    QVERIFY (c.load ("1.2 -0.5 30 40"));
    QCOMPARE (c.outcomes (), 70);
    QString const good = c.save ();
    nbm::LearnedCalib d;
    QVERIFY (d.load (good));
    QCOMPARE (d.save (), good);
    for (auto const& bad : {QString {"nan 0 1 1"}, QString {"1 inf 1 1"}, QString {"9 0 1 1"}, QString {"1 0 -1 3"},
                            QString {"1 0 1"}, QString {"uno due tre quattro"}, QString {""}, QString {"1 0 1 1 1"},
                            QString {"1 -7 1 1"}, QString {"1 0 99999999999 1"}})
      {
        nbm::LearnedCalib e;
        QVERIFY (e.load ("1.5 0.5 3 4"));
        QVERIFY2 (!e.load (bad), qPrintable (bad));
        QCOMPARE (e.save (), QString {"1.5 0.5 3 4"});   // un testo rovinato non cambia nulla
      }
  }

  void fileRighe ()
  {
    auto const m = nbm::NetLearnFile::parse ("# commento\nN2 1 0 3 4\r\nspazzatura\n\x01\x02 x\nN6 -5 8 0.12 5 10\n"
                                             "N1\n  N1 0.9 0.1 5 5  \nNOMETROPPOLUNGOPERESSEREUNARETE 1\n");
    QCOMPARE (m.value ("N2"), QString {"1 0 3 4"});
    QCOMPARE (m.value ("N1"), QString {"0.9 0.1 5 5"});
    QCOMPARE (m.value ("N6"), QString {"-5 8 0.12 5 10"});
    QCOMPARE (m.size (), 3);
    auto const back = nbm::NetLearnFile::parse (nbm::NetLearnFile::compose (m));
    QCOMPARE (back, m);
  }

  void n6SaltaSoloSeEntrambe ()
  {
    nbm::N6Neuron n;
    float empty[4] {1, 0.0f, 0.5f, 0.05f};     // canale vuoto: anche i pesi di serie lo saltano
    float weak[4] {1, 0.05f, 6.0f, 0.5f};      // segnale debole: i pesi di serie non lo saltano
    QVERIFY (n.skippable (empty));
    QVERIFY (!n.skippable (weak));
    // impara che i canali deboli non danno mai decodifiche: i pesi imparati lo darebbero per vuoto...
    for (int i = 0; i < 20000; ++i) n.learn (weak, 0);
    QVERIFY (n.scoreLearned (weak) < 0.1);
    // ...ma si salta solo se lo dicono anche i pesi di serie
    QVERIFY (!n.skippable (weak));
    for (int i = 0; i < 4; ++i) QVERIFY (n.w[i] >= nbm::N6Neuron::lo[i] && n.w[i] <= nbm::N6Neuron::hi[i]);
    // file: vecchi pesi di QSettings (4 numeri) e numeri rovinati
    nbm::N6Neuron m;
    QVERIFY (m.load ("-4.5 7.5 0.1 4.8"));
    QCOMPARE (m.outcomes, 0);
    QVERIFY (!m.load ("-4.5 7.5 nan 4.8"));
    QVERIFY (!m.load ("-400 7.5 0.1 4.8 3"));
    QVERIFY (!m.load ("-4.5 7.5 0.1 4.8 -3"));
    QCOMPARE (m.w[0], -4.5);
    m.reset ();
    QCOMPARE (m.w[0], nbm::N6Neuron::prior[0]);
  }

  void n1ImparaDalleZone ()
  {
    nbm::LearnedCalib c {nbm::LearnedCalib::Limits {0.5, 2.0, -2.0, 2.0, 5, 0.05, 0.0}};
    QList<nbm::N1Zone> zones {{1.0, 1.4, 0.0, true}, {5.0, 5.2, 0.0, true}, {8.0, 8.3, 0.0, false}};
    QCOMPARE (nbm::n1Learn (c, zones, {1.2, 8.1}), 2);     // la zona non provata non conta
    QCOMPARE (c.positives (), 1);
    QCOMPARE (c.negatives (), 1);
  }

  // N2: la riga giudicata dalla rete resta in attesa; il mittente che torna in un altro periodo = vera,
  // nessuna notizia per 30 minuti = falsa. Le righe per me non si giudicano ne' si imparano
  void n2ImparaDagliEsiti ()
  {
    // revisione: un esito per stazione ogni 30 minuti; «non torna» conta come falsa solo per le stazioni sconosciute
    // (non lavorate, non LoTW, non in CALL3); cambio di banda o silenzio di 3 minuti scartano le attese
    nbm::n2ResetLearning ();
    qint64 t = 1000000;
    QString const line {"120000 -12  0.3 1234 ~  EA1ABC DL2XYZ JO62"};
    auto v = nbm::n2Judge (line, nullptr, "IC8TEM", "DL2XYZ", "120000", t);
    QVERIFY (v.judged);
    QCOMPARE (nbm::n2Pending (), 1);
    nbm::n2Seen ("DL2XYZ", "120000", t + 1000);            // stesso periodo: non e' un esito
    QCOMPARE (nbm::n2Calib ().outcomes (), 0);
    nbm::n2Seen ("DL2XYZ", "120015", t + 15000);           // torna nel periodo dopo: vera
    QCOMPARE (nbm::n2Calib ().positives (), 1);
    QCOMPARE (nbm::n2Pending (), 0);
    // la stessa stazione poco dopo: niente secondo esito
    nbm::n2Judge ("120030 -12  0.3 1234 ~  EA1ABC DL2XYZ R-10", nullptr, "IC8TEM", "DL2XYZ", "120030", t + 30000);
    QCOMPARE (nbm::n2Pending (), 0);
    QCOMPARE (nbm::n2Calib ().outcomes (), 1);
    // una riga che non torna piu', da una stazione sconosciuta: falsa; da una nota: nessun esito
    v = nbm::n2Judge ("120030 -20  1.9  800 ~  K1XYZ ZS9QQQ RR73", nullptr, "IC8TEM", "ZS9QQQ", "120030", t + 30000);
    QVERIFY (v.judged);
    nbm::n2Judge ("120030 -20  1.9  900 ~  K1XYZ ZS8QQQ RR73", nullptr, "IC8TEM", "ZS8QQQ", "120030", t + 30000, true);
    QCOMPARE (nbm::n2Pending (), 2);
    for (int k = 1; k <= 32; ++k)                          // righe di altri ogni minuto per 32 minuti
      nbm::n2Seen ("EA1ABC", QString::number (130000 + k * 100), t + 30000 + k * 60000);
    QCOMPARE (nbm::n2Pending (), 0);
    QCOMPARE (nbm::n2Calib ().negatives (), 1);
    QCOMPARE (nbm::n2Calib ().outcomes (), 2);
    // gia' sentita in un periodo prima: vera subito
    t += 40 * 60000;
    nbm::n2Seen ("OK1AAA", "140000", t);
    nbm::n2Seen ("OK1AAA", "140015", t + 15000);
    nbm::n2Judge ("140015 -12  0.3 1500 ~  CQ OK1AAA JO70", nullptr, "IC8TEM", "OK1AAA", "140015", t + 15000);
    QCOMPARE (nbm::n2Calib ().positives (), 2);
    QCOMPARE (nbm::n2Pending (), 0);
    // cambio di banda: le attese si scartano senza imparare
    nbm::n2Seen ("EA1ABC", "140030", t + 30000, "FT8 20m");
    nbm::n2Judge (line, nullptr, "IC8TEM", "DL2XYZ", "140030", t + 30000);
    QCOMPARE (nbm::n2Pending (), 1);
    nbm::n2Seen ("EA1ABC", "140045", t + 45000, "FT8 40m");
    QCOMPARE (nbm::n2Pending (), 0);
    // silenzio di piu' di 3 minuti (Monitor spento): idem
    nbm::n2Judge (line, nullptr, "IC8TEM", "DL2XYZ", "140045", t + 45000);
    QCOMPARE (nbm::n2Pending (), 1);
    nbm::n2Seen ("EA1ABC", "141000", t + 45000 + nbm::kN2SilenceMs + 1000, "FT8 40m");
    QCOMPARE (nbm::n2Pending (), 0);
    QCOMPARE (nbm::n2Calib ().outcomes (), 3);
    t += 10 * 60000;
    // per me: mai giudicata (meglio un falso in piu' che un QSO perso)
    v = nbm::n2Judge ("120045 -24  2.5  900 ~  IC8TEM ZZ9ZZZ JJ00", nullptr, "IC8TEM", "ZZ9ZZZ", "120045", t);
    QVERIFY (!v.judged);
    QVERIFY (!v.doubtful);
    QCOMPARE (nbm::n2Pending (), 0);
    // un orologio che torna indietro chiude le attese senza imparare
    nbm::n2Judge (line, nullptr, "IC8TEM", "DL2XYZ", "120000", t);
    nbm::n2Seen ("X", "000000", t - 3600000);
    QCOMPARE (nbm::n2Pending (), 0);
    QCOMPARE (nbm::n2Calib ().outcomes (), 3);
    // rete spenta dal tetto di CPU: le attese si scartano senza imparare (non diventano «false» a torto)
    nbm::n2Judge (line, nullptr, "IC8TEM", "DL2XYZ", "120000", t);
    QCOMPARE (nbm::n2Pending (), 1);
    nbm::n2DropPending ();
    QCOMPARE (nbm::n2Pending (), 0);
    QCOMPARE (nbm::n2Calib ().outcomes (), 3);
    nbm::n2ResetLearning ();
    QCOMPARE (nbm::n2Calib ().outcomes (), 0);
  }

  // costo delle reti piu' care, per la misura sui PC vecchi (tempi stampati; il controllo e' largo per non fallire su
  // un PC carico): N2 per riga FT8, N1 per periodo MS di 30 s con 6 ping
  void costo ()
  {
    QElapsedTimer t;
    QStringList lines {"120000 -12  0.3 1234 ~  EA1ABC DL2XYZ JO62", "120000 -21  2.1 2950 ~  CQ QX7ZKP AA00",
                       "120000  -3  0.1  800 ~  K1ABC W9XYZ R-07", "120000 -18  0.4 1700 ~  CQ DX JA1ABC PM95"};
    int const n = 4000;
    t.start ();
    double sink = 0;
    for (int i = 0; i < n; ++i) sink += nbm::n2TrueProbability (lines[i % lines.size ()], nullptr, "IC8TEM");
    double const n2us = t.nsecsElapsed () / 1000. / n;
    // periodo MS di 30 s a 12 kHz: rumore e 6 ping da 80 ms
    QVector<short> x (30 * 12000);
    quint32 s = 1;
    for (int i = 0; i < x.size (); ++i)
      {
        s = s * 1664525u + 1013904223u;
        x[i] = short (int ((s >> 16) & 0x3ff) - 512);
      }
    for (int k = 0; k < 6; ++k)
      for (int i = 0; i < 960; ++i)
        x[(3 + 4 * k) * 12000 + i] += short (6000 * std::exp (-i / 300.) * std::sin (2 * M_PI * 1500. * i / 12000.));
    int const m = 5;
    t.restart ();
    for (int r = 0; r < m; ++r)
      for (auto const& seg : nbm::pingSegments (x.constData (), x.size (), 1.5))
        {
          float prob[nbm::kPingClasses];
          nbm::pingClassify (seg, prob);
          sink += nbm::pingDecodability (seg, prob);
        }
    double const n1ms = t.nsecsElapsed () / 1e6 / m;
    qInfo ("N2: %.1f us per riga; N1: %.1f ms per periodo MS di 30 s (somma %g)", n2us, n1ms, sink);
    // FT8 affollato: 40 righe ogni 15 s; MSK144: un periodo ogni 30 s. Quota di UN nucleo
    qInfo ("FT8 affollato: N2 %.4f%% di un nucleo; MSK144: N1 %.3f%% di un nucleo", 100. * 40 * n2us / 15e6,
           100. * n1ms / 30e3);
    QVERIFY (n2us < 2000);
    QVERIFY (n1ms < 3000);
  }

  // il giudizio con la correzione non in uso e' uguale a quello di serie (nessun cambiamento prima dei 300 esiti)
  void n2PrimaDelMinimoComeDiSerie ()
  {
    nbm::n2ResetLearning ();
    QString const line {"120000 -21  2.1 2950 ~  CQ QX7ZKP AA00"};
    float const base = nbm::n2TrueProbability (line, nullptr, "IC8TEM");
    auto const v = nbm::n2Judge (line, nullptr, "IC8TEM", "QX7ZKP", "120000", 0);
    QVERIFY (std::abs (v.p - base) < 1e-4);
    QCOMPARE (v.doubtful, base < nbm::kN2Threshold);
    nbm::n2ResetLearning ();
  }
};

QTEST_GUILESS_MAIN (TestNbmNetLearn);

#include "test_nbm_net_learn.moc"
