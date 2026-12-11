// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (8/12, voce 10, proposte FSK441 1-4): vedi NbmFsk441Seq.hpp
#include "NbmFsk441Seq.hpp"

#include <QHash>
#include <QRegularExpression>

namespace nbm
{
  namespace fsk441
  {
    namespace
    {
      QRegularExpression const kReport {QStringLiteral ("^(R?)([2-5][6-9])$")};
      QRegularExpression const kRrr {QStringLiteral ("^RRRR?$")};

      QStringList words (QString const& text)
      {
        return clean (text).split (QLatin1Char {' '}, Qt::SkipEmptyParts);
      }

      bool sameCall (QString const& a, QString const& b)
      {
        return !a.isEmpty () && !b.isEmpty () && baseCall (a) == baseCall (b);
      }
    }

    Messages messages (QString const& myCall, QString const& hisCall, QString const& reportSent)
    {
      Messages m;
      QString const my = clean (myCall).trimmed ();
      QString const his = clean (hisCall).trimmed ();
      QString const rpt = kReport.match (reportSent.trimmed ()).hasMatch () ? reportSent.trimmed () : QStringLiteral ("26");
      if (!his.isEmpty () && !my.isEmpty ())
        {
          m.tx[1] = his + ' ' + my;
          m.tx[2] = his + ' ' + my + ' ' + rpt;
          m.tx[3] = his + ' ' + my + " R" + rpt;
        }
      m.tx[4] = QStringLiteral ("RRR");
      m.tx[5] = QStringLiteral ("73");
      m.tx[6] = my.isEmpty () ? QString {} : QStringLiteral ("CQ ") + my;
      return m;
    }

    QString clean (QString const& text)
    {
      QString out;
      out.reserve (text.size ());
      for (QChar c : text.toUpper ())
        {
          ushort const u = c.unicode ();
          bool const ok = (u >= '0' && u <= '9') || (u >= 'A' && u <= 'Z') || u == ' ' || u == '.' || u == ','
            || u == '?' || u == '/' || u == '#' || u == '$';
          out += ok ? c : QChar {' '};
        }
      return out.simplified ();
    }

    int durationDigit (int pingMs)
    {
      if (pingMs <= 5000) return 2;
      if (pingMs <= 20000) return 3;
      if (pingMs <= 120000) return 4;
      return 5;
    }

    int strengthDigit (int pingDb)
    {
      // S3 / S5 / S7 come 8 / 16 / 24 dB sul rumore del decoder (un'unita' S = circa 6 dB, il rumore sta verso S1);
      // da confrontare con MSHV sugli stessi WAV (proposta 12)
      if (pingDb <= 7) return 6;
      if (pingDb <= 15) return 7;
      if (pingDb <= 23) return 8;
      return 9;
    }

    // IC8TEM-Claude (10/12, voce 148, IC8TEM: «jt6m rapporti come fsk441»): in JT6M il dB della riga di MSHV
    // (decoder6m.cpp) e' il segnale di sincronismo sul rumore mediato fra i pezzi del ping, con l'audio portato al
    // livello fisso di NbmJt6mLevel.hpp: stessa scala di MSHV (ALL.TXT del 10/12: righe vere 0-44 dB, tipiche 5-15).
    // Con le soglie FSK441 7/15/23 i ping JT6M tipici davano quasi sempre 6-7. MSHV non fa il rapporto JT6M; per FSK441
    // il suo rapporto automatico (decoderms.cpp, «S-unit Hanbook 7.00» di LZ2HV) usa 5/11/15 dB: si usano quelle
    int strengthDigitJt6m (int pingDb)
    {
      if (pingDb < 5) return 6;
      if (pingDb < 11) return 7;
      if (pingDb < 15) return 8;
      return 9;
    }

