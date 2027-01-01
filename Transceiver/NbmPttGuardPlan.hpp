// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (1/1/2027, voce 926, IC8TEM: «Sì, nella 1.19»): se NBMODES sparisce mentre trasmette col PTT via CAT, un piccolo
// processo separato (Transceiver/ptt-guard/nbm-ptt-guard.cpp) toglie il PTT. Studio: docs/STUDIO-926-GUARDIANO-PTT.md.
// Qui c'e' solo quello che i due programmi si passano nella memoria condivisa: niente Qt, niente API di Windows.
#ifndef NBM_PTT_GUARD_PLAN_HPP
#define NBM_PTT_GUARD_PLAN_HPP

#include <cstddef>
#include <cstdint>
#include <atomic>
#include <cstring>

namespace nbm
{
  namespace pttguard
  {
    constexpr std::uint32_t kMagic = 0x4E424D47;   // «NBMG»
    constexpr std::uint32_t kVersion = 1;

    enum class Route : std::uint32_t {none, hamlib, serial, tcp};

    // un passo del dialogo: manda send (anche niente), poi aspetta wait per waitMs. Senza wait e' una pausa
    struct Step
    {
      std::uint8_t send[240];
      std::uint8_t wait[48];
      std::uint16_t sendSize;
      std::uint16_t waitSize;
      std::uint32_t waitMs;
      std::uint32_t required;     // se la risposta non arriva: 1 = passo fallito, 0 = si va avanti lo stesso
    };

    // come si toglie il PTT di questa radio. Contiene solo il comando di spegnimento, mai quello di accensione
    struct Plan
    {
      Route route;
      char radio[160];            // chiave della radio, uguale per tutte le copie di NBMODES
      // Hamlib: modello e impostazioni «nome\0valore\0...\0» come le ha messe NBMODES
      std::uint32_t model;
      char conf[1536];
      std::uint32_t confSize;
      // seriale
      char port[64];
      std::uint32_t baud;
      std::uint32_t dataBits;
      std::uint32_t stopBits;
      std::uint32_t flow;         // 0 niente, 1 XonXoff, 2 hardware
      std::uint32_t dtr;
      std::uint32_t rts;
      // rete
      char host[256];
      std::uint32_t tcpPort;
      // dialogo (seriale e rete)
      Step steps[3];
      std::uint32_t stepCount;
      std::uint32_t repeatFrom;   // da quale passo si ripete se la radio non conferma
      std::uint32_t sendAtLeast;  // radio che non risponde al comando: quante volte mandarlo
      // la radio dice da se' che non trasmette: si guarda quale dei due e' arrivato per ultimo prima dell'ultimo passo
      char idle[32];
      char busy[32];
    };

    // memoria condivisa. La scrive solo NBMODES (thread della radio), tranne ready
    struct Shared
    {
      std::uint32_t magic;
      std::uint32_t version;
      std::uint32_t size;
      std::uint32_t parentPid;
      std::uint64_t parentCreated;     // ora di nascita: un PID riusato non e' NBMODES
      volatile long armed;             // 1 = PTT acceso (o non si sa se spento)
      volatile long ready;             // il guardiano sta aspettando
      wchar_t hamlib[520];             // la DLL di Hamlib gia' caricata da NBMODES
      wchar_t log[520];
      Plan plan;
    };

    // nomi degli oggetti di Windows comuni ai due programmi, dopo «Local\»
    constexpr wchar_t const * kInUsePrefix = L"Local\\NBMODES-radio-in-uso-";
    constexpr wchar_t const * kActingPrefix = L"Local\\NBMODES-guardiano-";
    constexpr wchar_t const * kSharedPrefix = L"Local\\NBMODES-ptt-";
    constexpr wchar_t const * kQuitSuffix = L"-fine";

    // il guardiano non resta mai piu' di cosi' dopo la fine di NBMODES
    constexpr unsigned kActionLimitMs = 15000;

    inline bool put (char * to, std::size_t room, char const * from, std::size_t size)
    {
      if (size >= room) return false;
      std::memcpy (to, from, size);
      to[size] = 0;
      return true;
    }

    // falso = non ci sta: la via resta scoperta, mai un comando tagliato
    inline bool addStep (Plan& plan, void const * send, std::size_t sendSize, void const * wait, std::size_t waitSize,
                         unsigned waitMs, bool required)
    {
      if (plan.stepCount >= sizeof plan.steps / sizeof plan.steps[0]) return false;
      auto& s = plan.steps[plan.stepCount];
      if (sendSize > sizeof s.send || waitSize > sizeof s.wait) return false;
      if (sendSize) std::memcpy (s.send, send, sendSize);
      if (waitSize) std::memcpy (s.wait, wait, waitSize);
      s.sendSize = static_cast<std::uint16_t> (sendSize);
      s.waitSize = static_cast<std::uint16_t> (waitSize);
      s.waitMs = waitMs;
      s.required = required;
      ++plan.stepCount;
      return true;
    }

    inline bool addConf (Plan& plan, char const * name, char const * value)
    {
      auto const n = std::strlen (name) + 1, v = std::strlen (value) + 1;
      if (plan.confSize + n + v > sizeof plan.conf) return false;
      std::memcpy (plan.conf + plan.confSize, name, n);
      std::memcpy (plan.conf + plan.confSize + n, value, v);
      plan.confSize += static_cast<std::uint32_t> (n + v);
      return true;
    }

    // NBMODES chiama questi dal thread della radio (TransceiverBase). Senza guardiano (prove, Linux, Mac) e' nullo e non cambia niente
    class Keeper
    {
    public:
      virtual ~Keeper () {}
      // prima di aprire: annuncia la radio e lascia finire un guardiano al lavoro. Rende il gettone per closed: col TCI la
      // chiusura della radio vecchia puo' finire dopo l'apertura della nuova
      virtual unsigned opening (char const * radio) = 0;
      virtual void opened (bool covered) = 0;           // radio aperta: covered = il suo PTT ha bisogno del guardiano
      virtual void closed (unsigned token) = 0;
      virtual void keying (Plan const&) = 0;            // subito prima del PTT acceso
      virtual void released () = 0;                     // subito dopo il PTT spento riuscito
    };
    // PTT acceso, o non si sa se spento. Lo legge anche il gestore dei crash (NbmCrashReport), da un thread qualsiasi
    inline std::atomic<bool>& armed ()
    {
      static std::atomic<bool> value {false};
      return value;
    }

    inline Keeper *& keeper ()
    {
      static Keeper * instance {nullptr};
      return instance;
    }
  }
}

#endif
