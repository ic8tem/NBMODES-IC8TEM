// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (16/12, voce 427): macro Tx1-Tx7 come MSHV per MSK144, FT8, FT4, Q65, JT65. Vedi NbmTxMacros.hpp.
// Idee e macro di serie da MSHV 2.76 di LZ2HV (GPL v3): HvTxW::DecodeMacros (hvtxw.cpp 3906-4131) e
// HvMakros::SetDefaultMacros_b (hvmakros.cpp 492-526); provenienza in docs/PROVENIENZA.md.
#include "NbmTxMacros.hpp"

#include <QRegularExpression>
#include <QSettings>

#include "NbmFsk441Seq.hpp"

namespace nbm
{
  namespace txmacro
  {
    bool editable (int activity)
    {
      return activity >= Standard && activity <= Q65Pileup && activity != Fox && activity != Hound;
    }

    namespace
    {
      QStringList rawDefaults (int activity, QString const& fdExchange, QString const& ruExchange);
    }

    QStringList defaults (int activity, QString const& fdExchange, QString const& ruExchange)
    {
      // revisione: con lo scambio vuoto «%T %M %R » ha uno spazio in fondo; le righe salvate sono semplificate
      QStringList l = rawDefaults (activity, fdExchange, ruExchange);
      for (auto & t : l) t = t.simplified ();
      return l;
    }

    namespace
    {
    QStringList rawDefaults (int activity, QString const& fdExchange, QString const& ruExchange)
    {
      // Tx1, Tx4, Tx5 e Tx7 sono uguali in tutte le attivita' (genStdMsgs: t0 + locatore, RR73/RRR, 73; Tx7 e' il CQ
      // con la frequenza di «CQ su altra frequenza», che nei contest il programma riscrive col nome del contest)
      QString const tx1 {QStringLiteral ("%T %M %G4")};
      QString const tx4 {QStringLiteral ("%T %M RR73")};
      QString const tx5 {QStringLiteral ("%T %M 73")};
      QString const tx7 {QStringLiteral ("CQ %QRG %M %G4")};
      switch (activity)
        {
        case Standard:
          return {tx1, "%T %M %R", "%T %M R%R", tx4, tx5, "CQ %M %G4", tx7};
        case NaVhf:
        case ArrlDigi:
          return {tx1, "%T %M %G4", "%T %M R %G4", tx4, tx5, "CQ TEST %M %G4", tx7};
        case WwDigi:
          return {tx1, "%T %M %G4", "%T %M R %G4", tx4, tx5, "CQ WW %M %G4", tx7};
        case Q65Pileup:   // nel Q65 Pileup il CQ resta quello normale (genCQMsg)
          return {tx1, "%T %M %G4", "%T %M R %G4", tx4, tx5, "CQ %M %G4", tx7};
        case EuVhf:       // «<K1ABC> <IC8TEM> 570001 JN70CN»: RS, numero di 4 cifre, locatore intero
          return {tx1, "%T %M %R%N %G6", "%T %M R %R%N %G6", tx4, tx5, "CQ TEST %M %G4", tx7};
        case FieldDay:
          {
            QString const x = fdExchange.trimmed ().toUpper ();
            return {tx1, "%T %M " + x, "%T %M R " + x, tx4, tx5, "CQ FD %M %G4", tx7};
          }
        case Rtty:
          {
            // genStdMsgs: con «DX» o «#» lo scambio e' il numero progressivo di 4 cifre
            QString const x = ruExchange.trimmed ().toUpper ();
            QString const ex = x == QLatin1String ("DX") || x == QLatin1String ("#") ? QStringLiteral ("%N") : x;
            return {tx1, "%T %M %R " + ex, "%T %M R %R " + ex, tx4, tx5, "CQ RU %M %G4", tx7};
          }
        default:
          return {};
        }
    }
    }

    namespace
    {
      QString key (int activity)
      {
        return activity == Standard ? QStringLiteral ("NBM/MsMacros/B")
                                    : QStringLiteral ("NBM/MsMacros/B%1").arg (activity);
      }
    }

    QStringList load (QSettings * settings, int activity, QString const& fdExchange, QString const& ruExchange)
    {
      QStringList const def = defaults (activity, fdExchange, ruExchange);
      if (def.isEmpty ()) return {};
      QStringList m = settings ? settings->value (key (activity)).toStringList () : QStringList {};
      while (m.size () < 7) m << QString {};
      while (m.size () > 7) m.removeLast ();
      for (int i = 0; i < 7; ++i)
        {
          m[i] = m[i].simplified ();
          if (m[i].isEmpty ()) m[i] = def[i];
        }
      return m;
    }

