// NBMODES-IC8TEM - N2 (GPLv3)
#include "NbmFalseDecode.hpp"
#include "NbmFalseDecodeWeights.hpp"

// IC8TEM-Claude (11/12, voce 11, revisione): la soglia deve venire dallo stesso addestramento dei pesi
static_assert (nbm::kN2Threshold == nbm::n2::kThreshold, "kN2Threshold diversa dalla soglia dei pesi della N2: vedi tools/n2/LEGGIMI.md");

#include <QRegularExpression>
#include <QStringList>
#include <cmath>

#include "logbook/AD1CCty.hpp"
#include "NbmNetLearn.hpp"

#include <QHash>

namespace nbm
{
  namespace
  {
    QRegularExpression const lineRe {R"(^\s*(\d+)\s+(-?\d+)\s+(-?[\d.]+)\s+(\d+)\s+~\s+(.*)$)"};
    QRegularExpression const flagsRe {R"(\s{2,}(\?|a\d|\?\s+a\d)\s*$)"};
    QRegularExpression const stdRe {R"(^[A-Z0-9]{1,2}[0-9][A-Z]{1,4}$|^[0-9][A-Z][0-9][A-Z]{1,3}$)"};
    QRegularExpression const gridRe {R"(^[A-R]{2}[0-9]{2}$)"};
    QRegularExpression const repRe {R"(^R?[+-]\d\d$)"};

    QString bare (QString s) { s.remove ('<'); s.remove ('>'); return s; }
    int digits (QString const& s) { int n = 0; for (auto c : s) if (c.isDigit ()) ++n; return n; }

    double distanceKm (double la1, double lo1, double la2, double lo2)
    {
      constexpr double r = M_PI / 180.;
      double const c = std::sin (la1 * r) * std::sin (la2 * r) + std::cos (la1 * r) * std::cos (la2 * r) * std::cos ((lo1 - lo2) * r);
      return std::acos (std::max (-1., std::min (1., c))) * 6371.;
    }
  }

  std::vector<float> n2Features (QString const& line, AD1CCty const * cty)
  {
    auto const m = lineRe.match (line);
    if (!m.hasMatch ()) return {};
    float const snr = m.captured (2).toFloat ();
    float const dt = m.captured (3).toFloat ();
    QString rest = m.captured (5);
    while (rest.endsWith (' ')) rest.chop (1);
    QString flags;
    auto const fm = flagsRe.match (rest);
    if (fm.hasMatch ())
      {
        flags = fm.captured (1);
        rest = rest.left (fm.capturedStart ());
      }
    auto const w = rest.split (' ', Qt::SkipEmptyParts);
    bool const iscq = !w.isEmpty () && w[0] == QLatin1String ("CQ");
    QStringList words = iscq ? QStringList {w.mid (1)} : w;
    if (iscq && words.size () >= 2 && !stdRe.match (bare (words[0])).hasMatch () && words[0].size () <= 4)
      {
        bool alpha = true;
        for (auto c : words[0]) if (!c.isLetter ()) alpha = false;
        if (alpha) words = words.mid (1);          // CQ DX, CQ NA, ...
      }
    QString const c1 = words.value (0);
    QString const c2 = words.value (1);
    QString const last = words.isEmpty () ? QString {} : words.last ();
    // voce 844: in «IZ0DZX JN61» la stazione e' la prima parola, il locatore non e' un nominativo giapponese
    bool const callGrid = !iscq && w.size () == 2 && c2 != QLatin1String ("RR73") && gridRe.match (c2).hasMatch ();
    QString const sender = iscq || callGrid ? c1 : c2;
    bool const std1 = stdRe.match (bare (c1)).hasMatch ();
    bool const std2 = !c2.isEmpty () && stdRe.match (bare (c2)).hasMatch ();
    bool const hasgrid = gridRe.match (last).hasMatch () && last != QLatin1String ("RR73");
    bool const isrep = repRe.match (last).hasMatch ();
    bool const is73 = last == QLatin1String ("RR73") || last == QLatin1String ("73") || last == QLatin1String ("RRR");
    bool const free = !(std1 && (std2 || iscq));
    bool entity = false;
    float gd = 0.f;
    if (cty && !sender.isEmpty ())
      {
        auto const rec = cty->lookup (bare (sender));
        entity = !std::isnan (rec.latitude);
        if (entity && hasgrid)
          {
            double const lon = (last[0].unicode () - 'A') * 20 - 180 + (last[2].unicode () - '0') * 2 + 1;
            double const lat = (last[1].unicode () - 'A') * 10 - 90 + (last[3].unicode () - '0') + 0.5;
            gd = float (distanceKm (lat, lon, rec.latitude, -rec.longtitude) / 20000.);   // cty.dat: + = Ovest
          }
      }
    return {snr / 30.f, dt / 2.f, float (std::min (std::abs (dt - 0.2f), 3.f) / 2.f), float (iscq), float (hasgrid),
            float (isrep), float (is73), float (free), float (std1), float (std2), float (entity), gd,
            float (flags.contains ('?')), float (flags.contains ('a')),
            float (c1.startsWith ('<') || c2.startsWith ('<')), float (sender.size ()) / 10.f,
            float (digits (c1)) / 4.f, float (digits (c2)) / 4.f, float (w.size () == 2 && !iscq),
            float (last == QLatin1String ("R")), float (entity && hasgrid && gd > 0.15f)};
  }

