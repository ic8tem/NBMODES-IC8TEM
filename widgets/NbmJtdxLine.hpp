// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (7/12, IC8TEM: «la stampa delle decodifiche non deve essere secondo lo stile di wsjtx, ma secondo
// lo stile di jtdx»): riga di decodifica come JTDX.
//   - un solo spazio fra livello del segnale e DT, e uno solo dopo il segno del modo (~, +, #...);
//   - dopo il messaggio: un carattere di controllo (sfondo = colore della notifica, dentro il pallino LoTW),
//     poi la marca del filtro a priori ([PSK], [BYP]…, voce 646), se c'e', e il paese DXCC, poi la sigla a priori
//     (a1..a9, q.., d, (L)) che WSJT-X scrive in fondo al messaggio.
// La riga resta divisa dal separatore (nbsp) fra messaggio e aggiunte, come prima: il doppio clic legge solo la
// parte prima del separatore. La riga compattata si riallarga con expand () prima di essere letta a colonne
// fisse (DecodedText). Funzioni pure, provate da test_nbm_jtdx_line.
#ifndef NBM_JTDX_LINE_HPP
#define NBM_JTDX_LINE_HPP

#include <QChar>
#include <QRegularExpression>
#include <QString>

namespace nbm
{
  namespace jtdxLine
  {
    inline int padding (QString const& head) {return head.indexOf (QLatin1Char (' ')) > 4 ? 2 : 0;}

    // un solo spazio dopo il segno del modo. Torna i pezzi tolti: 2 = spazio dopo il modo (0 = riga non di WSJT-X);
    // 1 (spazio prima del DT) non si toglie piu' ma expand () lo capisce ancora per le righe gia' scritte.
    // IC8TEM-Claude (8/12, IC8TEM: «serve ritornare ad uno spazio in più per tenere conto del DT negativo»): lo
    // spazio fra dB e DT resta sempre, cosi' il DT positivo e quello negativo stanno nella stessa colonna
    inline int compactHeader (QString * head)
    {
      int const p = padding (*head);
      int const a = 8 + p, b = 21 + p;   // colonne di WSJT-X: spazio prima del DT, secondo spazio dopo il modo
      if (head->size () <= b + 1 || head->at (a) != QLatin1Char (' ') || head->at (a - 1) == QLatin1Char (' ')
          || head->at (b) != QLatin1Char (' ') || head->at (b - 1) != QLatin1Char (' ') || head->at (b + 1) == QLatin1Char (' '))
        return 0;
      head->remove (b, 1);
      return 2;
    }

    // la riga compattata torna nelle colonne di WSJT-X (per DecodedText)
    inline QString expand (QString line, int mask)
    {
      int const p = padding (line);
      if (mask & 1) line.insert (8 + p, QLatin1Char (' '));
      if ((mask & 2) && line.size () > 20 + p) line.insert (21 + p, QLatin1Char (' '));
      return line;
    }

    struct Styled
    {
      QString text;
      int marker {-1};   // posizione del carattere di controllo (-1 = nessuno)
      int compact {0};   // pezzi tolti (compactHeader)
      int countryEnd {-1};   // fine delle aggiunte (paese...) prima della sigla a priori
    };

    // line: riga come la prepara DisplayText (messaggio, poi nbsp e le aggiunte: paese, ✓PSK, ⊘ CQ…);
    // lotw: pallino LoTW nel carattere di controllo
    // column: colonna (nelle colonne di WSJT-X) del separatore prima del pallino: 44 = 22 caratteri di messaggio,
    // quanti ne servono a quasi tutti i messaggi standard (piu' l'allineamento scelto in Impostazioni)
    // markerCol (se > 1): posizione esatta del pallino nella riga mostrata (8/12: 42, DisplayText::nbmMarkerColumn; prima il
    // primo carattere dopo la riga grigia del periodo); i messaggi piu' lunghi lo spingono a destra, mai tagliati
    inline Styled style (QString const& line, bool lotw, int column = 44, int markerCol = -1)
    {
      static QRegularExpression const hintRe {
        QStringLiteral (R"(\s+((?:a[0-9]|q[0-9][0-9]?#?|d|\([BL]\))(?:\s+(?:a[0-9]|q[0-9][0-9]?#?|d|\([BL]\)))*)\s*$)")};
      Styled out;
      int const sep = line.indexOf (QChar::Nbsp);
      QString head = (sep < 0 ? line : line.left (sep));
      QString tail = sep < 0 ? QString {} : line.mid (sep + 1).trimmed ();
      // pallino LoTW messo prima in fondo: ora sta nel carattere di controllo
      if (tail.endsWith (QChar {0x25CF})) {tail.chop (1); tail = tail.trimmed (); lotw = true;}
      QString hint;
      auto const m = hintRe.match (head);
      if (m.hasMatch () && m.capturedStart () > 22)
        {
          hint = m.captured (1).simplified ();
          head = head.left (m.capturedStart ());
        }
      // IC8TEM-Claude (7/12, test_displaytext hideHintChar): la sigla a priori puo' arrivare gia' nella parte aggiunta
      // (dopo il nbsp, anche da sola): si toglie da li' e va dopo il paese con uno spazio, come quella nel messaggio
      if (hint.isEmpty () && !tail.isEmpty ())
        {
          auto const mt = hintRe.match (QLatin1Char (' ') + tail);
          if (mt.hasMatch ())
            {
              hint = mt.captured (1).simplified ();
              tail = (QLatin1Char (' ') + tail).left (mt.capturedStart ()).trimmed ();
            }
        }
      // IC8TEM-Claude (8/12, schermata 10 m 07:54:30 «●a9 L…»: «che comando ti ho dato qua?»): DisplayText scrive la
      // sigla PRIMA del paese («a9 Bulgaria»); anche li' si toglie e va dopo il paese, come chiesto il 7/12
      if (hint.isEmpty () && !tail.isEmpty ())
        {
          static QRegularExpression const hintFirstRe {
            QStringLiteral (R"(^((?:a[0-9]|q[0-9][0-9]?#?|d|\([BL]\))(?:\s+(?:a[0-9]|q[0-9][0-9]?#?|d|\([BL]\)))*)(?:\s+|$))")};
          auto const mf = hintFirstRe.match (tail);
          if (mf.hasMatch ())
            {
              hint = mf.captured (1).simplified ();
              tail = tail.mid (mf.capturedEnd ()).trimmed ();
            }
        }
      head = head.trimmed ();
      out.compact = compactHeader (&head);
      // il carattere di controllo in colonna, come JTDX
      // IC8TEM-Claude (8/12, IC8TEM: «serve riaccorciare lo spazio tra il testo della decodifica ed il pallino»): 22 caratteri
      // di messaggio e non piu' 37; i messaggi piu' lunghi spingono il pallino a destra
      int const width = markerCol > 1 ? markerCol - 1 : column - (out.compact ? 1 : 0) + padding (head);
      if (head.size () < width) head = head.leftJustified (width, QLatin1Char (' '));
      out.text = head + QChar::Nbsp;
      out.marker = out.text.size ();
      out.text += lotw ? QChar {0x25CF} : QChar::Nbsp;
      if (!tail.isEmpty ()) out.text += tail;
      out.countryEnd = out.text.size ();
      if (!hint.isEmpty ()) out.text += QLatin1Char (' ') + hint;
      return out;
    }
  }
}

#endif