    // IC8TEM-Claude (10/12, voce 148, IC8TEM: «anche iscat e mskms hanno i rapporti come fsk441»): il dB delle righe
    // ISCAT di MSHV (decoderiscat.cpp, colonna 2) e' il segnale mediato sul rumore, non dipende dal livello dell'audio.
    // Banco offline (nbm_ms_gen ISCAT-B «IV3KKW IC8TEM 26», rumore 300): ampiezza 300 -> -7 dB (al limite della
    // decodifica), 1000 -> -3/-2, 3000 -> -1/0, 10000 -> +1/+2. Soglie sulla stessa scala: -6 / -2 / +1
    int strengthDigitIscat (int db)
    {
      if (db < -6) return 6;
      if (db < -2) return 7;
      if (db < 1) return 8;
      return 9;
    }

    // IC8TEM-Claude (10/12, voce 148): MSKMS di MSHV (MSK144 v1) mette in colonna 4 il suo rapporto, calcolato da
    // GetStandardRPT con la durata in colonna 2 e i dB in colonna 3 (banco: 640 ms 20 dB -> 39). Stesse soglie qui,
    // cosi' il rapporto di NBMODES coincide con quello che MSHV mostra all'altro operatore
    int durationDigitMsk (int pingMs)
    {
      if (pingMs < 500) return 2;
      if (pingMs < 1000) return 3;
      if (pingMs < 5000) return 4;
      return 5;
    }

    Scale scaleFor (QString const& msMode)
    {
      if (msMode == QLatin1String ("JT6M")) return Scale::Jt6m;
      if (msMode == QLatin1String ("MSKMS")) return Scale::Mskms;
      if (msMode.startsWith (QLatin1String ("ISCAT"))) return Scale::Iscat;
      return Scale::Fsk441;
    }

    QString report (int maxPingMs, int maxPingDb, Scale scale)
    {
      if (maxPingMs <= 0) return QStringLiteral ("26");
      int const s = (scale == Scale::Jt6m || scale == Scale::Mskms) ? strengthDigitJt6m (maxPingDb)
        : scale == Scale::Iscat ? strengthDigitIscat (maxPingDb) : strengthDigit (maxPingDb);
      int const d = scale == Scale::Mskms ? durationDigitMsk (maxPingMs) : durationDigit (maxPingMs);
      return QString::number (d) + QString::number (s);
    }

    QString cleanTx (QString const& text, QString const& msMode)
    {
      if (msMode == QLatin1String ("JT6M")) return clean (text);
      if (!msMode.startsWith (QLatin1String ("ISCAT"))) return text;
      // geniscat di MSHV: alfabeto 0-9 A-Z spazio / . ? @ - (l'@ e' l'inizio del messaggio); il resto va in aria
      // come spazio
      QString out;
      for (QChar c : text.toUpper ())
        {
          ushort const u = c.unicode ();
          bool const ok = (u >= '0' && u <= '9') || (u >= 'A' && u <= 'Z') || u == ' ' || u == '/' || u == '.'
            || u == '?' || u == '-';
          out += ok ? c : QChar {' '};
        }
      return out.simplified ();
    }

    QString adifMode (QString const& msMode)
    {
      if (msMode.startsWith (QLatin1String ("ISCAT"))) return QStringLiteral ("ISCAT");
      if (msMode == QLatin1String ("MSKMS")) return QStringLiteral ("MSK144");
      return msMode;
    }

    QString baseCall (QString const& call)
    {
      QString best;
      for (auto const& p : call.trimmed ().toUpper ().split (QLatin1Char {'/'}, Qt::SkipEmptyParts))
        if (p.size () > best.size ()) best = p;
      return best;
    }

    bool looksLikeCall (QString const& token)
    {
      static QRegularExpression const call {QStringLiteral ("^[A-Z0-9/]{3,12}$")};
      static QRegularExpression const grid {QStringLiteral ("^[A-R]{2}[0-9]{2}([A-X]{2})?$")};
      if (!call.match (token).hasMatch () || grid.match (token).hasMatch ()) return false;
      if (kReport.match (token).hasMatch () || kRrr.match (token).hasMatch ()) return false;
      auto const b = baseCall (token);
      bool digit = false, letter = false;
      for (QChar c : b)
        {
          digit = digit || c.isDigit ();
          letter = letter || c.isLetter ();
        }
      return digit && letter && b.size () >= 3;
    }

