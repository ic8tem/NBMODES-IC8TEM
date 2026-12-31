// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (8/12, voce 10, proposte FSK441 1-4): vedi NbmFsk441Seq.hpp
#include "NbmFsk441Seq.hpp"

#include <QHash>
#include <QRegularExpression>
#include <QSettings>

namespace nbm
{
  namespace fsk441
  {
    namespace
    {
      QRegularExpression const kReport {QStringLiteral ("^(R?)([2-5][6-9])$")};
      QRegularExpression const kRrr {QStringLiteral ("^RRRR?$")};
      // IC8TEM-Claude (11/12, voce 148): con le macro di MSHV arrivano anche locatori («K1ABC IC8TEM JN70»,
      // «RR JN70») e l'RSQ a 3 cifre dei contest («559 001 JN70CN»)
      QRegularExpression const kRsq {QStringLiteral ("^(R?)([1-5][1-9][1-9])$")};
      QRegularExpression const kGrid {QStringLiteral ("^[A-R]{2}[0-9]{2}([A-X]{2})?$")};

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
      // IC8TEM-Claude (11/12, voce 148): il JTMS di MSHV calcola il rapporto (colonna 4, decoderms.cpp) con le
      // stesse soglie di MSKMS: durata 0.5/1/5 s, picco 5/11/15 dB
      if (msMode == QLatin1String ("MSKMS") || msMode == QLatin1String ("JTMS")) return Scale::Mskms;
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
      if (!msMode.startsWith (QLatin1String ("ISCAT")) && msMode != QLatin1String ("JTMS")) return text;
      // geniscat di MSHV: alfabeto 0-9 A-Z spazio / . ? @ - (l'@ e' l'inizio del messaggio); il resto va in aria
      // come spazio. Voce 148 (11/12): il JTMS (cc_JTMS_TX) ha lo stesso alfabeto, con «_» e «@» riservati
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

    Received parse (QString const& text, QString const& myCall, QString const& hisCall, int exchange)
    {
      Received r;
      auto const w = words (text);
      bool const cq = w.contains (QStringLiteral ("CQ")) || w.contains (QStringLiteral ("QRZ"));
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
          // voce 148: locatore (non RR73), «RR» o «R» davanti = locatore confermato (Tx3 delle macro col locatore)
          if (exchange == MacroGrid && t != QLatin1String ("RR73") && kGrid.match (t).hasMatch ())
            {
              bool const rr = i > 0 && (w[i - 1] == QLatin1String ("RR") || w[i - 1] == QLatin1String ("R"));
              if (r.grid.isEmpty () || (rr && !r.rGrid))
                {
                  r.grid = t;
                  r.rGrid = rr;
                }
              continue;
            }
          auto m = kReport.match (t);
          // «CQ 155 K1ABC»: 155 e' una frequenza, non un RSQ; RSQ solo col tipo di macro «RSQ e numero progressivo»
          // (revisione: in FSK441 il rumore incolla cifre, «266» non deve diventare un rapporto)
          if (!m.hasMatch () && !cq && exchange == MacroContest) m = kRsq.match (t);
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
          // voce 148: le macro di serie di MSKMS (gruppo MSK di MSHV) mandano «K1ABC IC8TEM RR73» = RRR e 73
          else if (t == QLatin1String ("RR73")) r.rrr = r.s73 = true;
        }
      if (!r.other.isEmpty () && sameCall (r.other, hisCall)) r.hasHis = true;
      // un locatore conta come risposta solo se la riga e' per me o e' «RR <locatore>», mai in un CQ
      if (cq || !(r.hasMy || r.rGrid))
        {
          r.grid.clear ();
          r.rGrid = false;
        }
      return r;
    }

