// SPDX-License-Identifier: GPL-3.0-or-later
// NBMODES-IC8TEM (S5): motore ExtIO (Windows). Carica una DLL ExtIO_*.dll (HDSDR/Winrad), anche
// quella dell'IC-7610 per l'uscita I/Q sulla porta USB 2 (DLL Icom, non inclusa nell'installer).
// Formati I/Q gestiti: 16, 24 e 32 bit interi, 32 bit float.
#include "Audio/NbmSdrInput.hpp"
#include "Audio/NbmPeMachine.hpp"

#if defined (Q_OS_WIN)
#include <QFile>
#include <QCoreApplication>
#include <QLibrary>
#include <cstring>
#include <QMutex>
#include <atomic>
#include <cstdint>
#include <vector>
#include <windows.h>
#include "Logger.hpp"
#include "qt_helpers.hpp"

namespace nbm
{
  namespace
  {
    using InitHW_t = bool (__stdcall *) (char *, char *, int &);
    using OpenHW_t = bool (__stdcall *) ();
    using StartHW_t = int (__stdcall *) (long);
    using StartHW64_t = int (__stdcall *) (int64_t);
    using StopHW_t = void (__stdcall *) ();
    using CloseHW_t = void (__stdcall *) ();
    using SetHWLO_t = int (__stdcall *) (long);
    using SetHWLO64_t = int64_t (__stdcall *) (int64_t);
    using GetHWSR_t = long (__stdcall *) ();
    // IC8TEM-Claude (17/12, voce 461): le funzioni della DLL sono __stdcall, ma la callback no: e' cdecl
    // (pfnExtIOCallback senza convenzione). Verificato sulla ExtIO_SDRplay_RSP1A.dll a 32 bit: dopo ogni chiamata
    // alla callback c'e' add esp,0x10. Con __stdcall la build a 32 bit toglieva due volte i 16 byte; a 64 bit e' uguale.
    using Callback_t = int (*) (int, int, float, void *);
    using SetCallback_t = void (__stdcall *) (Callback_t);
    using ShowGUI_t = void (__stdcall *) ();

    class ExtIoBackend;
    std::atomic<ExtIoBackend *> g_active {nullptr};   // l'API ExtIO ha una sola callback globale

    class ExtIoBackend final : public IqBackend
    {
    public:
      ~ExtIoBackend () override {close ();}
      QString name () const override {return "extio";}
      double sampleRate () const override {return rate_;}
      double centerHz () const override {return center_;}

      bool open (QVariantMap const& config, QString * error) override
      {
        // IC8TEM-Claude (16/12, voce 381 seguito, IC8TEM: «fai partire altre sessioni che sono ferme»): messaggi d'errore del
        // motore in inglese con la traduzione italiana (prima solo italiano anche con l'interfaccia in inglese); si vedono nel
        // riquadro «Errore della sorgente SDR» (voce 381)
        auto fail = [&] (QString const& e) {if (error) *error = e; lib_.unload (); return false;};
        // le ExtIO per HDSDR sono quasi tutte a 32 bit: NBMODES a 64 bit non puo' caricarle, quello a 32 bit si'.
        // IC8TEM-Claude (17/12, voce 461): si rifiuta solo la DLL di architettura diversa dall'eseguibile (prima si
        // rifiutavano le DLL a 32 bit anche nella build a 32 bit)
        {
          QFile f {config.value ("device").toString ()};
          if (f.open (QIODevice::ReadOnly))
            {
              quint16 const machine = peMachine (f.read (4096));
              if (machine && machine != peMachineOfThisBuild ())
                {
                  if (machine == PeMachineI386)
                    return fail (QCoreApplication::translate ("nbm::SdrAudioInput", "this ExtIO DLL is 32-bit and NBMODES is 64-bit: it cannot be loaded (for the IC-7610 choose \"IC-7610 direct\"; a 32-bit bridge is planned for the others)"));
                  if (machine == PeMachineAmd64)
                    return fail (QCoreApplication::translate ("nbm::SdrAudioInput", "this ExtIO DLL is 64-bit and this NBMODES is 32-bit: it cannot be loaded (use the 64-bit NBMODES)"));
                  return fail (QCoreApplication::translate ("nbm::SdrAudioInput", "this ExtIO DLL is for another processor (PE machine 0x%1): it cannot be loaded").arg (machine, 0, 16));
                }
            }
        }
        lib_.setFileName (config.value ("device").toString ());
        if (!lib_.load ()) return fail (QCoreApplication::translate ("nbm::SdrAudioInput", "ExtIO DLL not loaded: %1").arg (lib_.errorString ()));
        auto sym = [&] (char const * n) {return lib_.resolve (n);};
        initHW_ = reinterpret_cast<InitHW_t> (sym ("InitHW"));
        openHW_ = reinterpret_cast<OpenHW_t> (sym ("OpenHW"));
        startHW_ = reinterpret_cast<StartHW_t> (sym ("StartHW"));
        startHW64_ = reinterpret_cast<StartHW64_t> (sym ("StartHW64"));
        stopHW_ = reinterpret_cast<StopHW_t> (sym ("StopHW"));
        closeHW_ = reinterpret_cast<CloseHW_t> (sym ("CloseHW"));
        setHWLO_ = reinterpret_cast<SetHWLO_t> (sym ("SetHWLO"));
        setHWLO64_ = reinterpret_cast<SetHWLO64_t> (sym ("SetHWLO64"));
        getHWSR_ = reinterpret_cast<GetHWSR_t> (sym ("GetHWSR"));
        auto const setCallback = reinterpret_cast<SetCallback_t> (sym ("SetCallback"));
        if (!initHW_ || !openHW_ || !(startHW_ || startHW64_) || !stopHW_ || !closeHW_ || !setCallback)
          return fail (QCoreApplication::translate ("nbm::SdrAudioInput", "the DLL is not a complete ExtIO (InitHW/OpenHW/StartHW/StopHW/CloseHW/SetCallback)"));
        char hwName[256] {}, hwModel[256] {};
        int type = 0;
        if (!initHW_ (hwName, hwModel, type)) return fail (QCoreApplication::translate ("nbm::SdrAudioInput", "InitHW: device not found"));
        type_ = type;
        if (type_ != 3 && type_ != 5 && type_ != 6 && type_ != 7)
          return fail (QCoreApplication::translate ("nbm::SdrAudioInput", "ExtIO I/Q format %1 not supported").arg (type_));
        setCallback (&ExtIoBackend::callback);
        if (!openHW_ ()) return fail (QCoreApplication::translate ("nbm::SdrAudioInput", "OpenHW: opening failed"));
        center_ = config.value ("centerHz").toDouble ();
        g_active = this;
        int const n = startHW64_ ? startHW64_ (int64_t (center_)) : startHW_ (long (center_));
        if (n <= 0)
          {
            g_active = nullptr;
            closeHW_ ();
            return fail (QCoreApplication::translate ("nbm::SdrAudioInput", "StartHW: stream not started"));
          }
        blockPairs_ = n;
        rate_ = getHWSR_ ? double (getHWSR_ ()) : config.value ("rate", 192000).toDouble ();
        opened_ = true;
        LOG_INFO ("ExtIO: " << hwName << " " << hwModel << ", formato " << type_ << ", "
                  << rate_ << " S/s, blocchi " << blockPairs_);
        return true;
      }