    Received parse (QString const& text, QString const& myCall, QString const& hisCall)
    {
      Received r;
      auto const w = words (text);
      for (int i = 0; i < w.size (); ++i)
        {
          auto const& t = w[i];
          if (sameCall (t, myCall))
            {
              r.hasMy = true;
              if (r.other.isEmpty () && i + 1 < w.size () && looksLikeCall (w[i + 1]) && !sameCall (w[i + 1], myCall))
                r.other = w[i + 1];
              continue;
            }
          if (sameCall (t, hisCall))
            {
              r.hasHis = true;
              continue;
            }
          auto const m = kReport.match (t);
          if (m.hasMatch ())
            {
              // a parita' vince la R (chi la manda ha gia' ricevuto il mio rapporto)
              if (r.report.isEmpty () || (!r.rReport && !m.captured (1).isEmpty ()))
                {
                  r.report = m.captured (2);
                  r.rReport = !m.captured (1).isEmpty ();
                }
              continue;
            }
          if (kRrr.match (t).hasMatch ()) r.rrr = true;
          else if (t == QLatin1String ("73")) r.s73 = true;
        }
      if (!r.other.isEmpty () && sameCall (r.other, hisCall)) r.hasHis = true;
      return r;
    }

    Step next (int curNtx, QString const& text, QString const& myCall, QString const& hisCall)
    {
      Step s;
      auto const r = parse (text, myCall, hisCall);
      s.reportRcvd = r.report;
      bool const inQso = !hisCall.trimmed ().isEmpty () && curNtx >= 1 && curNtx <= 5;
      // per me ma da un altro: durante un QSO non si cambia corrispondente da soli
      if (inQso && r.hasMy && !r.other.isEmpty () && !r.hasHis)
        {
          s.reportRcvd.clear ();
          s.why = QStringLiteral ("per me da %1, ma il QSO e' con %2").arg (r.other, hisCall.trimmed ());
          return s;
        }
      auto const go = [&s] (int ntx, QString const& why) {
          s.ntx = ntx;
          s.why = why;
        };
      switch (curNtx)
        {
        case 1:
          if (!r.hasHis) break;
          if (!r.report.isEmpty () && r.rReport) go (4, QStringLiteral ("R+rapporto ricevuto: RRR"));
          else if (!r.report.isEmpty ()) go (3, QStringLiteral ("rapporto ricevuto: R+rapporto"));
          else if (r.hasMy) go (2, QStringLiteral ("risponde con i nominativi: rapporto"));
          break;
        case 2:
          if (r.rrr) {go (5, QStringLiteral ("RRR ricevuto: 73 e log")); s.log = true;}
          else if (!r.report.isEmpty () && r.rReport) go (4, QStringLiteral ("R+rapporto ricevuto: RRR"));
          else if (!r.report.isEmpty () && r.hasHis) go (3, QStringLiteral ("rapporto ricevuto: R+rapporto"));
          break;
        case 3:
          if (r.rrr || (r.s73 && r.hasHis)) {go (5, QStringLiteral ("%1 ricevuto: 73 e log").arg (r.rrr ? "RRR" : "73")); s.log = true;}
          else if (!r.report.isEmpty () && r.rReport) go (4, QStringLiteral ("R+rapporto ricevuto: RRR"));
          break;
        case 4:
          if (r.s73) {s.log = true; s.stopTx = true; s.why = QStringLiteral ("73 ricevuto: QSO completo, log e fine delle TX");}
          else if (r.rrr) {go (5, QStringLiteral ("RRR ricevuto: 73 e log")); s.log = true;}
          break;
        case 5:
          break;
        default:   // Tx6 (CQ) o nessun messaggio: risposta al CQ
          if (r.hasMy && !r.other.isEmpty ())
            {
              s.hisCall = r.other;
              if (!r.report.isEmpty () && r.rReport) go (4, QStringLiteral ("risposta con R+rapporto: RRR"));
              else if (!r.report.isEmpty ()) go (3, QStringLiteral ("risposta con rapporto: R+rapporto"));
              else go (2, QStringLiteral ("risposta al CQ: rapporto"));
            }
          break;
        }
      if (!s.ntx && !s.log) s.reportRcvd.clear ();
      return s;
    }

