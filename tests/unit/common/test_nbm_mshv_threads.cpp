// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (20/12, voce 551, IC8TEM: «più programmi aperti sul mac mandino in crisi nbmodes»): thread di
// decodifica di MSHV dentro il processo (fase tardiva FT8, modi MS, secondo canale, QO-100, WideWatch).
//  - due DecoderMs FT8 decodificano lo stesso periodo nello stesso momento: il pianificatore di FFTW (non thread-safe)
//    ora e' protetto da un mutex vero (nbm_mshv_fftw_plan_mutex) invece di un bool statico non atomico; stesse righe
//    di una decodifica sola, nessun crash;
//  - dopo la fine nessun thread resta vivo sull'oggetto (nbmLiveThreads () == 0): da li' si puo' cancellare subito.
//    Prima il thread leggeva ancora pt->th dopo thred_busy = false e MshvEngine::release aspettava 2 s «a occhio».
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
            std::vector<int> x (size_t (n));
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

  // decodifica dello stesso audio su tutti i decoder insieme; righe (testo del messaggio) per decoder
  std::vector<QSet<QString>> decodeTogether (std::vector<DecoderMs *> const& ds, std::vector<int>& raw, QString const& utc)
  {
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
    QTimer::singleShot (120000, &loop, &QEventLoop::quit);
    loop.exec ();
    for (int i = 0; i < 5; ++i) QCoreApplication::processEvents ();
    for (auto const& c : cs) QObject::disconnect (c);
    return lines;
  }
}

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
    auto single = makeFt8 ();
    auto const one = decodeTogether ({single.get ()}, raw_, QStringLiteral ("133430"));
    QVERIFY2 (!one[0].isEmpty (), "il decoder FT8 di MSHV non ha decodificato il campione");
    QTRY_VERIFY_WITH_TIMEOUT (!single->nbmThreadBusy () && single->nbmLiveThreads () == 0, 10000);

    for (int round = 0; round < 3; ++round)
      {
        auto a = makeFt8 ();
        auto b = makeFt8 ();
        auto const two = decodeTogether ({a.get (), b.get ()}, raw_, QStringLiteral ("133445"));
        QCOMPARE (two[0], one[0]);
        QCOMPARE (two[1], one[0]);
        // nessun thread resta sull'oggetto: si puo' cancellare subito, senza i 2 s di attesa di prima
        QTRY_VERIFY_WITH_TIMEOUT (!a->nbmThreadBusy () && a->nbmLiveThreads () == 0, 10000);
        QTRY_VERIFY_WITH_TIMEOUT (!b->nbmThreadBusy () && b->nbmLiveThreads () == 0, 10000);
      }
  }
};

QTEST_GUILESS_MAIN (TestNbmMshvThreads)

#include "test_nbm_mshv_threads.moc"
