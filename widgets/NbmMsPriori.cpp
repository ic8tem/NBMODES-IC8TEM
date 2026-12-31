// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (8/12, voce 23 = #12): riconoscitore MS a priori. Vedi NbmMsPriori.hpp.
#include "NbmMsPriori.hpp"

#include <algorithm>
#include <cmath>
#include <cstring>

#include <QRegularExpression>
#include <QTextStream>

namespace nbm
{
  namespace
  {
    QString clean (QString t)
    {
      t = t.toUpper ();
      t.remove ('<');
      t.remove ('>');
      return t;
    }

    bool hasDigit (QString const& t)
    {
      return std::any_of (t.begin (), t.end (), [] (QChar c) {return c.isDigit ();});
    }

    bool containsBytes (char const * h, int hn, char const * n, int nn)
    {
      for (int i = 0; i + nn <= hn; ++i)
        if (h[i] == n[0] && std::memcmp (h + i, n, size_t (nn)) == 0) return true;
      return false;
    }

    // a ha un carattere in piu' di b: togliendone uno si ottiene b
    bool oneExtra (char const * a, int an, char const * b, int bn)
    {
      if (an != bn + 1) return false;
      int i = 0, j = 0;
      bool skipped = false;
      while (i < an && j < bn)
        {
          if (a[i] == b[j]) {++i; ++j; continue;}
          if (skipped) return false;
          skipped = true;
          ++i;
        }
      return true;
    }

    // pezzo di testo t contro un nominativo c: 0 = nessuna somiglianza; piu' alto = piu' simile
    int fragmentScore (char const * t, int tn, char const * c, int cn)
    {
      if (tn <= 0 || cn <= 0) return 0;
      if (tn == cn && std::memcmp (t, c, size_t (tn)) == 0) return 100;
      if (tn < cn && containsBytes (c, cn, t, tn)) return 60 + tn;              // ping tagliato: un pezzo del nominativo
      // nominativo attaccato ad altri caratteri (due nominativi senza spazio). Solo da 5 caratteri e con 2-4 caratteri
      // in piu': un nominativo corto si trova per caso nelle righe di rumore lunghe (banco 8/12), e con un solo
      // carattere in piu' e' piu' probabile un carattere sbagliato (vale la regola sotto)
      if (cn >= 5 && tn - cn >= 2 && tn - cn <= 4 && containsBytes (t, tn, c, cn)) return 55 + cn;
      if (tn >= 4 && tn <= cn)
        for (int i = 0; i + tn <= cn; ++i)                                       // un carattere sbagliato nel pezzo
          {
            int miss = 0;
            for (int k = 0; k < tn && miss <= 1; ++k) if (t[k] != c[i + k]) ++miss;
            if (miss <= 1) return 40 + tn;
          }
      if (tn >= 5 && (oneExtra (t, tn, c, cn) || oneExtra (c, cn, t, tn))) return 35 + tn;   // un carattere in piu'/meno
      return 0;
    }

    // regola larga, solo per le fonti piccole (nominativi della riga, QSO, PSKReporter): almeno 4 caratteri di fila in
    // comune che coprono il nominativo salvo al piu' 2 caratteri (banco 8/12: «PN3FEE» per KC3FEE, «LA8TEM» e
    // «475KC8TEM» per IC8TEM finivano su un vicino di CALL3). Con 1,3 milioni di nominativi sarebbe un tiro a sorte
    int looseScore (char const * t, int tn, char const * c, int cn)
    {
      int const s = fragmentScore (t, tn, c, cn);
      if (s > 0) return s;
      int best = 0;
      for (int i = 0; i < tn; ++i)
        for (int j = 0; j < cn; ++j)
          {
            int k = 0;
            while (i + k < tn && j + k < cn && t[i + k] == c[j + k]) ++k;
            best = std::max (best, k);
          }
      return best >= 4 && best >= cn - 2 && tn <= cn + 4 ? 30 + best : 0;   // non dentro sequenze di rumore lunghe
    }