    Step pick (QString const& text, QString const& myCall)
    {
      auto s = next (6, text, myCall, {});
      if (s.ntx) return s;
      auto const w = words (text);
      // Il testo FSK441 arriva ripetuto e spesso con pezzi rovinati dal rumore
      // («! Q1IC8TEM CQ IC8TEM CQ IC8TEM»): vince il nominativo che ricorre di piu',
      // non quello in una posizione fissa.  A parita', il primo incontrato.
      auto best = [] (QStringList const& order, QHash<QString, int> const& n) {
        QString b;
        for (auto const& c : order)
          if (b.isEmpty () || n.value (c) > n.value (b)) b = c;
        return b;
      };
      QStringList order;
      QHash<QString, int> n;
      // 1) «CQ K1ABC», «CQ 370 K1ABC», «CQ DX K1ABC», ovunque nella riga
      for (int i = 0; i < w.size (); ++i)
        if (w[i] == QLatin1String ("CQ") || w[i] == QLatin1String ("QRZ"))
          for (int j = i + 1; j < w.size () && j <= i + 2; ++j)
            if (looksLikeCall (w[j]))
              {
                if (!sameCall (w[j], myCall))
                  {
                    if (!n.contains (w[j])) order << w[j];
                    ++n[w[j]];
                  }
                break;
              }
      s.hisCall = best (order, n);
      if (s.hisCall.isEmpty ())
        {
          // 2) «K1ABC G4XYZ 27»: trasmette il secondo della coppia di nominativi
          for (int i = 1; i < w.size (); ++i)
            if (looksLikeCall (w[i - 1]) && looksLikeCall (w[i]) && !sameCall (w[i], myCall))
              {
                if (!n.contains (w[i])) order << w[i];
                ++n[w[i]];
              }
          s.hisCall = best (order, n);
        }
      if (s.hisCall.isEmpty ())
        {
          // 3) altrimenti il nominativo piu' frequente della riga
          for (auto const& t : w)
            if (looksLikeCall (t) && !sameCall (t, myCall))
              {
                if (!n.contains (t)) order << t;
                ++n[t];
              }
          s.hisCall = best (order, n);
        }
      if (!s.hisCall.isEmpty ())
        {
          s.ntx = 1;
          s.why = QStringLiteral ("doppio clic: chiamo %1").arg (s.hisCall);
        }
      return s;
    }

    // ---- IC8TEM-Claude (11/12, voce 178): proposte FSK441 5, 7, 14, 17 (vedi NbmFsk441Seq.hpp) ----
    namespace
    {
      QRegularExpression const kGrid {QStringLiteral ("^[A-R]{2}[0-9]{2}([A-X]{2})?$")};
      QRegularExpression const kKHz {QStringLiteral ("^[0-9]{3}$")};
    }

    bool endsQso (QString const& txText)
    {
      auto const w = words (txText);
      return w.contains (QStringLiteral ("73")) && !w.contains (QStringLiteral ("CQ"));
    }