    void save (QSettings * settings, int activity, QStringList const& macros, QString const& fdExchange,
               QString const& ruExchange)
    {
      QStringList const def = defaults (activity, fdExchange, ruExchange);
      if (!settings || def.isEmpty ()) return;
      QStringList out;
      bool any = false;
      for (int i = 0; i < 7; ++i)
        {
          QString const t = macros.value (i).simplified ().toUpper ();
          bool const same = t.isEmpty () || t == def[i].toUpper ();
          out << (same ? QString {} : t);
          any = any || !same;
        }
      // Standard: la chiave e' anche quella di MSKMS (voce 148); vuota = tutte di serie
      if (any) settings->setValue (key (activity), out);
      else settings->remove (key (activity));
    }

    namespace
    {
      // %O/%H e %SO/%SH come DetectSufix di MSHV (hvtxw.cpp 3534) e suffixOf della voce 148 (NbmFsk441Seq.cpp):
      // la parte dopo la prima cifra (IC8TEM -> «TEM», con la cifra «8TEM»; OE/LZ2HV -> «HV»)
      QString suffixOf (QString const& call, bool withDigit)
      {
        QString c = call;
        int const slash = c.indexOf ('/');
        if (slash >= 0 && slash < c.size () - 1 - slash) c = c.mid (slash + 1);
        for (int i = 0; i < c.size (); ++i)
          if (c[i].isDigit ()) return c.mid (withDigit ? i : i + 1);
        return {};
      }

      QString bare (QString const& call)
      {
        QString c = call.trimmed ().toUpper ();
        c.remove ('<');
        c.remove ('>');
        return c;
      }
    }

    QString expand (QString const& macro, Fields const& f)
    {
      QString t = macro.toUpper ();
      QString const my = bare (f.myCall);
      QString const his = bare (f.hisCall);
      if (his.isEmpty () && (t.contains (QLatin1String ("%T")) || t.contains (QLatin1String ("%H"))
                             || t.contains (QLatin1String ("%SH"))))
        return {};
      QString const grid = f.myGrid.trimmed ().toUpper ();
      // MSHV sostituisce nell'ordine %T %M %H %O %SH %SO %R %G4 %G6 %QRG %N; qui prima i segnaposto lunghi, poi quelli
      // che ne sono l'inizio (%QRG prima di %R non serve, ma %SO prima di %O si'), con lo stesso risultato
      t.replace (QLatin1String ("%QRG"), f.qrg.trimmed ());
      t.replace (QLatin1String ("%G6"), f.grid6 ? grid.left (6) : grid.left (4));
      t.replace (QLatin1String ("%G4"), grid.left (4));
      t.replace (QLatin1String ("%SO"), suffixOf (my, true));
      t.replace (QLatin1String ("%SH"), suffixOf (his, true));
      t.replace (QLatin1String ("%O"), suffixOf (my, false));
      t.replace (QLatin1String ("%H"), suffixOf (his, false));
      t.replace (QLatin1String ("%M"), f.bracketMy && !my.isEmpty () ? '<' + my + '>' : my);
      t.replace (QLatin1String ("%T"), f.bracketHis && !his.isEmpty () ? '<' + his + '>' : his);
      t.replace (QLatin1String ("%R"), f.report.trimmed ().toUpper ());
      t.replace (QLatin1String ("%N"), f.serial.trimmed ());
      return t.simplified ();
    }

    QString applyRr73 (QString const& message, bool sendRr73)
    {
      if (sendRr73 || !message.endsWith (QLatin1String (" RR73"))) return message;
      return message.left (message.size () - 4) + QStringLiteral ("RRR");
    }

    namespace
    {
      // come Radio::is_standard_callsign, piu' il nominativo col codice «<...>»
      bool isCall (QString const& w)
      {
        static QRegularExpression const stdCall {QStringLiteral ("^([A-Z]{0,2}|[A-Z][0-9]|[0-9][A-Z])[0-9][A-Z]{0,3}(/R|/P)?$")};
        static QRegularExpression const hashed {QStringLiteral ("^<[A-Z0-9/]{3,13}>$")};
        return stdCall.match (w).hasMatch () || hashed.match (w).hasMatch ();
      }
      bool isGrid4 (QString const& w)
      {
        static QRegularExpression const re {QStringLiteral ("^[A-R]{2}[0-9]{2}$")};
        return w != QLatin1String ("RR73") && re.match (w).hasMatch ();
      }
      bool isReport (QString const& w)
      {
        static QRegularExpression const re {QStringLiteral ("^[+-][0-9]{2}$")};
        if (!re.match (w).hasMatch ()) return false;
        int const n = w.toInt ();
        return n >= -50 && n <= 49;
      }

