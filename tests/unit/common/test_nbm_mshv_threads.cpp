// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (20/12, voce 551, IC8TEM: «più programmi aperti sul mac mandino in crisi nbmodes»): thread di
// decodifica di MSHV dentro il processo (fase tardiva FT8, modi MS, secondo canale, QO-100, WideWatch).
//  - due DecoderMs FT8 decodificano lo stesso periodo nello stesso momento: piani FFTW e buffer di lavoro sono comuni e
//    li protegge il lucchetto del posto (hvSlotMutex in decoderpom.cpp); stesse righe di una decodifica sola, nessun
//    crash. Il lucchetto del pianificatore (nbm_mshv_fftw_plan_mutex) qui non viene mai conteso: tutti e due usano il
//    posto 0;
//  - un cambio di modo in un altro decoder, o nello stesso mentre decodifica, non tocca la decodifica in corso;
//  - dopo la fine nessun thread resta vivo sull'oggetto (nbmLiveThreads () == 0): da li' si puo' cancellare subito.
//    Prima il thread leggeva ancora pt->th dopo thred_busy = false e MshvEngine::release aspettava 2 s «a occhio».
// Una decodifica oltre il limite fa fallire la prova in chiaro: l'oggetto resta in memoria (il suo thread e' vivo).
#include <QtTest>
#include <QEventLoop>
#include <QFile>
#include <QSet>
#include <QTimer>
#include <cstring>
#include <memory>
#include <vector>
#include "HvDecoderMs/decoderms.h"
#undef I

namespace
{
  std::vector<int> readWav (QString const& path)
  {
    QFile f {path};
    if (!f.open (QIODevice::ReadOnly)) return {};
    QByteArray const b = f.readAll ();
    int pos = 12;
    while (pos + 8 <= b.size ())
      {
        quint32 len;
        std::memcpy (&len, b.constData () + pos + 4, 4);
        if (b.mid (pos, 4) == "data")
          {
            int const n = int (std::min<qint64> (len, b.size () - pos - 8) / 2);
            std::vector<int> x (static_cast<size_t> (n));
            for (int i = 0; i < n; ++i)
              {
                qint16 s;
                std::memcpy (&s, b.constData () + pos + 8 + 2 * i, 2);
                x[size_t (i)] = s;
              }
            return x;
          }
        pos += 8 + int (len) + (len & 1);
      }
    return {};
  }

  std::unique_ptr<DecoderMs> makeFt8 ()
  {
    DecoderMs::nbm_lazy_subdecoders = true;   // come nbm::MshvEngine::ensure
    std::unique_ptr<DecoderMs> d {new DecoderMs {""}};
    d->setMode (11);                           // FT8 di MSHV, come MshvEngine::setMode ("FT8")
    return d;
  }

  int const kDecodeLimitMs = 90000;

  // decodifica dello stesso audio su tutti i decoder insieme; righe (testo del messaggio) per decoder.
  // ended = false: oltre il limite, almeno un thread sta ancora lavorando
  std::vector<QSet<QString>> decodeTogether (std::vector<DecoderMs *> const& ds, std::vector<int>& raw, QString const& utc,
                                             bool& ended)
  {
    ended = false;
    std::vector<QSet<QString>> lines (ds.size ());
    std::vector<QMetaObject::Connection> cs;
    int pending = int (ds.size ());
    QEventLoop loop;
    for (size_t k = 0; k < ds.size (); ++k)
      {
        cs.push_back (QObject::connect (ds[k], &DecoderMs::EmitDecodetText, &loop, [&lines, k] (QStringList l, bool, bool) {
            if (l.size () > 4 && !l.value (4).trimmed ().isEmpty ()) lines[k] << l.value (4).trimmed ();
          }, Qt::QueuedConnection));
        cs.push_back (QObject::connect (ds[k], &DecoderMs::EmitDecode, &loop, [&pending, &loop] (bool busy, int) {
            if (!busy && --pending <= 0) loop.quit ();
          }, Qt::QueuedConnection));
      }
    QTimer::singleShot (0, &loop, [&] {
        for (auto * d : ds) d->SetDecode (raw.data (), int (raw.size ()), utc, 0, 0, false, false, false);
      });
    QTimer::singleShot (kDecodeLimitMs, &loop, &QEventLoop::quit);
    loop.exec ();
    ended = pending <= 0;
    for (int i = 0; i < 5; ++i) QCoreApplication::processEvents ();
    for (auto const& c : cs) QObject::disconnect (c);
    return lines;
  }

