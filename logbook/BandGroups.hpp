// SPDX-License-Identifier: GPL-3.0-or-later
// NBMODES-IC8TEM: gruppi di bande (HF, VHF, UHF, Up) e prefisso WPX, usati dai colori
// "Nuovo nel gruppo" e "Nuovo prefisso" (requisiti C5, C6, C12).
#ifndef NBM_BAND_GROUPS_HPP
#define NBM_BAND_GROUPS_HPP

#include <QRegularExpression>
#include <QString>
#include <QStringList>

namespace nbm
{
  enum class BandGroup {None, HF, VHF, UHF, Up};

  // HF 1,8-30 MHz con i 5 MHz; VHF 40/50/70/144 (e 220); UHF 432/902/1296; Up da 2,3 GHz
  // in su, QO-100 compreso (13 cm / 3 cm). Le bande sotto 1,8 MHz restano fuori dai gruppi.
  inline QStringList const& bandsIn (BandGroup g)
  {
    static QStringList const hf {"160M", "80M", "60M", "40M", "30M", "20M", "17M", "15M", "12M", "10M"};
    static QStringList const vhf {"8M", "6M", "5M", "4M", "2M", "1.25M"};
    static QStringList const uhf {"70CM", "33CM", "23CM"};
    static QStringList const up {"13CM", "9CM", "6CM", "3CM", "1.25CM", "6MM", "4MM", "2.5MM", "2MM", "1MM"};
    static QStringList const none;
    switch (g)
      {
      case BandGroup::HF: return hf;
      case BandGroup::VHF: return vhf;
      case BandGroup::UHF: return uhf;
      case BandGroup::Up: return up;
      default: return none;
      }
  }

  inline BandGroup bandGroup (QString const& band)
  {
    auto const b = band.trimmed ().toUpper ();
    for (auto g : {BandGroup::HF, BandGroup::VHF, BandGroup::UHF, BandGroup::Up})
      if (bandsIn (g).contains (b)) return g;
    return BandGroup::None;
  }

  // 1.1.0 (richiesta del 2/12 08:39): due gruppi per escludere i nominativi gia' lavorati: HF da 1,8 a 28 MHz
  // e VHF-up da 50 MHz in su. Gli 8 m (40 MHz) non sono in nessuno dei due e restano banda per banda.
  inline QStringList const& workedGroupBands (QString const& band)
  {
    static QStringList const hf {"160M", "80M", "60M", "40M", "30M", "20M", "17M", "15M", "12M", "10M"};
    static QStringList const vup {"6M", "5M", "4M", "2M", "1.25M", "70CM", "33CM", "23CM", "13CM", "9CM", "6CM", "3CM",
                                  "1.25CM", "6MM", "4MM", "2.5MM", "2MM", "1MM"};
    static QStringList const none;
    auto const b = band.trimmed ().toUpper ();
    if (hf.contains (b)) return hf;
    if (vup.contains (b)) return vup;
    return none;
  }

  inline QString bandGroupName (BandGroup g)
  {
    switch (g)
      {
      case BandGroup::HF: return QStringLiteral ("HF");
      case BandGroup::VHF: return QStringLiteral ("VHF");
      case BandGroup::UHF: return QStringLiteral ("UHF");
      case BandGroup::Up: return QStringLiteral ("Up");
      default: return {};
      }
  }

  // Prefisso WPX: IC8TEM -> IC8, 3DA0XX -> 3DA0, F/IC8TEM -> F0, IC8TEM/P -> IC8,
  // senza cifra nella parte prima della barra si aggiunge 0 (regola CQ WPX).
  inline QString wpxPrefix (QString const& rawCall)
  {
    auto call = rawCall.trimmed ().toUpper ();
    call.remove ('<').remove ('>');
    if (call.isEmpty ()) return {};
    static QStringList const suffixes {"P", "M", "MM", "AM", "QRP", "A", "B", "LH", "R"};
    auto parts = call.split ('/', Qt::SkipEmptyParts);
    while (parts.size () > 1 && (suffixes.contains (parts.last ()) || (parts.last ().size () == 1 && parts.last ()[0].isDigit ())))
      {
        // W1AW/4 -> W4: una sola cifra dopo la barra cambia il distretto
        if (parts.last ().size () == 1 && parts.last ()[0].isDigit ())
          {
            static QRegularExpression const lead {"^(.*?)\\d+[A-Z]*$"};
            auto const m = lead.match (parts.first ());
            if (m.hasMatch ()) return m.captured (1) + parts.last ();
          }
        parts.removeLast ();
      }
    QString base;
    if (parts.size () > 1)
      {
        // la parte piu' corta e' il prefisso di chi opera fuori casa (F/IC8TEM, IC8TEM/F)
        auto const& a = parts.at (0);
        auto const& b = parts.at (1);
        auto const& pre = a.size () <= b.size () ? a : b;
        if (pre.isEmpty ()) return {};
        if (pre.back ().isDigit ()) return pre;
        static QRegularExpression const hasDigit {"\\d"};
        if (pre.contains (hasDigit)) return pre;
        return pre + '0';
      }
    base = parts.value (0);
    static QRegularExpression const re {"^([A-Z0-9]*\\d)[A-Z]+$"};
    auto const m = re.match (base);
    return m.hasMatch () ? m.captured (1) : QString {};
  }
}

#endif