    int cqQsyKHz (QString const& text)
    {
      auto const w = words (text);
      // «CQ 375 K1ABC»: il numero subito dopo il CQ e un nominativo dopo (un pezzo di riga «CQ 375» da solo non basta)
      for (int i = 0; i + 2 < w.size (); ++i)
        if (w[i] == QLatin1String ("CQ") && kKHz.match (w[i + 1]).hasMatch () && looksLikeCall (w[i + 2]))
          return w[i + 1].toInt ();
      return -1;
    }

    qint64 qsyDialHz (qint64 dialHz, int kHz)
    {
      if (dialHz <= 0 || kHz < 0 || kHz > 999) return 0;
      return (dialHz / 1000000) * 1000000 + qint64 (kHz) * 1000;
    }

    qint64 randomDialHz (qint64 dialHz, bool toFsk441)
    {
      qint64 const from = toFsk441 ? kMsk1442mHz : kRandom2mHz;
      return qAbs (dialHz - from) <= 500 ? (toFsk441 ? kRandom2mHz : kMsk1442mHz) : 0;
    }

    Spot spot (QString const& text, QString const& myCall)
    {
      Spot sp;
      auto const w = words (text);
      // messaggio pulito, una sola copia: «CQ [nnn] K1ABC [griglia]» o «G4XYZ K1ABC [26|R26]»
      QString clean1;
      {
        int i = 0;
        if (w.value (0) == QLatin1String ("CQ"))
          {
            i = kKHz.match (w.value (1)).hasMatch () ? 2 : 1;
            if (i < w.size () && looksLikeCall (w[i])
                && (w.size () == i + 1 || (w.size () == i + 2 && kGrid.match (w[i + 1]).hasMatch ())))
              clean1 = w[i];
          }
        else if ((w.size () == 2 || (w.size () == 3 && kReport.match (w[2]).hasMatch ()))
                 && looksLikeCall (w[0]) && looksLikeCall (w[1]) && !sameCall (w[0], w[1]))
          clean1 = w[1];
      }
      // chi trasmette: dopo CQ/QRZ, altrimenti il secondo di una coppia di nominativi; vince il piu' ripetuto
      QStringList order;
      QHash<QString, int> n;
      auto add = [&] (QString const& c) {
          if (sameCall (c, myCall)) return;
          if (!n.contains (c)) order << c;
          ++n[c];
        };
      for (int i = 0; i < w.size (); ++i)
        if (w[i] == QLatin1String ("CQ") || w[i] == QLatin1String ("QRZ"))
          for (int j = i + 1; j < w.size () && j <= i + 2; ++j)
            if (looksLikeCall (w[j])) {add (w[j]); break;}
      if (order.isEmpty ())
        for (int i = 1; i < w.size (); ++i)
          if (looksLikeCall (w[i - 1]) && looksLikeCall (w[i]) && !sameCall (w[i - 1], w[i])) add (w[i]);
      QString call;
      for (auto const& c : order)
        if (call.isEmpty () || n.value (c) > n.value (call)) call = c;
      if (call.isEmpty ()) return sp;
      int copies = 0;
      for (auto const& t : w) if (t == call) ++copies;
      // una copia sola: messaggio pulito e nominativo intero (revisione: «CQ OH5» e' un ping tagliato, un nominativo
      // finisce con una lettera dopo l'ultima cifra)
      bool const whole = !baseCall (call).isEmpty () && baseCall (call).back ().isLetter ();
      if (copies < 2 && (call != clean1 || !whole)) return sp;
      sp.call = call;
      // locatore subito dopo il nominativo, in una qualunque delle copie
      for (int i = 0; i + 1 < w.size (); ++i)
        if (w[i] == call && kGrid.match (w[i + 1]).hasMatch () && w[i + 1] != QLatin1String ("RR73"))
          {
            sp.grid = w[i + 1];
            break;
          }
      return sp;
    }