  namespace
  {
    float n2Eval (QString const& line, AD1CCty const * cty, QString const& myCall, bool * byNet);
  }

  float n2TrueProbability (QString const& line, AD1CCty const * cty, QString const& myCall)
  {
    return n2Eval (line, cty, myCall, nullptr);
  }

  namespace
  {
  float n2Eval (QString const& line, AD1CCty const * cty, QString const& myCall, bool * byNet)
  {
    if (byNet) *byNet = false;
    // casi che la rete non ha visto in addestramento: non si giudicano
    auto const m = lineRe.match (line);
    if (!m.hasMatch ()) return 1.f;
    QString msg = m.captured (5);
    auto const fm = flagsRe.match (msg);
    if (fm.hasMatch ()) msg = msg.left (fm.capturedStart ());
    auto const w = msg.split (' ', Qt::SkipEmptyParts);
    if (msg.contains (QLatin1String ("RR73;"))) return 1.f;                 // DXpedition, messaggio composto
    if (!myCall.isEmpty ())
      for (auto const& t : w)
        if (bare (t).section ('/', 0, 0) == myCall.section ('/', 0, 0) || bare (t) == myCall) return 1.f;   // per me
    for (auto const& t : w)
      if (t.contains ('/') && !t.startsWith ('<'))
        for (auto const& part : t.split ('/'))
          if (stdRe.match (part).hasMatch ()) return 1.f;                   // portatile W1AW/7, EA8/DL1ABC
    bool anyStd = false;
    for (auto const& t : w) if (stdRe.match (bare (t)).hasMatch ()) anyStd = true;
    if (!anyStd)
      {
        // testo libero: dubbio solo se c'e' una "parola" lunga di lettere e cifre mescolate (UZQ9QTK6IFP1I)
        for (auto const& t : w)
          {
            int letters = 0, nums = 0;
            for (auto c : t) { if (c.isLetter ()) ++letters; else if (c.isDigit ()) ++nums; }
            if (t.size () >= 7 && letters && nums) return 0.f;
          }
        return 1.f;
      }
    auto const x = n2Features (line, cty);
    if (int (x.size ()) != n2::kIn) return 1.f;          // riga non riconosciuta: non si giudica
    if (byNet) *byNet = true;
    float z = n2::B2;
    for (int j = 0; j < n2::kHid; ++j)
      {
        float a = n2::B1[j];
        for (int i = 0; i < n2::kIn; ++i) a += x[i] * n2::W1[i * n2::kHid + j];
        z += std::tanh (a) * n2::W2[j];
      }
    return 1.f / (1.f + std::exp (-z));
  }
  }

