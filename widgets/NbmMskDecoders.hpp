// NBMODES-IC8TEM - scelta dei decoder MSK144 (GPLv3)
// IC8TEM-Claude (6/12, voce 9c, IC8TEM: «decoder automatico - tutti e due sui PC veloci, solo MSHV su quelli
// lenti»). Parte pura: dalla scelta del menu e dalla misura del PC ai decoder che lavorano davvero. La prova
// test_nbm_msk_decoders.
#ifndef NBM_MSK_DECODERS_HPP
#define NBM_MSK_DECODERS_HPP

#include <QString>

namespace nbm
{
  enum class MskDecoders {Auto = 0, Both = 1, Wsjtx = 2, Mshv = 3};

  inline QString mskDecodersKey (MskDecoders d)
  {
    switch (d)
      {
      case MskDecoders::Both: return QStringLiteral ("both");
      case MskDecoders::Wsjtx: return QStringLiteral ("wsjtx");
      case MskDecoders::Mshv: return QStringLiteral ("mshv");
      default: return QStringLiteral ("auto");
      }
  }

  inline MskDecoders mskDecodersFromKey (QString const& k)
  {
    if (k == QLatin1String ("both")) return MskDecoders::Both;
    if (k == QLatin1String ("wsjtx")) return MskDecoders::Wsjtx;
    if (k == QLatin1String ("mshv")) return MskDecoders::Mshv;
    return MskDecoders::Auto;   // anche chiave vuota o sconosciuta: la scelta di serie
  }

  // PC lento: 2 core o meno (il PC vecchio di riferimento: Windows 7, 2 core, 4 GB), oppure il decoder in tempo
  // reale di WSJT-X occupa piu' del 35% del tempo fra un blocco audio e il successivo (media mobile)
  inline bool mskSlowPc (int cores, double wsjtxLoad)
  {
    return (cores > 0 && cores <= 2) || wsjtxLoad > 0.35;
  }

  // decoder che lavorano: con Automatico sempre tutti e due.
  // IC8TEM-Claude (8/12, IC8TEM: «se incontra un ping lo deve decodificare all'istante con il sistema mshv e wsjtx»): prima
  // un PC giudicato lento passava a «solo MSHV»; nel log dell'8/12 un PC a 8 core e' stato giudicato lento (misura falsata
  // dai blocchi della decodifica del clic) e WSJT-X in tempo reale e' rimasto spento. «slow» resta solo per il registro.
  inline MskDecoders mskEffective (MskDecoders choice, bool slow)
  {
    Q_UNUSED (slow);
    if (choice != MskDecoders::Auto) return choice;
    return MskDecoders::Both;
  }
}

#endif
