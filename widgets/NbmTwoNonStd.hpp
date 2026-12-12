// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (12/12, voce 261, IC8TEM: «fai la voce 261», JTDX 2.2.160 rc10 «QSO fra due nominativi non
// standard», compatibile con MSHV): in FT8/FT4/FST4/Q65/MSK144 (77 bit) un QSO in cui nessuno dei due nominativi e'
// standard non si poteva fare. genStdMsgs metteva «<suo> mio locatore» e «<suo> mio -10», che il packer rifiuta
// (il tipo 4 porta un solo nominativo intero e niente rapporto): in aria andava solo il Tx1 senza locatore e il
// QSO restava fermo. Stesso guaio con un mio /P (o /R) davanti a un suo non standard: «<suo> IC8TEM/P -10» non si
// codifica (accanto a un nominativo fra < > il tipo 1 non accetta una barra nell'altro).
// La regola e' quella di MSHV 2.76 (HvTxW::DecodeMacros e MultiAnswerModW::isStandardCalls, sorgente pubblico
// GPL), cosi' JTDX, MSHV e NBMODES si capiscono:
//   - Tx1:          «<suo> mio»                      (tipo 4, il mio intero, il suo come hash)
//   - Tx2/Tx3:      secondo i nominativi base (senza prefisso/suffisso), un caso su otto:
//                   «<suo> miobase -10», «suobase <mio> -10» o «<suo> <mio> -10» (tipo 1 con uno o due hash)
//   - Tx4/Tx5:      «suo <mio> RR73» o «<suo> mio RR73» (tipo 4)
// Il nominativo base va in chiaro solo se e' standard; con tutti e due i base non standard (YW18FIFA, LZ2020HV)
// il rapporto viaggia con due hash: chi riceve li riconosce dai Tx1/CQ prima, che portano i nominativi interi.
// Verificato con ft8code (packer di NBMODES): le forme qui sotto si codificano (vedi test_nbm_jtdx_rc9), tranne due
// limiti del protocollo, uguali in WSJT-X, MSHV e JTDX (revisione 12/12): un nominativo di piu' di 11 caratteri, e il
// caso 7 con una barra in uno dei due (YW18FIFA/P con LZ2020HV): «<LZ2020HV> <YW18FIFA/P> -10» non si codifica (il
// tipo 1 non accetta una «/» accanto a un hash). Li' il QSO resta fermo al rapporto, come prima della voce.
#pragma once

#include <QString>

#include "Radio.hpp"

namespace nbm
{
  namespace twononstd
  {
    struct Plan
    {
      bool active {false};   // vero: i messaggi si compongono con le regole qui sotto, non con quelle di WSJT-X
      int kind {0};          // il caso di MSHV (noQSO 0..7), per i test e per il registro
      QString tx1;           // «<suo> mio»
      QString rptCalls;      // i due nominativi del rapporto, senza il rapporto: «<suo> miobase»…
      QString endCalls;      // i due nominativi di RRR/RR73/73: «suo <mio>» o «<suo> mio»
    };

    inline bool isStd (QString const& c) {return Radio::is_standard_callsign (c);}
    inline QString base (QString const& c) {return Radio::base_callsign (c);}
    inline bool portable (QString const& c)
    {
      return c.endsWith (QLatin1String ("/P"), Qt::CaseInsensitive) || c.endsWith (QLatin1String ("/R"), Qt::CaseInsensitive);
    }

    // my, his: nominativi interi (quelli delle Impostazioni e della casella DX)
    inline Plan plan (QString my, QString his)
    {
      Plan p;
      my = my.trimmed ().toUpper ();
      his = his.trimmed ().toUpper ();
      if (my.isEmpty () || his.isEmpty ()) return p;
      bool myStd = isStd (my);
      bool hisStd = isStd (his);
      int kind = 0;
      if (myStd && hisStd)
        {
          // due standard ma uno /P e l'altro /R: il tipo 1 (/R) e il tipo 2 (/P) non si mescolano
          bool const mix = (my.endsWith (QLatin1String ("/P")) && his.endsWith (QLatin1String ("/R")))
            || (my.endsWith (QLatin1String ("/R")) && his.endsWith (QLatin1String ("/P")));
          if (!mix) return p;
          myStd = hisStd = false;
        }
      else if (myStd)
        {
          if (!portable (my)) return p;   // il mio e' standard senza barra: basta la regola di WSJT-X
          kind = isStd (base (his)) ? 2 : 1;
          myStd = false;
        }
      else if (hisStd)
        {
          if (!portable (his)) return p;
          kind = isStd (base (my)) ? 4 : 3;
          hisStd = false;
        }
      else
        {
          bool const mb = isStd (base (my));
          bool const hb = isStd (base (his));
          kind = mb && hb ? 0 : (!mb && hb ? 5 : (mb && !hb ? 6 : 7));
        }
      p.active = true;
      p.kind = kind;
      QString const hisHash = QLatin1Char ('<') + his + QLatin1Char ('>');
      QString const myHash = QLatin1Char ('<') + my + QLatin1Char ('>');
      p.tx1 = hisHash + QLatin1Char (' ') + my;
      switch (kind)
        {
        case 3: case 4: case 5:
          p.rptCalls = base (his) + QLatin1Char (' ') + myHash;
          break;
        case 7:
          p.rptCalls = hisHash + QLatin1Char (' ') + myHash;
          break;
        default:   // 0, 1, 2, 6
          p.rptCalls = hisHash + QLatin1Char (' ') + base (my);
          break;
        }
      if (kind == 3 || kind == 4) p.endCalls = hisHash + QLatin1Char (' ') + my;
      else p.endCalls = his + QLatin1Char (' ') + myHash;
      // un nominativo di piu' di 11 caratteri (OE/IK0NHT/QRP) non entra in nessun messaggio a 77 bit, neanche fra
      // < >: ft8code li rifiuta tutti, come in MSHV e in WSJT-X. Non c'e' ripiego: i messaggi restano segnati male.
      return p;
    }
  }
}