    int minFragment (MsTier tier, QString const& t)
    {
      switch (tier)
        {
        case MsTier::Qso: return hasDigit (t) ? 3 : 4;
        case MsTier::Psk: return 4;
        case MsTier::Call3: return hasDigit (t) ? 5 : 6;
        default: return 99;
        }
    }

    double sigmoid (double z) {return 1.0 / (1.0 + std::exp (-z));}

    char const * familyKey (MsFamily f) {return f == MsFamily::Msk ? "MSK" : "TXT";}

    // nominativo base (A-Z, 0-9, al piu' 12 caratteri) <-> numero, cifre in base 37 dalla prima lettera
    int symbolOf (char ch)
    {
      if (ch >= 'A' && ch <= 'Z') return ch - 'A' + 1;
      if (ch >= 'a' && ch <= 'z') return ch - 'a' + 1;
      if (ch >= '0' && ch <= '9') return ch - '0' + 27;
      return 0;
    }

    bool isLetter (char c) {return (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z');}
    bool isDigit (char c) {return c >= '0' && c <= '9';}

    // stessa forma di msLooksLikeCall (prefisso, cifra, 1-4 lettere): CALL3.TXT ha anche voci come «KD0FRTEM29» che
    // al banco 8/12 venivano proposte per i pezzi
    bool callShape (char const * s, int n)
    {
      if (n < 3 || n > 10) return false;
      int d = n - 1;
      while (d >= 0 && !isDigit (s[d])) --d;
      int const suffix = n - 1 - d;
      if (d < 1 || suffix < 1 || suffix > 4) return false;
      for (int i = d + 1; i < n; ++i) if (!isLetter (s[i])) return false;
      int const p = d;   // prefisso s[0..d)
      if (p == 1 || p == 2) return (isLetter (s[0]) && (p == 1 || isLetter (s[1]))) || (p == 2 && (isDigit (s[0]) || isDigit (s[1])) && (isLetter (s[0]) || isLetter (s[1])));
      if (p == 3) return isDigit (s[0]) && isLetter (s[1]) && isLetter (s[2]);
      return false;
    }

    quint64 encodeCall (char const * s, int n)
    {
      if (!callShape (s, n)) return 0;
      quint64 code = 0, mul = 1;
      bool digit = false;
      for (int i = 0; i < n; ++i)
        {
          int const v = symbolOf (s[i]);
          if (!v) return 0;
          digit = digit || v >= 27;
          code += quint64 (v) * mul;
          mul *= 37;
        }
      return digit ? code : 0;
    }

    quint64 encodeCall (QString const& call)
    {
      auto const b = call.toLatin1 ();
      return encodeCall (b.constData (), b.size ());
    }

    void appendDecoded (QByteArray& out, quint64 code)
    {
      while (code)
        {
          int const v = int (code % 37);
          out += v >= 27 ? char ('0' + v - 27) : char ('A' + v - 1);
          code /= 37;
        }
    }

    // parte base di un nominativo con la barra (EA8/OH2TTT -> OH2TTT): la piu' lunga con una cifra
    void baseRange (char const * s, int n, int& b, int& e)
    {
      b = 0;
      e = n;
      if (!std::memchr (s, '/', size_t (n))) return;
      int best = -1, bestLen = 0, start = 0;
      for (int i = 0; i <= n; ++i)
        if (i == n || s[i] == '/')
          {
            int const len = i - start;
            bool dig = false;
            for (int k = start; k < i; ++k) dig = dig || (s[k] >= '0' && s[k] <= '9');
            if (dig && len >= 3 && len > bestLen) {best = start; bestLen = len;}
            start = i + 1;
          }
      if (best >= 0) {b = best; e = best + bestLen;}
    }
  }

  char const * msTierName (MsTier t)
  {
    switch (t)
      {
      case MsTier::Qso: return "QSO";
      case MsTier::Psk: return "PSKReporter";
      case MsTier::Call3: return "CALL3";
      default: return "nessuna";
      }
  }

  MsFamily msFamilyOf (QString const& mode)
  {
    auto const m = mode.toUpper ();
    if (m == "MSK144" || m == "MSKMS") return MsFamily::Msk;
    if (m == "FSK441" || m == "FSK315" || m == "JTMS" || m.startsWith ("ISCAT") || m == "JT6M") return MsFamily::Text;
    return MsFamily::None;
  }

  QString msBaseCall (QString const& call)
  {
    auto const c = clean (call).trimmed ();
    if (!c.contains ('/')) return c;
    QString best;
    for (auto const& p : c.split ('/', Qt::SkipEmptyParts))
      if (hasDigit (p) && p.size () > best.size () && p.size () >= 3) best = p;
    return best.isEmpty () ? c : best;
  }

  bool msLooksLikeCall (QString const& token)
  {
    static QRegularExpression const re {"^(?:[A-Z]{1,2}|[0-9][A-Z]{1,2}|[A-Z][0-9])[0-9][A-Z]{1,4}$"};
    auto const b = msBaseCall (token);
    return b.size () >= 3 && b.size () <= 10 && re.match (b).hasMatch ();
  }

  bool msKnownWord (QString const& token)
  {
    static QRegularExpression const words {"^(?:CQ|DE|QRZ|TNX|TU|QSL|TEST|RO|RR+|R+73|73+|R)$"};
    static QRegularExpression const reports {"^R?[+-]?[0-9]{2,4}$"};
    static QRegularExpression const grid {"^[A-R]{2}[0-9]{2}(?:[A-X]{2})?$"};
    auto const t = clean (token);
    return words.match (t).hasMatch () || reports.match (t).hasMatch () || grid.match (t).hasMatch ();
  }

  bool msFskMode (QString const& mode)
  {
    auto const m = mode.toUpper ();
    return m == "FSK441" || m == "FSK315";
  }

  bool msNothingRecognised (QString const& text, QStringList const& calls)
  {
    // piu' stretta di msKnownWord: li' ogni numero da 2 a 4 cifre e' un rapporto, ma nel testo di rumore «42» o «918»
    // escono per caso. Qui solo i rapporti IARU (26..59) e gli RSQ dei contest (559)
    static QRegularExpression const words {"^(?:CQ|QRZ|TNX|QSL|TEST|RRRR?|RR73|73|R?[2-5][6-9]|R?[1-5][1-9][1-9]|[A-R]{2}[0-9]{2}(?:[A-X]{2})?)$"};
    QStringList bases;
    for (auto const& c : calls)
      {
        auto const b = msBaseCall (c);
        if (b.size () >= 3) bases << b;
      }
    QString t = text.toUpper ();
    for (auto& ch : t)
      if (!((ch >= 'A' && ch <= 'Z') || (ch >= '0' && ch <= '9') || ch == '/')) ch = ' ';
    for (auto const& w : t.simplified ().split (' ', Qt::SkipEmptyParts))
      {
        if (words.match (w).hasMatch () || msLooksLikeCall (w)) return false;
        if (w.size () >= 3)
          for (auto const& b : bases) if (b.contains (w) || w.contains (b)) return false;
      }
    return true;
  }

  // ---------------------------------------------------------------- CALL3

  MsCall3Index MsCall3Index::fromCodes (std::vector<quint64>&& codes)
  {
    std::sort (codes.begin (), codes.end ());
    codes.erase (std::unique (codes.begin (), codes.end ()), codes.end ());
    MsCall3Index x;
    x.blob_.reserve (int (codes.size () * 8 + 1));
    x.blob_ += '\n';
    for (auto c : codes)
      {
        appendDecoded (x.blob_, c);
        x.blob_ += '\n';
      }
    x.codes_ = std::move (codes);
    return x;
  }

  MsCall3Index MsCall3Index::fromText (QByteArray const& text)
  {
    std::vector<quint64> codes;
    codes.reserve (size_t (text.size () / 16));
    char const * p = text.constData ();
    char const * const end = p + text.size ();
    char call[24];
    while (p < end)
      {
        char const * nl = static_cast<char const *> (std::memchr (p, '\n', size_t (end - p)));
        char const * const le = nl ? nl : end;
        if (!(le - p >= 2 && p[0] == '/' && p[1] == '/'))
          {
            int n = 0;
            for (char const * q = p; q < le && *q != ',' && n < int (sizeof call); ++q)
              if (*q != ' ' && *q != '\t' && *q != '\r') call[n++] = (*q >= 'a' && *q <= 'z') ? char (*q - 32) : *q;
            int b, e;
            baseRange (call, n, b, e);
            if (auto const code = encodeCall (call + b, e - b)) codes.push_back (code);
          }
        p = le + 1;
      }
    return fromCodes (std::move (codes));
  }

  MsCall3Index MsCall3Index::fromCalls (QStringList const& calls)
  {
    std::vector<quint64> codes;
    for (auto const& c : calls)
      if (auto const code = encodeCall (msBaseCall (c))) codes.push_back (code);
    return fromCodes (std::move (codes));
  }

  bool MsCall3Index::contains (QString const& baseCall) const
  {
    auto const code = encodeCall (baseCall);
    return code && std::binary_search (codes_.begin (), codes_.end (), code);
  }

  QStringList msParseCall3 (QByteArray const& text)
  {
    QStringList out;
    for (auto const& c : MsCall3Index::fromText (text).blob ().split ('\n'))
      if (!c.isEmpty ()) out << QString::fromLatin1 (c);
    return out;
  }

  QString MsVerdict::mark () const
  {
    QStringList g;
    for (auto const& x : guesses) if (!g.contains ('?' + x.call)) g << '?' + x.call;
    if (!g.isEmpty ()) return g.join (' ');
    return doubtful ? QStringLiteral ("?") : QString {};
  }

  // ---------------------------------------------------------------- gate appreso

  MsPrioriGate::Vec MsPrioriGate::initial (MsFamily f)
  {
    // pesi di partenza scelti a mano (vedi COMMIT-MANCANTI voce 23 per i casi d'esempio)
    if (f == MsFamily::Msk) return {{-0.5, 4.0, 3.0, 2.5, -1.0, 1.0, 0.5, 1.5}};
    return {{-1.0, 3.5, 3.0, 2.5, -0.5, 2.0, 0.3, 0.0}};
  }

  MsPrioriGate::MsPrioriGate () {reset ();}

  void MsPrioriGate::reset ()
  {
    msk_ = initial (MsFamily::Msk);
    text_ = initial (MsFamily::Text);
    nMsk_ = nText_ = 0;
  }

  double MsPrioriGate::probability (MsFamily f, Vec const& x) const
  {
    auto const& w = f == MsFamily::Msk ? msk_ : text_;
    double z = 0;
    for (int i = 0; i < kFeatures; ++i) z += w[i] * x[i];
    return sigmoid (z);
  }

  void MsPrioriGate::learn (MsFamily f, Vec const& x, bool truth)
  {
    if (f == MsFamily::None) return;
    auto& w = f == MsFamily::Msk ? msk_ : text_;
    auto const w0 = initial (f);
    double const err = (truth ? 1.0 : 0.0) - probability (f, x);
    for (int i = 0; i < kFeatures; ++i)
      w[i] = qBound (w0[i] - kSpan, w[i] + kRate * err * x[i], w0[i] + kSpan);
    ++(f == MsFamily::Msk ? nMsk_ : nText_);
  }

  QString MsPrioriGate::save () const
  {
    QString s;
    QTextStream o {&s};
    o << "# NBMODES, riconoscitore MS a priori (voce 23): pesi appresi in questa stazione. Cancellare il file li azzera.\n";
    for (auto f : {MsFamily::Msk, MsFamily::Text})
      {
        o << familyKey (f) << ' ' << updates (f);
        for (double v : weights (f)) o << ' ' << QString::number (v, 'g', 8);
        o << '\n';
      }
    o.flush ();
    return s;
  }

  bool MsPrioriGate::load (QString const& text)
  {
    MsPrioriGate g;
    int found = 0;
    for (auto const& line : text.split ('\n'))
      {
        auto const p = line.simplified ().split (' ');
        if (p.size () != 2 + kFeatures || (p[0] != "MSK" && p[0] != "TXT")) continue;
        MsFamily const f = p[0] == "MSK" ? MsFamily::Msk : MsFamily::Text;
        Vec w;
        auto const w0 = initial (f);
        bool ok = true;
        int const n = p[1].toInt (&ok);
        for (int i = 0; ok && i < kFeatures; ++i)
          {
            w[i] = p[2 + i].toDouble (&ok);
            ok = ok && std::isfinite (w[i]);
            if (ok) w[i] = qBound (w0[i] - kSpan, w[i], w0[i] + kSpan);
          }
        if (!ok) continue;
        (f == MsFamily::Msk ? g.msk_ : g.text_) = w;
        (f == MsFamily::Msk ? g.nMsk_ : g.nText_) = n;
        ++found;
      }
    if (!found) {reset (); return false;}
    *this = g;
    return true;
  }

  // ---------------------------------------------------------------- riconoscitore

  void MsPrioriCore::setMyCall (QString const& call)
  {
    auto const mine = msBaseCall (call);
    if (mine == myCall_) return;
    QStringList others = qso_;
    if (!others.isEmpty ()) others.removeFirst ();   // posto 0: il mio nominativo
    myCall_ = mine;
    setQsoCalls (others);
  }

  void MsPrioriCore::setQsoCalls (QStringList const& calls)
  {
    QStringList list {myCall_};   // posto 0 riservato al mio nominativo (anche vuoto)
    for (auto const& c : calls)
      {
        auto const b = msBaseCall (c);
        if (b.size () >= 3 && !list.contains (b)) list << b;
      }
    qso_ = list;
    qsoSet_.clear ();
    for (auto const& c : qso_) if (!c.isEmpty ()) qsoSet_.insert (c);
  }

  void MsPrioriCore::setPskActive (QSet<QString> const& calls)
  {
    pskSet_.clear ();
    psk_.clear ();
    for (auto const& c : calls)
      {
        auto const b = msBaseCall (c);
        if (b.size () >= 3 && !pskSet_.contains (b)) {pskSet_.insert (b); psk_ << b;}
      }
    std::sort (psk_.begin (), psk_.end ());
  }

  MsTier MsPrioriCore::tierOf (QString const& call) const
  {
    auto const b = msBaseCall (call);
    if (b.isEmpty ()) return MsTier::None;
    if (qsoSet_.contains (b)) return MsTier::Qso;
    if (pskSet_.contains (b)) return MsTier::Psk;
    if (call3_ && call3_->contains (b)) return MsTier::Call3;
    return MsTier::None;
  }

  MsGuess MsPrioriCore::complete (QString const& fragment, QStringList const& lineCalls) const
  {
    QString t;
    for (auto ch : clean (fragment)) if (ch.isLetterOrNumber ()) t += ch;
    if (t.size () < 3) return {};
    QByteArray const tb = t.toLatin1 ();
    int const tn = tb.size ();
    // prima i nominativi gia' riconosciuti nella stessa riga: un pezzo storpiato di uno di loro (banco 8/12:
    // «DG4JCB» accanto a «KG4JCB») non va attribuito a un altro nominativo di CALL3
    if (tn >= 4)
      {
        int top = 0;
        QString best;
        int ties = 0;
        for (auto const& c : lineCalls)
          {
            auto const cb = c.toLatin1 ();
            int const s = looseScore (tb.constData (), tn, cb.constData (), cb.size ());
            if (s <= 0 || s < top || s == 100) continue;
            if (s > top) {top = s; best = c; ties = 0;}
            else if (c != best) ++ties;
          }
        if (top > 0 && !ties) return MsGuess {t, best, tierOf (best)};
      }
    int const maxScore = 60 + tn;   // un pezzo vero di un nominativo: piu' di cosi' non si trova
    for (auto tier : {MsTier::Qso, MsTier::Psk, MsTier::Call3})
      {
        if (tn < minFragment (tier, t)) continue;
        if (tier == MsTier::Call3 && tn > 14) continue;   // nessun nominativo (fino a 10) con 2-4 caratteri attaccati: e' rumore
        int top = 0;
        QList<QByteArray> best;
        auto const consider = [&] (char const * c, int cn) {
            int const s = tier == MsTier::Call3 ? fragmentScore (tb.constData (), tn, c, cn) : looseScore (tb.constData (), tn, c, cn);
            if (s <= 0 || s < top) return;
            QByteArray const call {c, cn};
            if (s > top) {top = s; best.clear ();}
            if (!best.contains (call)) best << call;
          };
        if (tier != MsTier::Call3)
          {
            for (auto const& c : tier == MsTier::Qso ? qso_ : psk_)
              if (!c.isEmpty ())
                {
                  auto const cb = c.toLatin1 ();
                  consider (cb.constData (), cb.size ());
                }
          }
        else if (call3_)
          {
            // si scorre tutto il testo di CALL3; ci si ferma appena due nominativi diversi contengono il pezzo
            auto const& blob = call3_->blob ();
            char const * p = blob.constData () + 1;
            char const * const end = blob.constData () + blob.size ();
            while (p < end && !(top >= maxScore && best.size () > 1))
              {
                char const * nl = static_cast<char const *> (std::memchr (p, '\n', size_t (end - p)));
                if (!nl) break;
                int const cn = int (nl - p);
                // scarto veloce: lunghezze troppo diverse non danno nessun punteggio
                if (cn >= tn - 1 || (cn >= 4 && cn < tn)) consider (p, cn);
                p = nl + 1;
              }
          }
        if (best.size () == 1) return MsGuess {t, QString::fromLatin1 (best.first ()), tier};
        if (best.size () > 1) return {};   // piu' candidati ugualmente vicini: nessuna proposta
      }
    return {};
  }

  void MsPrioriCore::expire (qint64 nowMs)
  {
    while (!pending_.isEmpty () && (nowMs - pending_.first ().ms > kConfirmMs || pending_.size () > kMaxPending))
      {
        auto const p = pending_.takeFirst ();
        // IC8TEM-Claude (8/12, banco): una stazione nota (QSO, PSKReporter, CALL3) che fa un solo ping non e' una prova
        // di riga falsa: con «non confermata = falsa» per tutte, il banco FSK441 spingeva in grigio il 36% delle righe
        // vere. Insegna «falsa» solo la riga senza nessun nominativo di una fonte
        if (nowMs - p.ms > kConfirmMs && p.tier == MsTier::None)
          {
            gate_.learn (p.fam, p.x, false);
            ++learnedFalse_;
          }
      }
  }

  void MsPrioriCore::confirm (QStringList const& calls, QString const& utc)
  {
    for (int i = pending_.size () - 1; i >= 0; --i)
      {
        auto const& p = pending_[i];
        if (p.utc == utc) continue;
        if (std::none_of (calls.begin (), calls.end (), [&p] (QString const& c) {return p.calls.contains (c);})) continue;
        gate_.learn (p.fam, p.x, true);
        ++learnedTrue_;
        pending_.removeAt (i);
      }
  }

  MsVerdict MsPrioriCore::judge (MsPrioriInput const& in, qint64 nowMs)
  {
    MsVerdict v;
    MsFamily const fam = msFamilyOf (in.mode);
    if (fam == MsFamily::None) return v;
    v.judged = true;
    expire (nowMs);

    double counted = 0, recognized = 0;
    double fQso = 0, fPsk = 0, fCall3 = 0;
    auto const note = [&] (MsTier t, double w) {
        if (t == MsTier::Qso) fQso = std::max (fQso, w);
        else if (t == MsTier::Psk) fPsk = std::max (fPsk, w);
        else if (t == MsTier::Call3) fCall3 = std::max (fCall3, w);
        if (t != MsTier::None && (v.tier == MsTier::None || int (t) < int (v.tier))) v.tier = t;
      };
    // modi a caratteri: un carattere che non sta in un nominativo («KG4JC$», «0Y*B») e' un errore di decodifica e
    // separa i pezzi, invece di incollarli (banco 8/12)
    QString text = in.message;
    if (fam == MsFamily::Text)
      for (auto& ch : text)
        if (!(ch.isLetterOrNumber () || ch == '/')) ch = ' ';
    auto const tokens = text.simplified ().split (' ', Qt::SkipEmptyParts);
    // nominativi scritti per intero nella riga e presenti in una fonte: si cercano per primi coi pezzi
    QStringList lineCalls;
    for (auto const& tok : tokens)
      {
        auto const t = clean (tok);
        if (msLooksLikeCall (t) && tierOf (t) != MsTier::None && !lineCalls.contains (msBaseCall (t))) lineCalls << msBaseCall (t);
      }
    for (auto const& tok : tokens)
      {
        auto const t = clean (tok);
        if (t.size () < 2 || t == "...") continue;   // lettere sole e nominativi «<...>» non dicono nulla
        counted += 1;
        if (msKnownWord (t)) {recognized += 1; continue;}
        bool const callLike = msLooksLikeCall (t);
        if (callLike)
          {
            auto const b = msBaseCall (t);
            auto const tier = tierOf (b);
            if (tier != MsTier::None)
              {
                recognized += 1;
                if (!v.calls.contains (b)) v.calls << b;
                note (tier, 1.0);
                continue;
              }
          }
        if (fam == MsFamily::Text)
          {
            auto const g = complete (t, lineCalls);
            if (!g.call.isEmpty ())
              {
                // un pezzo completato solo da CALL3 (1,3 milioni di nominativi) vale meno di uno del QSO o di PSKReporter
                double const w = g.tier == MsTier::Call3 ? 0.4 : 0.6;
                recognized += w;
                note (g.tier, w);
                if (!lineCalls.contains (g.call)) v.guesses << g;   // gia' scritto per intero nella riga: niente segno
                continue;
              }
          }
        if (callLike)
          {
            auto const b = msBaseCall (t);
            if (!v.unknownCalls.contains (b)) v.unknownCalls << b;
            if (!v.calls.contains (b)) v.calls << b;
          }
      }

    MsPrioriGate::Vec const x {{1.0, fQso, fPsk, fCall3, v.unknownCalls.isEmpty () ? 0.0 : 1.0,
                                counted > 0 ? recognized / counted : 0.0, qBound (-1.0, in.snr / 10.0, 2.5),
                                in.source == 'B' ? 1.0 : 0.0}};
    v.p = gate_.probability (fam, x);
    v.doubtful = v.p < kThreshold;

    QStringList reason;
    // voce 905: in FSK441 una riga senza niente di riconoscibile e' sempre grigia, anche se i pesi appresi in questa stazione
    // dicono «vera» (la costante puo' salire fino a +2). Un pezzo completato da una fonte («?IC8TEM») e' riconoscibile
    if (msFskMode (in.mode) && v.tier == MsTier::None && msNothingRecognised (in.message, qso_ + QStringList {myCall_}))
      {
        v.doubtful = true;
        reason << QStringLiteral ("niente di riconoscibile");
      }
    reason << QStringLiteral ("p=%1").arg (v.p, 0, 'f', 2) << QStringLiteral ("fonte=%1").arg (msTierName (v.tier));
    if (!v.unknownCalls.isEmpty ()) reason << QStringLiteral ("sconosciuti=") + v.unknownCalls.join (',');
    for (auto const& g : v.guesses)
      reason << QStringLiteral ("pezzo %1->%2 (%3)").arg (g.fragment, g.call, msTierName (g.tier));
    v.reason = reason.join (' ');

    // apprendimento: i nominativi della riga (non il mio: compare in troppe righe) confermano le righe precedenti
    // di un altro periodo che li contenevano; questa riga aspetta la sua conferma per 10 minuti
    QStringList ids;
    for (auto const& c : v.calls) if (c != myCall_ && !ids.contains (c)) ids << c;
    for (auto const& g : v.guesses) if (g.call != myCall_ && !ids.contains (g.call)) ids << g.call;
    if (!ids.isEmpty ())
      {
        confirm (ids, in.utc);
        pending_.append ({in.utc, ids, fam, x, nowMs, v.tier});
        expire (nowMs);
      }
    return v;
  }

  MsPrioriMark& msPrioriMark ()
  {
    static MsPrioriMark m;
    return m;
  }
}
