// NBMODES-IC8TEM voce 89: campionatore di pile per un thread di un processo (solo lettura, niente simboli PDB).
// Sospende il thread ogni N ms, legge il contesto e risale la pila con StackWalk64 (.pdata x64 dei moduli),
// stampa gli indirizzi come modulo+RVA; i nomi li mette poi addr2line (DWARF dei binari MinGW).
// Uso: campiona <pid> <tid> <secondi> <ms> > campioni.txt
#include <windows.h>
#include <dbghelp.h>
#include <psapi.h>
#include <cstdio>
#include <cstdlib>
#include <map>
#include <string>
#include <vector>

int main (int argc, char ** argv)
{
  if (argc < 5) { std::fprintf (stderr, "uso: campiona pid tid secondi ms\n"); return 2; }
  DWORD pid = std::strtoul (argv[1], nullptr, 10), tid = std::strtoul (argv[2], nullptr, 10);
  int secs = std::atoi (argv[3]), ms = std::atoi (argv[4]);
  HANDLE proc = OpenProcess (PROCESS_QUERY_INFORMATION | PROCESS_VM_READ, FALSE, pid);
  HANDLE th = OpenThread (THREAD_SUSPEND_RESUME | THREAD_GET_CONTEXT | THREAD_QUERY_INFORMATION, FALSE, tid);
  if (!proc || !th) { std::fprintf (stderr, "OpenProcess/OpenThread: %lu\n", GetLastError ()); return 1; }
  SymSetOptions (SYMOPT_DEFERRED_LOADS);
  SymInitialize (proc, nullptr, TRUE);
  // moduli: base -> nome
  std::map<DWORD64, std::pair<DWORD64, std::string>> mods;
  {
    HMODULE hm[1024]; DWORD need = 0;
    EnumProcessModulesEx (proc, hm, sizeof hm, &need, LIST_MODULES_ALL);
    for (DWORD i = 0; i < need / sizeof (HMODULE); ++i)
      {
        MODULEINFO mi; char name[MAX_PATH];
        GetModuleInformation (proc, hm[i], &mi, sizeof mi);
        GetModuleFileNameExA (proc, hm[i], name, MAX_PATH);
        mods[DWORD64 (mi.lpBaseOfDll)] = {mi.SizeOfImage, name};
      }
  }
  auto where = [&] (DWORD64 a) -> std::string {
    auto it = mods.upper_bound (a);
    if (it == mods.begin ()) return "?";
    --it;
    if (a >= it->first + it->second.first) return "?";
    auto n = it->second.second; auto s = n.find_last_of ("\\/");
    char buf[64]; std::snprintf (buf, sizeof buf, "+0x%llx", (unsigned long long) (a - it->first));
    return n.substr (s + 1) + buf;
  };
  int n = secs * 1000 / ms, ok = 0, idle = 0;
  for (int i = 0; i < n; ++i)
    {
      Sleep (ms);
      // contato solo se il thread sta usando CPU (non fermo in attesa): confronto dei tempi
      if (SuspendThread (th) == DWORD (-1)) break;
      CONTEXT c {}; c.ContextFlags = CONTEXT_FULL;
      if (GetThreadContext (th, &c))
        {
          STACKFRAME64 f {};
          f.AddrPC.Offset = c.Rip; f.AddrPC.Mode = AddrModeFlat;
          f.AddrFrame.Offset = c.Rbp; f.AddrFrame.Mode = AddrModeFlat;
          f.AddrStack.Offset = c.Rsp; f.AddrStack.Mode = AddrModeFlat;
          std::vector<DWORD64> pcs;
          for (int d = 0; d < 64; ++d)
            {
              if (!StackWalk64 (IMAGE_FILE_MACHINE_AMD64, proc, th, &f, &c, nullptr, SymFunctionTableAccess64, SymGetModuleBase64, nullptr)) break;
              if (!f.AddrPC.Offset) break;
              pcs.push_back (f.AddrPC.Offset);
            }
          std::printf ("S");
          for (auto pc : pcs) std::printf (" %s", where (pc).c_str ());
          std::printf ("\n");
          ++ok;
        }
      ResumeThread (th);
    }
  std::fprintf (stderr, "campioni %d (inattivi %d)\n", ok, idle);
  return 0;
}