      void close () override
      {
        if (!opened_) return;
        stopHW_ ();
        g_active = nullptr;
        closeHW_ ();
        opened_ = false;
        lib_.unload ();
      }

      bool setCenterHz (double hz) override
      {
        if (!opened_) return false;
        if (setHWLO64_) setHWLO64_ (int64_t (hz));
        else if (setHWLO_) setHWLO_ (long (hz));
        else return false;
        center_ = hz;
        return true;
      }

    private:
      static int callback (int cnt, int status, float, void * data)   // cdecl, vedi Callback_t
      {
        auto * self = g_active.load ();
        if (!self) return 0;
        if (cnt < 0)
          {
            if (status == 100 && self->getHWSR_) self->rate_ = double (self->getHWSR_ ());   // cambio di campionamento
            return 0;
          }
        int const n = cnt > 0 ? cnt : self->blockPairs_;
        auto& buf = self->buf_;
        buf.resize (n);
        switch (self->type_)
          {
          case 3: {auto const * s = static_cast<int16_t const *> (data);
              for (int i = 0; i < n; ++i) buf[i] = {s[2*i] / 32768.f, s[2*i+1] / 32768.f};} break;
          case 5: {auto const * b = static_cast<uint8_t const *> (data);
              auto s24 = [] (uint8_t const * p) {return int32_t (uint32_t (p[0]) << 8 | uint32_t (p[1]) << 16 | uint32_t (p[2]) << 24) >> 8;};
              for (int i = 0; i < n; ++i) buf[i] = {s24 (b + 6*i) / 8388608.f, s24 (b + 6*i + 3) / 8388608.f};} break;
          case 6: {auto const * s = static_cast<int32_t const *> (data);
              for (int i = 0; i < n; ++i) buf[i] = {s[2*i] / 2147483648.f, s[2*i+1] / 2147483648.f};} break;
          case 7: {auto const * s = static_cast<float const *> (data);
              for (int i = 0; i < n; ++i) buf[i] = {s[2*i], s[2*i+1]};} break;
          }
        if (self->onSamples) self->onSamples (buf.data (), n);
        return 0;
      }

      QLibrary lib_;
      InitHW_t initHW_ {}; OpenHW_t openHW_ {}; StartHW_t startHW_ {}; StartHW64_t startHW64_ {};
      StopHW_t stopHW_ {}; CloseHW_t closeHW_ {}; SetHWLO_t setHWLO_ {}; SetHWLO64_t setHWLO64_ {};
      GetHWSR_t getHWSR_ {};
      int type_ {0}, blockPairs_ {0};
      double rate_ {0}, center_ {0};
      bool opened_ {false};
      std::vector<std::complex<float>> buf_;
    };
  }

  std::unique_ptr<IqBackend> makeExtIoBackend () {return std::unique_ptr<IqBackend> {new ExtIoBackend};}
}
#endif
