// IC8TEM-Claude (20/12, voce 550, G1): l'onda TX (nbm_foxwave, 57,7 MB) con l'allocatore «pigro» della GUI impegna solo
// i pezzi da 1 MB che si scrivono o si leggono. Prima la calloc impegnava tutta l'area al primo TX: nei registri di
// IC8TEM +52-57 MB di memoria impegnata della GUI, mai restituiti. L'onda prodotta deve restare identica byte per byte.
#include <QtTest>
#include <cstring>
#include <vector>

#include "wsjtx_config.h"
#include "commons.h"
#include "NbmLazyAlloc.hpp"
#include "widgets/itoneAndicw.h"

#ifdef _WIN32
#include <windows.h>
#include <psapi.h>
#endif

extern "C" {
  void genft8_ (char * msg, int * i3, int * n3, char * msgsent, char ft8msgbits[],
                int itone[], fortran_charlen_t, fortran_charlen_t);
  void gen_ft8wave_ (int itone[], int * nsym, int * nsps, float * bt, float * fsample, float * f0,
                     float xjunk[], float wave[], int * icmplx, int * nwave);
  void gen_ft4wave_ (int itone[], int * nsym, int * nsps, float * fsample, float * f0,
                     float xjunk[], float wave[], int * icmplx, int * nwave);
}

namespace
{
  constexpr std::size_t kMB = 1u << 20;

  // memoria impegnata (privata) del processo in MB; 0 fuori da Windows
  double commitMB ()
  {
#ifdef _WIN32
    PROCESS_MEMORY_COUNTERS_EX pmc {};
    pmc.cb = sizeof pmc;
    if (GetProcessMemoryInfo (GetCurrentProcess (), reinterpret_cast<PROCESS_MEMORY_COUNTERS *> (&pmc), sizeof pmc))
      return pmc.PrivateUsage / double (kMB);
#endif
    return 0;
  }

  // come MainWindow per FT8 (mainwindow.cpp, «int nsym=79; int nsps=4*1920»)
  void ft8Wave (int * tones, float * wave)
  {
    int nsym = 79, nsps = 4 * 1920, icmplx = 0, nwave = nsym * nsps;
    float fsample = 48000.f, bt = 2.f, f0 = 1500.f;
    gen_ft8wave_ (tones, &nsym, &nsps, &bt, &fsample, &f0, wave, wave, &icmplx, &nwave);
  }

  void ft4Wave (int * tones, float * wave)
  {
    int nsym = 103, nsps = 4 * 576, icmplx = 0, nwave = (nsym + 2) * nsps;
    float fsample = 48000.f, f0 = 1200.f;
    gen_ft4wave_ (tones, &nsym, &nsps, &fsample, &f0, wave, wave, &icmplx, &nwave);
  }
}

class TestNbmFoxwaveLazy : public QObject
{
  Q_OBJECT
private slots:
  void initTestCase ()
  {
    QVERIFY (nbm_foxwave_if_allocated () == nullptr);   // nessuno l'ha ancora chiesta
    nbm_foxwave_set_allocator (&nbm::lazy_zero_alloc_or_null);   // come la GUI (mainwindow.cpp)
  }

  // FT8: stessa onda di un buffer normale, ma impegnati solo i pezzi scritti
  void ft8WaveSameBytesFewMegabytes ()
  {
    char msg[38] = "CQ IC8TEM JN70                       ";
    char sent[38] {};
    char bits[77] {};
    int tones[MAX_NUM_SYMBOLS] {};
    int i3 = 0, n3 = 0;
    genft8_ (msg, &i3, &n3, sent, bits, tones, 37, 37);

    double const before = commitMB ();
    float * w = nbm_foxwave ();
    QVERIFY (w != nullptr);
    ft8Wave (tones, w);
    double const after = commitMB ();
#ifdef _WIN32
    std::size_t const used = nbm::lazy_committed_bytes (w);
    qInfo ("FT8: area %zu MB, impegnati %zu MB; impegnata del processo %.1f -> %.1f MB (+%.1f)",
           std::size_t (NBM_FOXWAVE_N) * sizeof (float) / kMB, used / kMB, before, after, after - before);
    QVERIFY (used > 0);
    QVERIFY (used <= 3 * kMB);          // 79*7680 float = 2,3 MB scritti; prima calloc: 57,7 MB
    QVERIFY (after - before < 10.0);    // prima +57,7 MB
#endif
    std::vector<float> ref (std::size_t (79) * 4 * 1920 + 4096, 0.f);
    ft8Wave (tones, ref.data ());
    QCOMPARE (std::memcmp (w, ref.data (), ref.size () * sizeof (float)), 0);
  }

  // FT4 dopo FT8 sulla stessa area, poi lettura come il Modulator oltre la parte scritta: zeri, nessun crash
  void ft4AfterFt8AndReadBeyond ()
  {
    int tones[MAX_NUM_SYMBOLS] {};
    for (int i = 0; i < 103; ++i) tones[i] = i % 4;
    float * w = nbm_foxwave ();
    std::vector<float> ref (std::size_t (105) * 4 * 576, 0.f);
    ft4Wave (tones, ref.data ());
    std::fill_n (w, std::size_t (79) * 4 * 1920 + 4096, 0.f);   // come prima di un nuovo TX
    ft4Wave (tones, w);
    QCOMPARE (std::memcmp (w, ref.data (), ref.size () * sizeof (float)), 0);
    QCOMPARE (w[std::size_t (NBM_FOXWAVE_N) - 1], 0.f);         // ultimo campione: il gestore impegna 1 MB
    QCOMPARE (w[std::size_t (NBM_FOXWAVE_N) / 2], 0.f);
#ifdef _WIN32
    QVERIFY (nbm::lazy_committed_bytes (w) <= 6 * kMB);
#endif
  }

  // clearSuperFoxPreparedTx: lazy_zero azzera senza impegnare l'area intera (memset la impegnava tutta)
  void lazyZeroKeepsCommitLow ()
  {
    float * w = nbm_foxwave ();
    w[1000] = 0.5f;
#ifdef _WIN32
    std::size_t const used = nbm::lazy_committed_bytes (w);
#endif
    nbm::lazy_zero (w, std::size_t (NBM_FOXWAVE_N) * sizeof (float));
    QCOMPARE (w[1000], 0.f);
#ifdef _WIN32
    QCOMPARE (nbm::lazy_committed_bytes (w), used);
#endif
  }

  // il Fox scrive tutta l'area (foxgen: wave=0.): deve funzionare anche cosi', a pezzi
  void wholeAreaWritable ()
  {
    float * w = nbm_foxwave ();
    std::memset (w, 0, std::size_t (NBM_FOXWAVE_N) * sizeof (float));
    w[std::size_t (NBM_FOXWAVE_N) - 1] = 1.f;
    QCOMPARE (w[std::size_t (NBM_FOXWAVE_N) - 1], 1.f);
#ifdef _WIN32
    QVERIFY (nbm::lazy_committed_bytes (w) >= std::size_t (NBM_FOXWAVE_N) * sizeof (float));
#endif
  }
};

QTEST_GUILESS_MAIN (TestNbmFoxwaveLazy)
#include "test_nbm_foxwave_lazy.moc"