    KstSked parseKstSked (QString const& text, qint64 dialHz)
    {
      KstSked k;
      static QRegularExpression const sep {QStringLiteral ("[^A-Z0-9.,]+")};
      static QRegularExpression const mhzKhz {QStringLiteral ("^(50|70|144|432|1296)[.,]([0-9]{3})[0-9]*$")};
      static QRegularExpression const khzAll {QStringLiteral ("^(50|70|144|432)([0-9]{3})$")};
      auto t = text.toUpper ().split (sep, Qt::SkipEmptyParts);
      for (auto& x : t)
        while (x.endsWith ('.') || x.endsWith (',')) x.chop (1);   // «sked 144.370.» a fine frase
      bool keyword = false, first = false, any = false;
      int period = -1;   // 1 = 1st, 0 = 2nd, del periodo di chi scrive salvo «U»
      bool you = false;
      qint64 const mhz = dialHz > 0 ? (dialHz / 1000000) * 1000000 : 0;
      for (int i = 0; i < t.size (); ++i)
        {
          auto const& x = t[i];
          if (x == QLatin1String ("SKED") || x == QLatin1String ("SKD") || x == QLatin1String ("QRV")) {keyword = true; continue;}
          if (x == QLatin1String ("FSK441") || x == QLatin1String ("FSK") || x == QLatin1String ("441"))
            {k.mode = QStringLiteral ("FSK441"); any = true; continue;}
          if (x == QLatin1String ("MSK144") || x == QLatin1String ("MSK")) {k.mode = QStringLiteral ("MSK144"); any = true; continue;}
          if (x == QLatin1String ("JT6M") || x == QLatin1String ("ISCAT") || x == QLatin1String ("JTMS"))
            {k.mode = x; any = true; continue;}
          first = x == QLatin1String ("1ST") || x == QLatin1String ("FIRST");
          if (first || x == QLatin1String ("2ND") || x == QLatin1String ("SECOND"))
            {
              period = first ? 1 : 0;
              auto const p = t.value (i - 1);
              you = p == QLatin1String ("U") || p == QLatin1String ("YOU") || p == QLatin1String ("UR")
                || p == QLatin1String ("YR") || p == QLatin1String ("YOUR");
              any = true;
              continue;
            }
          auto m = mhzKhz.match (x);
          if (m.hasMatch ()) {k.dialHz = m.captured (1).toLongLong () * 1000000 + m.captured (2).toLongLong () * 1000; any = true; continue;}
          m = khzAll.match (x);
          if (m.hasMatch ()) {k.dialHz = m.captured (1).toLongLong () * 1000000 + m.captured (2).toLongLong () * 1000; any = true; continue;}
          // «144 370»
          if ((x == QLatin1String ("144") || x == QLatin1String ("432") || x == QLatin1String ("50"))
              && kKHz.match (t.value (i + 1)).hasMatch ())
            {
              k.dialHz = x.toLongLong () * 1000000 + t[i + 1].toLongLong () * 1000;
              ++i;
              any = true;
              continue;
            }
          // «370»: kHz nella banda dove sono (revisione: non i numeri delle bande, «QRV 432» non e' 144,432)
          if (kKHz.match (x).hasMatch () && mhz > 0 && !k.dialHz && x != QLatin1String ("144") && x != QLatin1String ("432")
              && x != QLatin1String ("222"))
            {k.dialHz = mhz + x.toLongLong () * 1000; any = true;}
        }
      if (period >= 0) k.myFirst = you ? period : 1 - period;
      k.ok = keyword && any;
      if (!k.ok) return KstSked {};
      return k;
    }

    QString kstQrvText (QString const& mode, qint64 dialHz, bool txFirst)
    {
      QString const f = dialHz > 0 ? QString::number (double (dialHz) / 1e6, 'f', 3) : QString {};
      return QStringLiteral ("QRV %1 %2 %3").arg (mode, f, txFirst ? QStringLiteral ("1st") : QStringLiteral ("2nd")).simplified ();
    }

    QString kstTnxText (QString const& mode)
    {
      return QStringLiteral ("TNX QSO %1 73").arg (mode).simplified ();
    }
  }
}