  // il thread e' ancora vivo: l'oggetto non si cancella, cosi' la prova fallisce in chiaro invece di cadere
  template <typename... P> void leave (P&... p)
  {
    int const unused[] {(static_cast<void> (p.release ()), 0)...};
    (void) unused;
  }
}

#define NBM_MUST_END(ended, ...) \
  do {if (!(ended)) {leave (__VA_ARGS__); QFAIL ("decodifica oltre il limite di 90 s");}} while (false)

class TestNbmMshvThreads : public QObject
{
  Q_OBJECT

  std::vector<int> raw_;

private slots:
  void initTestCase ()
  {
    raw_ = readWav (QStringLiteral (NBM_SOURCE_DIR "/samples/FT8/210703_133430.wav"));
    QVERIFY (raw_.size () > 12000 * 12);
  }

  void plannerMutexIsShared ()
  {
    auto& m = nbm_mshv_fftw_plan_mutex ();
    QCOMPARE (&m, &nbm_mshv_fftw_plan_mutex ());
    QVERIFY (m.try_lock ());
    m.unlock ();
  }

  void twoDecodersTogetherMatchOne ()
  {
    bool ended = false;
    auto single = makeFt8 ();
    auto const one = decodeTogether ({single.get ()}, raw_, QStringLiteral ("133430"), ended);
    NBM_MUST_END (ended, single);
    QVERIFY2 (!one[0].isEmpty (), "il decoder FT8 di MSHV non ha decodificato il campione");
    QTRY_VERIFY_WITH_TIMEOUT (!single->nbmThreadBusy () && single->nbmLiveThreads () == 0, 10000);

    for (int round = 0; round < 3; ++round)
      {
        auto a = makeFt8 ();
        auto b = makeFt8 ();
        auto const two = decodeTogether ({a.get (), b.get ()}, raw_, QStringLiteral ("133445"), ended);
        NBM_MUST_END (ended, a, b);
        QCOMPARE (two[0], one[0]);
        QCOMPARE (two[1], one[0]);
        // nessun thread resta sull'oggetto: si puo' cancellare subito, senza i 2 s di attesa di prima
        QTRY_VERIFY_WITH_TIMEOUT (!a->nbmThreadBusy () && a->nbmLiveThreads () == 0, 10000);
        QTRY_VERIFY_WITH_TIMEOUT (!b->nbmThreadBusy () && b->nbmLiveThreads () == 0, 10000);
      }
  }

  // revisione del 22/12: i piani FFTW e i buffer di lavoro sono comuni a tutti i DecoderMs del processo. Un cambio di
  // modo in un motore (fase tardiva FT8/FT4, WideWatch a ogni periodo) li distrugge tutti, anche quelli che un altro
  // motore sta usando: memoria gia' liberata o piano di un'altra misura. Le righe devono restare le stesse
  void modeChangeInAnotherDecoderIsHarmless ()
  {
    bool ended = false;
    auto a = makeFt8 ();
    auto const one = decodeTogether ({a.get ()}, raw_, QStringLiteral ("133430"), ended);
    NBM_MUST_END (ended, a);
    QVERIFY (!one[0].isEmpty ());
    QTRY_VERIFY_WITH_TIMEOUT (!a->nbmThreadBusy () && a->nbmLiveThreads () == 0, 10000);

    auto b = makeFt8 ();
    QTimer changer;
    int changes = 0;
    connect (&changer, &QTimer::timeout, this, [&b, &changes] {b->setMode (++changes % 2 ? 13 : 11);});
    changer.start (50);   // ogni cambio fa ripreparare i piani: piu' fitto, su un PC carico, durerebbe minuti
    auto fresh = makeFt8 ();
    auto const two = decodeTogether ({fresh.get ()}, raw_, QStringLiteral ("133430"), ended);
    changer.stop ();
    NBM_MUST_END (ended, fresh);
    QVERIFY2 (changes > 0, "nessun cambio di modo durante la decodifica");
    QCOMPARE (two[0], one[0]);
    QTRY_VERIFY_WITH_TIMEOUT (!fresh->nbmThreadBusy () && fresh->nbmLiveThreads () == 0, 10000);
  }
};

QTEST_GUILESS_MAIN (TestNbmMshvThreads)

#include "test_nbm_mshv_threads.moc"
