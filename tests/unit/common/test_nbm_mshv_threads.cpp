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
//  - (23/12, voce 713, Mac di IK0LYL) se il sistema rifiuta la pila grande si perde il periodo, non NBMODES: riga nel
//    registro, motore di nuovo libero, periodo dopo intero;
//  - pila usata davvero dal thread di decodifica in FT8, FT4 e ISCAT (la catena piu' lunga), misurata sul thread vero.
// Una decodifica oltre il limite fa fallire la prova in chiaro: l'oggetto resta in memoria (il suo thread e' vivo).
#include <QtTest>
#include <QElapsedTimer>
#include <QEventLoop>
#include <QFile>
#include <QSet>
#include <QSignalSpy>
#include <QThread>
#include <QTimer>
#include <atomic>
#include <cerrno>
#include <cstdint>
#include <cstring>
#include <memory>
#include <new>
#include <pthread.h>
#include <thread>
#include <utility>
#include <vector>
#include "HvDecoderMs/decoderms.h"
#include "lib/nbm_thread_stack.h"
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

  std::unique_ptr<DecoderMs> makeDecoder (int mode)
  {
    DecoderMs::nbm_lazy_subdecoders = true;   // come nbm::MshvEngine::ensure
    std::unique_ptr<DecoderMs> d {new DecoderMs {""}};
    d->setMode (mode);                         // numeri di MSHV, come mshvModeId in widgets/NbmMshvEngine.cpp
    return d;
  }

  std::unique_ptr<DecoderMs> makeFt8 () {return makeDecoder (11);}

  // voce 783: riempie di un byte la pila sotto chi chiama, dove poi lavora il costruttore del decoder
  void __attribute__ ((noinline)) dirtyStack (unsigned char value)
  {
    volatile unsigned char buf[size_t {1} << 20];
    for (size_t i = sizeof buf; i-- > 0;) buf[i] = value;
  }

  // voce 713: al posto di DecoderMs::nbm_create_thread, rimesso com'era alla fine della prova
  struct CreateThreadGuard
  {
    decltype (DecoderMs::nbm_create_thread) const create {DecoderMs::nbm_create_thread};
    decltype (DecoderMs::nbm_log) const log {DecoderMs::nbm_log};
    ~CreateThreadGuard () {DecoderMs::nbm_create_thread = create; DecoderMs::nbm_log = log;}
  };

  QStringList g_log;                 // scritta solo dal thread della prova
  std::atomic<int> g_refused {0};
  int refuseThread (pthread_t *, void * (*) (void *), void *) {++g_refused; return EAGAIN;}

  // Pila usata davvero: il thread la riempie di un valore noto fino a 6 MB sotto, poi decodifica; alla sua fine (il
  // distruttore della chiave gira nel thread, dopo pthread_exit) si cerca dal basso il primo byte cambiato.
  size_t const kPaintBytes = size_t {6} << 20;
  unsigned char const kPaint = 0xA5;
  pthread_key_t g_paintKey;
  void * (*g_body) (void *) = nullptr;
  std::atomic<uintptr_t> g_top {0};
  std::atomic<uintptr_t> g_low {0};
  std::atomic<size_t> g_used {0};    // byte usati, 0 = non misurata
  std::atomic<size_t> g_size {0};    // pila data dal sistema al thread, 0 = non si sa (Windows)

  size_t threadStackSize ()
  {
#if defined (__APPLE__)
    return pthread_get_stacksize_np (pthread_self ());
#elif defined (__linux__)
    pthread_attr_t a;
    size_t s = 0;
    if (pthread_getattr_np (pthread_self (), &a) == 0)
      {
        pthread_attr_getstacksize (&a, &s);
        pthread_attr_destroy (&a);
      }
    return s;
#else
    return 0;   // quella dell'eseguibile, qui linkato con 16 MB come wsjtx
#endif
  }

  void __attribute__ ((noinline)) paintStack ()
  {
    volatile unsigned char buf[kPaintBytes];
    for (size_t i = kPaintBytes; i-- > 0;) buf[i] = kPaint;
    g_low.store (reinterpret_cast<uintptr_t> (&buf[0]));
  }

  void measureStack (void *)
  {
    auto const low = g_low.load ();
    if (!low) return;
    auto const * p = reinterpret_cast<unsigned char const volatile *> (low);
    size_t i = 0;
    while (i < kPaintBytes && p[i] == kPaint) ++i;
    g_used.store (size_t (g_top.load () - low) - i);
  }

  void * paintedBody (void * arg)
  {
    unsigned char here = 0;
    g_top.store (reinterpret_cast<uintptr_t> (&here));
    g_size.store (threadStackSize ());
    g_low.store (0);
    pthread_setspecific (g_paintKey, &g_top);   // non nullo: alla fine del thread gira measureStack
    // con la pila di serie del Mac riempire 6 MB farebbe cadere la prova prima ancora della decodifica
    if (!g_size.load () || g_size.load () >= NBM_THREAD_STACK_BYTES) paintStack ();
    return g_body (arg);
  }

  int createPainted (pthread_t * t, void * (*fn) (void *), void * arg)
  {
    g_body = fn;
    return nbm_pthread_create (t, paintedBody, arg);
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
    QCOMPARE (pthread_key_create (&g_paintKey, measureStack), 0);
  }

  void plannerMutexIsShared ()
  {
    auto& m = nbm_mshv_fftw_plan_mutex ();
    QCOMPARE (&m, &nbm_mshv_fftw_plan_mutex ());
    QVERIFY (m.try_lock ());
    m.unlock ();
  }

  // IC8TEM-Claude (25/12, voce 783, prove di Linux della 1.15.0): il filtro che toglie i segnali gia' letti si calcola nel
  // costruttore, e una cella della finestra restava com'era in memoria: con 0xFE (numeri enormi) si perdeva una riga
  void decoderDoesNotDependOnOldStack ()
  {
    QSet<QString> lines[2];
    int k = 0;
    for (unsigned char const value : {0x00, 0xFE})
      {
        bool ended = false;
        dirtyStack (value);
        auto d = makeFt8 ();
        lines[k++] = decodeTogether ({d.get ()}, raw_, QStringLiteral ("133430"), ended)[0];
        NBM_MUST_END (ended, d);
        QTRY_VERIFY_WITH_TIMEOUT (!d->nbmThreadBusy () && d->nbmLiveThreads () == 0, 10000);
      }
    QVERIFY (!lines[0].isEmpty ());
    QCOMPARE (lines[1], lines[0]);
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
    QVERIFY (a->nbmPeriodLost ());   // voce 713
    QTRY_VERIFY_WITH_TIMEOUT (!a->nbmThreadBusy () && a->nbmLiveThreads () == 0, 10000);
    disconnect (c);
    // il decoder serve ancora
    auto const again = decodeTogether ({a.get ()}, raw_, QStringLiteral ("133500"), ended);
    NBM_MUST_END (ended, a);
    QCOMPARE (again[0], one[0]);
    QTRY_VERIFY_WITH_TIMEOUT (!a->nbmThreadBusy () && a->nbmLiveThreads () == 0, 10000);
  }

  // voce 713, il caso: IK0LYL, 22/12 22:20:34, MSHV con 512K di pila. Con 16 MB non cade, ma se il sistema li rifiutava il
  // thread nasceva lo stesso con 512K. Ora non nasce: qui il rifiuto e' finto, il resto e' il decoder vero.
  void refusedThreadLosesOnlyThePeriod_data ()
  {
    QTest::addColumn<int> ("threads");
    QTest::newRow ("un thread, come NBMODES") << 1;
    QTest::newRow ("tre thread") << 3;   // SetThrLevel: oggi non lo chiama nessuno
  }

  void refusedThreadLosesOnlyThePeriod ()
  {
    QFETCH (int, threads);
    CreateThreadGuard guard;
    auto a = makeFt8 ();
    a->SetThrLevel (threads);
    g_log.clear ();
    g_refused = 0;
    DecoderMs::nbm_log = [] (QString const& l) {g_log << l;};
    DecoderMs::nbm_create_thread = refuseThread;
    QSignalSpy progress {a.get (), &DecoderMs::EmitDecodeInProgresPskRep};
    bool ended = false;
    auto const none = decodeTogether ({a.get ()}, raw_, QStringLiteral ("133430"), ended);
    NBM_MUST_END (ended, a);
    QCOMPARE (g_refused.load (), threads);
    QVERIFY (a->nbmPeriodLost ());   // «niente righe» qui non vuol dire «niente segnali»
    QVERIFY (none[0].isEmpty ());
    QVERIFY (!a->nbmThreadBusy ());
    QCOMPARE (a->nbmLiveThreads (), 0);
    QVERIFY (!progress.isEmpty ());
    QCOMPARE (progress.last ().at (0).toBool (), false);
    auto const lines = g_log.filter (QStringLiteral ("periodo saltato"));
    QCOMPARE (lines.size (), 1);
    QVERIFY2 (lines[0].contains (QString::number (EAGAIN)), qPrintable (lines[0]));

    // il sistema torna a dare i thread: periodo dopo intero, e il suo tempo non comprende quello saltato
    DecoderMs::nbm_create_thread = guard.create;
    QTest::qWait (3000);
    float elapsed = -1.f;
    connect (a.get (), &DecoderMs::EmitTimeElapsed, this, [&elapsed] (float s) {elapsed = s;}, Qt::QueuedConnection);
    QElapsedTimer t;
    t.start ();
    auto const next = decodeTogether ({a.get ()}, raw_, QStringLiteral ("133445"), ended);
    float const real = float (t.elapsed ()) * 0.001f;
    NBM_MUST_END (ended, a);
    QVERIFY (!next[0].isEmpty ());
    QVERIFY (!a->nbmPeriodLost ());
    QVERIFY2 (elapsed >= 0.f && elapsed <= real + 0.5f, qPrintable (QStringLiteral ("%1 s, vera %2 s").arg (elapsed).arg (real)));
    QTRY_VERIFY_WITH_TIMEOUT (!a->nbmThreadBusy () && a->nbmLiveThreads () == 0, 10000);
  }

  void realStackUse_data ()
  {
    QTest::addColumn<int> ("mode");
    QTest::addColumn<QString> ("wav");
    QTest::addColumn<int> ("atLeastKb");   // sotto, la misura non vale: il decoder non ha lavorato
    QTest::newRow ("FT8") << 11 << "FT8/210703_133430.wav" << 400;
    QTest::newRow ("FT4") << 13 << "FT4/000000_000002.wav" << 400;
    QTest::newRow ("ISCAT-A") << 4 << "FT8/210703_133430.wav" << 1000;   // il segnale non conta: la pila e' la stessa
  }

  void realStackUse ()
  {
    QFETCH (int, mode);
    QFETCH (QString, wav);
    QFETCH (int, atLeastKb);
    CreateThreadGuard guard;
    auto raw = readWav (QStringLiteral (NBM_SOURCE_DIR "/samples/") + wav);
    QVERIFY (!raw.empty ());
    DecoderMs::nbm_create_thread = createPainted;
    auto d = makeDecoder (mode);
    // due periodi: in FT4 e FT8 il secondo usa anche le righe del primo (passata a7)
    for (auto const * utc : {"133430", "133500"})
      {
        g_used = 0;
        g_size = 0;
        bool ended = false;
        decodeTogether ({d.get ()}, raw, QLatin1String (utc), ended);
        NBM_MUST_END (ended, d);
        QTRY_VERIFY_WITH_TIMEOUT (!d->nbmThreadBusy () && d->nbmLiveThreads () == 0, 10000);
#if defined (__APPLE__) || defined (__linux__)
        QVERIFY2 (g_size.load () >= NBM_THREAD_STACK_BYTES, qPrintable (QString::number (g_size.load ())));
#endif
        QTRY_VERIFY_WITH_TIMEOUT (g_used.load () > 0, 10000);
        auto const used = g_used.load ();
        qInfo ("%s %s: %u KB di pila usati", QTest::currentDataTag (), utc, unsigned (used >> 10));
        QVERIFY2 (used >= size_t (atLeastKb) << 10, qPrintable (QString::number (used)));
        // la pila di serie che accettiamo quando quella grande e' rifiutata deve bastare con 1 MB di margine
        QVERIFY2 (used + (size_t {1} << 20) <= NBM_THREAD_STACK_ENOUGH_BYTES, qPrintable (QString::number (used)));
      }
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
