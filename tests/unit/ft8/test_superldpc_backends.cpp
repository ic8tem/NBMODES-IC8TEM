// IC8TEM-Claude (23/12, voce 744): il backend superldpc per le CPU con AVX2 e quello SSE2 devono dare gli stessi
// bit, con il preset di serie (norder 2) e con quello sensibile (norder 6): i conti veloci non cambiano le decodifiche.
#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <cstring>

#if defined(NBM_SUPERLDPC_X86) && defined(__GNUC__)
extern "C" {
void encode174_91_ (signed char*, signed char*);
void superldpc_simd_set_ft8_mode_c (int);
void superldpc_simd_decode174_91_c (float const*, int, int, int, signed char const*, signed char*, signed char*,
                                    int*, int*, float*);
void superldpc_sse2_set_ft8_mode_c (int);
void superldpc_sse2_decode174_91_c (float const*, int, int, int, signed char const*, signed char*, signed char*,
                                    int*, int*, float*);
}

namespace
{
std::uint32_t g_seme = 744;
std::uint32_t casuale () { g_seme ^= g_seme << 13; g_seme ^= g_seme >> 17; g_seme ^= g_seme << 5; return g_seme; }
// somma di 12 uniformi: rumore quasi gaussiano, uguale su ogni compilatore
float rumore () { float s = -6.f; for (int i = 0; i < 12; ++i) s += (casuale () >> 8) / 16777216.f; return s; }
struct Esito { signed char m[91], cw[174]; int tipo, nh; float d; };
}

int main ()
{
  __builtin_cpu_init ();
  if (!__builtin_cpu_supports ("avx2") || !__builtin_cpu_supports ("fma")) {
    std::puts ("CPU senza AVX2: niente da confrontare");
    return 0;
  }
  superldpc_simd_set_ft8_mode_c (1);
  superldpc_sse2_set_ft8_mode_c (1);
  int giuste = 0, diverse = 0;
  for (int i = 0; i < 600; ++i) {
    signed char msg[77], cw[174], ap[174] = {0};
    float llr[174];
    for (auto& b : msg) b = casuale () >> 31;
    encode174_91_ (msg, cw);
    float const s = i % 3 == 0 ? 0.f : 0.8f + 0.06f * (i % 9);            // un terzo solo rumore, poi deboli e medi
    for (int k = 0; k < 174; ++k) llr[k] = 2.83f * ((cw[k] ? s : -s) + rumore ());
    if (i % 5 == 1) for (int k = 0; k < 29; ++k) { llr[k] = cw[k] ? 30.f : -30.f; ap[k] = 1; }   // bit a priori
    for (int ordine : {2, 6}) {
      Esito a {}, b {};
      superldpc_simd_decode174_91_c (llr, 91, 2, ordine, ap, a.m, a.cw, &a.tipo, &a.nh, &a.d);
      superldpc_sse2_decode174_91_c (llr, 91, 2, ordine, ap, b.m, b.cw, &b.tipo, &b.nh, &b.d);
      if (a.nh != b.nh || a.tipo != b.tipo || a.d != b.d || std::memcmp (a.m, b.m, 91) || std::memcmp (a.cw, b.cw, 174)) {
        ++diverse;
        std::printf ("parola %d, ordine %d: AVX2 %d, SSE2 %d\n", i, ordine, a.nh, b.nh);
      }
      if (a.nh >= 0 && std::equal (msg, msg + 77, a.m)) ++giuste;
    }
  }
  std::printf ("giuste %d, diverse %d\n", giuste, diverse);
  return diverse || giuste < 100;       // con zero decodifiche il confronto non proverebbe niente
}
#else
int main () { std::puts ("superldpc x86 non compilato qui"); return 0; }
#endif
