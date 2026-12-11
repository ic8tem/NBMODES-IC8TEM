// NBMODES-IC8TEM - schede audio DAX di SmartSDR (FlexRadio), GPLv3
// IC8TEM-Claude (11/12, voce 280, IC8TEM: «Sì, procedi»): le DAX di SmartSDR sono normali schede audio di
// Windows, quindi non si aggiungono voci all'elenco (come fa MSHV con «Flex Native»): si riconoscono, con una
// radio Flex scelta si propongono (non si cambia niente da soli) e si mostra un breve aiuto.
//
// Qui solo le decisioni, senza Windows e senza widget: nome della radio e delle schede -> cosa mostrare.
// Le prova test_nbm_flex_dax. La riga sotto le schede audio e' in Configuration.cpp.
#ifndef NBM_FLEX_DAX_LOGIC_HPP
#define NBM_FLEX_DAX_LOGIC_HPP

#include <QCoreApplication>
#include <QRegularExpression>
#include <QString>
#include <QStringList>

namespace nbm
{
  namespace flex
  {
    // le radio di Hamlib che passano da SmartSDR; PowerSDR/Thetis e SDR-1000 non hanno le DAX
    inline bool isSmartSdrRig (QString const& rig)
    {
      return QStringLiteral ("FlexRadio 6xxx") == rig
        || rig.startsWith (QStringLiteral ("FlexRadio SmartSDR Slice "));
    }

    // canale DAX che si propone per la slice (A = 1 ... H = 8); 0 = la radio non dice la slice
    inline int sliceChannel (QString const& rig)
    {
      static QString const prefix {QStringLiteral ("FlexRadio SmartSDR Slice ")};
      if (!rig.startsWith (prefix) || rig.size () != prefix.size () + 1) return 0;
      int const n {rig.at (prefix.size ()).unicode () - 'A' + 1};
      return n >= 1 && n <= 8 ? n : 0;
    }

    // le schede di riserva e quelle I/Q hanno «DAX» nel nome ma non sono audio della slice (e quelle di
    // riserva finiscono con «(FlexRadio Systems DAX TX)»)
    inline bool isOtherDax (QString const& device)
    {
      static QRegularExpression const re {QStringLiteral ("\\b(RESERVED|IQ|MIC)\\b")
          , QRegularExpression::CaseInsensitiveOption};
      return re.match (device).hasMatch ();
    }

    // «DAX Audio RX 1 (FlexRadio ...)», «DAX RX 1 (...)» -> 1; 0 se non e' una DAX RX audio
    inline int daxRxChannel (QString const& device)
    {
      static QRegularExpression const re {QStringLiteral ("\\bDAX(?:\\s+AUDIO)?\\s+RX\\s*([1-8])\\b")
          , QRegularExpression::CaseInsensitiveOption};
      if (isOtherDax (device)) return 0;
      auto const m = re.match (device);
      return m.hasMatch () ? m.captured (1).toInt () : 0;
    }

    inline bool isDaxTx (QString const& device)
    {
      static QRegularExpression const re {QStringLiteral ("\\bDAX(?:\\s+AUDIO)?\\s+TX\\b")
          , QRegularExpression::CaseInsensitiveOption};
      return !isOtherDax (device) && re.match (device).hasMatch ();
    }

    // ingresso DAX RX del canale chiesto; canale 0 = quello col numero piu' basso
    inline QString findRx (QStringList const& inputs, int channel)
    {
      QString found;
      int best {9};
      for (auto const& device : inputs)
        {
          int const n {daxRxChannel (device)};
          if (!n || (channel && n != channel) || n >= best) continue;
          best = n;
          found = device;
        }
      return found;
    }

    inline QString findTx (QStringList const& outputs)
    {
      for (auto const& device : outputs)
        {
          if (isDaxTx (device)) return device;
        }
      return {};
    }

    struct Advice
    {
      enum Kind {None,       // niente da dire
                 InUse,      // DAX gia' scelte: solo l'aiuto
                 Propose,    // radio Flex e DAX presenti: si propongono rx e/o tx (vuoto = non si tocca)
                 NotFound};  // radio Flex ma manca una DAX
      Kind kind;
      QString rx;
      QString tx;
    };

    // serve l'elenco delle schede? Solo con la radio Flex e se una delle due non e' gia' DAX: cosi' chi non
    // ha un Flex non paga l'enumerazione delle schede (lenta sui PC vecchi)
    inline bool needsDeviceLists (QString const& rig, QString const& currentIn, QString const& currentOut)
    {
      return isSmartSdrRig (rig) && !(daxRxChannel (currentIn) && isDaxTx (currentOut));
    }

    inline Advice advise (QString const& rig, QString const& currentIn, QString const& currentOut
                          , QStringList const& inputs, QStringList const& outputs)
    {
      bool const inDax {daxRxChannel (currentIn) > 0};
      bool const outDax {isDaxTx (currentOut)};
      if (!needsDeviceLists (rig, currentIn, currentOut))
        {
          return {inDax || outDax ? Advice::InUse : Advice::None, {}, {}};
        }
      // una DAX RX gia' scelta resta: il canale della slice si assegna in SmartSDR
      QString const rx {inDax ? QString {} : findRx (inputs, sliceChannel (rig))};
      QString const tx {outDax ? QString {} : findTx (outputs)};
      if ((!inDax && rx.isEmpty ()) || (!outDax && tx.isEmpty ()))
        {
          return {Advice::NotFound, {}, {}};
        }
      return {Advice::Propose, rx, tx};
    }

    // testo della riga sotto le schede audio (vuoto = riga nascosta)
    inline QString adviceText (Advice const& advice)
    {
      auto const help = QCoreApplication::translate ("NbmFlexDax"
        , "DAX: the DAX channel that SmartSDR assigns to your slice must be the one of the \"DAX RX\" device, "
          "and a DAX device must not be the Windows default sound device.");
      switch (advice.kind)
        {
        case Advice::InUse:
          return help;
        case Advice::Propose:
          {
            QStringList names;
            if (!advice.rx.isEmpty ()) names << advice.rx;
            if (!advice.tx.isEmpty ()) names << advice.tx;
            return QCoreApplication::translate ("NbmFlexDax", "SmartSDR DAX sound cards found: %1.")
              .arg (names.join (QStringLiteral (", "))) + QStringLiteral ("\n") + help;
          }
        case Advice::NotFound:
          return QCoreApplication::translate ("NbmFlexDax"
            , "FlexRadio: DAX sound cards not found. Start SmartSDR and DAX, then press Refresh.");
        case Advice::None:
          break;
        }
      return {};
    }
  }
}

#endif
