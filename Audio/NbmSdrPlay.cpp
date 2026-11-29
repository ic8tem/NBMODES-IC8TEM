// SPDX-License-Identifier: GPL-3.0-or-later
// NBMODES-IC8TEM (S1): motore SDRplay (API 3.x caricata a runtime; l'API non e' inclusa
// nell'installer: si installa dal sito SDRplay). Implementazione in corso per giovedi' 3/12.
#include "Audio/NbmSdrInput.hpp"

namespace nbm
{
  namespace
  {
    class SdrplayBackend final : public IqBackend
    {
    public:
      QString name () const override {return "sdrplay";}
      double sampleRate () const override {return 0;}
      double centerHz () const override {return 0;}
      bool open (QVariantMap const&, QString * error) override
      {
        if (error) *error = "motore SDRplay non ancora pronto (consegna di giovedi' 3/12)";
        return false;
      }
      void close () override {}
    };
  }
  std::unique_ptr<IqBackend> makeSdrplayBackend () {return std::unique_ptr<IqBackend> {new SdrplayBackend};}
}