      // ruolo della parte dopo i due nominativi
      enum class Tail {None, Grid, Report, RReport, RGrid, Rrr, Rr73, S73, Exchange, RExchange, Other};
      Tail tailOf (QStringList const& w)   // w = parole dopo i due nominativi
      {
        if (w.isEmpty ()) return Tail::None;
        if (w.size () == 1)
          {
            QString const& a = w[0];
            if (isGrid4 (a)) return Tail::Grid;
            if (isReport (a)) return Tail::Report;
            if (a.startsWith ('R') && isReport (a.mid (1))) return Tail::RReport;
            if (a == QLatin1String ("RRR")) return Tail::Rrr;
            if (a == QLatin1String ("RR73")) return Tail::Rr73;
            if (a == QLatin1String ("73")) return Tail::S73;
            return Tail::Other;
          }
        bool const r = w[0] == QLatin1String ("R");
        QStringList const x = r ? QStringList {w.mid (1)} : w;
        if (r && x.size () == 1 && isGrid4 (x[0])) return Tail::RGrid;
        // scambi dei contest: Field Day «1D NB», Roundup «559 MA» o «559 0001», EU VHF «570001 JN70CN»
        static QRegularExpression const fd {QStringLiteral ("^[0-9]{1,2}[A-F] [A-Z]{2,3}$")};
        static QRegularExpression const ru {QStringLiteral ("^5[2-9]9 ([A-Z]{2,3}|[0-9]{4})$")};
        static QRegularExpression const eu {QStringLiteral ("^5[2-9][0-9]{4} [A-R]{2}[0-9]{2}([A-X]{2})?$")};
        QString const s = x.join (' ');
        if (fd.match (s).hasMatch () || ru.match (s).hasMatch () || eu.match (s).hasMatch ())
          return r ? Tail::RExchange : Tail::Exchange;
        return Tail::Other;
      }

      bool isCq (QStringList const& w)
      {
        if (w.size () < 2 || w.size () > 4 || w[0] != QLatin1String ("CQ")) return false;
        int i = 1;
        static QRegularExpression const dir {QStringLiteral ("^([0-9]{3}|[A-Z]{1,4})$")};
        if (w.size () >= 3 && !isCall (w[1]) && dir.match (w[1]).hasMatch ()) ++i;
        if (i >= w.size () || !isCall (w[i])) return false;
        ++i;
        if (i < w.size () && !isGrid4 (w[i])) return false;
        return i + 1 >= w.size ();
      }

      // testo libero di FT8/FT4/MSK144/Q65: 13 caratteri di questo alfabeto
      bool freeTextChars (QString const& s)
      {
        static QString const ok {QStringLiteral (" 0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZ+-./?")};
        for (auto const& c : s)
          if (!ok.contains (c)) return false;
        return true;
      }
    }

    Check check (QString const& message, int line)
    {
      Check c;
      QString const m = message.simplified ().toUpper ();
      if (m.isEmpty ()) {c.verdict = Verdict::Empty; return c;}
      QStringList const w = m.split (' ');
      bool standard = false;
      bool roleOk = false;
      if (isCq (w))
        {
          standard = true;
          roleOk = line == 6 || line == 7;
        }
      else if (w.size () >= 2 && isCall (w[0]) && isCall (w[1]))
        {
          Tail const t = tailOf (w.mid (2));
          standard = t != Tail::Other;
          switch (line)
            {
            case 1: roleOk = t == Tail::None || t == Tail::Grid; break;
            case 2: roleOk = t == Tail::Report || t == Tail::Grid || t == Tail::Exchange; break;
            case 3: roleOk = t == Tail::RReport || t == Tail::RGrid || t == Tail::RExchange; break;
            case 4: roleOk = t == Tail::Rrr || t == Tail::Rr73; break;
            case 5: roleOk = t == Tail::S73 || t == Tail::Rr73; break;
            default: roleOk = false;
            }
        }
      if (!standard)
        c.verdict = m.size () > 13 || !freeTextChars (m) ? Verdict::TooLong : Verdict::FreeText;
      else if (!roleOk)
        c.verdict = Verdict::WrongRole;
      return c;
    }

    Check checkFreeTextMs (QString const& message)
    {
      Check c;
      QString const m = message.simplified ().toUpper ();
      if (m.isEmpty ()) {c.verdict = Verdict::Empty; return c;}
      // FSK441 e JT6M (clean), JTMS e ISCAT (cleanTx): un carattere che uno dei due toglie non va in aria
      if (nbm::fsk441::clean (m) != m || nbm::fsk441::cleanTx (m, QStringLiteral ("JTMS")) != m)
        c.verdict = Verdict::FreeText;
      return c;
    }
  }
}
