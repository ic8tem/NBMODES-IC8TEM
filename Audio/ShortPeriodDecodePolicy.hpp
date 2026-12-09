#ifndef SHORT_PERIOD_DECODE_POLICY_HPP
#define SHORT_PERIOD_DECODE_POLICY_HPP

// IC8TEM-Claude (9/12, voce 55, come JTDX): «decodifica lo stesso» quando al periodo FT8/FT4
// mancano pochi blocchi audio. Un blocco e' un passo di symspec (m_FFTSize campioni a 12 kHz,
// 0,288 s): un periodo FT8 ne ha 52, uno FT4 26. Se il periodo finisce (scheda audio o USB che
// perde campioni, PC troppo impegnato) prima che il conteggio arrivi al passo della decodifica
// (m_hsymStop), con al piu' 6 blocchi su 52 mancanti (in proporzione per gli altri periodi) i
// blocchi mancanti si riempiono di silenzio e la decodifica parte comunque. Con piu' blocchi
// mancanti resta il comportamento di prima: periodo non decodificato e avviso.
namespace ShortPeriodDecodePolicy
{
  constexpr int maxMissingPer52 = 6;

  // Blocchi in un periodo di trPeriodMs millisecondi con blocchi da stepFrames campioni a 12 kHz.
  constexpr int periodBlocks (int trPeriodMs, int stepFrames)
  {
    return stepFrames > 0 && trPeriodMs > 0
      ? static_cast<int> ((static_cast<long long> (trPeriodMs) * 12) / stepFrames) : 0;
  }

  // Blocchi che possono mancare nell'intero periodo: 6 su 52, in proporzione (FT8 6, FT4 3).
  constexpr int maxMissing (int blocks)
  {
    return blocks > 0 ? maxMissingPer52 * blocks / 52 : 0;
  }

  // Blocchi ricevuti che bastano per decodificare: FT8 46 su 52 (passo di decodifica 48-50),
  // FT4 20 (passo di decodifica 21: i 5 blocchi dopo il passo non contano).
  constexpr int minimumBlocks (int blocks, int hsymStop)
  {
    int minimum = blocks - maxMissing (blocks);
    if (minimum > hsymStop - 1) minimum = hsymStop - 1;
    if (minimum < 1) minimum = 1;
    return minimum;
  }

  // Vero se il periodo, finito con received blocchi, va decodificato riempiendo il resto di silenzio.
  constexpr bool decodeAnyway (int received, int hsymStop, int blocks)
  {
    return blocks > 0 && hsymStop > 1 && received < hsymStop
      && received >= minimumBlocks (blocks, hsymStop);
  }
}

#endif
