#ifndef WSJTX_DECODER_ANNOTATIONS_HPP
#define WSJTX_DECODER_ANNOTATIONS_HPP

#include <QRegularExpression>
#include <QString>

namespace DecoderAnnotations
{
  inline QString ap_suffix_pattern ()
  {
    // NBMODES-IC8TEM (D2): "d" finale = recuperato col drift
    // IC8TEM-Claude (6/12, IC8TEM: «per i nominativi decodificati tardi per cui metti la L in realta' servirebbe
    // mettere (L) dove wsjtx mette a1 a3 a9»): "(L)" = trovata dalla fase tardiva, nella colonna delle sigle a priori
    // IC8TEM-Claude (11/12, voce 210): "(N)" = riga FSK441 trovata solo dal secondo motore (NbmFsk441N), stessa colonna
    // IC8TEM-Claude (23/12, voce 716): "(B)" dopo q0, q1, q2 = riga Q65 letta con la metrica di Bessel
    return QStringLiteral (R"((?:\?\s)?(?:a[0-9]|q[0-9][0-9]?|(?<=\s)d(?=\s*$)|\([BLN]\)))");
  }

  // IC8TEM-Claude (6/12): riga della fase tardiva con "(L)" nella colonna dove WSJT-X scrive a1, a3, a9...
  // (messaggio di 37 caratteri + uno spazio dopo la colonna del testo: 22, +2 con i secondi nell'ora).
  // Se la riga ha gia' una sigla (a7, ?, d...) "(L)" va subito dopo. Prima la "L" stava attaccata al
  // messaggio («DJ9WH JI1CNA -10 L»): il messaggio non era piu' standard e il doppio clic non faceva nulla.
  // IC8TEM-Claude (11/12, voce 210): la stessa colonna per un altro segno fra parentesi ("(N)" del secondo motore FSK441)
  inline QString column_marked (QString const& line, QString const& mark)
  {
    static QRegularExpression const tagged {R"(\s(?:a[0-9]+|q[0-9][0-9]?(?:#?\s\(B\))?|\?|d)\s*$)"};
    auto const l = line.trimmed ();
    if (tagged.match (l).hasMatch ()) return l + QLatin1Char {' '} + mark;
    int const col = 22 + (l.indexOf (' ') > 4 ? 2 : 0) + 38;
    return l.size () >= col ? l + QLatin1Char {' '} + mark : l.leftJustified (col, ' ') + mark;
  }

  inline QString late_marked (QString const& line) {return column_marked (line, QStringLiteral ("(L)"));}

  inline QString normalized_message (QString message)
  {
    static QRegularExpression const suffix {ap_suffix_pattern () + R"(\s*$)"};
    // 6/12: "a7 (L)": si tolgono tutte le sigle in fondo, non solo l'ultima
    for (int i = 0; i < 4 && suffix.match (message.trimmed ()).hasMatch (); ++i) message = message.trimmed ().remove (suffix);
    message = message.trimmed ();
    // A bare '?' may be decoder confidence or free text; retain the stored text for QSO handling.
    if (message.endsWith ('?')) message.chop (1);
    return message.trimmed ();
  }
}

#endif