  // IC8TEM-Claude (11/12, voce 11): apprendimento locale della N2
  namespace
  {
    // known: stazione gia' lavorata, utente LoTW o in CALL3.TXT: se non torna non e' una prova di decodifica falsa
    // (revisione: QSB o «solo CQ» facevano contare come false righe vere)
    struct N2Pending {QString period; double z; qint64 t; bool known;};
    // ultimo e penultimo periodo in cui si e' sentito un mittente: una riga e' vera anche se il mittente era gia' stato
    // sentito in un periodo PRIMA (revisione: altrimenti l'ultima riga di ogni stazione contava sempre come falsa)
    // learnedT: ultimo esito imparato da questo mittente; uno solo ogni 30 minuti, se no le stazioni che trasmettono
    // tanto pesano piu' delle altre (revisione)
    struct N2Heard {QString period; qint64 t {0}; QString prevPeriod; qint64 prevT {0}; qint64 learnedT {-1};};
    struct N2Learner
    {
      // limiti: la correzione non puo' ribaltare la rete (a fra 0,5 e 2, b fra -2 e +2) e serve a qualcosa solo dopo
      // 300 esiti (qualche ora di FT8)
      LearnedCalib calib {LearnedCalib::Limits {0.5, 2.0, -2.0, 2.0, 300, 0.01, 0.002}};
      QHash<QString, N2Pending> pending;
      QHash<QString, N2Heard> heard;
      QString context;
      qint64 lastLine {0};
      qint64 lastExpire {0};
      void expire (qint64 now)
      {
        if (now >= lastExpire && now - lastExpire < 10000 && pending.size () < 4000) return;
        lastExpire = now;
        for (auto it = heard.begin (); it != heard.end ();)
          if (now < it->t || now - it->t > kN2OutcomeMs) it = heard.erase (it); else ++it;
        while (heard.size () > 20000) heard.erase (heard.begin ());
        for (auto it = pending.begin (); it != pending.end ();)
          {
            // orologio tornato indietro (cambio d'ora del PC): l'attesa si chiude senza imparare
            if (now < it->t) {it = pending.erase (it); continue;}
            if (now - it->t > kN2OutcomeMs) {if (!it->known) calib.learn (it->z, 0); it = pending.erase (it);}
            else ++it;
          }
        // al massimo 3000 righe in attesa: si scartano le piu' vecchie senza imparare
        while (pending.size () > 3000)
          {
            auto oldest = pending.begin ();
            for (auto it = pending.begin (); it != pending.end (); ++it) if (it->t < oldest->t) oldest = it;
            pending.erase (oldest);
          }
      }
    };
    N2Learner& learner () {static N2Learner l; return l;}
    QString senderKey (QString const& s) {return bare (s).section ('/', 0, 0).toUpper ();}
  }

  bool n2TrainedOnReal () {return n2::kTrainedOnReal;}
  LearnedCalib& n2Calib () {return learner ().calib;}
  int n2Pending () {return learner ().pending.size ();}
  void n2ResetLearning () {n2DropPending (); learner ().calib.reset (); learner ().context.clear ();}
  void n2DropPending ()
  {
    auto& l = learner ();
    if (!l.pending.isEmpty ()) l.pending.clear ();
    if (!l.heard.isEmpty ()) l.heard.clear ();
    l.lastLine = 0;
  }

  void n2Seen (QString const& sender, QString const& period, qint64 nowMs, QString const& context)
  {
    auto& l = learner ();
    // banda o modo cambiati, oppure righe ferme da piu' di 3 minuti (Monitor spento, sospensione): i mittenti in
    // attesa non possono tornare, si scartano senza imparare (revisione: diventavano tutti «falsi» in un colpo solo)
    if ((!context.isEmpty () && context != l.context) || (l.lastLine && (nowMs < l.lastLine || nowMs - l.lastLine > kN2SilenceMs)))
      n2DropPending ();
    if (!context.isEmpty ()) l.context = context;
    l.lastLine = nowMs;
    if (!sender.isEmpty ())
      {
        auto& h = l.heard[senderKey (sender)];
        if (h.period != period)
          {
            h.prevPeriod = h.period;
            h.prevT = h.t;
            h.period = period;
          }
        h.t = nowMs;
      }
    if (!sender.isEmpty () && !l.pending.isEmpty ())
      {
        auto it = l.pending.find (senderKey (sender));
        if (it != l.pending.end () && it->period != period)
          {
            l.calib.learn (it->z, 1);
            l.pending.erase (it);
            l.heard[senderKey (sender)].learnedT = nowMs;
          }
      }
    l.expire (nowMs);
  }

