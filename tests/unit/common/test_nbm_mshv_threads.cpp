// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (20/12, voce 551, IC8TEM: «più programmi aperti sul mac mandino in crisi nbmodes»): thread di
// decodifica di MSHV dentro il processo (fase tardiva FT8, modi MS, secondo canale, QO-100, WideWatch).
//  - due DecoderMs FT8 decodificano lo stesso periodo nello stesso momento: piani FFTW e buffer di lavoro sono comuni e
//    li protegge il lucchetto del posto (hvSlotMutex in decoderpom.cpp); stesse righe di una decodifica sola, nessun
//    crash. Il lucchetto del pianificatore (nbm_mshv_fftw_plan_mutex) qui non viene mai conteso: tutti e due usano il
//    posto 0;
//  - un cambio di modo in un altro decoder, o nello stesso mentre decodifica, non tocca la decodifica in corso;
//  - la tabella dei nominativi abbreviati (<...>), comune a tutti, regge due thread che salvano e leggono insieme;
//  - un'eccezione nel thread di decodifica fa perdere il periodo, non chiude il programma;
//  - dopo la fine nessun thread resta vivo sull'oggetto (nbmLiveThreads () == 0): da li' si puo' cancellare subito.
//    Prima il thread leggeva ancora pt->th dopo thred_busy = false e MshvEngine::release aspettava 2 s «a occhio».
// Una decodifica oltre il limite fa fallire la prova in chiaro: l'oggetto resta in memoria (il suo thread e' vivo).
#include <QtTest>
#include <QEventLoop>
#include <QFile>
#include <QSet>
#include <QTimer>
#include <atomic>
#include <cstring>
#include <memory>
#include <new>
#include <thread>
#include <utility>
#include <vector>
#include "HvDecoderMs/decoderms.h"
#include "HvMsPlayer/libsound/HvPackUnpackMsg/pack_unpack_msg77.h"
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
    // il conto di tutto il processo, quello che aspetta main.cpp alla chiusura
    QTRY_COMPARE_WITH_TIMEOUT (DecoderMs::nbmAllLiveThreads (), 0, 10000);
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

  // clic su un altro modo mentre quello stesso decoder lavora (modi MS sul display): prima s_mode, la frequenza e i
  // piani FFT cambiavano sotto il thread; ora la decodifica finisce col suo modo e quello nuovo entra dopo
  void modeChangeOnTheBusyDecoderWaits ()
  {
    bool ended = false;
    auto a = makeFt8 ();
    auto const one = decodeTogether ({a.get ()}, raw_, QStringLiteral ("133430"), ended);
    NBM_MUST_END (ended, a);
    QVERIFY (!one[0].isEmpty ());

    auto b = makeFt8 ();
    QTimer changer;
    int changes = 0;
    int asked = 11;
    bool changedUnder = false;
    connect (&changer, &QTimer::timeout, this, [&] {
        if (!b->nbmThreadBusy ()) return;
        asked = ++changes % 2 ? 6 : 13;   // JT6M (11025 Hz) e FT4
        b->setMode (asked);
        // se il thread finisce proprio qui in mezzo il cambio e' immediato, ed e' giusto: e' sbagliato solo quello fatto
        // sotto un thread ancora al lavoro
        if (b->nbmMode () == asked && b->nbmThreadBusy ()) changedUnder = true;
      });
    changer.start (10);
    auto const two = decodeTogether ({b.get ()}, raw_, QStringLiteral ("133430"), ended);
    changer.stop ();
    NBM_MUST_END (ended, b);
    QVERIFY2 (changes > 0, "nessun cambio di modo durante la decodifica");
    QCOMPARE (two[0], one[0]);
    QTRY_VERIFY_WITH_TIMEOUT (!b->nbmThreadBusy () && b->nbmLiveThreads () == 0, 10000);
    QVERIFY2 (!changedUnder, "il modo e' cambiato sotto il thread");
    b->nbmApplyNextMode ();
    QCOMPARE (b->nbmMode (), asked);
    b->setMode (11);   // a thread fermo il cambio e' immediato, e non resta niente in attesa
    b->nbmApplyNextMode ();
    QCOMPARE (b->nbmMode (), 11);
  }

  // memoria finita (o altro errore) nel thread di decodifica: prima l'eccezione usciva dal thread e chiudeva il programma.
  // Il periodo dopo deve dare tutte le sue righe. atTimer: l'errore arriva a righe gia' mostrate, prima che l'elenco dei
  // doppioni si svuoti (terza revisione: il periodo dopo le scartava tutte come doppie)
  void errorInTheDecodeThreadLosesOnlyThePeriod_data ()
  {
    QTest::addColumn<bool> ("atTimer");
    QTest::newRow ("alla fine") << false;
    QTest::newRow ("con le righe gia' mostrate") << true;
  }

  void errorInTheDecodeThreadLosesOnlyThePeriod ()
  {
    QFETCH (bool, atTimer);
    auto a = makeFt8 ();
    bool ended = false;
    auto const one = decodeTogether ({a.get ()}, raw_, QStringLiteral ("133430"), ended);
    NBM_MUST_END (ended, a);
    QVERIFY (!one[0].isEmpty ());
    QTRY_VERIFY_WITH_TIMEOUT (!a->nbmThreadBusy () && a->nbmLiveThreads () == 0, 10000);

    std::atomic<int> thrown {0};
    auto * const gui = QThread::currentThread ();
    // senza oggetto di contesto la funzione gira nel thread che emette: quello di decodifica
    auto const once = [&thrown, gui] {
        if (QThread::currentThread () != gui && thrown.fetch_add (1) == 0) throw std::bad_alloc {};
      };
    auto const c = atTimer
      ? connect (a.get (), &DecoderMs::EmitTimeElapsed, [once] (float) {once ();})
      : connect (a.get (), &DecoderMs::EmitDecodeInProgresPskRep, [once] (bool on) {if (!on) once ();});
    decodeTogether ({a.get ()}, raw_, QStringLiteral ("133445"), ended);
    NBM_MUST_END (ended, a);
    QVERIFY (thrown.load () > 0);
    QTRY_VERIFY_WITH_TIMEOUT (!a->nbmThreadBusy () && a->nbmLiveThreads () == 0, 10000);
    disconnect (c);
    // il decoder serve ancora
    auto const again = decodeTogether ({a.get ()}, raw_, QStringLiteral ("133500"), ended);
    NBM_MUST_END (ended, a);
    QCOMPARE (again[0], one[0]);
    QTRY_VERIFY_WITH_TIMEOUT (!a->nbmThreadBusy () && a->nbmLiveThreads () == 0, 10000);
  }

  // tabella dei nominativi abbreviati: due thread che salvano e leggono migliaia di nominativi diversi. Senza lucchetto
  // lo stesso posto riceveva due QString insieme (memoria liberata due volte)
  void callsignTableStandsTwoThreads ()
  {
    int const kTokens = 2063592;   // NTOKENS di unpack28: da li' partono i codici a 22 bit
    PackUnpackMsg77 a;
    PackUnpackMsg77 b;
    a.initPackUnpack77 (true);
    b.initPackUnpack77 (true);
    // nominativi con codici a 22 bit tutti diversi, preparati qui in un thread solo
    std::vector<std::pair<QString, int>> calls;
    QSet<int> seen;
    for (int i = 0; calls.size () < 20000u; ++i)
      {
        QString call = QStringLiteral ("PJ");
        for (int k = 0, v = i; k < 4; ++k, v /= 26) call += QChar {char ('A' + v % 26)};
        call += QStringLiteral ("/IC8");
        int n10 = 0, n12 = 0, n22 = 0;
        a.save_hash_call (call + QStringLiteral ("             "), n10, n12, n22);
        if (seen.contains (n22)) continue;
        seen.insert (n22);
        calls.emplace_back (call, n22);
      }
    // anche i nominativi scartati qui sopra (codice doppio) sono finiti nella tabella: la si riempie di nuovo (600 posti,
    // piu' di due giri) solo con quelli buoni, se no un «sbagliato» potrebbe venire dalla preparazione e non dai thread
    for (size_t i = 0; i < 1300; ++i)
      {
        int n10 = 0, n12 = 0, n22 = 0;
        a.save_hash_call (calls[i].first + QStringLiteral ("             "), n10, n12, n22);
      }
    std::atomic<int> wrong {0};
    std::atomic<int> resolved {0};
    auto const work = [&calls, &wrong, &resolved] (PackUnpackMsg77 * p, size_t first) {
        for (int round = 0; round < 4; ++round)
          for (size_t i = first; i < calls.size (); i += 2)
            {
              int n10 = 0, n12 = 0, n22 = 0;
              p->save_hash_call (calls[i].first + QStringLiteral ("             "), n10, n12, n22);
              QString text;
              bool ok = false;
              p->unpack28 (kTokens + n22, text, ok);
              // l'altro thread puo' aver gia' riusato quel posto: allora <...>, mai un altro nominativo
              if (text == QLatin1Char {'<'} + calls[i].first + QLatin1Char {'>'}) ++resolved;
              else if (text != QLatin1String ("<...>")) ++wrong;
            }
      };
    std::thread one {work, &a, size_t (0)};
    std::thread two {work, &b, size_t (1)};
    one.join ();
    two.join ();
    QCOMPARE (wrong.load (), 0);
    QVERIFY2 (resolved.load () > 1000, qPrintable (QString::number (resolved.load ())));
  }
};

QTEST_GUILESS_MAIN (TestNbmMshvThreads)

#include "test_nbm_mshv_threads.moc"