    Step next (int curNtx, QString const& text, QString const& myCall, QString const& hisCall, int exchange)
    {
      Step s;
      auto const r = parse (text, myCall, hisCall, exchange);
      // voce 148: con le macro del locatore il locatore fa da rapporto («RR <locatore>» da R+rapporto)
      bool const rep = !r.report.isEmpty () || !r.grid.isEmpty ();
      bool const rRep = (!r.report.isEmpty () && r.rReport) || r.rGrid;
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
          if (rRep) go (4, QStringLiteral ("R+rapporto ricevuto: RRR"));
          else if (rep) go (3, QStringLiteral ("rapporto ricevuto: R+rapporto"));
          else if (r.hasMy) go (2, QStringLiteral ("risponde con i nominativi: rapporto"));
          break;
        case 2:
          if (r.rrr) {go (5, QStringLiteral ("RRR ricevuto: 73 e log")); s.log = true;}
          else if (rRep) go (4, QStringLiteral ("R+rapporto ricevuto: RRR"));
          else if (rep && r.hasHis) go (3, QStringLiteral ("rapporto ricevuto: R+rapporto"));
          break;
        case 3:
          if (r.rrr || (r.s73 && r.hasHis)) {go (5, QStringLiteral ("%1 ricevuto: 73 e log").arg (r.rrr ? "RRR" : "73")); s.log = true;}
          else if (rRep) go (4, QStringLiteral ("R+rapporto ricevuto: RRR"));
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
              if (rRep) go (4, QStringLiteral ("risposta con R+rapporto: RRR"));
              else if (rep) go (3, QStringLiteral ("risposta con rapporto: R+rapporto"));
              else go (2, QStringLiteral ("risposta al CQ: rapporto"));
            }
          break;
        }
      if (!s.ntx && !s.log) s.reportRcvd.clear ();
      return s;
    }

    bool wholeForMe (QString const& text, QString const& myCall, QString const& hisCall, int exchange)
    {
      auto const w = words (text);
      int const n = w.size ();
      if (n < 3 || myCall.trimmed ().isEmpty () || hisCall.trimmed ().isEmpty () || sameCall (myCall, hisCall)) return false;
      // parola che non e' un nominativo ma porta lo scambio: rapporto, RRR, 73, locatore; vuota = niente di noto
      auto const payloadOf = [exchange] (QString const& t) {
          if (kRrr.match (t).hasMatch ()) return QStringLiteral ("RRR");
          if (kReport.match (t).hasMatch () || t == QLatin1String ("73") || t == QLatin1String ("RR73")) return t;
          if (exchange == MacroGrid && kGrid.match (t).hasMatch ()) return t;
          return QString {};
        };
      QStringList payloads {QString {}};
      for (auto const& t : w)
        {
          auto const p = payloadOf (t);
          if (!p.isEmpty () && !payloads.contains (p)) payloads << p;
        }
      // la riga deve essere il giro di uno solo di questi messaggi: «mio suo», «mio suo X», «mio suo X X»
      for (auto const& x : payloads)
        for (int copies = x.isEmpty () ? 0 : 1; copies <= (x.isEmpty () ? 0 : 2); ++copies)
          {
            int const len = 2 + copies;
            auto const equal = [&] (QString const& t, int k) {
                return k == 0 ? sameCall (t, myCall) : k == 1 ? sameCall (t, hisCall) : payloadOf (t) == x;
              };
            auto const full = [&] (int k) {
                return k == 0 ? myCall.trimmed ().toUpper () : k == 1 ? hisCall.trimmed ().toUpper ()
                  : x == QLatin1String ("RRR") ? QStringLiteral ("RRRR") : x;
              };
            // prima e ultima parola: anche tagliate dal ping o sporcate dal rumore, ma non un altro scambio o nominativo
            auto const edge = [&] (QString const& t, int k, bool tail) {
                if (equal (t, k) || (tail ? full (k).endsWith (t) : full (k).startsWith (t))) return true;
                return payloadOf (t).isEmpty () && !looksLikeCall (t);
              };
            for (int phase = 0; phase < len; ++phase)
              {
                bool ok = true, whole = false;
                for (int i = 0; ok && i < n; ++i)
                  {
                    int const k = (phase + i) % len;
                    ok = i == 0 ? edge (w[i], k, true) : i == n - 1 ? edge (w[i], k, false) : equal (w[i], k);
                    if (!ok || k || i + len > n) continue;
                    bool copy = true;
                    for (int j = 0; j < len; ++j) copy = copy && equal (w[i + j], j);
                    // senza scambio deve ricominciare col mio nominativo: se no il rapporto puo' essere stato tagliato
                    if (copy && !copies)
                      copy = i + len < n && w[i + len].size () >= 2
                        && (sameCall (w[i + len], myCall) || full (0).startsWith (w[i + len]));
                    whole = whole || copy;
                  }
                if (ok && whole) return true;
              }
          }
      return false;
    }

    bool freshPeriod (int hhmmss, int nowSecondOfDay, double trPeriod)
    {
      int const start = hhmmss / 10000 * 3600 + hhmmss / 100 % 100 * 60 + hhmmss % 100;
      int const age = ((nowSecondOfDay - start) % 86400 + 86400) % 86400;
      return trPeriod > 0 && age < 2 * trPeriod;
    }

    Step pick (QString const& text, QString const& myCall, int exchange)
    {
      auto s = next (6, text, myCall, {}, exchange);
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
      // unione 1.9.0: kGrid e' gia' definita in cima al file (voce 148), qui solo kKHz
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

    // ---- voce 148: macro come MSHV (hvmakros.cpp, SetDefaultMacrosRep/Grid/Contest e SetDefaultMacros_b) ----
    QStringList defaultMacrosA (int region, int kind)
    {
      bool const r1 = region <= 0 || region > 2;
      if (kind == MacroGrid)
        {
          if (r1)
            return {"%T %M", "%T %M %G4", "%T %M RR %G4", "RRRR RRRR %M", "73 %M %G4", "CQ %M", "CQ %QRG %M"};
          return {"%T %M", "%T %M %G4", "RR %G4", "RRR", "73", "CQ %M", "CQ %QRG %M"};
        }
      if (kind == MacroContest)   // in MSHV uguali per le tre regioni
        return {"%T %M", "%T %M %R %N %G6", "%T %M R%R %N %G6", "RRRR RRRR %M", "73 %M", "CQ TEST %M", "CQ TEST %QRG %M"};
      if (r1)
        return {"%T %M", "%T %M %R %R", "%T %M R%R R%R", "RRRR RRRR %M", "73 %M", "CQ %M", "CQ %QRG %M"};
      return {"%T %M", "%T %M %R", "R%R", "RRR", "73", "CQ %M", "CQ %QRG %M"};
    }

    QStringList defaultMacrosB ()
    {
      // «Standard» di MSHV per MSK, FT, Q65, JT65
      return {"%T %M %G4", "%T %M %R", "%T %M R%R", "%T %M RR73", "%T %M 73", "CQ %M %G4", "CQ %QRG %M %G4"};
    }

    bool macroGroupA (QString const& msMode)
    {
      return msMode != QLatin1String ("MSKMS");
    }

    Macros loadMacros (QSettings * settings)
    {
      Macros m;
      if (settings)
        {
          m.region = qBound (0, settings->value (QStringLiteral ("NBM/MsMacros/Region"), 0).toInt (), 2);
          m.kind = qBound (0, settings->value (QStringLiteral ("NBM/MsMacros/Kind"), int (MacroReport)).toInt (), 2);
          m.a = settings->value (QStringLiteral ("NBM/MsMacros/A")).toStringList ();
          m.b = settings->value (QStringLiteral ("NBM/MsMacros/B")).toStringList ();
          m.rsq = settings->value (QStringLiteral ("NBM/MsMacros/Rsq"), m.rsq).toString ().trimmed ();
          m.serial = qBound (1, settings->value (QStringLiteral ("NBM/MsMacros/Serial"), 1).toInt (), 999);
          m.qrg = settings->value (QStringLiteral ("NBM/MsMacros/Qrg")).toString ().trimmed ();
        }
      // RSQ come lo controlla MSHV: R 1-5, S e Q almeno 1
      // IC8TEM-Claude (11/12, revisione 1.9.0): regex compilate una volta sola (prima a ogni chiamata, cioe' a ogni
      // riga MS decodificata su PC vecchi)
      static QRegularExpression const rsqOk {QStringLiteral ("^[1-5][1-9][1-9]$")};
      static QRegularExpression const qrgOk {QStringLiteral ("^[0-9]{3}$")};
      if (!rsqOk.match (m.rsq).hasMatch ()) m.rsq = QStringLiteral ("599");
      if (!qrgOk.match (m.qrg).hasMatch ()) m.qrg.clear ();
      // una lista incompleta (chiave rovinata a mano) si completa con quelle di serie, riga per riga
      auto complete = [] (QStringList & l, QStringList const& def) {
          while (l.size () < 7) l << QString {};
          while (l.size () > 7) l.removeLast ();
          for (int i = 0; i < 7; ++i)
            if (l[i].trimmed ().isEmpty ()) l[i] = def[i];
        };
      complete (m.a, defaultMacrosA (m.region, m.kind));
      complete (m.b, defaultMacrosB ());
      return m;
    }

    namespace
    {
      // IC8TEM-Claude (11/12, revisione 1.9.0): le macro lette dall'ini, tenute finche' saveMacros non le cambia
      // (OK della finestra Macro MS, numero progressivo dopo un QSO registrato). Solo thread GUI
      struct MacrosCache
      {
        QSettings * settings {nullptr};
        bool valid {false};
        Macros macros;
      };
      MacrosCache & macrosCache ()
      {
        static MacrosCache c;
        return c;
      }
    }

    Macros const& cachedMacros (QSettings * settings)
    {
      auto & c = macrosCache ();
      if (!c.valid || c.settings != settings)
        {
          c.macros = loadMacros (settings);
          c.settings = settings;
          c.valid = true;
        }
      return c.macros;
    }

    void invalidateMacrosCache ()
    {
      macrosCache ().valid = false;
    }

    void saveMacros (QSettings * settings, Macros const& m)
    {
      invalidateMacrosCache ();   // revisione 1.9.0: la prossima cachedMacros rilegge le chiavi appena scritte
      if (!settings) return;
      settings->setValue (QStringLiteral ("NBM/MsMacros/Region"), m.region);
      settings->setValue (QStringLiteral ("NBM/MsMacros/Kind"), m.kind);
      settings->setValue (QStringLiteral ("NBM/MsMacros/A"), m.a);
      settings->setValue (QStringLiteral ("NBM/MsMacros/B"), m.b);
      settings->setValue (QStringLiteral ("NBM/MsMacros/Rsq"), m.rsq);
      settings->setValue (QStringLiteral ("NBM/MsMacros/Serial"), m.serial);
      settings->setValue (QStringLiteral ("NBM/MsMacros/Qrg"), m.qrg);
    }

    namespace
    {
      // %O/%H e %SO/%SH come DetectCallSufix di MSHV (hvtxw.cpp): la parte dopo la prima cifra del nominativo
      // (IC8TEM -> «TEM», con la cifra «8TEM»; LZ2HV/P -> «HV/P»; OE/LZ2HV -> «HV»; S51A -> «1A», come MSHV)
      QString suffixOf (QString const& call, bool withDigit)
      {
        QString c = call;
        int const slash = c.indexOf ('/');
        if (slash >= 0 && slash < c.size () - 1 - slash) c = c.mid (slash + 1);   // «OE/LZ2HV»: via il prefisso
        for (int i = 0; i < c.size (); ++i)
          if (c[i].isDigit ()) return c.mid (withDigit ? i : i + 1);
        return {};
      }
    }

    QString expandMacro (QString const& macro, MacroFields const& f)
    {
      QString t = macro.toUpper ();
      QString const my = f.myCall.trimmed ().toUpper ();
      QString const his = f.hisCall.trimmed ().toUpper ();
      if (his.isEmpty () && (t.contains (QLatin1String ("%T")) || t.contains (QLatin1String ("%H"))
                             || t.contains (QLatin1String ("%SH"))))
        return {};
      QString const grid = f.myGrid.trimmed ().toUpper ();
      // prima i segnaposto lunghi, poi quelli corti che ne sono l'inizio (%SO prima di %O, %G6 e %G4 prima di nessuno)
      t.replace (QLatin1String ("%QRG"), f.qrg.trimmed ());
      t.replace (QLatin1String ("%G6"), f.grid6 ? grid.left (6) : grid.left (4));   // MSHV: 6 solo nel gruppo A
      t.replace (QLatin1String ("%G4"), grid.left (4));
      t.replace (QLatin1String ("%SO"), suffixOf (my, true));
      t.replace (QLatin1String ("%SH"), suffixOf (his, true));
      t.replace (QLatin1String ("%O"), suffixOf (my, false));
      t.replace (QLatin1String ("%H"), suffixOf (his, false));
      t.replace (QLatin1String ("%M"), my);
      t.replace (QLatin1String ("%T"), his);
      t.replace (QLatin1String ("%R"), f.report.trimmed ());
      t.replace (QLatin1String ("%N"), f.serial.trimmed ());
      return t.simplified ();
    }

    Messages messagesFromMacros (QStringList const& macros, MacroFields const& f)
    {
      Messages m;
      for (int i = 1; i <= 7; ++i) m.tx[i] = expandMacro (macros.value (i - 1), f);
      return m;
    }

    MacroFields macroFields (Macros const& m, QString const& msMode, QString const& myCall, QString const& hisCall,
                             QString const& myGrid, QString const& pingReport, qint64 dialHz)
    {
      MacroFields f;
      bool const a = macroGroupA (msMode);
      f.myCall = myCall;
      f.hisCall = hisCall;
      f.myGrid = myGrid;
      f.grid6 = a;
      // MSHV: col tipo «RSQ e numero progressivo» (solo gruppo A) %R e' l'RSQ scritto dall'operatore
      f.report = a && m.kind == MacroContest ? m.rsq : pingReport;
      f.serial = QStringLiteral ("%1").arg (qBound (1, m.serial, 999), 3, 10, QLatin1Char {'0'});
      // MSHV: %QRG = le 3 cifre del campo QRG, o quelle dei kHz della radio (SetQrgFromRig)
      f.qrg = !m.qrg.isEmpty () ? m.qrg
        : dialHz > 0 ? QStringLiteral ("%1").arg (int ((dialHz / 1000) % 1000), 3, 10, QLatin1Char {'0'}) : QString {};
      return f;
    }

    int exchangeFor (Macros const& m, QString const& msMode)
    {
      return macroGroupA (msMode) ? m.kind : int (MacroReport);
    }
  }
}