  N2Verdict n2Judge (QString const& line, AD1CCty const * cty, QString const& myCall, QString const& sender,
                     QString const& period, qint64 nowMs, bool known)
  {
    N2Verdict v;
    bool byNet = false;
    v.pBase = n2Eval (line, cty, myCall, &byNet);
    v.p = v.pBase;
    v.judged = byNet;
    if (byNet)
      {
        auto& l = learner ();
        double const z = logit (v.pBase);
        v.p = l.calib.pInUse (z);
        QString const key = senderKey (sender);
        auto const h = l.heard.find (key);
        bool const recent = h != l.heard.end () && h->learnedT >= 0 && nowMs >= h->learnedT && nowMs - h->learnedT <= kN2OutcomeMs;
        if (key.isEmpty () || recent || l.pending.contains (key))
          ;                                         // un esito per stazione ogni 30 minuti
        else if (h != l.heard.end () && !h->prevPeriod.isEmpty () && h->prevPeriod != period
                 && nowMs >= h->prevT && nowMs - h->prevT <= kN2OutcomeMs)
          {
            l.calib.learn (z, 1);                   // gia' sentito in un altro periodo poco fa: vera
            h->learnedT = nowMs;
          }
        else l.pending.insert (key, {period, z, nowMs, known});
      }
    v.doubtful = v.p < kN2Threshold;
    return v;
  }

  // N5 (8/12, voce 24): misure in docs/COMMIT-MANCANTI.md, voce 24
  QString& n5LineMode ()
  {
    static QString m;
    return m;
  }

  bool n5MsTextMode (QString const& mode)
  {
    auto const m = mode.toUpper ();
    return m == QLatin1String ("JTMS") || m == QLatin1String ("FSK441") || m == QLatin1String ("FSK315")
      || m.startsWith (QLatin1String ("ISCAT")) || m == QLatin1String ("JT6M");
  }

  bool n5MsSuspect (QString const& message, QString const& myCall, QString const& dxCall)
  {
    static QRegularExpression const msRepRe {R"(^R?[23][6-9]$)"};
    static QStringList const keys {"CQ", "QRZ", "RRR", "RR73", "RO", "73"};
    auto const toks = message.toUpper ().split (' ', Qt::SkipEmptyParts);
    if (toks.isEmpty ()) return true;
    // IC8TEM-Claude (11/12, voce 11, righe JT6M vere del 10/12 con DH8BQA e IZ8DSX): «RRRR», «RRRRR» valgono RRR
    static QRegularExpression const manyRRe {R"(^R{3,}$)"};
    auto const isKey = [&] (QString const& t) {return keys.contains (t) || msRepRe.match (t).hasMatch () || manyRRe.match (t).hasMatch ();};
    bool shortOnly = true;
    for (auto const& t : toks)
      if (!isKey (t) || t == QLatin1String ("CQ") || t == QLatin1String ("QRZ")) shortOnly = false;
    if (shortOnly) return false;                       // RRR, 73, R27 da soli
    auto const my = myCall.toUpper ().section ('/', 0, 0);
    auto const dx = dxCall.toUpper ().section ('/', 0, 0);
    QStringList calls;
    bool key = false;
    for (auto const& t : toks)
      {
        if (isKey (t)) key = true;
        auto const b = bare (t);
        bool call = !b.isEmpty () && (b == my || b == dx);
        for (auto const& part : b.split ('/'))
          if (stdRe.match (part).hasMatch ()) call = true;
        if (!call && b.size () >= 3)
          {
            bool alnum = true;
            for (auto c : b) if (!c.isLetterOrNumber ()) alnum = false;
            for (auto const& c : {my, dx})
              if (alnum && c.size () > b.size () && c.endsWith (b)) call = true;   // «TEM» di IC8TEM
          }
        // IC8TEM-Claude (11/12, voce 11, righe JT6M vere del 10/12: «TKG13R?117ZR/UDH8BQA RRRR», «4YJJIC8TEM4EA3N...»): il mio
        // nominativo o quello del DX intero dentro un pezzo rovinato conta come quel nominativo (una volta sola)
        QString name = b;
        if (!call && b.size () >= 5)
          for (auto const& c : {my, dx})
            if (c.size () >= 4 && b.contains (c)) {call = true; name = c;}
        if (call && !calls.contains (name)) calls << name;
      }
    return calls.size () < (key ? 1 : 2);
  }
}
